#include "Duel.h"
#include "Sockets.h"
#include "IPAddress.h"

using namespace Tide;

// Versioned Win64 records. No native actor pointers, UE containers or FState on the wire.
// Streams are independently replaceable. Only commit a projectile set after all pages arrive.
namespace Wire
{
enum EStream : uint8 { Roster=1, World, Effects, Full };
struct FHeader
{
    uint32 Tag=Protocol, Nonce=0, Ticket=0, Session=0, Round=0, Tick=0, Frame=0;
    uint8 Type=0, Slot=0, Page=0, Pages=1;
};
struct FVec
{
    int16 X=0,Y=0,Z=0;
    static int16 Q(double V) { return int16(FMath::Clamp(FMath::RoundToInt(V*4.),-32767,32767)); }
    static FVec Pack(FVector V) { return {Q(V.X),Q(V.Y),Q(V.Z)}; }
    FVector Unpack() const { return FVector(X,Y,Z)*.25; }
};
struct FRow
{
    uint32 Number, Life;
    int32 Score,Kills,Deaths;
    FVec Pos,Speed,Spawn;
    int16 Yaw, Pitch;
    uint16 Ping;
    uint8 HP, Armor, Ammo, Comb, Spindle, Weapon, Owned, Flags;
};
struct FBoard
{
    FHeader H;
    FRow Rows[Capacity];
    // Preserve exact integration state for replay on the owning client.
    double Motion[17];
    uint32 Ready[Sites], Ack, SupplySeq, Baseline;
    uint16 Generation[Sites], Winners, Finalists;
    uint8 LastSite, Phase, Cancelled, Teams;
    int32 Points[2];
    uint32 Sides;
    int32 Remaining,Goal,Stage,Age;
    uint32 ActiveSteps,RulesId,LastShock,Dose;
};
struct FShot
{
    uint32 Id;
    FVec Pos,Velocity;
    uint8 Owner,Kind,Banked,Ticks;
};
struct FZone
{
    uint32 Until;
    uint16 Spent;
    FVec Pos;
};
constexpr int PerPage=40;
struct FWorld
{
    FHeader H;
    FZone Zones[Capacity];
    uint32 Count;
    FShot Shots[PerPage];
};
struct FCueRecord
{
    uint32 Id;
    FVec A,B;
    uint8 Kind,Owner,Victim,Amount;
    uint32 Life,Input,TargetLife,At;
};
struct FEffects
{
    FHeader H;
    uint32 Count;
    FCueRecord List[32];
};
static_assert(sizeof(FBoard)<=MaxBytes && sizeof(FWorld)<=MaxBytes && sizeof(FEffects)<=MaxBytes
    && sizeof(FInputPacket)<=MaxBytes && (ProjectilesMax+PerPage-1)/PerPage<=16);
static_assert(sizeof(FVec)==6 && sizeof(FRow)==52 && sizeof(FHeader)==32);

bool Valid(const FPlayer& P)
{
    return P.HP<=100 && P.Armor<=75 && P.Has(0) && P.Has(P.Weapon) && P.Owned<=15 &&
        P.Ammo<=(P.Has(1)?16:0) && P.Comb<=(P.Has(2)?20:0) && P.Spindle<=(P.Has(3)?10:0) &&
        FMath::Abs(P.Pitch)<=90 && P.LastSite<Sites && P.Kills>=0 && P.Deaths>=0;
}
}

void FDuel::Reject(const FInputPacket& In,const FInternetAddr& Addr,bool Version)
{
    Wire::FHeader H;
    if (Version && In.Tag==0x45410701) H.Tag=In.Tag;
    H.Nonce=In.Nonce; H.Session=State.Session; H.Type=Wire::Full; H.Page=Version?1:0;
    int32 Size;
    Socket->SendTo(reinterpret_cast<const uint8*>(&H),sizeof(H),Size,Addr);
    UE_LOG(LogTemp,Display,TEXT("%s"),Version?TEXT("TIDE reject version"):TEXT("FFA reject full"));
}

void FDuel::Send()
{
    Sent[State.Tick%128]=Last;
    for (int I=0;I<Seats;++I) if (Peers[I].Addr) Encode(I);
}

void FDuel::Encode(int I,bool Inspect)
{
    using namespace Wire;
    auto& Peer=Peers[I];
    FHeader H;
    H.Nonce=Peer.Nonce; H.Ticket=Peer.Ticket; H.Session=State.Session; H.Round=State.Round;
    H.Tick=State.Tick; H.Frame=State.Frame; H.Slot=I;
    auto Put=[&](const void* Packet,int Size,int Type)
    {
        if (Size>MaxBytes) UE_LOG(LogTemp,Fatal,TEXT("FFA packet too large"));
        if (Size>Bytes[Type])
        {
            Bytes[Type]=Size;
            if (Lab) UE_LOG(LogTemp,Display,TEXT("FFA payload type=%d bytes=%d"),Type,Size);
        }
        int32 Written=0;
        if (!Inspect && (!Socket->SendTo(static_cast<const uint8*>(Packet),Size,Written,*Peer.Addr) || Written!=Size))
            UE_LOG(LogTemp,Warning,TEXT("FFA send retry on next snapshot type=%d"),Type);
    };
    FBoard B{};
    B.H=H; B.H.Type=Roster;
    B.Teams=State.Teams;
    for (int K=0;K<2;++K) B.Points[K]=State.Points[K];
    for (int J=0;J<Capacity;++J)
    {
        const auto& P=State.P[J];
        B.Sides|=uint32(P.Team)<<(2*J);
        B.Rows[J]={P.Number,P.Life,P.Score,P.Kills,P.Deaths,FVec::Pack(P.Pos),FVec::Pack(P.Speed),FVec::Pack(P.Spawn),
            int16(FMath::RoundToInt(FRotator::NormalizeAxis(P.Yaw)*100)),int16(FMath::RoundToInt(P.Pitch*100)),
            uint16(FMath::Clamp(FMath::RoundToInt(State.Ping[J]*10),0,50000)),uint8(P.HP),uint8(P.Armor),
            uint8(P.Ammo),uint8(P.Comb),uint8(P.Spindle),P.Weapon,P.Owned,
            uint8(P.Active|(P.Ground<<1)|(P.Waiting<<2)|(P.Safe()?8:0)|(P.Bot<<4))};
    }
    const auto& P=State.P[I];
    const double Motion[]={P.Pos.X,P.Pos.Y,P.Pos.Z,P.Speed.X,P.Speed.Y,P.Speed.Z,P.Normal.X,P.Normal.Y,P.Normal.Z,
        P.Clock,P.Edge,P.Queue,P.Locked,P.Next,P.Stride,P.Shield,P.Return};
    FMemory::Memcpy(B.Motion,Motion,sizeof(Motion));
    FMemory::Memcpy(B.Ready,State.Ready,sizeof(B.Ready));
    FMemory::Memcpy(B.Generation,State.Generation,sizeof(B.Generation));
    B.Ack=P.Ack; B.SupplySeq=P.SupplySeq; B.LastSite=P.LastSite; B.Stage=State.Stage; B.Age=State.Age;
    B.Phase=State.Phase; B.Remaining=State.Remaining; B.Goal=State.Goal; B.Winners=State.Winners;
    B.Finalists=State.Finalists;
    B.ActiveSteps=State.ActiveSteps; B.RulesId=Basin.Version|uint32(State.Cycle);
    B.LastShock=P.LastShock; B.Dose=P.Dose;
    B.Cancelled=State.Cancelled; B.Baseline=Peer.Event;
    Put(&B,sizeof(B),Roster);
    if (!Peer.Confirmed) return;

    FWorld M{};
    M.H=H; M.H.Type=World;
    for (int J=0;J<Capacity;++J)
    {
        const auto& Z=State.Traps[J];
        M.Zones[J]={Z.Until,uint16(Z.Spent),FVec::Pack(FVector(Z.Pos))};
    }
    int Count=0;
    for (auto& V:State.Bolts) if (V.Id) ++Count;
    M.H.Pages=FMath::Max(1,(Count+PerPage-1)/PerPage);
    int Next=0;
    for (int Page=0;Page<M.H.Pages;++Page)
    {
        M.H.Page=Page; M.Count=0;
        while (Next<ProjectilesMax && M.Count<PerPage)
        {
            const auto& V=State.Bolts[Next++];
            if (!V.Id) continue;
            M.Shots[M.Count++]={V.Id,FVec::Pack(FVector(V.Pos)),FVec::Pack(FVector(V.Velocity)),V.Owner,V.Kind,V.Banked,V.Ticks};
        }
        Put(&M,offsetof(FWorld,Shots)+M.Count*sizeof(FShot),World);
    }

    // Repeat unacknowledged cosmetic events. Health, scores and inventory never rely on them.
    FEffects E{};
    E.H=H; E.H.Type=Effects;
    for (uint32 N=Peer.Event+1;N<=State.LastCue && E.Count<UE_ARRAY_COUNT(E.List);++N)
    {
        const auto& V=Events[(N-1)%UE_ARRAY_COUNT(Events)];
        E.List[E.Count++]={V.Id,FVec::Pack(FVector(V.A)),FVec::Pack(FVector(V.B)),V.Kind,V.Owner,V.Victim,V.Amount,V.Life,V.Input,V.TargetLife,V.At};
    }
    if (E.Count) Put(&E,offsetof(FEffects,List)+E.Count*sizeof(FCueRecord),Effects);
}

void FDuel::Decode(const uint8* Data,int Size)
{
    using namespace Wire;
    FHeader H;
    if (Size<int(sizeof(H)) || Size>MaxBytes) return;
    FMemory::Memcpy(&H,Data,sizeof(H));
    if (H.Nonce!=Out.Nonce || !H.Session || H.Slot>=Seats || Refused) return;
    auto Incompatible=[this]()
    {
        Status=TEXT("Jiná verze hry nebo pravidel. Použij stejnou sestavu 0.7 O.");
        Refused=true;
        UE_LOG(LogTemp,Display,TEXT("TIDE incompatible"));
    };
    if (H.Tag!=Protocol)
    {
        if ((H.Tag==0x45410601 || H.Tag==0x45410701) && !Out.Ticket) Incompatible();
        return;
    }
    if (Embedded && ConnectedSession && H.Session!=ConnectedSession)
    {
        Refused=true;
        Status=TEXT("Původní hra skončila. Zvol nové připojení.");
        return;
    }
    if (H.Type==Full && !Out.Ticket && Size==sizeof(H))
    {
        if (H.Page==1) { Incompatible(); return; }
        if (!Refused) UE_LOG(LogTemp,Display,TEXT("FFA declined full"));
        Status=TEXT("Aréna je plná   /   8 míst obsazeno nebo rezervováno");
        Refused=true;
        return;
    }
    if (!H.Ticket || !H.Round || (Out.Ticket && (H.Ticket!=Out.Ticket || H.Session!=Out.Session ||
        H.Round<Out.Round || H.Slot!=Me))) return;
    if (H.Type==Roster)
    {
        if (H.Tick<=LastRoster || Size!=sizeof(FBoard)) return;
        FBoard B;
        FMemory::Memcpy(&B,Data,sizeof(B));
        if (B.Teams>1 || B.Cancelled>1 || (Ever && B.Teams!=int(State.Teams)) ||
            (!B.Teams && (B.Sides || B.Points[0] || B.Points[1]))) return;
        for (auto N:B.Points) if (N < -1000000 || N > 1000000) return;
        if (B.Phase>Results || B.LastSite>=Sites || B.Remaining<0 || B.Remaining>360000 ||
            B.Goal<=0 || B.Goal>10000 || B.Stage<0 || B.Stage>1000) return;
        if ((B.RulesId&~1u)!=Basin.Version) { Incompatible(); return; }
        const bool Cycling=B.RulesId&1u;
        if (B.ActiveSteps>H.Frame || B.ActiveSteps>360000 || (B.Phase<=Locked && B.ActiveSteps) ||
            B.Dose>=60 || B.LastShock>B.ActiveSteps || (!Cycling && (B.Dose || B.LastShock)) ||
            (Ever && (Cycling!=State.Cycle || (H.Round==Out.Round &&
                (B.ActiveSteps<State.ActiveSteps || B.ActiveSteps-State.ActiveSteps>H.Tick-LastRoster))))) return;
        FState S=State;
        S.ActiveSteps=B.ActiveSteps; S.Cycle=Cycling;
        S.Session=H.Session; S.Tick=H.Tick; S.Frame=H.Frame; S.Round=H.Round; S.Slot=H.Slot;
        S.Ticket=H.Ticket; S.Stage=B.Stage; S.Age=B.Age; S.Phase=EPhase(B.Phase);
        S.Finalists=B.Finalists;
        S.Teams=B.Teams!=0;
        for (int K=0;K<2;++K) S.Points[K]=B.Points[K];
        S.Remaining=B.Remaining; S.Goal=B.Goal; S.Winners=B.Winners; S.Cancelled=B.Cancelled!=0;
        for (int J=0;J<Capacity;++J)
        {
            auto& P=S.P[J];
            P=FPlayer{};
            const auto& V=B.Rows[J];
            P.Number=V.Number; P.Life=V.Life; P.Score=V.Score; P.Kills=V.Kills; P.Deaths=V.Deaths;
            P.Pos=V.Pos.Unpack(); P.Speed=V.Speed.Unpack(); P.Spawn=V.Spawn.Unpack();
            P.Yaw=V.Yaw*.01f; P.Pitch=V.Pitch*.01f; S.Ping[J]=V.Ping*.1f;
            P.HP=V.HP; P.Armor=V.Armor; P.Ammo=V.Ammo; P.Comb=V.Comb; P.Spindle=V.Spindle;
            P.Weapon=V.Weapon; P.Owned=V.Owned;
            P.Active=V.Flags&1; P.Ground=(V.Flags>>1)&1; P.Waiting=(V.Flags>>2)&1; P.Shield=(V.Flags&8)?1:0;
            P.Team=(B.Sides>>(2*J))&3;
            if (P.Team>2 || (S.Teams && P.Active && !P.Team)) return;
            P.Bot=V.Flags>>4;
            if (P.Bot>5 || (P.Bot && J==H.Slot) || !Valid(P)) return;
        }
        auto& P=S.P[H.Slot];
        auto& M=B.Motion;
        for (double V:M) if (!FMath::IsFinite(V) || FMath::Abs(V)>1.e7) return;
        P.Pos={M[0],M[1],M[2]}; P.Speed={M[3],M[4],M[5]}; P.Normal={M[6],M[7],M[8]};
        if (P.Pos.Size()>50000 || P.Speed.Size()>50000 || P.Normal.SizeSquared()>1.01 || (P.Ground && P.Normal.Z<.2)) return;
        P.Clock=M[9]; P.Edge=M[10]; P.Queue=M[11]; P.Locked=M[12]; P.Next=M[13];
        P.Stride=M[14]; P.Shield=M[15]; P.Return=M[16];
        P.Ack=B.Ack; P.SupplySeq=B.SupplySeq; P.LastSite=B.LastSite;
        P.Dose=B.Dose; P.LastShock=B.LastShock;
        for (int K=0;K<Sites;++K)
        {
            if (B.Ready[K]>H.Frame+1800) return;
            S.Ready[K]=B.Ready[K]; S.Generation[K]=B.Generation[K];
        }
        if (Out.Round!=H.Round)
        {
            History.Reset(); Flashes.Reset(); Assembly=Pages=WorldSeen=0;
            for (auto& V:S.Bolts) V=FBolt{};
            for (auto& Z:S.Traps) Z=FTrap{};
            Seen=B.Baseline;
        }
        LastRoster=H.Tick; Out.Session=H.Session; Out.Round=H.Round;
        Out.Event=Seen=FMath::Max(Seen,B.Baseline);
        Refused=false;
        Read(S);
        return;
    }
    if (!Ever || H.Round!=Out.Round) return;
    if (H.Type==World)
    {
        if (H.Tick<=WorldSeen || H.Tick<Assembly || H.Pages<1 || H.Pages>4 || H.Page>=H.Pages ||
            Size<int(offsetof(FWorld,Shots)) || Size>int(sizeof(FWorld))) return;
        FWorld M{};
        FMemory::Memcpy(&M,Data,Size);
        if (M.Count>PerPage || H.Page*PerPage+M.Count>ProjectilesMax ||
            Size!=offsetof(FWorld,Shots)+M.Count*sizeof(FShot)) return;
        for (const auto& Z:M.Zones) if (Z.Until>H.Frame+84) return;
        for (uint32 J=0;J<M.Count;++J)
        {
            const auto& V=M.Shots[J];
            if (!V.Id || V.Owner>=Capacity || V.Banked>1 || !V.Ticks ||
                (V.Kind!=Disc && V.Kind!=Rocket && V.Kind!=Shard && V.Kind!=Dart)) return;
        }
        if (Assembly!=H.Tick)
        {
            Assembly=H.Tick; Pages=0;
            for (auto& V:Incoming) V=FBolt{};
        }
        for (uint32 J=0;J<M.Count;++J)
        {
            const auto& V=M.Shots[J];
            Incoming[H.Page*PerPage+J]={FVector3f(V.Pos.Unpack()),FVector3f(V.Velocity.Unpack()),V.Id,V.Owner,V.Kind,V.Banked,V.Ticks};
        }
        Pages|=1<<H.Page;
        if (Pages!=(1<<H.Pages)-1) return;
        WorldSeen=H.Tick;
        FMemory::Memcpy(State.Bolts,Incoming,sizeof(Incoming));
        for (int J=0;J<Capacity;++J)
        {
            const auto& Z=M.Zones[J];
            State.Traps[J]={FVector3f(Z.Pos.Unpack()),Z.Until,Z.Spent};
        }
        return;
    }
    if (H.Type==Effects && Size>=int(offsetof(FEffects,List)) && Size<=int(sizeof(FEffects)))
    {
        FEffects E{};
        FMemory::Memcpy(&E,Data,Size);
        if (E.Count>UE_ARRAY_COUNT(E.List) || Size!=offsetof(FEffects,List)+E.Count*sizeof(FCueRecord)) return;
        for (uint32 J=0;J<E.Count;++J)
        {
            auto& V=E.List[J];
            if (V.Id<=Seen) continue;
            if (V.Id!=Seen+1 || V.Kind>Petal || V.At>H.Tick || V.Owner>=Capacity || V.Victim>=Capacity) return;
            Out.Event=Seen=V.Id;
            if (V.At+24>=FMath::Max(H.Tick,LastRoster) && !State.Frozen())
                Present({FVector3f(V.A.Unpack()),FVector3f(V.B.Unpack()),V.Id,V.Kind,V.Owner,V.Victim,V.Amount,V.Life,V.Input,V.TargetLife,V.At});
        }
    }
}
