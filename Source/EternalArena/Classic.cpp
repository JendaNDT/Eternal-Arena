#include "Duel.h"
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
    Frags=Read(TEXT("frags"),1000); Time=60*Read(TEXT("regulation_s"),3600);
    Count=60*Read(TEXT("countdown_s"),60); Lock=60*Read(TEXT("freeze_s"),Count/60-1);
    Overtime=60*Read(TEXT("overtime_s"),600); Board=60*Read(TEXT("results_s"),120);
    Reconnect=Read(TEXT("reconnect_s"),120); Credit=60*Read(TEXT("credit_s"),20);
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
    Ledger.Reset(); History.Reset();
    State.Winners=State.Finalists=0; State.Cancelled=false;
    for (auto& V:State.Bolts) V=FBolt{};
    for (auto& Z:State.Traps) Z=FTrap{};
    for (int K=0;K<Sites;++K) { State.Ready[K]=0; ++State.Generation[K]; }
    for (auto& T:Used) T=-100;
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
    for (int I=0;I<Seats;++I) if (Peers[I].Confirmed) Spawn(I);
    SetPhase(Staging?Locked:Warmup,Staging?Rules.Lock:0);
}

void FDuel::BeginStep()
{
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
    if (State.Phase==Play && State.Remaining>0 && Best<Rules.Frags) return;
    if (Tied>1)
    {
        if (State.Phase==Play) { SetPhase(Extra,Rules.Overtime); return; }
        if (State.Remaining>0) return;
    }
    State.Winners=Winners;
    Conclude(false);
}
