#pragma once
#include "CoreMinimal.h"

class ARunner;
class FSocket;
class FInternetAddr;
class UProceduralMeshComponent;

// Win64 local duel protocol. Both ends must use the same build. All distances in cm.
namespace Tide
{
constexpr uint32 Protocol=0x45410206;
constexpr double StepTime=1./60;
constexpr int Delay=4;
enum EButton : uint8 { Hop=1, Held=2, Trigger=4, Alternate=8 };
enum ECue : uint8 { Beam, Disc, Rocket, Pressure, Boost, Bounce, Burst, Hit, Down, Leap, Fizzle };
struct FIntent
{
    uint32 Seq=0, Life=0;
    float Yaw=0, Pitch=0;
    int8 Forward=0, Right=0;
    uint8 Keys=0, Weapon=0;
};
struct FInputPacket
{
    uint32 Tag=Protocol, Nonce=0, Ticket=0, Echo=0, Bye=0, Test=0;
    uint64 Room=0;
    FIntent Input[4];
};
struct FPlayer
{
    FVector Pos=FVector::ZeroVector, Speed=FVector::ZeroVector, Normal=FVector::UpVector, Spawn=FVector::ZeroVector;
    double Clock=0, Edge=-100, Queue=-100, Locked=0, Next=0, Stride=0, Shield=.9, Return=0;
    float Yaw=0, Pitch=0;
    int32 HP=100, Ammo=8, Score=0;
    uint32 Life=0, Ack=0;
    uint8 Ground=1, Weapon=0, Active=0, Pad=0;
    bool Alive() const { return Active && HP>0; }
    bool Safe() const { return Alive() && Clock<Shield; }
    FRotator Aim() const { return FRotator(Pitch,Yaw,0); }
};
struct FCue
{
    FVector3f A=FVector3f::ZeroVector, B=FVector3f::ZeroVector;
    uint32 Id=0;
    uint8 Kind=0, Owner=0, Victim=0, Amount=0;
};
struct FBolt
{
    FVector3f Pos=FVector3f::ZeroVector, Velocity=FVector3f::ZeroVector;
    uint32 Id=0;
    uint8 Owner=0, Kind=0, Banked=0, Ticks=0;
};
struct FState
{
    uint32 Tag=Protocol, Nonce=0, Ticket=0, Slot=0, Frame=0, LastCue=0;
    int32 Stage=0, Age=0;
    float Ping[2]={};
    FPlayer P[2];
    FBolt Bolts[8];
    FCue Cues[12];
};
static_assert(sizeof(FState)<1400 && std::is_trivially_copyable_v<FState>);
struct FPeer
{
    TSharedPtr<FInternetAddr> Addr;
    uint32 Nonce=0, Ticket=0, Echo=0;
    double Heard=0;
    TArray<FIntent> Queue;
};
struct FFlash
{
    FCue Cue;
    double Time=0;
};
}

class FDuel
{
    using FPlayer=Tide::FPlayer;
    using FIntent=Tide::FIntent;
    using FState=Tide::FState;
public:
    explicit FDuel(ARunner& In);
    ~FDuel();
    void Tick(float Dt);
    ARunner& R;
    FState State;
    FPlayer Local, Other;
    bool Server=false, Silent=false, Jump=false, Alt=false, Primary=false, Pad=false;
    int Weapon=0, Me=0, Points=0;
    double Kick=0, Mark=0, Hurt=0, Bearing=0, Correction=0, Kill=0;
    FString Status;
private:
    FSocket* Socket=nullptr;
    TSharedPtr<FInternetAddr> Host;
    Tide::FInputPacket Out;
    Tide::FPeer Peers[2];
    TArray<FState> History;
    TArray<FIntent> Pending;
    TArray<Tide::FFlash> Flashes;
    double Last=0, Total=0, Start=0, Heard=0, Sample=0;
    double Sent[128]={}, Used[14]={};
    FVector Death[2]={}, Smooth=FVector::ZeroVector;
    uint32 BindIp=0x7f000001;
    uint32 Serial=0, Sequence=0, Seen=0, PrevPad=0, Life=0;
    bool Ever=false, Lab=false, Probe=false, WantPad=false;
    FIntent Buttons;
    void Receive();
    void Send();
    void Accept(const Tide::FInputPacket& In,const TSharedRef<FInternetAddr>& Addr);
    void Read(const FState& S);
    void Disconnect(int I);
    void HostFrame();
    void ClientFrame();
    void Controls(float Dt);
    void Interpolate(double Dt);
    void Apply(const FPlayer& P);
    void Simulate(int I,FPlayer& P,const FIntent& C);
    void Spawn(int I);
    bool Wall(FVector A,FVector B,double Radius=0,FHitResult* Hit=nullptr) const;
    void Shoot(int I,int Kind);
    void Projectiles();
    bool Damage(int I,int Victim,int Amount,FVector From);
    void Cue(int Kind,int I,FVector A,FVector B,int Target=0,int Amount=0);
    void Present(const Tide::FCue& Event);
    void Visuals(double Dt);
    UProceduralMeshComponent *Shell=nullptr,*Head=nullptr,*Hand=nullptr,*WeaponBody[2]={},
        *Field=nullptr,*FX=nullptr,*Leg[2]={};
    double Walk=0, EnemyKick=0, EnemyHit=0;
#if !UE_BUILD_SHIPPING
    int Phase=0, Captured=0, ProbeAge=0, Rejected=0;
    double Highest=0, Furthest=0;
    void Scenario();
    void Script(FIntent& C);
    void Observe();
#endif
};
