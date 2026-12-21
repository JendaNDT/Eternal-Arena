#include "Bots.h"

namespace Tide
{
namespace
{
double Value(int Type,const FPlayer& P)
{
    if (Type<=3)
    {
        if (!P.Has(Type)) return Type==3?35:28;
        return P.Count(Type)<=2?15:0;
    }
    if (Type<=5) return P.Armor<75?(Type==4?36:20):0;
    if (Type==6) return P.HP<100?10+(100-P.HP)*.43:0;
    for (int W=1;W<=3;++W) if (P.Has(W) && P.Count(W)<Limit[W]/3) return 14;
    return 0;
}
}

// Seconds from the current step. Ingress includes the return journey.
// A level can rise between reaching the objective and leaving via the ramp.
static double Traverse(const FBotCourse& M,const FObservation& S,double Start,double Distance)
{
    const double UntilWet=FMath::Max(0.,(S.Water->Boundary[1]-S.Water->Step(S.Step))/60.-Start);
    const double Dry=FMath::Min(Distance,UntilWet*M.Run);
    return Start+Dry/M.Run+(Distance-Dry)/S.Water->Run;
}

static double Turn(const FSkill& Skill,double Yaw,FVector Offset)
{
    // A bot can strafe while turning. Charge a conservative full turn on entry.
    return FMath::Abs(FRotator::NormalizeAxis(Offset.Rotation().Yaw-Yaw))/Skill.TurnRate;
}

// Dijkstra on directed actions. Risk affects route cost, never the physical step.
void FBotBrain::Plan(const FBotCourse& Map,const FSkill& Skill,const FPlayer& Self,const FObservation& S)
{
    const int Count=Map.Nodes.Num();
    TArray<double> Cost;
    TArray<int> Parent;
    TArray<ETravel> Mode;
    TBitArray<> Closed(false,Count);
    Cost.Init(1.e12,Count); Parent.Init(-1,Count); Mode.Init(ETravel::Run,Count);
    Cost[S.Anchor]=0;
    TArray<double> Arrival;
    const bool TideAware=S.Water!=nullptr;
    if (TideAware)
    {
        Arrival.Init(0.,Count);
        const FVector Join=Map.Nodes[S.Anchor].Feet-S.Feet;
        Arrival[S.Anchor]=Join.Size()/Map.Run+(Map.Run-FMath::Min(Self.Speed.Size2D(),Map.Run))/Map.Acceleration+
            (Join.Size2D()>Map.Arrival?Turn(Skill,Self.Yaw,Join):0.);
    }
    const bool Enemy=Last.Id>=0 && S.Tick<Forget;
    const bool Flee=Self.HP<=Map.LowHealth;
    for (int Step=0;Step<Count;++Step)
    {
        int U=-1;
        for (int J=0;J<Count;++J)
            if (!Closed[J] && (U<0 || Cost[J]<Cost[U])) U=J;
        if (U<0 || Cost[U]>=1.e12) break;
        Closed[U]=true;
        for (const FLink& Link:Map.Nodes[U].Links)
        {
            const int V=Link.To;
            double Risk=V==AvoidNode?5000:0;
            if (Enemy && Flee && FVector::Dist(Map.Nodes[V].Feet,Last.Center)<Map.Avoid) Risk+=1200;
            const double NewCost=Cost[U]+Link.Cost+Risk;
            if (NewCost>=Cost[V]) continue;
            if (TideAware)
            {
                const auto& Dest=Map.Nodes[V];
                if (Dest.Low() && S.Closed()) continue;
                const auto Leg=Dest.Feet-Map.Nodes[U].Feet;
                const double Face=Parent[U]<0?Self.Yaw:(Map.Nodes[U].Feet-Map.Nodes[Parent[U]].Feet).Rotation().Yaw;
                double T=Arrival[U]+Turn(Skill,Face,Leg)*(Parent[U]<0?1.:.28);
                if (Dest.Low())
                {
                    T=Traverse(Map,S,T,Link.Cost);
                    if (Link.Via==ETravel::Drop) T+=.3;
                    const double Back=FMath::Min(Dest.Remaining[0],Dest.Remaining[1]);
                    const double Safe=Traverse(Map,S,T+Map.Dwell+180./Skill.TurnRate,Back)+Map.Reserve;
                    if (T*60>=S.Water->Boundary[0]-S.Water->Step(S.Step) || Safe*60>=S.Deadline) continue;
                }
                else T+=Link.Cost/Map.Run;
                Arrival[V]=T;
            }
            Cost[V]=NewCost; Parent[V]=U; Mode[V]=Link.Via;
        }
    }
    double High=-1.e12;
    int Target=S.Anchor;
    ETask Next=ETask::Patrol;
    for (int J=0;J<Count;++J)
    {
        const auto& N=Map.Nodes[J];
        if (Cost[J]>1.e11 || J==AvoidNode) continue;
        const double D=FVector::Dist(N.Feet,S.Feet);
        const double Metres=Cost[J]*.01;
        const double FromEnemy=Enemy?FVector::Dist(Last.Center,N.Feet)*.01:0;
        auto Offer=[&](double Score,ETask Job)
        {
            if (J==Goal && Job==Task) Score+=7;
            if (Score>High) { High=Score; Target=J; Next=Job; }
        };
        if (D>1000) Offer(4+Dice.FRandRange(0,7)-FMath::Abs(Metres-22)*.45,ETask::Patrol);
        if (D>650 && Enemy)
        {
            if (Flee) Offer(FMath::Min(FromEnemy,22.)-Metres*.55,ETask::Retreat);
            else Offer(13+Skill.Aggression*28-Metres*.50-FromEnemy*1.6,ETask::Hunt);
        }
        const int K=N.Site;
        if (K<0 || D<75) continue;
        const int Type=Map.Types[K];
        const double Reward=Value(Type,Self);
        if (Reward<=0) continue;
        const double Wait=(int64(Depleted[K])-S.Tick)/60.;
        if (Wait>0 && (!Skill.PredictItems || Wait>Skill.PredictItems/60. || Wait>Metres/8.+.25)) continue;
        const bool Heal=Type==6 && Flee;
        Offer(Reward+Dice.FRandRange(0,5)-Metres*.77+(Heal?54:0)+(Wait>0?7:0),
              Heal?ETask::Retreat:ETask::Loot);
    }
    const bool Expiring=TideAware && S.Water->Step(S.Step)>S.Water->Boundary[0]-900 && !S.Closed();
    const bool Returning=Expiring && Path.ContainsByPredicate([&](const FLink& Link)
        {return Map.Nodes[Link.To].Low();});
    if (Target==Goal && !Returning && Path.IsValidIndex(Index) && AvoidNode<0 && S.Tick>=EscapeUntil)
    {
        Task=Next; PlanAt=S.Tick+Map.Think;
        return;
    }
    Path.Reset();
    for (int V=Target;V>=0;V=Parent[V]) Path.Add({V,Mode[V],0});
    Index=Path.Num()-1;
    Goal=Target; Task=Next;
    PlanAt=S.Tick+Map.Think;
    AvoidNode=-1;
}

FAction FBotBrain::Decide(const FBotCourse& Map,const FSkill& Skill,const FPlayer& P,const FObservation& S)
{
    const uint32 Now=S.Tick;
    if (S.Emergency) return Evacuate(Map,Skill,P,S);
    if (Evacuating || Phase!=S.Phase)
    {
        Evacuating=false; Door=-1; RampExit=-1; Failed=0; LastNode=-1;
        Goal=Index=AvoidNode=-1; PlanAt=EscapeUntil=0; Phase=S.Phase;
        CheckAt=Now+Map.Recover; LongAt=Now+Map.Recover*3;
        Progress=Now; Check=LongCheck=S.Feet; Best=1.e8;
    }
    if (S.Visible.Id>=0)
    {
        if (Last.Id!=S.Visible.Id || Last.Life!=S.Visible.Life || Now>=Forget)
        {
            Alert=Now+Skill.Reaction;
            ErrorAt=0; PlanAt=0;
        }
        Last=S.Visible; Forget=Now+Map.Memory;
    }
    const bool Track=Last.Id>=0 && Now<Forget;
    const bool Seen=S.Visible.Id>=0 && Now>=Alert;
    const bool NeedsAid=P.HP<=Map.LowHealth;
    // Finish a slope along its axis. A rim just beyond the cutout may be
    // closer in a straight line but cannot be reached by walking sideways.
    if (P.Ground && P.Normal.Z<.999 && RampExit<0)
    {
        double Nearby=350;
        for (auto Pair:Map.Slopes)
        {
            const FVector A=Map.Nodes[Pair.X].Feet, B=Map.Nodes[Pair.Y].Feet;
            const double Gap=FMath::PointDistToSegment(S.Feet,A,B);
            if (Gap>=Nearby) continue;
            Nearby=Gap;
            if (S.Closed() && Map.Nodes[Pair.X].Low()) { RampExit=Pair.Y; continue; }
            RampExit=(P.Speed|(B-A))>=0?Pair.Y:Pair.X;
            if (Path.IsValidIndex(Index) && Path[Index].Via==ETravel::Ramp &&
                (Path[Index].To==Pair.X || Path[Index].To==Pair.Y)) RampExit=Path[Index].To;
        }
    }
    if (RampExit>=0 && (!P.Ground || (P.Normal.Z>=.999 && FVector::Dist(S.Feet,Map.Nodes[RampExit].Feet)<160)))
    {
        RampExit=-1;
        PlanAt=0;
        Index=-1;
    }
    if (Now>=CheckAt)
    {
        const bool Blocked=FVector::Dist(S.Feet,Check)<135;
        const bool Circle=Now>=LongAt && FVector::Dist(S.Feet,LongCheck)<330;
        if (Now>=LongAt) { LongAt=Now+Map.Recover*3; LongCheck=S.Feet; }
        Check=S.Feet;
        CheckAt=Now+Map.Recover;
        if (Blocked || Circle || Now-Progress>uint32(Map.Recover*2))
        {
            // Escape from a wall or an unproductive cycle via a different visible anchor.
            ++Recoveries;
            RampExit=-1;
            AvoidNode=Index>=0 && Path.IsValidIndex(Index)?Path[Index].To:Goal;
            EscapeUntil=Now+Map.Recover;
            PlanAt=0; Progress=Now; Best=1.e8;
        }
    }
    if (Now>=PlanAt || Index<0 || (NeedsAid && Task!=ETask::Retreat && Now>=Reconsider))
    {
        Plan(Map,Skill,P,S);
        Reconsider=Now+Map.Think;
    }
    while (Index>=0)
    {
        const auto& L=Path[Index];
        const auto& V=Map.Nodes[L.To].Feet;
        const double Reach=Index==0?58:Map.Arrival;
        const double Left=FVector::Dist(V,S.Feet);
        if (Left+40<Best) { Best=Left; Progress=Now; }
        if (Left>Reach) break;
        --Index;
        Best=1.e8; Progress=Now;
    }
    FAction A;
    A.Task=Task;
    FVector Dest=S.Feet;
    if (Index>=0)
    {
        A.Travel=Path[Index].Via;
        Dest=Map.Nodes[Path[Index].To].Feet;
    }
    if (RampExit>=0)
    {
        A.Travel=ETravel::Ramp;
        Dest=Map.Nodes[RampExit].Feet;
        // A bridge ramp meets the deck along a concave seam. At its graph
        // endpoint the capsule is still on the slope. Aim past that seam
        // until we get flat contact, otherwise steering reverses in place.
        for (const auto& Pair:Map.Slopes)
        {
            if (Map.Nodes[Pair.X].Low() || (RampExit!=Pair.X && RampExit!=Pair.Y)) continue;
            const FVector Base=Map.Nodes[Pair.X].Feet;
            const FVector Out=(Base-Map.Nodes[Pair.Y].Feet).GetSafeNormal2D();
            if (Index>=0 && Path[Index].Via==ETravel::Run && FVector::Dist(S.Feet,Base)<=Map.Arrival)
            {
                // A lateral skid at the foot must not send a runner back up
                // when the next leg of the planned route leaves the bridge.
                const FVector Leg=Map.Nodes[Path[Index].To].Feet-Base;
                if (FMath::Abs(Leg.Z)<1. && (Leg|Out)>0) RampExit=Pair.X;
            }
            if (RampExit==Pair.X) Dest=Base+Out*Map.Arrival;
            break;
        }
    }
    else if (Now<EscapeUntil)
    {
        A.Task=ETask::Escape;
        Dest=Exit;
        A.Travel=ETravel::Run;
        if (FVector::Dist(Dest,S.Feet)<95) EscapeUntil=Now;
    }
    const FVector Offset=Dest-S.Feet;
    // Compensate for inertia at corners without ever setting velocity.
    FVector Dir=(Offset-P.Speed.GetSafeNormal2D()*FMath::Min(P.Speed.Size2D()*.115,Offset.Size2D()*.45)).GetSafeNormal2D();
    if (Seen && !NeedsAid && A.Task==ETask::Hunt && Now>=EscapeUntil && A.Travel==ETravel::Run &&
        FVector::Dist(S.Eye,Last.Center)<850 && Offset.Size2D()>250)
    {
        const double Side=(Now/45)%2?1.:-1.;
        Dir+=FVector(-Dir.Y,Dir.X,0)*Side*.49;
        A.Task=ETask::Evade;
    }
    if (S.SafeMask!=255 && S.SafeMask && A.Travel==ETravel::Run)
    {
        double Merit=-2;
        FVector Safe=Dir;
        for (int K=0;K<8;++K) if (S.SafeMask&(1<<K))
        {
            const FVector Try=FRotator(0,45*K,0).Vector();
            const double Dot=Try|Dir;
            if (Dot>Merit) { Merit=Dot; Safe=Try; }
        }
        if (Merit<.924) Dir=Safe;
    }
    A.Move=Dir;
    A.Weapon=P.Weapon;
    A.Aim=Dir.Rotation();
    if (!Track || Now<Alert || A.Task==ETask::Escape) return A;
    const double Range=FVector::Distance(S.Eye,Last.Center);
    auto Ready=[&](int W){return P.Has(W) && P.Count(W)>0;};
    int W=0;
    if (Range<920 && Ready(2)) W=2;
    else if (Range>1720 && Ready(3)) W=3;
    else if (Range>520 && Range<1940 && Ready(1)) W=1;
    else if (Ready(3)) W=3;
    else if (Range<1550 && Ready(2)) W=2;
    if (P.Next>P.Clock && (!P.Weapon || Ready(P.Weapon))) W=P.Weapon;
    A.Weapon=W;
    if (Now>=ErrorAt)
    {
        ErrorAt=Now+FMath::Max(9,Skill.Reaction);
        YawError=Dice.FRandRange(-1,1)*Skill.Error;
        PitchError=Dice.FRandRange(-1,1)*Skill.Error*.60;
    }
    const bool Extra=P.Count(W)>=2;
    A.Alt=(W==0 && Range>900 && Range<1900 && (Now/53)%5==0) ||
          (W==1 && Extra && Range<600) || (W==2 && Extra && Range>940) ||
          (W==3 && Extra && Range<1650 && (Now/69)%3==0);
    const double Velocity=W==1&&!A.Alt?3200:A.Alt?(W==0?2500:W==2?1600:W==3?4000:0):0;
    const FVector Aim=Last.Center+Last.Speed.GetSafeNormal2D()*Last.Speed.Size2D()*
        (Velocity?FMath::Min(.65,Range/Velocity)*Skill.Lead:0.);
    A.Aim=(Aim-S.Eye).Rotation();
    A.Aim.Yaw+=YawError;
    A.Aim.Pitch+=PitchError;
    A.Shoot=Seen && (W!=1 || !A.Alt || A.Aim.Pitch>-50);
    if (S.JumpSafe && Skill.Aggression>.5 && Now>=NextJump && P.Ground && A.Travel==ETravel::Run &&
        Offset.Size2D()>640 && FMath::Abs(Offset.Z)<25 && Seen && P.Speed.Size2D()>600 &&
        (Dir|P.Speed.GetSafeNormal2D())>.94)
    {
        A.Travel=ETravel::Jump;
        NextJump=Now+220;
    }
    return A;
}
}
