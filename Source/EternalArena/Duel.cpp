#include "Duel.h"
#include "MatchSignals.h"
#include "Bots.h"
#include "DrySurvey.h"
#include <limits>
#include "Practice.h"
#include "PrilivArena.h"
#include "IPAddress.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "GameFramework/PlayerController.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include <Xinput.h>
#endif

using namespace Tide;

bool Tide::PrivateAddress(const FString& Text,uint32& Value)
{
    TArray<FString> Parts;
    if (Text.ParseIntoArray(Parts,TEXT("."),false)!=4) return false;
    Value=0;
    for (auto& Part:Parts)
    {
        if (Part.IsEmpty() || Part.Len()>3 || !Part.IsNumeric()) return false;
        int N=FCString::Atoi(*Part);
        if (N<0 || N>255 || FString::FromInt(N)!=Part) return false;
        Value=(Value<<8)|N;
    }
    return ((Value>>24)==10 || (Value>>20)==0xac1 || (Value>>16)==0xc0a8) &&
        (Value&255)!=0 && (Value&255)!=255;
}

namespace
{
bool ValidIntent(const FIntent& C)
{
    return FMath::IsFinite(C.Yaw) && FMath::IsFinite(C.Pitch) && FMath::Abs(C.Yaw)<=360 &&
        C.Pitch>=-90 && C.Pitch<=89 && C.Forward>=-1 && C.Forward<=1 &&
        C.Right>=-1 && C.Right<=1 && C.Weapon<=3 && C.Keys<=15;
}

uint32 NewTicket() { return FGuid::NewGuid().A|1u; }
template<class T>
void Datagram(FSocket* Socket,const T& Data,const FInternetAddr& To)
{
    static_assert(sizeof(T)<=MaxBytes);
    int32 Bytes;
    Socket->SendTo(reinterpret_cast<const uint8*>(&Data),sizeof(Data),Bytes,To);
}
}

FDuel::FDuel(ARunner& In,const FSession* Options) : R(In)
{
    const TCHAR* Args=FCommandLine::Get();
    LegacyCrew=FParse::Param(Args,TEXT("LegacyCrew"));
    Embedded=Options!=nullptr;
    Server=Options?Options->Host:FParse::Param(Args,TEXT("DuelHost"));
    State.Teams=Server && (Options?Options->Teams:FParse::Param(Args,TEXT("TeamPlay")));
    Silent=Server;
    WantPad=FParse::Param(Args,TEXT("DuelPad"));
#if !UE_BUILD_SHIPPING
    Lab=!Embedded && FParse::Param(Args,TEXT("DuelLab")) && FParse::Param(Args,TEXT("unattended"));
    Probe=!Embedded && FParse::Param(Args,TEXT("DuelProbe")) && FParse::Param(Args,TEXT("unattended"));
    if (Lab && FParse::Value(Args,TEXT("ArenaTrial="),Trial))
    {
        if (Trial!=4 && Trial!=8) Trial=0;
    }
    WalkTest=Probe && !Lab && !Server && FParse::Param(Args,TEXT("DuelWalk"));
#endif
    Start=Last=Heard=FPlatformTime::Seconds();
#if !UE_BUILD_SHIPPING
    if (Lab && Server)
    {
        uint32 Ip=0;
        bool Good=PrivateAddress(TEXT("10.2.3.4"),Ip) && PrivateAddress(TEXT("172.31.0.5"),Ip) &&
            PrivateAddress(TEXT("192.168.10.8"),Ip) && Ip==0xc0a80a08;
        for (auto Text:{TEXT("0.0.0.0"),TEXT("127.0.0.1"),TEXT("172.32.0.5"),TEXT("192.168.0.255"),
            TEXT("10.1.1.500"),TEXT("192.0.2.1"),TEXT("10.01.2.3")})
            if (PrivateAddress(Text,Ip)) Good=false;
        FIntent C;
        Good=Good && ValidIntent(C);
        C.Pitch=111; Good=Good && !ValidIntent(C);
        C.Pitch=0; C.Forward=2; Good=Good && !ValidIntent(C);
        C.Forward=0; C.Weapon=4; Good=Good && !ValidIntent(C);
        C.Weapon=0; C.Keys=16; Good=Good && !ValidIntent(C);
        C.Keys=0; C.Yaw=std::numeric_limits<float>::quiet_NaN();
        UE_LOG(LogTemp,Display,TEXT("DUEL validation passed=%d"),Good && !ValidIntent(C));
    }
#endif
    Rules.Load();
    for (auto& T:Used) T=State.Frame-Rules.RecentFrames;
    Basin.Load();
    Out.RulesVersion=Basin.Version;
    State.Cycle=Server && !Lab && (Options?Options->Cycle:FParse::Param(Args,TEXT("TideCycle")));
    if (State.Teams) Rules.Frags=Rules.TeamGoal;
    State.Goal=Rules.Frags;
    State.Session=NewTicket(); State.Round=1;
    LoadSites();
    R.TrailsOn=false;
    R.Plant->ShowTrails(false);
    R.Plant->TrainingMarks(false);
#if !UE_BUILD_SHIPPING
    FString SurveyPath;
    if (!Embedded && !Server && FParse::Param(Args,TEXT("unattended")) &&
        FParse::Value(Args,TEXT("DrySurvey="),SurveyPath))
    {
        Survey=MakeShared<FDrySurvey>(SurveyPath);
        return; // Local collision survey never opens a socket.
    }
#endif
    if(R.Listen && !Server)
    {
        State.Cycle=true; State.Teams=true; State.Phase=Play;
        State.Session=1; State.Round=1;
        return; // Local presentation only. Never open a socket for the listening walk.
    }
    int Port=28742;
    if (Options) Port=Options->Port;
    else FParse::Value(Args,TEXT("DuelPort="),Port);
    auto* Sys=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    FString Lan,Bind;
    uint32 Destination=BindIp;
    if (Options) { Lan=Options->Destination; Bind=Options->Local; }
    const bool Network=Options?Options->Network:FParse::Value(Args,TEXT("DuelLAN="),Lan);
    if (Network || (!Embedded && FParse::Param(Args,TEXT("DuelRoom"))))
    {
        // Never bind wildcard. The caller must explicitly supply both endpoints on the same /24.
        FString Code=Options?Options->Code:FPlatformMisc::GetEnvironmentVariable(TEXT("EA_DUEL_ROOM"));
        bool Valid=Code.Len()==12;
        for (TCHAR Digit:Code)
        {
            if (Digit<'0' || Digit>'9') { Valid=false; break; }
            Out.Room=Out.Room*10+(Digit-'0');
        }
        if (!Valid || !Out.Room || (Network && (Lab || Probe || !PrivateAddress(Lan,Destination) ||
            (!Options && !FParse::Value(Args,TEXT("DuelBind="),Bind)) || !PrivateAddress(Bind,BindIp) ||
            (Destination>>8)!=(BindIp>>8) || (Server && Destination!=BindIp))))
        {
            if (Embedded) return;
            UE_LOG(LogTemp,Error,TEXT("DUEL invalid private session"));
            FPlatformMisc::RequestExit(false);
            return;
        }
    }
    auto Address=[&](uint32 Ip,int Number)
    {
        auto A=Sys->CreateInternetAddr();
        A->SetIp(Ip); A->SetPort(Number);
        return A;
    };
    Socket=Sys->CreateSocket(NAME_DGram,TEXT("Priliv"),FNetworkProtocolTypes::IPv4);
    if (!Socket || Port<1024 || Port>65535 || !Socket->SetNonBlocking(true)
        || !Socket->Bind(*Address(BindIp,Server?Port:0)))
    {
        if (Embedded) return;
        UE_LOG(LogTemp,Error,TEXT("DUEL bind failed port=%d"),Port);
        FPlatformMisc::RequestExit(false);
        return;
    }
    Host=Address(Destination,Port);
    int Size=0;
    Socket->SetReceiveBufferSize(512*1024,Size);
    Socket->SetSendBufferSize(512*1024,Size);
    Out.Nonce=NewTicket(); Out.Test=Lab?uint32(Trial?Trial:1):0;
    Out.Identity=Options && Options->Identity.IsValid()?Options->Identity:FGuid::NewGuid();
    // Local seat identity is never committed, logged or accepted as a score.
    int Seat=Embedded && Network?1:0;
    if (!Server && !Lab && !Probe && (Seat || (!Embedded && FParse::Value(Args,TEXT("DuelSeat="),Seat))) && Seat>=1 && Seat<=Seats)
    {
        FString Path=FPaths::Combine(FPlatformMisc::GetEnvironmentVariable(TEXT("LOCALAPPDATA")),TEXT("EternalArena"),FString::Printf(TEXT("LocalSeat%d.txt"),Seat));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
        FString Existing;
        FGuid Id;
        if (FFileHelper::LoadFileToString(Existing,*Path) && FGuid::Parse(Existing,Id) && Id.IsValid()) Out.Identity=Id;
        else FFileHelper::SaveStringToFile(Out.Identity.ToString(),*Path);
    }
#if !UE_BUILD_SHIPPING
    OutageTest=Probe && !Lab && !Server && FParse::Param(Args,TEXT("OutageTest"));
    LongRun=Probe && !Lab && !Server && FParse::Param(Args,TEXT("LongMatch"));
    CancelTest=Trial && FParse::Param(Args,TEXT("TrialCancel"));
    Rejoining=Trial && FParse::Param(Args,TEXT("TrialReturn"));
    if (Trial && !Server && FParse::Value(Args,TEXT("TrialId="),TrialId))
        Out.Identity=FGuid(1,1,1,TrialId+1);
#endif
#if !UE_BUILD_SHIPPING
    DryMetrics=Server && !Embedded && BindIp==0x7f000001 && FParse::Param(Args,TEXT("unattended"))
        && FParse::Param(Args,TEXT("DryMetrics"));
#endif
#if !UE_BUILD_SHIPPING
    TideTest=!Embedded && BindIp==0x7f000001 && !Network && !Lab &&
        FParse::Param(Args,TEXT("unattended")) && FParse::Param(Args,TEXT("TideTest"));
    if (TideTest)
    {
        TideDriver=FParse::Param(Args,TEXT("TideDriver"));
        if (!Server)
        {
            FParse::Value(Args,TEXT("TideSeat="),TideSeat);
            Out.Identity=FGuid(7,7,2,TideSeat+1);
            if (FParse::Param(Args,TEXT("Mismatch"))) Out.RulesVersion^=2;
            if (FParse::Param(Args,TEXT("Previous"))) Out.Tag=0x45410601;
        }
    }
#endif
    if (Server) ConfigureBots(Options);
#if !UE_BUILD_SHIPPING
    Review=!Lab && !TideTest && !Network && BindIp==0x7f000001 &&
        FParse::Param(Args,TEXT("unattended")) && FParse::Param(Args,TEXT("NoSound")) &&
        FParse::Param(Args,TEXT("PrilivReview")) && (Server || Embedded || Probe);
    if(Review && Server)
    {
        Rules.Frags=State.Goal=1000;
        StepCosts.Reserve(7200);
    }
    if(Review && Embedded && !Server)
    {
        BotProbe=true;
        ProbeLength=28920;
    }
#endif
#if !UE_BUILD_SHIPPING
    if (DryMetrics && !Bots && FParse::Param(Args,TEXT("BotEndurance")))
        Rules.Frags=State.Goal=1000;
#endif
    Open=true;
#if !UE_BUILD_SHIPPING
    if (Probe && !Server && !Lab && FParse::Value(Args,TEXT("BotProbe="),ProbeLength))
    {
        BotProbe=true;
        FParse::Value(Args,TEXT("BotObserver="),ProbeSlot);
        Out.Identity=FGuid(1,5,1,ProbeSlot+1);
    }
#endif
    Status=TEXT("Připojuji se k serveru…");
    UE_LOG(LogTemp,Display,TEXT("DUEL ready host=%d port=%d lab=%d input=%d"),Server,Port,Lab,int(sizeof(Out)));
}

FDuel::~FDuel()
{
    if (!Socket) return;
    if (!Server && Out.Ticket && Host)
    {
        Out.Bye=1;
        for (int I=0;I<3;++I) Datagram(Socket,Out,*Host);
    }
    Socket->Close();
    ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Socket);
}

void FDuel::Accept(const FInputPacket& In,const TSharedRef<FInternetAddr>& Addr)
{
    if (In.Room!=Out.Room || In.Bye>1 || !In.Nonce || In.Test!=Out.Test || !In.Identity.IsValid()) return;
    if (In.Tag!=Protocol || In.RulesVersion!=Basin.Version)
    {
        if (!In.Ticket && !In.Bye) Reject(In,*Addr,true);
        return;
    }
    int I=-1, Free=-1, Returning=-1;
    for (int J=Seats-1;J>=0;--J)
    {
        if (Bots && J>=Seats-Bots->Count) continue;
        if (Peers[J].Addr)
        {
            if (*Peers[J].Addr==*Addr) I=J;
            else if (Peers[J].Identity==In.Identity) return;
        }
        else if (Reservations[J].Identity==In.Identity) Returning=J;
        else if (Reservations[J].Reserved<=Last && !(State.Phase==Results && State.P[J].Number)) Free=J;
    }
    if (I<0)
    {
        if (In.Ticket || In.Bye || In.Session) return;
        I=Returning>=0?Returning:Free;
        if (I<0) { Reject(In,*Addr); return; }
        auto& Peer=Peers[I];
        Peer.Addr=Addr; Peer.Identity=In.Identity;
        Peer.Nonce=In.Nonce; Peer.Ticket=NewTicket();
        Peer.Heard=Last; Peer.Event=State.LastCue;
        return;
    }
    auto& Peer=Peers[I];
    if (In.Nonce!=Peer.Nonce || In.Identity!=Peer.Identity || In.Ticket!=Peer.Ticket || In.Session!=State.Session) return;
    if (In.Bye) { Peer.Leaving=true; return; }
    if (Peer.Leaving) return;
    Peer.Heard=Last;
    if (In.Round!=State.Round) return;
    if (!Peer.Confirmed)
    {
        Peer.Confirmed=true;
        Ever=true;
#if !UE_BUILD_SHIPPING
        if (Legacy() && State.Stage==36 && I==1) State.Stage=37;
#endif
        auto& Joined=State.P[I];
        FStats Stats;
        if (const auto* Saved=Ledger.Find(In.Identity)) Stats=*Saved;
        else Stats.Number=++Number;
        if (Reservations[I].Identity!=In.Identity)
        {
            // A replacement may not inherit a shot, a trap or credit from the previous occupant.
            ClearOwnership(I);
        }
        Reservations[I]={In.Identity,0,-1,0};
        const bool Wait=State.Phase==Results || State.Phase==Extra ||
            ((State.Phase==Paused || State.Phase==Resuming) && BeforePause==Extra && !Ledger.Contains(In.Identity));
        if (State.Phase!=Results)
        {
            Joined=FPlayer{};
            static_cast<FStats&>(Joined)=Stats;
            Joined.Team=SideFor(false,Stats.Team);
            // The same seat may return on the other side after intervening joins.
            if (Stats.Team && Stats.Team!=Joined.Team) ClearOwnership(I);
        }
        if (State.Phase==Results && !Joined.Number)
        {
            // Reserve a new seat without replacing a finalist in the result snapshot.
            Joined.Number=Stats.Number;
            Joined.Team=SideFor(false,Stats.Team);
        }
        Joined.Active=1; Joined.Waiting=Wait;
        if (!Wait) Spawn(I);
        if (Bots) SeatBots();
        UE_LOG(LogTemp,Display,TEXT("DUEL join slot=%d frame=%u"),I,State.Frame);
        UE_LOG(LogTemp,Display,TEXT("FFA seated slot=%d id=%u phase=%d score=%d deaths=%d wait=%d"),I,Joined.Number,int(State.Phase),Joined.Score,Joined.Deaths,Wait);
    }
    if (In.Event>Peer.Event && In.Event<=State.LastCue) Peer.Event=In.Event;
    if (In.Echo>Peer.Echo && In.Echo<=State.Tick && State.Tick-In.Echo<128)
    {
        Peer.Echo=In.Echo;
        const double Ms=1000*(Last-Sent[In.Echo%128]);
        State.Ping[I]=FMath::Lerp(double(State.Ping[I]),Ms,.12);
    }
    if (State.Frozen()) return;
    const auto& P=State.P[I];
    if (!P.Alive()) return;
    // Redundant, oldest first. Never spend more than one simulation tick per player.
    for (const auto& C:In.Input)
    {
        if (!C.Seq) continue;
        if (C.Life!=P.Life)
        {
#if !UE_BUILD_SHIPPING
            if (Lab) ++Rejected;
#endif
            continue;
        }
        if (C.Seq<=P.Ack || C.Seq-P.Ack>240 || Peer.Queue.Num()>=24 || !ValidIntent(C)) continue;
        int K=0;
        while (K<Peer.Queue.Num() && Peer.Queue[K].Seq<C.Seq) ++K;
        if (K==Peer.Queue.Num() || Peer.Queue[K].Seq!=C.Seq) Peer.Queue.Insert(C,K);
    }
}

void FDuel::Receive()
{
    auto* Sys=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    for (int N=0;N<128;++N)
    {
        uint32 Available;
        if (!Socket->HasPendingData(Available)) break;
        auto From=Sys->CreateInternetAddr();
        uint8 Buffer[1600];
        int32 Size=0;
        if (!Socket->RecvFrom(Buffer,sizeof(Buffer),Size,*From)) continue;
        uint32 Ip=0;
        From->GetIp(Ip);
        if (BindIp==0x7f000001 ? Ip!=BindIp : (Ip>>8)!=(BindIp>>8)) continue;
        if (Server && Size==sizeof(FInputPacket))
        {
            FInputPacket Packet;
            FMemory::Memcpy(&Packet,Buffer,Size);
            Accept(Packet,From);
        }
        if (!Server && *From==*Host) Decode(Buffer,Size);
    }
}

#if !UE_BUILD_SHIPPING
// Sample before anyone moves. Each respawn is identified by its server life, not the seat.
void FDuel::SampleStarts()
{
    const FVector Eyes(0,0,R.T.Eye);
    for (int I=0;I<Seats;++I)
    {
        const auto& P=State.P[I];
        if (!P.Alive()) continue;
        if (!P.Clock && Birth[I].Life==P.Life)
        {
            int Exposed=0, Front=0, Enemies=0;
            for (int J=0;J<Seats;++J)
            {
                const auto& Q=State.P[J];
                if (J==I || State.Allies(I,J) || !Q.Alive()) continue;
                ++Enemies;
                if (Wall(Q.Pos+Eyes,P.Pos) && Wall(Q.Pos+Eyes,P.Pos+Eyes)) continue;
                ++Exposed;
                if (FMath::Abs(FMath::FindDeltaAngleDegrees(double(P.Yaw),(Q.Pos-P.Pos).Rotation().Yaw))<=52.5)
                    ++Front;
            }
            UE_LOG(LogTemp,Display,TEXT("DRY enter %u %u %d %d %d %d %d %d %d %d"),
                State.Frame,P.Life,Birth[I].Pad,I,P.Bot,P.Team,Birth[I].Repeat,Enemies,Exposed,Front);
        }
        // Foot position relative to W3. Keep raw samples to separate passing through from holding still.
        const FVector Delta=P.Pos-Site[2].Pos-FVector(0,0,R.T.Half);
        if (Delta.Size2D()<=150 && FMath::Abs(Delta.Z)<=10 && P.Ground)
        {
            int Mask=0;
            for (int IExit=0;IExit<4;++IExit) for (int Lane=-2;Lane<=2;++Lane)
            {
                const FVector Lip[]={FVector(-1900-Lane*100,600,400),FVector(-3700-Lane*100,6600,400),
                    FVector(-2000,4600+Lane*100,800),FVector(-3600,4600+Lane*100,800)};
                const FVector B=Lip[IExit]+FVector(0,0,R.T.Half+.4);
                if (!Wall(P.Pos+Eyes,B) || !Wall(P.Pos+Eyes,B+Eyes)) { Mask|=1<<IExit; break; }
            }
            UE_LOG(LogTemp,Display,TEXT("DRY deck %u %u %.1f %.1f %.1f %d"),
                State.Frame,P.Life,Delta.X,Delta.Y,P.Speed.Size2D(),Mask);
        }
    }
}
#endif

void FDuel::HostFrame()
{
    ++State.Tick;
    for (int I=0;I<Seats;++I) if (Peers[I].Addr && (Peers[I].Leaving || Last-Peers[I].Heard>5)) Disconnect(I);
    bool Any=Bots && Bots->Accelerated;
    for (auto& Peer:Peers) if (Peer.Addr) Any=true;
    if (!Embedded && !Any && Last-Heard>(Ever?6.:90.))
    {
        UE_LOG(LogTemp,Display,TEXT("DUEL idle shutdown"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if !UE_BUILD_SHIPPING
    if (Legacy()) Scenario();
    if (Trial) TestMatch();
#endif
    if (!Legacy()) BeginStep();
    if (Bots && !Any) return;
    if (!State.Frozen())
    {
        ++State.Frame;
        if (Fighting() && !Legacy()) ++State.ActiveSteps;
#if !UE_BUILD_SHIPPING
        if (TideTest && TideDriver && Fighting()) TideFixture();
        if (Review && State.Phase==Play && State.ActiveSteps%7200==1200) ReviewLine();
#endif
#if !UE_BUILD_SHIPPING
        if (DryMetrics && Fighting()) SampleStarts();
#endif
        FVector Before[Capacity];
        for (int I=0;I<Capacity;++I) Before[I]=State.P[I].Pos;
        for (int N=0;N<Seats;++N)
        {
            int I=(N+State.Frame)%Seats;
            auto& P=State.P[I];
            if (!P.Alive()) continue;
            FIntent C;
            C.Yaw=P.Yaw; C.Pitch=P.Pitch; C.Weapon=P.Weapon;
            auto& Q=Peers[I].Queue;
            if (P.Bot)
            {
                BotIntent(I,C);
                if (!ValidIntent(C) || C.Life!=P.Life || C.Seq!=P.Ack+1)
                    UE_LOG(LogTemp,Fatal,TEXT("Invalid server bot input"));
                P.Ack=C.Seq;
            }
            else if (!Q.IsEmpty())
            {
                C=Q[0]; Q.RemoveAt(0,1,EAllowShrinking::No);
                P.Ack=C.Seq;
            }
#if !UE_BUILD_SHIPPING
            if (Review && State.Phase==Play)
            {
                const int PhaseStep=State.ActiveSteps%7200;
                if(PhaseStep>=1200 && PhaseStep<1420)
                {
                    C.Keys=(PhaseStep==1260 || PhaseStep==1326)?Alternate:0;
                    C.Forward=C.Right=0; C.Yaw=180; C.Pitch=7; C.Weapon=2;
                }
            }
#endif
            Simulate(I,P,C,State.ActiveSteps);
#if !UE_BUILD_SHIPPING
            // Capture the opening of a real network round, after server input validation.
            if (DryMetrics && State.Phase==Play && State.Remaining>Rules.Time-300)
            {
                const auto Foot=P.Pos-FVector(0,0,R.T.Half+.4);
                UE_LOG(LogTemp,Display,TEXT("DRY input %u %u %d %.9g %.9g %d %d %d %d %d %d %d %d"),
                    State.Frame,P.Life,I,C.Yaw,C.Pitch,C.Forward,C.Right,C.Keys,C.Weapon,
                    FMath::RoundToInt32(Foot.X*10),FMath::RoundToInt32(Foot.Y*10),FMath::RoundToInt32(Foot.Z*10),P.Ground);
            }
#endif
            if (P.Pos.Z<R.T.Kill) { P.Shield=0; P.Armor=0; Damage(I,I,P.HP,P.Pos); }
        }
        ResolveHits();
        Projectiles();
        Traps();
        FloodDamage();
        Supplies(Before);
        if (Bots && Bots->Trace) TraceBots();
#if !UE_BUILD_SHIPPING
        else if (DryMetrics && !Bots) TraceBots();
#endif
        if (!Legacy()) EndStep();
        if (!State.Frozen()) for (int I=0;I<Seats;++I)
        {
            auto& P=State.P[I];
            if (P.Active && !P.Waiting && !P.Alive() && (P.Return-=StepTime)<=.00001) Spawn(I);
        }
        History.Add(State);
        if (History.Num()>17) History.RemoveAt(0,1,EAllowShrinking::No);
    }
#if !UE_BUILD_SHIPPING
    if (((Bots && Bots->Trace) || DryMetrics) && State.Cycle && Fighting() && State.ActiveSteps%600==0)
        UE_LOG(LogTemp,Display,TEXT("BOT water n=%u level=%d"),State.ActiveSteps,Basin.Level(State.ActiveSteps));
    if (TideTest && Fighting())
        for (int I=0;I<Seats;++I) if (Peers[I].Confirmed && !State.P[I].Bot) TraceTide(State,I);
#endif
    Send();
}

void FDuel::Read(const FState& S)
{
    Heard=Last;
    Me=S.Slot;
    Out.Ticket=S.Ticket; Out.Echo=S.Tick;
    const auto& P=S.P[Me];
    const bool Fresh=Local.Life!=P.Life || State.Round!=S.Round || State.Session!=S.Session;
    if (!Ever && !P.Active) return;
    const int MatchTone=PrilivSignal::Change(State,S,Ever);
    if(MatchTone!=PrilivSignal::None)
    {
        R.Tone(MatchTone);
#if !UE_BUILD_SHIPPING
        if(R.AudioTest) UE_LOG(LogTemp,Display,TEXT("POLISH edge=%d phase=%d left=%d tick=%u"),MatchTone,int(S.Phase),S.Remaining,S.Tick);
#endif
    }
    if (!Ever)
    {
        Ever=true;
        ConnectedSession=S.Session;
        UE_LOG(LogTemp,Display,TEXT("DUEL connected slot=%d frame=%u"),Me,S.Frame);
    }
    if (S.Phase!=State.Phase)
    {
        if (S.Phase==Results || S.Phase==Locked) { R.Help=false; R.Detail=false; }
        if (S.Frozen() || State.Frozen()) History.Reset();
    }
    State=S;
    if (!State.Frozen()) History.Add(S);
    if (History.Num()>15) History.RemoveAt(0,1,EAllowShrinking::No);
    if (Fresh || !P.Alive() || S.Frozen())
    {
        Pending.Reset(); Sequence=P.Ack;
        for (auto& C:Out.Input) C=FIntent{};
        Smooth=FVector::ZeroVector;
        Jump=Alt=Primary=false;
        Weapon=P.Weapon;
        if (Fresh)
        {
            R.Look=P.Aim();
            Hurt=Mark=Kick=Kill=Mechanism=Change=0;
            Equipped=P.Weapon; LastMode=-1;
            for (auto& V:Predicted) V=FImpulse{};
            R.Feedback=0;
            R.Message.Reset();
            ReceiptTime=0;
            Flashes.Reset();
            UE_LOG(LogTemp,Display,TEXT("DUEL life slot=%d id=%u hp=%d ammo=%d"),Me,P.Life,P.HP,P.Ammo);
        }
    }
    if (!Fresh && P.SupplySeq!=Local.SupplySeq && P.Alive())
    {
        const auto& Item=Site[P.LastSite];
        FString Label;
        if (Item.Type<=3)
        {
            Label=NameOf(Item.Type);
            if (Local.Has(Item.Type)) Label+=FString::Printf(TEXT("    %d / %d"),P.Count(Item.Type),Limit[Item.Type]);
            else Label=FString::Printf(TEXT("%d   %s"),Item.Type+1,*Label);
        }
        else if (Item.Type<=5) Label=FString::Printf(TEXT("Brnění    %d / 75"),P.Armor);
        else if (Item.Type==6) Label=FString::Printf(TEXT("Zdraví    %d / 100"),P.HP);
        else Label=TEXT("Munice doplněna");
        Receipt=Item.Id+TEXT("    /    ")+Label;
        ReceiptTime=1.35;
        R.Tone(Item.Type==6?21:Item.Type>=4 && Item.Type<=5?22:20);
    }
    const FVector Before=Local.Pos;
    Local=P;
    Pending.RemoveAll([&](const FIntent& C){return C.Seq<=P.Ack;});
    Silent=true;
    uint32 ReplayStep=State.ActiveSteps;
    for (auto& C:Pending) Simulate(Me,Local,C,Fighting()?++ReplayStep:0);
    Silent=false;
    Correction=Fresh?0:FVector::Dist(Before,Local.Pos);
#if !UE_BUILD_SHIPPING
    if (TideTest && P.Active && Fighting()) TraceTide(S,Me);
#endif
#if !UE_BUILD_SHIPPING
    // Several snapshots can arrive in one frame. Sample each reconciliation
    // before the next packet replaces the value displayed by the HUD.
    if (Lab && !Trial && State.Stage==1 && !Me && Correction>=20)
        UE_LOG(LogTemp,Display,TEXT("DUEL correction cm=%.1f"),Correction);
#endif
    if (Correction>0.01 && Correction<80 && P.Alive()) Smooth=(Smooth+Before-Local.Pos).GetClampedToMaxSize(20.);
    else if (Correction>=80) Smooth=FVector::ZeroVector;

}

void FDuel::Interpolate(double Dt)
{
    for (int J=0;J<Capacity;++J) Remote[J]=State.P[J];
    if (History.IsEmpty()) return;
    const double Target=double(State.Frame)-Delay;
    Sample=FMath::Clamp(Sample+Dt*60,Target-1.,Target+1.);
    for (int I=0;I<Capacity;++I)
    {
    if (I==Me || !State.P[I].Alive()) continue;
    auto& Body=Remote[I];
    for (int J=1;J<History.Num();J++)
    {
        const auto& A=History[J-1]; const auto& B=History[J];
        if (B.Frame<Sample || A.P[I].Life!=Body.Life || B.P[I].Life!=Body.Life || !Body.Alive()) continue;
        double Alpha=FMath::Clamp((Sample-A.Frame)/(B.Frame-A.Frame),0.,1.);
        Body.Pos=FMath::Lerp(A.P[I].Pos,B.P[I].Pos,Alpha);
        FRotator Rot=FMath::Lerp(A.P[I].Aim(),B.P[I].Aim(),Alpha);
        Body.Yaw=Rot.Yaw; Body.Pitch=Rot.Pitch;
        // Sample contact and velocity at the same instant as the rendered root.
        Body.Ground=Alpha<.5?A.P[I].Ground:B.P[I].Ground;
        Body.Speed=FMath::Lerp(A.P[I].Speed,B.P[I].Speed,Alpha);
        break;
    }
    }
    Other=Remote[Me==0?1:0]; // Observer for the two-player regression suite.
}

void FDuel::Controls(float Dt)
{
    auto* PC=CastChecked<APlayerController>(R.GetController());
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto HeldKey=[&](FKey K){return PC->IsInputKeyDown(K);};
    if (R.InMenu()) { Buttons=FIntent{}; Jump=Alt=Primary=false; return; }
    if (!Embedded && Press(EKeys::Escape))
    {
        if (R.Help) R.Help=false;
        else FPlatformMisc::RequestExit(false);
    }
    double X,Y;
    PC->GetInputMouseDelta(X,Y);
    X*=R.Sensitivity; Y*=R.Sensitivity*(R.Prefs.Reverse?-1:1);
    if (Press(R.Prefs.Keys[7])||Press(EKeys::MouseScrollDown)) Cycle(1);
    else if (Press(EKeys::MouseScrollUp)) Cycle(-1);
    Buttons.Forward=HeldKey(R.Prefs.Keys[0])-HeldKey(R.Prefs.Keys[2]);
    Buttons.Right=HeldKey(R.Prefs.Keys[3])-HeldKey(R.Prefs.Keys[1]);
    Buttons.Keys=(HeldKey(R.Prefs.Keys[4])?Held:0)|(HeldKey(R.Prefs.Keys[5])?Trigger:0);
    Primary|=Press(R.Prefs.Keys[5]);
#if PLATFORM_WINDOWS
    XINPUT_STATE Input{};
    Pad=WantPad && XInputGetState(0,&Input)==ERROR_SUCCESS;
    if (Pad)
    {
        const auto& G=Input.Gamepad;
        auto Stick=[](int V){ return FMath::Sign(V)*FMath::Max(0.,(FMath::Abs(V)-8000.)/24768.); };
        auto Axis=[](int V){return (V>10000)-(V< -10000);};
        X+=Stick(G.sThumbRX)*Dt*200; Y+=Stick(G.sThumbRY)*Dt*155;
        Buttons.Forward=Axis(G.sThumbLY); Buttons.Right=Axis(G.sThumbLX);
        uint32 Bits=G.wButtons|(G.bLeftTrigger>80?65536:0);
        const uint32 Edge=Bits&~PrevPad; PrevPad=Bits;
        Buttons.Keys=((Bits&XINPUT_GAMEPAD_A)?Held:0)|(G.bRightTrigger>80?Trigger:0);
        Jump|=(Edge&XINPUT_GAMEPAD_A)!=0;
        Alt|=(Edge&65536)!=0;
        if (Edge&XINPUT_GAMEPAD_Y) Cycle(1);
        if (Edge&XINPUT_GAMEPAD_START) R.Help=!R.Help;
    }
#endif
    R.Look.Yaw=FRotator::NormalizeAxis(R.Look.Yaw+X);
    R.Look.Pitch=FMath::Clamp(R.Look.Pitch+Y,-90.,89.);
}

void FDuel::ClientFrame()
{
    if (Local.Alive() && !State.Frozen() && Pending.Num()<90)
    {
        FIntent C=Buttons;
        C.Seq=++Sequence; C.Life=Local.Life;
        C.Yaw=R.Look.Yaw; C.Pitch=R.Look.Pitch; C.Weapon=Weapon;
        C.Keys|=(Jump?Hop:0)|(Alt?Alternate:0)|(Primary?Trigger:0);
#if !UE_BUILD_SHIPPING
        if (Legacy()) Script(C);
        else if (Trial) FireTrial(C);
        else if (TideTest) DriveTide(C);
        else if (BotProbe) DriveProbe(C);
        else if (WalkTest) SingleClient(C);
#endif
        for (int K=0;K<3;++K) Out.Input[K]=Out.Input[K+1];
        Out.Input[3]=C;
        Pending.Add(C);
        Simulate(Me,Local,C,Forecast());
    }
    Jump=Alt=Primary=false;
    Datagram(Socket,Out,*Host);
}

void FDuel::Tick(float Dt)
{
    if(R.Listen && !Server){ if(R.ShowCrew) CrewWalk(Dt); else if(R.ShowArsenal) ArsenalWalk(Dt); else SoundWalk(Dt); return; }
#if !UE_BUILD_SHIPPING
    if (Survey) { Survey->Tick(*this); return; }
#endif
    if (!Open || !Socket || !Host) return;
#if !UE_BUILD_SHIPPING
    if (Server && TideTest && Bots && State.Cycle && FParse::Param(FCommandLine::Get(),TEXT("EscapeChecks")))
    {
        Open=false;
        CheckEscapes();
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (Server && TideTest && FParse::Param(FCommandLine::Get(),TEXT("TideChecks")))
    {
        Open=false;
        CheckTide();
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (Server && State.Teams && !Embedded && !Lab && BindIp==0x7f000001 &&
        FParse::Param(FCommandLine::Get(),TEXT("TeamChecks")) && FParse::Param(FCommandLine::Get(),TEXT("unattended")))
    {
        Open=false;
        CheckTeams();
        FPlatformMisc::RequestExit(false);
        return;
    }
#endif
    double Now=FPlatformTime::Seconds();
    double Delta=FMath::Min(.15,Now-Last);
    Last=Now; Total+=Delta;
#if !UE_BUILD_SHIPPING
    // Isolated local exercise: never accept a datagram, run real simulation steps only.
    if (Server && Bots && Bots->Accelerated)
    {
        for (int K=0;K<60 && State.Phase!=Results;++K) HostFrame();
        if (State.Phase==Results)
        {
            UE_LOG(LogTemp,Display,TEXT("BOT exercise finished"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
#endif
    Receive();
    if (!Server)
    {
        Controls(Dt);
        if (!Refused && Out.Ticket && Last-Heard>6.)
        {
            // New challenge, same private seat identity. No stale simulation or unconfirmed fire.
            UE_LOG(LogTemp,Display,TEXT("FFA reconnect"));
            Out.Ticket=Out.Session=Out.Round=Out.Event=Out.Echo=0;
            Out.Nonce=NewTicket();
            for (auto& Intent:Out.Input) Intent=FIntent{};
            LastRoster=WorldSeen=Assembly=Seen=Sequence=0;
            Pending.Reset(); History.Reset(); Flashes.Reset();
            Local=FPlayer{}; State=FState{}; Ever=false;
            Start=Heard=Last;
            Status=TEXT("Obnovuji spojení…");
        }
    }
    while (Total>=StepTime)
    {
        Total-=StepTime;
        if (Server)
        {
#if !UE_BUILD_SHIPPING
            const uint32 PreviousStep=State.ActiveSteps;
            const double Stamp=Review?FPlatformTime::Seconds():0.;
#endif
            HostFrame();
#if !UE_BUILD_SHIPPING
            if(Review && State.Phase==Play && State.ActiveSteps>PreviousStep) ReviewStep(Stamp);
#endif
        }
        else if (!Refused) ClientFrame();
    }
    if (Server) return;
    if (!Refused && Last-Heard>(Ever?3.:10.)) Status=Ever?TEXT("Spojení přerušeno   /   čekám na server"):TEXT("Bez spojení   /   ověř adresu serveru a kód");
    else if (Ever) Status=TEXT("");
#if !UE_BUILD_SHIPPING
    if (TideTest && Refused) { FPlatformMisc::RequestExit(false); return; }
    if (Trial && Refused) { FPlatformMisc::RequestExit(false); return; }
    if (Probe && !Ever && Last-Start>=4.)
    {
        UE_LOG(LogTemp,Display,TEXT("DUEL probe no handshake"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#endif
    if (!Ever) return;
    Interpolate(Delta);
    Apply(Local);
    Smooth*=FMath::Exp(-22*Delta);
    R.SetActorLocation(Local.Pos+Smooth);
    R.GetController()->SetControlRotation(R.Look);
    ReceiptTime-=Delta;
#if !UE_BUILD_SHIPPING
    TGuardValue<FRotator> RestoreLook(R.Look,R.Look);
    if (Review && State.Phase==Play && FApp::CanEverRender()) ReviewView();
#endif
    if (State.Cycle) WaterView(Delta);
    Footfalls(Delta);
    R.AudioFrame(Dt);
    Visuals(Delta);
#if !UE_BUILD_SHIPPING
    if (TideTest) SurveyTide();
#endif
#if !UE_BUILD_SHIPPING
    if (BotProbe) WatchProbe();
    else if (Trial || LongRun || OutageTest) WatchMatch();
    else if (Lab || Probe) Observe();
#endif
}
