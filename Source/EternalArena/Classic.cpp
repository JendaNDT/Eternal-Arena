#include "Duel.h"
#include "FlowData.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using namespace Tide;

void FRules::Load()
{
    FString Text;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectDir()/TEXT("Design/Classic.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root.IsValid())
        UE_LOG(LogTemp,Fatal,TEXT("Missing Design/Classic.json"));
    auto Read=[&](const TCHAR* Field,int Max)
    {
        int32 Value=0;
        if (!Root->TryGetNumberField(Field,Value) || Value<=0 || Value>Max)
            UE_LOG(LogTemp,Fatal,TEXT("Invalid Classic rule %s"),Field);
        return Value;
    };
    TeamGoal=Read(TEXT("team_frags"),1000);
    for (int Team=1;Team<=2;++Team)
    {
        const auto& Group=Root->GetArrayField(Team==1?TEXT("tide_starts"):TEXT("flare_starts"));
        if (Group.Num()!=7) UE_LOG(LogTemp,Fatal,TEXT("Expected seven starts per team"));
        for (auto& V:Group)
        {
            int J=int(V->AsNumber())-1;
            if (J<0 || J>=14 || Starts[J]) UE_LOG(LogTemp,Fatal,TEXT("Invalid team start"));
            Starts[J]=Team;
        }
    }
    Frags=Read(TEXT("frags"),1000); Time=60*Read(TEXT("regulation_s"),3600);
    Count=60*Read(TEXT("countdown_s"),60); Lock=60*Read(TEXT("freeze_s"),Count/60-1);
    Overtime=60*Read(TEXT("overtime_s"),600); Board=60*Read(TEXT("results_s"),120);
    Reconnect=Read(TEXT("reconnect_s"),120); Credit=60*Read(TEXT("credit_s"),20);
    // Two sight samples along the first turns of each playable start.
    // These are not movement waypoints and are never handed to a player or bot.
    if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectDir()/TEXT("Design/Priliv.returns.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root ||
        Root->GetStringField(TEXT("map"))!=TEXT("Priliv") || Read(TEXT("schema"),1)!=1)
        UE_LOG(LogTemp,Fatal,TEXT("Invalid return data"));
    RecentFrames=60*Read(TEXT("recent_s"),30);
    Exposure=100*Read(TEXT("exposure_m"),60);
    ProtectionRadius=100*Read(TEXT("protection_m"),10);
    auto Crowded=Flow::At(Root,TEXT("crowded_ffa"));
    CrowdedAt=int(Flow::N(Crowded,TEXT("min_players")));
    if (CrowdedAt<2 || CrowdedAt>Seats) UE_LOG(LogTemp,Fatal,TEXT("Invalid FFA density"));
    auto Costs=Flow::At(Crowded,TEXT("cost"));
    auto Marks=Flow::At(Root,TEXT("exits_xyz"));
    for (int J=0;J<14;++J)
    {
        const FString Name=FString::Printf(TEXT("S%d"),J+1);
        RunoutCost[J]=0;
        if (Costs->HasField(Name) && (!Costs->TryGetNumberField(Name,RunoutCost[J]) ||
            RunoutCost[J]<0 || RunoutCost[J]>8)) UE_LOG(LogTemp,Fatal,TEXT("Invalid start cost %s"),*Name);
        const auto& Pair=Marks->GetArrayField(Name);
        if (Pair.Num()!=2) UE_LOG(LogTemp,Fatal,TEXT("Missing runouts S%d"),J+1);
        for (int K=0;K<2;++K)
        {
            const auto& XYZ=Pair[K]->AsArray();
            if (XYZ.Num()!=3) UE_LOG(LogTemp,Fatal,TEXT("Invalid runout S%d"),J+1);
            const auto V=Flow::Vector(XYZ);
            if (!(V.X>0 && V.X<72 && V.Y>0 && V.Y<56 && (V.Z==0 || V.Z==4)))
                UE_LOG(LogTemp,Fatal,TEXT("Runout outside arena S%d"),J+1);
            Exits[J][K]=Flow::P(V.X,V.Y,V.Z);
        }
    }
}

// Joining players cannot choose a side. Prefer a previous seat when it still fits.
uint8 FDuel::SideFor(bool Bot,int Preferred) const
{
    if (!State.Teams) return 0;
    int Diff=0, Kind=0;
    for (auto& V:State.P) if (V.Active && !V.Waiting && V.Team)
    {
        int D=V.Team==1?1:-1;
        Diff+=D;
        if (bool(V.Bot)==Bot) Kind+=D;
    }
    if (!Diff && Preferred) return Preferred;
    return (Diff?Diff:Kind)>0?2:1;
}

void FDuel::ClearOwnership(int Slot)
{
    for (auto& B:State.Bolts) if (B.Owner==Slot) B.Id=0;
    State.Traps[Slot]=FTrap{};
    for (auto& Record:Reservations) if (Record.Source==Slot) Record.Source=-1;
    Reservations[Slot].Source=-1;
}

void FDuel::Balance()
{
    if (!State.Teams || State.Phase==Results) return;
    for (;;)
    {
        int Diff=0;
        for (auto& V:State.P) if (V.Active && !V.Waiting) Diff+=V.Team==1?1:-1;
        if (FMath::Abs(Diff)<=1) return;
        int Pick=-1;
        for (int I=0;I<Seats;++I)
        {
            auto& V=State.P[I];
            if (!V.Active || V.Waiting || V.Team!=(Diff>0?1:2)) continue;
            if (Pick<0 || bool(V.Bot)>bool(State.P[Pick].Bot) ||
                (V.Bot==State.P[Pick].Bot && V.Number>State.P[Pick].Number)) Pick=I;
        }
        if (Pick<0) return;
        auto& V=State.P[Pick];
        // Keep position, health and past points. Discard actions tied to the old side.
        V.Team=3-V.Team;
        ClearOwnership(Pick);
        Peers[Pick].Queue.Reset();
        V.Life=++Life; V.Ack=0;
        UE_LOG(LogTemp,Display,TEXT("TDM moved id=%u side=%d"),V.Number,V.Team);
    }
}

int FDuel::Population() const
{
    int N=0;
    for (auto& P:State.P) if (P.Active && !P.Waiting) ++N;
    return N;
}

bool FDuel::Fighting() const
{
    return Legacy() || State.Phase==Play || State.Phase==Extra;
}

void FDuel::Disconnect(int I)
{
    auto& Peer=Peers[I];
    if (Peer.Confirmed)
    {
        auto& P=State.P[I];
#if !UE_BUILD_SHIPPING
        if (DryMetrics) UE_LOG(LogTemp,Display,TEXT("DRY leave %u %u"),State.Frame,P.Life);
#endif
        UE_LOG(LogTemp,Display,TEXT("DUEL leave slot=%d"),I);
        if (!Legacy() && (Fighting() || State.Phase==Paused || State.Phase==Resuming))
        {
            if (P.Alive())
            {
                P.Shield=0;
                Damage(I,I,1000,P.Pos);
            }
            Ledger.Add(Peer.Identity,static_cast<const FStats&>(P));
            Reservations[I].Reserved=Last+Rules.Reconnect;
        }
        P.Active=0;
        if (Legacy())
        {
            P=FPlayer{};
            Reservations[I]=FSeat{};
            State.Traps[I]=FTrap{};
            for (auto& B:State.Bolts) if (B.Owner==I) B.Id=0;
        }
        State.Ping[I]=0;
        Heard=Last;
    }
    Peer=FPeer{};
}

void FDuel::SetPhase(EPhase Next,int Ticks)
{
    State.Phase=Next; State.Remaining=Ticks;
    if (State.Frozen())
    {
        for (auto& Peer:Peers) Peer.Queue.Reset();
        History.Reset();
    }
    UE_LOG(LogTemp,Display,TEXT("FFA phase=%d tick=%u frame=%u round=%u remain=%d players=%d winners=%u cancelled=%d"),
        int(Next),State.Tick,State.Frame,State.Round,Ticks,Population(),int(State.Winners),State.Cancelled);
}

void FDuel::ResetArena(bool Staging)
{
    ++State.Round;
    State.ActiveSteps=0;
#if !UE_BUILD_SHIPPING
    // Compare one active round. The warmup must consume the same random draws
    // and life IDs in both arms, otherwise the starting lineup itself changes.
    if (Staging && PairedExercise && ReferenceRank) Rules.ProtectionRadius=300.;
#endif
    Ledger.Reset(); History.Reset();
    State.Points[0]=State.Points[1]=0;
    State.Winners=State.Finalists=0; State.Cancelled=false;
    for (auto& V:State.Bolts) V=FBolt{};
    for (auto& Z:State.Traps) Z=FTrap{};
    for (int K=0;K<Sites;++K) { State.Ready[K]=0; ++State.Generation[K]; }
    for (auto& T:Used) T=State.Frame-Rules.RecentFrames;
    for (int I=0;I<Capacity;++I)
    {
        auto& Peer=Peers[I];
        Peer.Queue.Reset(); Peer.Event=State.LastCue;
        uint32 Id=State.P[I].Number;
        const uint8 Level=State.P[I].Bot;
        State.P[I]=FPlayer{};
        Reservations[I]=FSeat{};
        if (!Peer.Confirmed) continue;
        State.P[I].Bot=Level;
        State.P[I].Number=Id?Id:++Number;
        Reservations[I].Identity=Peer.Identity;
    }
    for (int I=0;I<Seats;++I) if (Peers[I].Confirmed)
    {
        State.P[I].Team=SideFor(State.P[I].Bot!=0);
        Spawn(I);
    }
    SetPhase(Staging?Locked:Warmup,Staging?Rules.Lock:0);
}

void FDuel::BeginStep()
{
    Balance();
    const int Count=Population();
    auto PhaseNow=State.Phase;
    if (PhaseNow==Results)
    {
        if (--State.Remaining<=0) ResetArena(false);
        return;
    }
    if (!Count && PhaseNow!=Warmup)
    {
        ResetArena(false);
        return;
    }
    if (PhaseNow==Warmup)
    {
        if (Count>=2) SetPhase(Countdown,Rules.Count);
        return;
    }
    if (PhaseNow==Countdown || PhaseNow==Locked)
    {
        if (Count<2) { ResetArena(false); return; }
        if (--State.Remaining==Rules.Lock) ResetArena(true);
        else if (!State.Remaining) SetPhase(Play,Rules.Time);
        return;
    }
    if (PhaseNow==Paused || PhaseNow==Resuming)
    {
        if (Count<2)
        {
            if (Last>=PauseEnd) Conclude(true);
            else
            {
                if (PhaseNow==Resuming) SetPhase(Paused,1);
                State.Remaining=FMath::CeilToInt((PauseEnd-Last)*60.);
            }
        }
        else if (PhaseNow==Paused) SetPhase(Resuming,Rules.Lock);
        else if (--State.Remaining<=0)
        {
            SetPhase(BeforePause,FrozenTime);
            History.Reset();
        }
        return;
    }
    if (Count<2)
    {
        for (auto& P:State.P) if (P.Active) { P.Life=++Life; P.Ack=0; }
        BeforePause=PhaseNow; FrozenTime=State.Remaining; PauseEnd=Last+Rules.Reconnect;
        SetPhase(Paused,FMath::RoundToInt(Rules.Reconnect*60));
    }
}

void FDuel::Conclude(bool Aborted)
{
    for (int I=0;I<Seats;++I) if (State.P[I].Active && !State.P[I].Waiting) State.Finalists|=1u<<I;
    State.Cancelled=Aborted;
    if (Aborted) State.Winners=0;
    for (auto& P:State.P) if (P.Active) UE_LOG(LogTemp,Display,TEXT("FFA final id=%u score=%d kills=%d deaths=%d"),P.Number,P.Score,P.Kills,P.Deaths);
    if (State.Teams) UE_LOG(LogTemp,Display,TEXT("TDM final a=%d b=%d winners=%u cancelled=%d"),State.Points[0],State.Points[1],int(State.Winners),State.Cancelled);
    SetPhase(Results,Rules.Board);
}

void FDuel::EndStep()
{
    if (!Fighting()) return;
    --State.Remaining;
    int Best=MIN_int32, Tied=0;
    uint16 Winners=0;
    for (int I=0;I<Capacity;++I)
    {
        const auto& P=State.P[I];
        if (!P.Active || P.Waiting || P.Score<Best) continue;
        if (P.Score>Best) { Best=P.Score; Winners=0; Tied=0; }
        ++Tied; Winners|=1u<<I;
    }
    if (State.Teams)
    {
        const int A=State.Points[0], B=State.Points[1];
        Best=FMath::Max(A,B); Tied=A==B?2:1;
        Winners=0;
        for (int I=0;I<Seats;++I)
        {
            const auto& V=State.P[I];
            if (V.Active && !V.Waiting && V.Team && State.Points[V.Team-1]==Best) Winners|=1u<<I;
        }
    }
    if (State.Phase==Play && State.Remaining>0 && Best<Rules.Frags) return;
    if (Tied>1)
    {
        if (State.Phase==Play) { SetPhase(Extra,Rules.Overtime); return; }
        if (State.Remaining>0) return;
    }
    State.Winners=Winners;
    Conclude(false);
}
