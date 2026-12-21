#include "Bots.h"
#include "Practice.h"
#include "FlowData.h"
#include "Serialization/JsonSerializer.h"

using namespace Tide;

namespace
{
Flow::Doc RulesFile(const TCHAR* Name)
{
    FString Text;
    Flow::Doc Data;
    if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectDir()/TEXT("Design")/Name)) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Data) || !Data ||
        Flow::N(Data,TEXT("schema"))!=1 || Data->GetStringField(TEXT("map"))!=TEXT("Priliv"))
        UE_LOG(LogTemp,Fatal,TEXT("Invalid bot data: %s"),Name);
    return Data;
}
}

void FBotTeam::Load(const FSite* Stands)
{
    using namespace Flow;
    auto Config=RulesFile(TEXT("Bots.json"));
    auto Course=RulesFile(TEXT("Priliv.nav.json"));
    auto Ticks=[](Doc D,const TCHAR* K){return FMath::RoundToInt(60*N(D,K));};
    const auto Flood=At(Config,TEXT("flood"));
    Map.Reserve=N(Flood,TEXT("reserve_s")); Map.Switch=N(Flood,TEXT("switch_s"));
    Map.Dwell=N(Flood,TEXT("task_s")); Map.Clearance=100*N(Flood,TEXT("safety_m"));
    Map.Think=Ticks(Config,TEXT("rethink_s"));
    Map.Memory=Ticks(Config,TEXT("memory_s"));
    Map.Recover=Ticks(Config,TEXT("recover_s"));
    Map.Arrival=100*N(Config,TEXT("waypoint_m"));
    Map.Avoid=100*N(Config,TEXT("avoid_m"));
    Map.Sight=100*N(Config,TEXT("sight_m"));
    Map.ViewCos=FMath::Cos(FMath::DegreesToRadians(.5*N(Config,TEXT("fov_deg"))));
    Map.LowHealth=int(N(Config,TEXT("retreat_hp")));
    const auto& Levels=Config->GetArrayField(TEXT("profiles"));
    if (Levels.Num()!=5) UE_LOG(LogTemp,Fatal,TEXT("Expected five profiles"));
    auto D=Levels[Level-1]->AsObject();
    Skill.Reaction=Ticks(D,TEXT("reaction_s"));
    Skill.PredictItems=Ticks(D,TEXT("timer_s"));
    Skill.Error=N(D,TEXT("error_deg"));
    Skill.TurnRate=N(D,TEXT("turn_dps"));
    Skill.Aggression=N(D,TEXT("aggression"));
    Skill.Lead=N(D,TEXT("lead"));
    for (auto& V:Course->GetArrayField(TEXT("nodes")))
    {
        const auto Point=Flow::Vector(V->AsArray());
        Map.Nodes.AddDefaulted_GetRef().Feet=Flow::P(Point.X,Point.Y,Point.Z);
    }
    const auto& Run=Course->GetArrayField(TEXT("run"));
    if (Map.Nodes.Num()<Sites || Map.Nodes.Num()!=Run.Num()) UE_LOG(LogTemp,Fatal,TEXT("Invalid navigation graph"));
    auto Add=[&](int A,int B,ETravel Type)
    {
        if (!Map.Nodes.IsValidIndex(A) || !Map.Nodes.IsValidIndex(B) || A==B)
            UE_LOG(LogTemp,Fatal,TEXT("Invalid graph link %d to %d"),A,B);
        auto& Node=Map.Nodes[A];
        Node.Links.Add({B,Type,FVector::Dist(Node.Feet,Map.Nodes[B].Feet)});
    };
    for (int I=0;I<Run.Num();++I)
        for (auto& V:Run[I]->AsArray()) Add(I,int(V->AsNumber()),ETravel::Run);
    for (auto Key:{TEXT("ramp"),TEXT("drop")})
        for (auto& V:Course->GetArrayField(Key))
        {
            const auto& Pair=V->AsArray();
            int A=int(Pair[0]->AsNumber()), B=int(Pair[1]->AsNumber());
            if (*Key=='r') { Map.Slopes.Emplace(A,B); Add(A,B,ETravel::Ramp); Add(B,A,ETravel::Ramp); }
            else Add(A,B,ETravel::Drop);
        }
    const auto Escape=At(Course,TEXT("flood"));
    const auto& Exits=Escape->GetArrayField(TEXT("exits"));
    if (Exits.Num()!=2 || Map.Reserve<=0 || Map.Switch<0 || Skill.TurnRate<=0)
        UE_LOG(LogTemp,Fatal,TEXT("Invalid escape parameters"));
    for (int I=0;I<2;++I)
    {
        const auto& A=Exits[I]->AsArray();
        auto& Door=Map.Mouth[I];
        Door={int(A[0]->AsNumber()),int(A[1]->AsNumber()),A[2]->AsNumber(),A[3]->AsNumber()};
        if (!Map.Slopes.Contains(FIntPoint(Door.Low,Door.High)) || Door.Wet<=Door.Deep || Door.Wet>1)
            UE_LOG(LogTemp,Fatal,TEXT("Invalid evacuation ramp"));
    }
    for (auto& V:Escape->GetArrayField(TEXT("floor")))
    {
        const auto& A=V->AsArray();
        auto& Node=Map.Nodes[int(A[0]->AsNumber())];
        for (int I=0;I<2;++I)
        {
            Node.Next[I]=int(A[1+2*I]->AsNumber());
            Node.Remaining[I]=100*A[2+2*I]->AsNumber();
        }
    }
    for (const auto& Node:Map.Nodes) if (Node.Low())
        for (int I=0;I<2;++I)
        {
            const int J=Node.Next[I];
            if (!Node.Links.ContainsByPredicate([J](const FLink& Link){ return Link.To==J; }) ||
                (J!=Map.Mouth[I].High && (!Map.Nodes[J].Low() || Map.Nodes[J].Remaining[I]>=Node.Remaining[I])))
                UE_LOG(LogTemp,Fatal,TEXT("Invalid downhill cost in evacuation route"));
        }
    for (int K=0;K<Sites;++K)
    {
        int J=int(N(At(Course,TEXT("sites")),*Stands[K].Id));
        if (!Map.Nodes.IsValidIndex(J) || !Map.Nodes[J].Feet.Equals(Stands[K].Pos,1))
            UE_LOG(LogTemp,Fatal,TEXT("Stale navigation data at %s"),*Stands[K].Id);
        Map.Nodes[J].Site=K;
        Map.Types[K]=Stands[K].Type;
    }
}

void FDuel::ConfigureBots(const FSession* Options)
{
    const TCHAR* Args=FCommandLine::Get();
    int N=0, Level=3;
    if (Lab) return;
    if (Options) { N=Options->Bots; Level=Options->Level; }
    else
    {
        FParse::Value(Args,TEXT("Bots="),N);
        FParse::Value(Args,TEXT("BotLevel="),Level);
    }
    if (!N) return;
    int MaxBots=Seats-1;
#if !UE_BUILD_SHIPPING
    // Isolated comparison runs finish before Receive(), never on a playable host.
    int Seed=0;
    if (!Embedded && !Options && BindIp==0x7f000001 && DryMetrics && N>=2 &&
        FParse::Param(Args,TEXT("BotExercise")) && FParse::Param(Args,TEXT("BotTrace")) &&
        FParse::Param(Args,TEXT("NoSound")) && FParse::Value(Args,TEXT("BalanceSeed="),Seed) && Seed>0)
    {
        PairedExercise=true;
        MaxBots=Seats;
        ExerciseDice.Initialize(Seed);
        ReferenceRank=FParse::Param(Args,TEXT("ReferenceRank"));
        if (ReferenceRank) Rules.ProtectionRadius=300.;
        UE_LOG(LogTemp,Display,TEXT("BALANCE isolated seed=%d reference=%d"),Seed,int(ReferenceRank));
    }
#endif
    if (N<1 || N>MaxBots || Level<1 || Level>5)
    {
        UE_LOG(LogTemp,Error,TEXT("Use -Bots=1..7 and -BotLevel=1..5"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    Bots=MakeShared<FBotTeam>();
    Bots->Count=N; Bots->Level=Level;
    Bots->Load(Site);
    Bots->Map.Run=R.T.Speed; Bots->Map.Acceleration=R.T.Acceleration;
#if !UE_BUILD_SHIPPING
    Bots->Trace=BindIp==0x7f000001 && FParse::Param(Args,TEXT("unattended")) && FParse::Param(Args,TEXT("BotTrace"));
    Bots->Accelerated=Bots->Trace && N>=2 && FParse::Param(Args,TEXT("BotExercise"));
    if (Bots->Trace && (Bots->Accelerated || FParse::Param(Args,TEXT("BotEndurance")))) Rules.Frags=State.Goal=1000;
    if (Bots->Accelerated) SeatBots();
#endif
    UE_LOG(LogTemp,Display,TEXT("BOT configured n=%d level=%d nodes=%d reaction=%d timer=%d goal=%d"),
        N,Level,Bots->Map.Nodes.Num(),Bots->Skill.Reaction,Bots->Skill.PredictItems,State.Goal);
}

// Reserve the high slots. No socket, no fabricated client connection or score.
void FDuel::SeatBots()
{
    for (int I=Seats-Bots->Count;I<Seats;++I)
    {
        auto& P=State.P[I];
        if (P.Bot) continue;
        P.Team=SideFor(true);
        P.Bot=Bots->Level;
        P.Number=++Number;
        Peers[I].Confirmed=true;
        Spawn(I);
    }
}

void FDuel::BotIntent(int I,FIntent& C)
{
    auto& P=State.P[I];
    auto& B=Bots->Mind[I];
    const auto& Map=Bots->Map;
    FObservation S;
    S.Tick=State.Frame;
    S.Feet=P.Pos-FVector(0,0,R.T.Half+.4);
    S.Eye=P.Pos+FVector(0,0,R.T.Eye);
    if (P.Life!=B.Life)
    {
        B=FBotBrain{};
        B.Life=P.Life;
        B.Dice.Initialize(int32(P.Life*71237u+I*3331u+State.Round));
        B.CheckAt=S.Tick+Map.Recover; B.LongAt=S.Tick+Map.Recover*3;
        B.Check=B.LongCheck=S.Feet; B.Progress=S.Tick;
        B.SupplySeq=P.SupplySeq;
    }
    const FVector Forward=P.Aim().Vector();
    auto Visible=[&](FVector Point)
    {
        const FVector Delta=Point-S.Eye;
        return Delta.SizeSquared()<=FMath::Square(Map.Sight) && (Forward|Delta.GetSafeNormal())>=Map.ViewCos &&
               !Wall(S.Eye,Point);
    };
    // Never hand the planner an enemy list, hidden health, inventory or remote respawn clock.
    double Best=Map.Sight+1;
    for (int J=0;J<Seats;++J)
    {
        const auto& OtherBody=State.P[J];
        if (J==I || State.Allies(I,J) || !OtherBody.Alive() || OtherBody.Safe()) continue;
        const double Distance=FVector::Dist(S.Eye,OtherBody.Pos)*(J==B.Last.Id?.72:1.);
        if (Distance<Best && Visible(OtherBody.Pos))
        {
            S.Visible={J,OtherBody.Life,OtherBody.Pos,OtherBody.Speed};
            Best=Distance;
        }
    }
    if (State.Cycle && Fighting())
    {
        S.Water=&Basin;
        S.Step=State.ActiveSteps;
        S.Phase=int(Basin.Phase(S.Step));
        S.Depth=WaterDepth(P.Pos,S.Step);
        const int DeepAt=Basin.Boundary[1]+1+Basin.Deep*(Basin.Boundary[2]-Basin.Boundary[1])/Basin.Top;
        S.Deadline=DeepAt-Basin.Step(S.Step);
#if !UE_BUILD_SHIPPING
        S.ClosedExit=Bots->ClosedExit;
#endif
        // A falling body is already committed. Do not select the bridge overhead.
        S.Emergency=S.Closed() && Basin.Contains(S.Feet) &&
            (S.Feet.Z<396 || (!P.Ground && P.Speed.Z<=0 &&
                !Wall(P.Pos,FVector(P.Pos.X,P.Pos.Y,2.))));
        if (S.Closed() && !S.Emergency && P.Ground && P.Normal.Z>.999)
        {
            // Local ground probes, including the space needed to brake. A ray
            // under the bridge must not treat a floor eight metres below as safe.
            const double Coasting=P.Speed.Size2D()/(2*R.T.Acceleration);
            const auto Future=S.Feet+P.Speed*Coasting;
            const auto Flight=S.Feet+P.Speed*(2*R.T.Jump/R.T.Gravity);
            S.JumpSafe=!Basin.Contains(Flight) && !Basin.Contains((S.Feet+Flight)*.5);
            for (int K=0;K<8;++K)
            {
                const auto Landing=Future+FRotator(0,45*K,0).Vector()*Map.Clearance;
                if (!Basin.Contains(Landing)) continue;
                if (!Wall(Landing+FVector(0,0,180),Landing-FVector(0,0,70)))
                    S.SafeMask&=~(1u<<K);
            }
            if (S.SafeMask!=255) S.JumpSafe=false;
        }
        if (S.Emergency)
        {
            for (int J=0;J<2;++J)
            {
                const auto& Box=Basin.Area[J+1];
                const auto& V=S.Feet;
                if (V.X>=Box.Min.X && V.X<=Box.Max.X && V.Y>=Box.Min.Y && V.Y<=Box.Max.Y)
                    if (J!=S.ClosedExit) S.OnSlope=J;
            }
            const auto Shift=FVector(0,0,R.T.Half+4.);
            const auto Shape=FCollisionShape::MakeCapsule(R.T.Radius,R.T.Half);
            FCollisionQueryParams Query(SCENE_QUERY_STAT(EscapeLink),false,&R);
            auto Clear=[&](int J)
            {
                const FVector End=Map.Nodes[J].Feet+Shift;
                return !R.GetWorld()->SweepTestByChannel(S.Feet+Shift,End,FQuat::Identity,ECC_Pawn,Shape,Query);
            };
            const bool Current=B.Path.IsValidIndex(B.Index) && B.Evacuating;
            if (Current && B.Index>0 && S.OnSlope<0 && P.Ground)
                S.Blocked=!Clear(B.Path[B.Index].To);
            if (!Current || S.Blocked || B.Phase!=S.Phase || S.Tick-B.BestAt>=uint32(Map.Recover) ||
                (S.OnSlope>=0 && S.OnSlope!=B.Door))
            {
                double Distance=1.e10;
                for (int J=0;J<Map.Nodes.Num();++J)
                {
                    if (!Map.Nodes[J].Low()) continue;
                    const double D=FVector::Dist2D(Map.Nodes[J].Feet,S.Feet);
                    if (D<Distance) { Distance=D; S.Anchor=J; }
                    if (S.OnSlope<0 && D<1150 && Clear(J)) S.Connect.Add(J);
                }
            }
        }
    }
    const bool Collected=P.SupplySeq!=B.SupplySeq;
    if (Collected)
    {
        B.SupplySeq=P.SupplySeq; ++B.Picks;
        if (Site[P.LastSite].Type==6) ++B.Heals;
        B.PlanAt=0;
        if (Bots->Trace) UE_LOG(LogTemp,Display,TEXT("BOT pickup i=%d frame=%u site=%s task=%d"),I,S.Tick,*Site[P.LastSite].Id,int(B.Task));
    }
    if (Collected || (S.Tick+I)%10==0)
    {
        for (int K=0;K<Sites;++K)
        {
            if (Submerged(K,State.ActiveSteps))
            {
                B.Depleted[K]=S.Tick+Basin.Boundary[4]-Basin.Step(State.ActiveSteps);
                continue;
            }
            const bool Mine=Collected && P.LastSite==K;
            if (!Mine && (FVector::Dist(S.Feet,Site[K].Pos)>2000 || !Visible(Site[K].Pos+FVector(0,0,65)))) continue;
            const bool Empty=State.Ready[K]>S.Tick;
            if (!Empty) B.Depleted[K]=0;
            else if (Bots->Skill.PredictItems && (Mine || (B.SeenGen[K] && B.SeenGen[K]==State.Generation[K] && !B.Depleted[K])))
                B.Depleted[K]=S.Tick+Site[K].Respawn;
            else B.Depleted[K]=FMath::Max(B.Depleted[K],S.Tick+110u);
            B.SeenGen[K]=State.Generation[K];
        }
    }
    // Project the runner onto a nearby accessible segment, even after knockback.
    double Nearest=1.e10, Escape=-1.e10;
    const bool Check=S.Tick>=B.CheckAt;
    const bool Replan=B.Evacuating || B.Phase!=S.Phase || Check || B.RampExit>=0 || S.Tick>=B.PlanAt || B.Index<0 || S.Visible.Id!=B.Last.Id || P.HP<=Map.LowHealth;
    if (!S.Emergency && Replan)
    {
        for (int J=0;J<Map.Nodes.Num();++J)
        {
            if (S.Closed() && Map.Nodes[J].Low()) continue;
            const FVector Delta=Map.Nodes[J].Feet-S.Feet;
            double Distance=Delta.Size()+FMath::Abs(Delta.Z)*.7;
            if (Distance>Nearest && (!Check || Distance>950)) continue;
            const FVector End=P.Pos+Delta;
            if (Wall(P.Pos,End,38)) continue;
            if (Distance<Nearest) { Nearest=Distance; S.Anchor=J; }
            if (Check && Distance<950 && Distance>240 && J!=B.Goal)
            {
                double Merit=Distance-B.Dice.FRandRange(0,260)-FMath::Abs(Delta.Z)-
                    (Delta.GetSafeNormal2D()|P.Speed.GetSafeNormal2D())*180;
                if (Merit>Escape) { Escape=Merit; B.Exit=Map.Nodes[J].Feet; }
            }
        }
        if (S.Anchor<0)
        {
            for (int J=0;J<Map.Nodes.Num();++J)
            {
                if (S.Closed() && Map.Nodes[J].Low()) continue;
                double D=FVector::Dist(S.Feet,Map.Nodes[J].Feet);
                if (D<Nearest) { Nearest=D; S.Anchor=J; }
            }
        }
        if (Check && Escape<0) B.Exit=Map.Nodes[S.Anchor].Feet;
    }
    else if (!S.Emergency) S.Anchor=B.Goal;
    const int Previous=B.Recoveries;
#if !UE_BUILD_SHIPPING
    const bool WasLeaving=B.Evacuating;
    const int PreviousDoor=B.Door;
#endif
    const auto Action=B.Decide(Map,Bots->Skill,P,S);
#if !UE_BUILD_SHIPPING
    if (DryMetrics && (WasLeaving!=B.Evacuating || PreviousDoor!=B.Door))
        UE_LOG(LogTemp,Display,TEXT("FLOW route %u %u %u %d %d %d %d %d %.1f %.1f %.1f %.2f"),
            State.Frame,State.ActiveSteps,P.Life,I,int(B.Evacuating),B.Evacuating?B.Door:PreviousDoor,
            P.HP,S.Depth,S.Feet.Y,-S.Feet.X,S.Feet.Z,B.Budget);
#endif
    C=ToInput(P,Action,Bots->Skill);
    if (C.Keys&Hop) ++B.Jumps;
    if (C.Keys&(Trigger|Alternate))
    {
        ++B.Attacks;
        if (C.Keys&Alternate) ++B.AltShots;
        if (Bots->Trace && (S.Visible.Id<0 || State.Allies(I,S.Visible.Id) || S.Tick<B.Alert))
            UE_LOG(LogTemp,Error,TEXT("BOT unseen attack"));
    }
    if (Bots->Trace && Previous!=B.Recoveries)
        UE_LOG(LogTemp,Display,TEXT("BOT escape i=%d frame=%u anchor=%d goal=%d"),I,S.Tick,S.Anchor,B.Goal);
}

void FDuel::TraceBots()
{
    if (!Fighting()) return;
    if (State.Frame%120==0) for (int I=0;I<Seats;++I) if (Peers[I].Addr && Peers[I].Confirmed)
        UE_LOG(LogTemp,Display,TEXT("BOT RTT i=%d ms=%.1f"),I,State.Ping[I]);
    FString Board;
    for (auto& V:State.P) if (V.Active)
        Board+=FString::Printf(TEXT(" %u,%d,%d,%d,%d"),V.Number,int(V.Bot),V.Score,V.Kills,V.Deaths);
    if (State.Teams)
    {
        Board+=FString::Printf(TEXT(" | %d %d"),State.Points[0],State.Points[1]);
        for (auto& V:State.P) if (V.Active) Board+=FString::Printf(TEXT(" %d"),int(V.Team));
    }
    UE_LOG(LogTemp,Display,TEXT("BOT truth %u%s"),State.Frame,*Board);
    if (State.Frame%15) return;
#if !UE_BUILD_SHIPPING
    if (DryMetrics)
    {
        for (int I=0;I<Seats;++I)
        {
            const auto& P=State.P[I];
            if (!P.Alive()) continue;
            const auto* Brain=P.Bot?&Bots->Mind[I]:nullptr;
            const auto V=P.Pos-FVector(0,0,R.T.Half+.4);
            UE_LOG(LogTemp,Display,TEXT("FLOW sample %u %u %d %u %d %d %d %.0f %.0f %.0f %d %d %d %d %d"),
                State.Frame,State.ActiveSteps,I,P.Life,int(P.Bot),int(P.Team),int(P.HP),V.Y,-V.X,V.Z,
                WaterDepth(P.Pos,State.ActiveSteps),Brain?int(Brain->Task):-1,Brain?Brain->Door:-1,
                Brain && Brain->Index>=0?Brain->Path[Brain->Index].To:-1,int(P.Ground));
        }
    }
#endif
    if (!Bots) return;
    for (int I=Seats-Bots->Count;I<Seats;++I)
    {
        const auto& P=State.P[I];
        const auto& B=Bots->Mind[I];
        UE_LOG(LogTemp,Display,TEXT("BOT step %u %d %u %d %.0f %.0f %.0f %d %d %d %d %d %d %d %d %d %d %d"),
            State.Frame,I,P.Life,P.HP,P.Pos.Y,-P.Pos.X,P.Pos.Z-R.T.Half-.4,int(B.Task),B.Goal,
            B.Attacks,B.AltShots,B.Jumps,B.Picks,B.Heals,P.Score,P.Kills,P.Deaths,int(P.Weapon));
    }
}
