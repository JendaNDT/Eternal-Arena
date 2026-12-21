#include "Duel.h"
#include "Practice.h"
#include "FlowData.h"
#include "PrilivArena.h"
#include "Engine/World.h"

using namespace Tide;

namespace
{
// First entry into the vertical capsule inflated by the projectile radius.
double Entry(FVector A,FVector Unit,FVector Center,double Extra,const FFlowTuning& T)
{
    const FVector Offset=A-Center;
    const double Half=T.Half-T.Radius, Radius=T.Radius+Extra;
    double Best=1.e9;
    auto Solve=[&](FVector D,FVector V,bool Cylinder)
    {
        const double a=V.SizeSquared(), b=D|V, c=D.SizeSquared()-Radius*Radius;
        if (a<1.e-10 && c>0) return;
        const double Discriminant=b*b-a*c;
        if (Discriminant<0) return;
        const double Hit=c<=0?0:(-b-FMath::Sqrt(Discriminant))/a;
        if (Hit>=0 && (!Cylinder || FMath::Abs(Offset.Z+Unit.Z*Hit)<=Half)) Best=FMath::Min(Best,Hit);
    };
    Solve(FVector(Offset.X,Offset.Y,0),FVector(Unit.X,Unit.Y,0),true);
    for (int Sign:{-1,1}) Solve(Offset+FVector(0,0,Sign*Half),Unit,false);
    return Best;
}

double Surface(FVector Point,FVector Center,const FFlowTuning& T)
{
    const double Half=T.Half-T.Radius;
    Center.Z+=FMath::Clamp(Point.Z-Center.Z,-Half,Half);
    return FMath::Max(0.,FVector::Dist(Point,Center)-T.Radius);
}
}

bool FDuel::Wall(FVector A,FVector B,double Radius,FHitResult* Hit) const
{
    FHitResult Temp;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DuelWall),false,&R);
    if (Radius>0) return R.GetWorld()->SweepSingleByChannel(Hit?*Hit:Temp,A,B,FQuat::Identity,
        ECC_Visibility,FCollisionShape::MakeSphere(Radius),Q);
    return R.GetWorld()->LineTraceSingleByChannel(Hit?*Hit:Temp,A,B,ECC_Visibility,Q);
}

// Score the next corner from the server snapshot, not from a bot's target.
// A second shooter is dangerous even when the nearest one is behind cover.
// Each opponent contributes once, taking the worse of the two exit samples.
double FDuel::ExitRisk(int Slot,int StartIndex) const
{
    const FVector Eyes(0,0,R.T.Eye);
    double Risk=0;
    for (int K=0;K<Seats;++K)
    {
        const auto& Enemy=State.P[K];
        if (K==Slot || !Enemy.Alive() || State.Allies(Slot,K)) continue;
        double Worst=0;
        for (const FVector& Feet:Rules.Exits[StartIndex])
        {
            const FVector Center=Feet+FVector(0,0,R.T.Half+.4);
            const FVector Delta=Center-Enemy.Pos;
            const double Gap=Delta.Size();
            if (Gap>=Rules.Exposure) continue;
            const FVector Eye=Enemy.Pos+Eyes;
            if (Wall(Eye,Center) && Wall(Eye,Center+Eyes)) continue;
            const bool Aimed=(Enemy.Aim().Vector()|Delta.GetSafeNormal())>.87;
            const double RiskAtExit=(Aimed?17.:11.)*(1.-Gap/Rules.Exposure);
            Worst=FMath::Max(Worst,RiskAtExit);
        }
        Risk+=Worst;
    }
    return FMath::Min(22.,Risk);
}

void FDuel::Spawn(int I)
{
    auto& P=State.P[I];

    const auto Starts=Flow::At(R.Plant->Data,TEXT("spawns"));
    double Best=-1.e6;
    const bool Returning=P.Life && !P.HP && Fighting();
    const bool Crowded=Returning && !State.Teams && Population()>=Rules.CrowdedAt;
    int Index=-1;
    FVector Place{};
    float Yaw=0;
    for (int J=0;J<14;++J)
    {
        auto D=Flow::At(Starts,*FString::Printf(TEXT("S%d"),J+1));
        if (State.Cycle && Basin.Closed(State.ActiveSteps,Flow::V(D,TEXT("feet_cm")))) continue;
        FVector A=Flow::V(D,TEXT("center_cm"))+FVector(0,0,.4);
        double Range=100., Clearance=100.;
        if (R.GetWorld()->OverlapBlockingTestByChannel(A,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(R.T.Radius,R.T.Half),FCollisionQueryParams(NAME_None,false,&R))) continue;
        FVector Eyes=FVector(0,0,R.T.Eye);
        bool Visible=false;
        for (int K=0;K<Capacity;++K)
        {
            auto& Enemy=State.P[K];
            if (K==I || !Enemy.Alive()) continue;
            double Separation=FVector::Dist(A,Enemy.Pos)*.01;
            Clearance=FMath::Min(Clearance,Separation);
            if (State.Allies(I,K)) continue;
            Range=FMath::Min(Range,Separation);
            if (!Wall(Enemy.Pos+Eyes,A) || !Wall(Enemy.Pos+Eyes,A+Eyes)) Visible=true;
        }
        if (Clearance<2) continue;
        bool Threat=false;
        for (auto& B:State.Bolts) if (B.Id && !State.Allies(I,B.Owner))
        {
            FVector From(B.Pos);
            if (FMath::PointDistToSegment(A,From,From+FVector(B.Velocity)*.5)<300) Threat=true;
        }
        for (int K=0;K<Capacity;++K) if (K!=I && !State.Allies(I,K) && State.Traps[K].Until &&
            FVector::Dist(A,FVector(State.Traps[K].Pos))<350.) Threat=true;
        double Noise;
#if !UE_BUILD_SHIPPING
        if (PairedExercise) Noise=ExerciseDice.FRand();
        else
#endif
        Noise=FMath::FRand();
        const bool Recent=State.Frame-Used[J]<uint32(Rules.RecentFrames);
        double Rank=FMath::Min(Range,24.)-12*Visible-8*Threat-6*Recent
            -4*(P.Life && FVector::Dist(A,Death[I])<800)+Noise*.1;
        if (Range>=10 && !Visible && !Threat) Rank+=50;
        const bool Home=State.Teams && P.Team==Rules.Starts[J];
        if (Home) Rank+=100;
        if (Rank<=Best) continue; // Remaining terms only subtract.
        if (Returning)
        {
#if !UE_BUILD_SHIPPING
            if (!ReferenceRank)
#endif
            {
                Rank-=ExitRisk(I,J);
                if (Crowded) Rank-=Rules.RunoutCost[J];
                if (State.Cycle && Basin.Phase(State.ActiveSteps)==EWater::Alarm &&
                    Basin.Contains(A) && A.Z<300) Rank-=8;
            }
        }
        if (Rank>Best) { Best=Rank; Place=A; Yaw=Flow::N(D,TEXT("yaw_deg")); Index=J; }
    }
    if (Index<0) { P.Active=1; P.HP=0; P.Return=.15; return; }
    Used[Index]=State.Frame;
    if (State.Teams) UE_LOG(LogTemp,Display,TEXT("TDM spawn id=%u team=%d start=%d home=%d"),P.Number,P.Team,Index+1,Rules.Starts[Index]==P.Team);
#if !UE_BUILD_SHIPPING
    if (DryMetrics) Birth[I]={Index+1,Life+1,P.Life!=0 && P.HP==0};
#endif
    const uint8 Level=P.Bot;
    auto Stats=static_cast<FStats&>(P);
    Reservations[I].Source=-1;
    P=FPlayer{};
    P.Active=1; P.Life=++Life; P.Bot=Level; static_cast<FStats&>(P)=Stats;
    P.Pos=P.Spawn=Place; P.Yaw=Yaw;
    Peers[I].Queue.Reset();
    UE_LOG(LogTemp,Display,TEXT("DUEL spawn slot=%d S%d life=%u hp=%d ammo=%d shield=%.1f rank=%.1f"),
        I,Index+1,P.Life,P.HP,P.Ammo,P.Shield,Best);
}

void FDuel::Apply(const FPlayer& P)
{
    R.Pos=P.Pos; R.Speed=P.Speed; R.FloorN=P.Normal;
    R.Clock=P.Clock; R.Edge=P.Edge; R.Queue=P.Queue; R.Locked=P.Locked; R.NextFire=P.Next;
    R.Stride=P.Stride; R.Grounded=P.Ground!=0; R.HP=P.HP; R.Ammo=P.Ammo;
    R.Waiting=R.Fire=false;
}

void FDuel::Simulate(int I,FPlayer& P,const FIntent& C,uint32 Step)
{
    if (!P.Alive()) return;
    P.Yaw=C.Yaw; P.Pitch=C.Pitch;
    if (C.Weapon!=P.Weapon && P.Has(C.Weapon))
    {
        P.Weapon=C.Weapon;
        if (!Silent) R.Feedback=0;
        P.Next=FMath::Max(P.Clock+.30,P.Next);
    }
    const bool B=(C.Keys&Alternate)!=0;
    static constexpr int ModeIds[][2]={{Beam,Disc},{Rocket,Pressure},{Fan,Shard},{Needle,Dart}};
    static constexpr double Intervals[][2]={{.12,.65},{.82,.95},{.75,1.05},{1.10,1.35}};
    const int Mode=ModeIds[P.Weapon][B];
    const int Price=P.Weapon?(B?2:1):0;
    bool Boosting=false;
    if ((B || (C.Keys&Trigger)) && P.Clock+1.e-7>=P.Next)
    {
        Boosting=Mode==Pressure && P.Ground && -P.Pitch>=R.T.MinDown;
        if (P.Count(P.Weapon)>=Price && (!Boosting || P.HP>R.T.Cost))
        {
#if !UE_BUILD_SHIPPING
            if (Server && DryMetrics && Fighting())
                UE_LOG(LogTemp,Display,TEXT("BAL fire %u %u %d"),State.Frame,P.Life,Boosting?int(Boost):Mode);
#endif
            P.Shield=0;
            if (!Boosting)
            {
                if (P.Weapon) P.Stock(P.Weapon)-=Price;
                // Preserve the fractional remainder for continuous automatic fire.
                double At=P.Clock;
                if (Mode==Beam && P.Next>0 && At-P.Next<StepTime) At=P.Next;
                P.Next=At+Intervals[P.Weapon][B];
                if (Server) Shoot(I,Mode);
            }
            else if (Server) Cue(Boost,I,P.Pos,P.Pos-FVector(0,0,94));
            if (!Silent) Discharge(P.Life,C.Seq,Boosting?Boost:Mode);
        }
        else
        {
            Boosting=false;
            if (!Silent && (B || R.Feedback<=0))
            {
                R.Message=P.Count(P.Weapon)<Price?TEXT("Chybí munice   /   1   Spona"):TEXT("Málo zdraví na odraz");
                R.Feedback=.8; R.Tone(5);
            }
        }
    }
    Apply(P);
    const auto Look=R.Look;
    R.Look=P.Aim();
    if (C.Keys&Hop) R.Queue=R.Clock;
    R.Fire=Boosting;
    int Hops=R.Hops;
    auto Wish=FRotator(0,P.Yaw,0).RotateVector(FVector(C.Forward,C.Right,0));
    const FWaterStep FlowStep{&Basin,State.Cycle?Basin.Level(Step):0};
    R.Advance(StepTime,Wish,(C.Keys&Held)!=0,FlowStep);
    R.Look=Look;
    P.Pos=R.Pos; P.Speed=R.Speed; P.Normal=R.FloorN;
    P.Clock=R.Clock; P.Edge=R.Edge; P.Queue=R.Queue; P.Locked=R.Locked; P.Next=R.NextFire;
    P.Stride=R.Stride; P.Ground=R.Grounded; P.HP=R.HP; P.Ammo=R.Ammo;
    if (FVector::Dist(P.Pos,P.Spawn)>Rules.ProtectionRadius) P.Shield=0;
    if (Server && R.Hops>Hops && !Boosting) Cue(Leap,I,P.Pos,P.Pos);
}

void FDuel::Cue(int Kind,int I,FVector A,FVector B,int Target,int Amount)
{
    const uint32 Id=++State.LastCue;
    Events[(Id-1)%UE_ARRAY_COUNT(Events)]={FVector3f(A),FVector3f(B),Id,uint8(Kind),uint8(I),uint8(Target),uint8(FMath::Min(Amount,255)),
        State.P[I].Life,State.P[I].Ack,State.P[Target].Life,State.Tick};
    for (auto& Peer:Peers) if (Peer.Addr && Id-Peer.Event>UE_ARRAY_COUNT(Events))
    {
        Peer.Event=Id-UE_ARRAY_COUNT(Events);
        UE_LOG(LogTemp,Warning,TEXT("FFA cosmetic backlog resync"));
    }
    if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL event stage=%d t=%d kind=%d from=%d to=%d amount=%d"),State.Stage,State.Age,Kind,I,Target,Amount);
}

bool FDuel::Damage(int I,int Victim,int Amount,FVector From,bool Electric,int Mode)
{
    auto& P=State.P[Victim];
    if (State.Allies(I,Victim) || !P.Alive() || (!Electric && P.Safe()) || Amount<=0) return false;
    auto& Record=Reservations[Victim];
    if (I!=Victim) { Record.Source=I; Record.At=State.Frame; }
    const int Absorbed=Electric?0:FMath::Min(P.Armor,Amount/2);
#if !UE_BUILD_SHIPPING
    // Record the actual origin of deferred impacts, even after switching weapons.
    if (DryMetrics && Fighting() && Mode>=0 && I!=Victim)
        UE_LOG(LogTemp,Display,TEXT("BAL hit %u %u %d %d %d %d"),State.Frame,P.Life,Mode,
            FMath::Min(P.HP,Amount-Absorbed),Absorbed,int(Amount-Absorbed>=P.HP));
#endif
    P.Armor-=Absorbed;
    P.HP=FMath::Max(0,P.HP-Amount+Absorbed);
    if (Lab && Absorbed)
        UE_LOG(LogTemp,Display,TEXT("DUEL absorbed stage=%d raw=%d plate=%d hp=%d armor=%d"),State.Stage,Amount,Absorbed,P.HP,P.Armor);
    if (Electric) P.LastShock=State.ActiveSteps;
    else Cue(Hit,I,From,P.Pos,Victim,Amount);
    if (!P.HP)
    {
        P.Return=2; P.Speed=FVector::ZeroVector; Death[Victim]=P.Pos;
        P.Owned=1; P.Ammo=P.Comb=P.Spindle=P.Armor=P.Weapon=0;
        Peers[Victim].Queue.Reset();
        int Credit=I;
        if (Victim==I && Record.Source>=0 && State.Frame-Record.At<=uint32(Rules.Credit)) Credit=Record.Source;
        if (Fighting() || State.Phase==Paused || State.Phase==Resuming)
        {
            ++P.Deaths;
#if !UE_BUILD_SHIPPING
            if (DryMetrics)
            {
                UE_LOG(LogTemp,Display,TEXT("FLOW death %u %u %d %d %d %d %d %d"),State.Frame,P.Life,Credit,
                    Victim,int(Electric),WaterDepth(P.Pos,State.ActiveSteps),int(P.Bot),Record.Source);
                const auto Foot=State.P[Credit].Pos-FVector(0,0,R.T.Half+.4);
                UE_LOG(LogTemp,Display,TEXT("DRY down %u %u %d %d %.1f %.1f %.1f"),
                    State.Frame,P.Life,Credit,Victim,Foot.X,Foot.Y,Foot.Z);
            }
#endif
            auto& Owner=State.P[Credit];
            if (State.Teams && Owner.Team) State.Points[Owner.Team-1]+=Credit==Victim?-1:1;
            if (Credit==Victim) --P.Score;
            else { ++Owner.Score; ++Owner.Kills; }
            if (!Owner.Active && Reservations[Credit].Identity.IsValid())
                Ledger.Add(Reservations[Credit].Identity,static_cast<const FStats&>(Owner));
        }
        Cue(Down,Credit,From,P.Pos,Victim);
        if (Lab) UE_LOG(LogTemp,Display,TEXT("FFA down source=%d victim=%d credit=%d score=%d"),I,Victim,Credit,State.P[Credit].Score);
    }
    return true;
}

uint32 FDuel::Forecast(int Ahead) const
{
    if (!State.Cycle) return 0;
    return State.ActiveSteps+(Fighting()?Pending.Num()+Ahead:0);
}

int FDuel::WaterDepth(FVector Center,uint32 Step) const
{
    const FVector Feet=Center-FVector(0,0,R.T.Half+.4);
    return State.Cycle?Basin.Depth(Basin.Level(Step),Feet):0;
}

void FDuel::FloodDamage()
{
    if (!State.Cycle || !Fighting()) return;
    for (int I=0;I<Seats;++I)
    {
        auto& P=State.P[I];
        if (!P.Alive() || WaterDepth(P.Pos,State.ActiveSteps)<=Basin.Deep) continue;
        P.Dose+=Basin.Drain;
        if (P.Dose>=60)
        {
            P.Dose-=60;
            Damage(I,I,1,P.Pos,true);
        }
    }
}

void FDuel::Shoot(int I,int Kind)
{
    auto& P=State.P[I];
    FVector A=P.Pos+FVector(0,0,R.T.Eye), Unit=P.Aim().Vector();
    FVector Muzzle=A+Unit*55+P.Aim().RotateVector(FVector(0,13,-12));
    if (Kind==Beam || Kind==Fan || Kind==Needle)
    {
        // Only rewind the other capsule. Never trust a client-provided timestamp or target.
        // The displayed snapshot has travelled to the player AND the intent has travelled back.
        // Include display interpolation and bound the whole history search to 250 ms.
        int Frames=Delay+FMath::Clamp(FMath::RoundToInt(State.Ping[I]*.06)+Peers[I].Queue.Num(),0,11);
        const auto& Past=!P.Bot && History.Num()>=Frames?History[History.Num()-Frames]:State;
        const int Rays=Kind==Fan?9:1;
        const double Reach=Kind==Fan?2400:Kind==Needle?8000:4800;
        int DamageSum[Capacity]={};
        bool LiveHit=false,PastHit=false;
        FVector Endpoint=A+Unit*Reach;
        for (int Ray=0;Ray<Rays;++Ray)
        {
            double Angle=(Ray-1)*UE_PI*.25;
            FVector Dir=Unit;
            if (Ray) Dir=P.Aim().RotateVector(FVector(1,.08748866353*cos(Angle),.08748866353*sin(Angle)).GetSafeNormal());
            FHitResult Cover;
            double Distance=Wall(A,A+Dir*Reach,0,&Cover)?Cover.Distance:Reach;
            int Nearest=-1;
            for (int J=0;J<Capacity;++J)
            {
                if (J==I || State.Allies(I,J)) continue;
                const auto& T=Past.P[J];
                const auto& Now=State.P[J];
                if (!Ray && Now.Alive() && Entry(A,Dir,Now.Pos,0,R.T)<Reach) LiveHit=true;
                if (!T.Alive() || T.Life!=Now.Life) continue;
                double D=Entry(A,Dir,T.Pos,0,R.T);
                if (D<Distance) { Distance=D; Nearest=J; }
            }
            if (Nearest>=0 && !Past.P[Nearest].Safe())
            {
                PastHit=true;
                DamageSum[Nearest]+=Kind==Fan?11:Kind==Needle?70:14;
            }
            if (!Ray) Endpoint=A+Dir*Distance;
            else Cue(Petal,I,Muzzle,A+Dir*Distance,0,Ray);
        }
        for (int J=0;J<Capacity;++J) if (DamageSum[J])
            Hits.Add({I,J,DamageSum[J],Kind,A});
        Cue(Kind,I,Muzzle,Endpoint);
        if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL rewind frames=%d ping=%.1f live_hit=%d past_hit=%d rays=%d"),
            Frames,State.Ping[I],LiveHit,PastHit,Rays);
    }
    else if (Kind==Pressure)
    {
        Cue(Pressure,I,Muzzle,A+Unit*600);
        for (int J=0;J<Capacity;++J)
        {
            auto& Target=State.P[J];
            FVector V=Target.Pos-A;
            if (I==J || State.Allies(I,J) || !Target.Alive() || V.Size()>600 || (V.GetSafeNormal()|Unit)<.8660254 || Wall(A,Target.Pos)) continue;
            Hits.Add({I,J,18,Kind,A,Unit});
        }
    }
    else
    {
        const int Speed=Kind==Disc?2500:Kind==Shard?1600:Kind==Dart?4000:3200;
        const int Ticks=Kind==Disc?96:Kind==Shard?72:Kind==Dart?60:120;
        const int Spread=Kind==Shard?1:0;
        for (int J=-Spread;J<=Spread;++J)
        {
            const FVector Velocity=P.Aim().RotateVector(FRotator(0,J*8,0).Vector())*Speed;
            bool Added=false;
            for (auto& B:State.Bolts) if (!B.Id)
            {
                Added=true;
                B={FVector3f(A),FVector3f(Velocity),++Serial,uint8(I),uint8(Kind),0,uint8(Ticks)};
                if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL bolt stage=%d kind=%d offset=%d speed=%.0f ticks=%d"),
                    State.Stage,Kind,J*8,Velocity.Size(),Ticks);
                break;
            }
            if (!Added) UE_LOG(LogTemp,Error,TEXT("FFA projectile pool exhausted"));
        }
        Cue(Kind,I,Muzzle,A+Unit*80);
    }
}

void FDuel::Projectiles()
{
    for (auto& B:State.Bolts)
    {
        if (!B.Id) continue;
        const int I=B.Owner;
        double Time=StepTime;
        for (int Segment=0;Segment<2 && Time>0;++Segment)
        {
            FVector A(B.Pos), V(B.Velocity), End=A+V*Time, Unit=V.GetSafeNormal();

            FHitResult Cover;
            bool Block=Wall(A,End,10,&Cover);
            double Distance=Block?Cover.Distance:V.Size()*Time;
            int VictimId=-1;
            for (int J=0;J<Capacity;++J) if (J!=I && !State.Allies(I,J) && State.P[J].Alive())
            {
                double EntryAt=Entry(A,Unit,State.P[J].Pos,10,R.T);
                if (EntryAt<Distance) { Distance=EntryAt; VictimId=J; }
            }
            bool Direct=VictimId>=0;
            if (!Direct && !Block) { B.Pos=FVector3f(End); break; }
            FVector Point=Direct?A+Unit*Distance:FVector(Cover.Location);
            if (B.Kind==Disc && !Direct && !B.Banked && FMath::Abs(Cover.Normal.Z)<.5)
            {
                B.Banked=1;
                B.Pos=FVector3f(Point+Cover.Normal*.3);
                B.Velocity=FVector3f(V.MirrorByVector(Cover.Normal));
                Time*=1-Cover.Time;
                Cue(Bounce,I,Point,Point+FVector(B.Velocity)*.04);
                continue;
            }
            B.Id=0;
            if (B.Kind==Dart)
            {
                if (Direct)
                {
                    Damage(I,VictimId,40,A,false,B.Kind);
                    Cue(Fizzle,I,Point,A,0,B.Kind);
                }
                else
                {
                    auto& Trap=State.Traps[I];
                    if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL anchor stage=%d frame=%u replacing=%d"),State.Stage,State.Frame,Trap.Until>State.Frame);
                    Trap={FVector3f(Point),State.Frame+84,0};
                    Cue(Anchor,I,Point,A);
                }
            }
            else if (B.Kind==Shard)
            {
                if (Direct) Damage(I,VictimId,35,A,false,B.Kind);
                Cue(Fizzle,I,Point,A,0,B.Kind);
            }
            else if (B.Kind==Disc)
            {
                if (Direct) Damage(I,VictimId,38,A,false,B.Kind);
                Cue(Fizzle,I,Point,A,0,B.Kind);
            }
            else
            {
                Cue(Burst,I,Point,A);
                for (int J=0;J<Capacity;++J)
                {
                    if (J==VictimId) { Damage(I,J,76,A,false,B.Kind); continue; }
                    auto& Victim=State.P[J];
                    double Range=Surface(Point,Victim.Pos,R.T);
                    if (!Victim.Alive() || Range>=350) continue;
                    bool Occluded=Wall(Point,Victim.Pos);
                    if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL splash stage=%d victim=%d cm=%.1f blocked=%d"),State.Stage,J,Range,Occluded);
                    if (!Occluded) Damage(I,J,FMath::RoundToInt((1-Range/350)*(J==I?30:60)),Point,false,B.Kind);
                }
            }
            break;
        }
        if (--B.Ticks==0 && B.Id)
        {
            if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL bolt-expired stage=%d kind=%d"),State.Stage,B.Kind);
            B.Id=0;
        }
    }
}

// Resolve all instant attacks after collecting the step's intents, even on a mutual kill.
void FDuel::ResolveHits()
{
    for (const auto& H:Hits)
    {
        auto& Target=State.P[H.Victim];
        if (!Damage(H.Source,H.Victim,H.Points,H.From,false,H.Mode) || !Target.Alive() || H.Push.IsZero()) continue;
        Target.Speed=(Target.Speed+H.Push.GetSafeNormal2D()*880).GetClampedToMaxSize2D(R.T.Cap);
        Target.Speed.Z=FMath::Max(360.,Target.Speed.Z);
        Target.Ground=0; Target.Edge=-100;
    }
    Hits.Reset();
}
