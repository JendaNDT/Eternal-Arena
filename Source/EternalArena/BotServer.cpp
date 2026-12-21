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
    if (N<1 || N>=Seats || Level<1 || Level>5)
    {
        UE_LOG(LogTemp,Error,TEXT("Use -Bots=1..7 and -BotLevel=1..5"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    Bots=MakeShared<FBotTeam>();
    Bots->Count=N; Bots->Level=Level;
    Bots->Load(Site);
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
    const bool Replan=Check || B.RampExit>=0 || S.Tick>=B.PlanAt || B.Index<0 || S.Visible.Id!=B.Last.Id || P.HP<=Map.LowHealth;
    if (Replan)
    {
        for (int J=0;J<Map.Nodes.Num();++J)
        {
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
                double D=FVector::Dist(S.Feet,Map.Nodes[J].Feet);
                if (D<Nearest) { Nearest=D; S.Anchor=J; }
            }
        }
        if (Check && Escape<0) B.Exit=Map.Nodes[S.Anchor].Feet;
    }
    else S.Anchor=B.Goal;
    const int Previous=B.Recoveries;
    const auto Action=B.Decide(Map,Bots->Skill,P,S);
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
    for (int I=Seats-Bots->Count;I<Seats;++I)
    {
        const auto& P=State.P[I];
        const auto& B=Bots->Mind[I];
        UE_LOG(LogTemp,Display,TEXT("BOT step %u %d %u %d %.0f %.0f %.0f %d %d %d %d %d %d %d %d %d %d %d"),
            State.Frame,I,P.Life,P.HP,P.Pos.Y,-P.Pos.X,P.Pos.Z-R.T.Half-.4,int(B.Task),B.Goal,
            B.Attacks,B.AltShots,B.Jumps,B.Picks,B.Heals,P.Score,P.Kills,P.Deaths,int(P.Weapon));
    }
}
