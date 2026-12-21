#include "Duel.h"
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

namespace
{
bool PrivateAddress(const FString& Text,uint32& Value)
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

bool ValidState(const FState& S)
{
    auto Bounded=[](double N,double Max){return FMath::IsFinite(N) && FMath::Abs(N)<=Max;};
    auto Vector=[&](auto V){return Bounded(V.X,50000) && Bounded(V.Y,50000) && Bounded(V.Z,50000);};
    for (int I:{0,1})
    {
        const auto& P=S.P[I];
        if (!Vector(P.Pos) || !Vector(P.Speed) || !Vector(P.Spawn) || !Vector(P.Normal)
            || P.Normal.SizeSquared()>1.01 || (P.Ground && P.Normal.Z<.2)
            || !Bounded(P.Yaw,360) || !Bounded(P.Pitch,90) || !Bounded(S.Ping[I],5000)
            || P.Ammo<0 || P.Ammo>16 || P.Comb<0 || P.Comb>20 || P.Spindle<0 || P.Spindle>10
            || P.Armor<0 || P.Armor>75 || P.LastSite>=Sites || P.Owned>15 || !P.Has(0) || !P.Has(P.Weapon)
            || (!P.Has(1) && P.Ammo) || (!P.Has(2) && P.Comb) || (!P.Has(3) && P.Spindle) || P.HP<0 || P.HP>100 || P.Ground>1 || P.Weapon>3 || P.Active>1)
            return false;
        for (auto Value:{P.Clock,P.Edge,P.Queue,P.Locked,P.Next,P.Stride,P.Shield,P.Return})
            if (!Bounded(Value,1.e7)) return false;
    }
    for (const auto& B:S.Bolts)
        if (B.Id && (!Vector(B.Pos) || !Vector(B.Velocity) || B.Owner>1 || (B.Kind!=Disc && B.Kind!=Rocket && B.Kind!=Shard && B.Kind!=Dart))) return false;
    for (auto T:S.Ready) if (T>S.Frame+1800) return false;
    for (const auto& Trap:S.Traps)
        if (!Vector(Trap.Pos) || Trap.Until>S.Frame+84 || Trap.Spent>1) return false;
    for (const auto& E:S.Cues)
        if (E.Id && (E.Id>S.LastCue || !Vector(E.A) || !Vector(E.B) || E.Owner>1 || E.Victim>1 || E.Kind>Collect)) return false;
    return true;
}

uint32 NewTicket() { return FGuid::NewGuid().A|1u; }
template<class T>
void Datagram(FSocket* Socket,const T& Data,const FInternetAddr& To)
{
    int32 Bytes;
    Socket->SendTo(reinterpret_cast<const uint8*>(&Data),sizeof(Data),Bytes,To);
}
}

FDuel::FDuel(ARunner& In) : R(In)
{
    const TCHAR* Args=FCommandLine::Get();
    Server=FParse::Param(Args,TEXT("DuelHost"));
    Silent=Server;
    WantPad=FParse::Param(Args,TEXT("DuelPad"));
#if !UE_BUILD_SHIPPING
    Lab=FParse::Param(Args,TEXT("DuelLab")) && FParse::Param(Args,TEXT("unattended"));
    Probe=FParse::Param(Args,TEXT("DuelProbe")) && FParse::Param(Args,TEXT("unattended"));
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
        FState Invalid;
        Invalid.P[1].Weapon=2;
        Good=Good && !ValidState(Invalid);
        Invalid.P[1].Weapon=0; Invalid.P[0].Pitch=111;
        UE_LOG(LogTemp,Display,TEXT("DUEL validation passed=%d"),Good && !ValidState(Invalid));
    }
#endif
    for (double& U:Used) U=-100;
    LoadSites();
    R.TrailsOn=false;
    R.Plant->ShowTrails(false);
    int Port=28742;
    FParse::Value(Args,TEXT("DuelPort="),Port);
    auto* Sys=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    FString Lan,Bind;
    uint32 Destination=BindIp;
    const bool Network=FParse::Value(Args,TEXT("DuelLAN="),Lan);
    if (Network || FParse::Param(Args,TEXT("DuelRoom")))
    {
        // Never bind wildcard. The caller must explicitly supply both endpoints on the same /24.
        FString Code=FPlatformMisc::GetEnvironmentVariable(TEXT("EA_DUEL_ROOM"));
        bool Valid=Code.Len()==12;
        for (TCHAR Digit:Code)
        {
            if (Digit<'0' || Digit>'9') { Valid=false; break; }
            Out.Room=Out.Room*10+(Digit-'0');
        }
        if (!Valid || !Out.Room || (Network && (Lab || Probe || !PrivateAddress(Lan,Destination) ||
            !FParse::Value(Args,TEXT("DuelBind="),Bind) || !PrivateAddress(Bind,BindIp) ||
            (Destination>>8)!=(BindIp>>8) || (Server && Destination!=BindIp))))
        {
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
        UE_LOG(LogTemp,Error,TEXT("DUEL bind failed port=%d"),Port);
        FPlatformMisc::RequestExit(false);
        return;
    }
    Host=Address(Destination,Port);
    Out.Nonce=NewTicket(); Out.Test=Lab;
    Status=TEXT("Připojuji se k místnímu serveru…");
    UE_LOG(LogTemp,Display,TEXT("DUEL ready host=%d port=%d lab=%d bytes=%d"),Server,Port,Lab,int(sizeof(FState)));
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

void FDuel::Disconnect(int I)
{
    UE_LOG(LogTemp,Display,TEXT("DUEL leave slot=%d"),I);
    Peers[I]=FPeer{};
    State.P[I]=FPlayer{};
    State.Ping[I]=0;
    State.Traps[I]=FTrap{};
    for (auto& B:State.Bolts) if (B.Owner==I) B.Id=0;
    Heard=Last;
}

void FDuel::Accept(const FInputPacket& In,const TSharedRef<FInternetAddr>& Addr)
{
    if (In.Room!=Out.Room || In.Bye>1 || In.Tag!=Protocol || !In.Nonce || In.Test!=uint32(Lab)) return;
    int I=-1, Free=-1;
    for (int J:{1,0})
    {
        if (!Peers[J].Addr) Free=J;
        else if (*Peers[J].Addr==*Addr) I=J;
    }
    if (I<0)
    {
        if (Free<0 || In.Ticket || In.Bye) return;
        I=Free;
#if !UE_BUILD_SHIPPING
        if (Lab && State.Stage==36 && I==1) State.Stage=37;
#endif
        Peers[I].Addr=Addr;
        Peers[I].Nonce=In.Nonce;
        Peers[I].Ticket=NewTicket();
        Peers[I].Heard=Last;
        Ever=true;
        Spawn(I);
        UE_LOG(LogTemp,Display,TEXT("DUEL join slot=%d frame=%u"),I,State.Frame);
        return;
    }
    auto& Peer=Peers[I];
    if (In.Nonce!=Peer.Nonce || In.Ticket!=Peer.Ticket) return;
    if (In.Bye) { Disconnect(I); return; }
    Peer.Heard=Last;
    if (In.Echo>Peer.Echo && In.Echo<=State.Frame && State.Frame-In.Echo<128)
    {
        Peer.Echo=In.Echo;
        const double Ms=1000*(Last-Sent[In.Echo%128]);
        State.Ping[I]=FMath::Lerp(double(State.Ping[I]),Ms,.12);
    }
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
        if (C.Seq<=P.Ack || C.Seq-P.Ack>240 || Peer.Queue.Num()>=24 ||
            !FMath::IsFinite(C.Yaw) || !FMath::IsFinite(C.Pitch) || FMath::Abs(C.Yaw)>360 ||
            C.Pitch< -90 || C.Pitch>89 || C.Forward< -1 || C.Forward>1 || C.Right< -1 || C.Right>1 ||
            C.Weapon>3 || C.Keys>15) continue;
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
        if (!Server && Size==sizeof(FState) && *From==*Host)
        {
            FState S;
            FMemory::Memcpy(&S,Buffer,Size);
            if (S.Tag==Protocol && S.Nonce==Out.Nonce && S.Ticket && S.Slot<2 &&
                (!Out.Ticket || S.Ticket==Out.Ticket) && S.Frame>State.Frame && ValidState(S)) Read(S);
        }
    }
}

void FDuel::Send()
{
    Sent[State.Frame%128]=Last;
    for (int I:{0,1}) if (Peers[I].Addr)
    {
        State.Slot=I; State.Nonce=Peers[I].Nonce; State.Ticket=Peers[I].Ticket;
        Datagram(Socket,State,*Peers[I].Addr);
    }
}

void FDuel::HostFrame()
{
    ++State.Frame;
    for (int I:{0,1}) if (Peers[I].Addr && Last-Peers[I].Heard>5) Disconnect(I);
    if (!Peers[0].Addr && !Peers[1].Addr && Last-Heard>(Ever?6.:90.))
    {
        UE_LOG(LogTemp,Display,TEXT("DUEL idle shutdown"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if !UE_BUILD_SHIPPING
    if (Lab) Scenario();
#endif
    const FVector Before[]={State.P[0].Pos,State.P[1].Pos};
    for (int N=0;N<2;++N)
    {
        int I=(N+State.Frame)%2;
        auto& P=State.P[I];
        if (!P.Active) continue;
        if (!P.Alive())
        {
            if ((P.Return-=StepTime)<=.00001) Spawn(I);
            continue;
        }
        FIntent C;
        C.Yaw=P.Yaw; C.Pitch=P.Pitch; C.Weapon=P.Weapon;
        auto& Q=Peers[I].Queue;
        if (!Q.IsEmpty())
        {
            C=Q[0]; Q.RemoveAt(0,1,EAllowShrinking::No);
            P.Ack=C.Seq;
        }
        Simulate(I,P,C);
        if (P.Pos.Z<R.T.Kill) { P.Shield=0; P.Armor=0; Damage(I,I,P.HP,P.Pos); }
    }
    Projectiles();
    Traps();
    Supplies(Before);
    History.Add(State);
    if (History.Num()>17) History.RemoveAt(0,1,EAllowShrinking::No);
    Send();
}

void FDuel::Read(const FState& S)
{
    Heard=Last;
    Me=S.Slot;
    Out.Ticket=S.Ticket; Out.Echo=S.Frame;
    const auto& P=S.P[Me];
    const bool Fresh=Local.Life!=P.Life;
    if (!Ever)
    {
        Seen=S.LastCue; Ever=true;
        UE_LOG(LogTemp,Display,TEXT("DUEL connected slot=%d frame=%u"),Me,S.Frame);
    }
    State=S; History.Add(S);
    if (History.Num()>15) History.RemoveAt(0,1,EAllowShrinking::No);
    if (Fresh || !P.Alive())
    {
        Pending.Reset(); Sequence=0;
        for (auto& C:Out.Input) C=FIntent{};
        Smooth=FVector::ZeroVector;
        Jump=Alt=Primary=false;
        Weapon=P.Weapon;
        if (Fresh)
        {
            R.Look=P.Aim();
            Hurt=Mark=Kick=Kill=0;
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
    for (auto& C:Pending) Simulate(Me,Local,C);
    Silent=false;
    Correction=Fresh?0:FVector::Dist(Before,Local.Pos);
    if (Correction>0.01 && Correction<80 && P.Alive()) Smooth=(Smooth+Before-Local.Pos).GetClampedToMaxSize(20.);
    else if (Correction>=80) Smooth=FVector::ZeroVector;
    for (const auto& E:S.Cues) if (E.Id>Seen) Present(E);
    Seen=S.LastCue;
}

void FDuel::Interpolate(double Dt)
{
    if (History.IsEmpty()) return;
    const double Target=double(State.Frame)-Delay;
    Sample=FMath::Clamp(Sample+Dt*60,Target-1.,Target+1.);
    int I=1-Me;
    Other=State.P[I];
    for (int J=1;J<History.Num();J++)
    {
        const auto& A=History[J-1]; const auto& B=History[J];
        if (B.Frame<Sample || A.P[I].Life!=Other.Life || B.P[I].Life!=Other.Life || !Other.Alive()) continue;
        double Alpha=FMath::Clamp((Sample-A.Frame)/(B.Frame-A.Frame),0.,1.);
        Other.Pos=FMath::Lerp(A.P[I].Pos,B.P[I].Pos,Alpha);
        FRotator Rot=FMath::Lerp(A.P[I].Aim(),B.P[I].Aim(),Alpha);
        Other.Yaw=Rot.Yaw; Other.Pitch=Rot.Pitch;
        break;
    }
}

void FDuel::Controls(float Dt)
{
    auto* PC=CastChecked<APlayerController>(R.GetController());
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto HeldKey=[&](FKey K){return PC->IsInputKeyDown(K);};
    if (Press(EKeys::Escape))
    {
        if (R.Help) R.Help=false;
        else FPlatformMisc::RequestExit(false);
    }
    double X,Y;
    PC->GetInputMouseDelta(X,Y);
    X*=R.Sensitivity; Y*=R.Sensitivity;
    if (Press(EKeys::Q)||Press(EKeys::MouseScrollDown)) Cycle(1);
    else if (Press(EKeys::MouseScrollUp)) Cycle(-1);
    Buttons.Forward=HeldKey(EKeys::W)-HeldKey(EKeys::S);
    Buttons.Right=HeldKey(EKeys::D)-HeldKey(EKeys::A);
    Buttons.Keys=(HeldKey(EKeys::SpaceBar)?Held:0)|(HeldKey(EKeys::LeftMouseButton)?Trigger:0);
    Primary|=Press(EKeys::LeftMouseButton);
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
    if (Local.Alive() && Pending.Num()<90)
    {
        FIntent C=Buttons;
        C.Seq=++Sequence; C.Life=Local.Life;
        C.Yaw=R.Look.Yaw; C.Pitch=R.Look.Pitch; C.Weapon=Weapon;
        C.Keys|=(Jump?Hop:0)|(Alt?Alternate:0)|(Primary?Trigger:0);
#if !UE_BUILD_SHIPPING
        if (Lab) Script(C);
        else if (WalkTest) SingleClient(C);
#endif
        for (int K=0;K<3;++K) Out.Input[K]=Out.Input[K+1];
        Out.Input[3]=C;
        Pending.Add(C);
        Simulate(Me,Local,C);
    }
    Jump=Alt=Primary=false;
    Datagram(Socket,Out,*Host);
}

void FDuel::Tick(float Dt)
{
    if (!Socket || !Host) return;
    double Now=FPlatformTime::Seconds();
    double Delta=FMath::Min(.15,Now-Last);
    Last=Now; Total+=Delta;
    Receive();
    if (!Server) Controls(Dt);
    while (Total>=StepTime)
    {
        Total-=StepTime;
        if (Server) HostFrame(); else ClientFrame();
    }
    if (Server) return;
    if (Last-Heard>(Ever?3.:10.)) Status=TEXT("Bez spojení   /   ověř server, volné místo a kód, pak spusť hru znovu");
    else if (Ever) Status=State.P[1-Me].Active?TEXT(""):TEXT("Čekám na druhého hráče");
#if !UE_BUILD_SHIPPING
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
    R.AudioFrame(Dt);
    ReceiptTime-=Delta;
    Visuals(Delta);
#if !UE_BUILD_SHIPPING
    if (Lab || Probe) Observe();
#endif
}
