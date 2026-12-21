#pragma once
#include "CoreMinimal.h"
#include "SoundEdges.h"
#include "TideCycle.h"
#include "CrewRig.h"

class FPrilivMesh;
class ARunner;
class FSocket;
class FInternetAddr;
class UProceduralMeshComponent;

// Win64 local duel protocol. Both ends must use the same build. All distances in cm.
namespace Tide
{
constexpr uint32 Protocol=0x45410707;
struct FBotTeam;
constexpr int Capacity=16, Seats=8, ProjectilesMax=128, MaxBytes=1200;
enum EPhase : uint8 { Warmup, Countdown, Locked, Play, Extra, Paused, Resuming, Results };
struct FSession
{
    bool Host=false, Teams=false, Network=false, Cycle=false;
    int Bots=0, Level=3, Port=28742;
    FString Local, Destination, Code;
    FGuid Identity;
};
bool PrivateAddress(const FString& Text,uint32& Value);
struct FRules
{
    uint8 Starts[14]={};
    FVector Exits[14][2]={};
    int RecentFrames=360;
    double Exposure=3000, ProtectionRadius=600;
    int CrowdedAt=6, RunoutCost[14]={};
    int TeamGoal=35;
    int Frags=25, Time=36000, Count=480, Lock=180, Overtime=5400, Board=720, Credit=240;
    double Reconnect=30;
    void Load();
};
struct FStats
{
    uint32 Number=0;
    int32 Score=0, Kills=0, Deaths=0;
    uint8 Team=0;
};
constexpr double StepTime=1./60;
constexpr int Delay=4;
enum EButton : uint8 { Hop=1, Held=2, Trigger=4, Alternate=8 };
enum ECue : uint8 { Beam, Disc, Rocket, Pressure, Boost, Bounce, Burst, Hit, Down, Leap, Fizzle,
    Fan, Shard, Needle, Dart, Anchor, Collect, Petal };
constexpr int Sites=16;
constexpr int Limit[]={0,16,20,10};
constexpr int Initial[]={0,8,10,5};
constexpr int Refill[]={0,4,5,2};
inline const TCHAR* NameOf(int I)
{
    static const TCHAR* Names[]={TEXT("Spona"),TEXT("Píst"),TEXT("Hřeben"),TEXT("Vřeteno")};
    return Names[I];
}
struct FSite
{
    FString Id;
    FVector Pos=FVector::ZeroVector;
    int Type=0, Respawn=0;
    uint32 Warned=0, DryAt=0, Round=0;
    bool Covered=false;
};
struct FTrap
{
    FVector3f Pos=FVector3f::ZeroVector;
    uint32 Until=0, Spent=0;
};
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
    FGuid Identity;
    uint32 Session=0, Round=0, Event=0;
    FIntent Input[4];
    uint32 RulesVersion=0;
};
struct FPlayer : FStats
{
    FVector Pos=FVector::ZeroVector, Speed=FVector::ZeroVector, Normal=FVector::UpVector, Spawn=FVector::ZeroVector;
    double Clock=0, Edge=-100, Queue=-100, Locked=0, Next=0, Stride=0, Shield=.9, Return=0;
    float Yaw=0, Pitch=0;
    int32 HP=100, Ammo=0, Armor=0, Comb=0, Spindle=0;
    uint32 SupplySeq=0, LastShock=0;
    int Dose=0;
    uint8 LastSite=0, Owned=1, Spare[2]={};
    bool Has(int W) const { return W>=0 && W<4 && (Owned&(1<<W)); }
    int32& Stock(int W) { return W==2?Comb:W==3?Spindle:Ammo; }
    int32 Count(int W) const { return W==2?Comb:W==3?Spindle:W==1?Ammo:0; }
    uint32 Life=0, Ack=0;
    uint8 Ground=1, Weapon=0, Active=0, Waiting=0, Bot=0;
    bool Alive() const { return Active && !Waiting && HP>0; }
    bool Safe() const { return Alive() && Clock<Shield; }
    double ShieldLeft() const { return Safe()?Shield-Clock:0.; }
    double RadiusLeft(double Radius) const { return Safe()?FMath::Max(0.,Radius-FVector::Dist(Pos,Spawn)):0.; }
    FRotator Aim() const { return FRotator(Pitch,Yaw,0); }
};
struct FCue
{
    FVector3f A=FVector3f::ZeroVector, B=FVector3f::ZeroVector;
    uint32 Id=0;
    uint8 Kind=0, Owner=0, Victim=0, Amount=0;
    uint32 Life=0, Input=0, TargetLife=0, At=0;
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
    uint32 Session=0, Round=0, Tick=0;
    EPhase Phase=Warmup;
    int32 Remaining=0, Goal=25;
    uint16 Winners=0, Finalists=0;
    bool Cancelled=false, Teams=false, Cycle=false;
    uint32 ActiveSteps=0;
    int32 Points[2]={};
    bool Allies(int A,int B) const { return Teams && A!=B && P[A].Team && P[A].Team==P[B].Team; }
    bool Frozen() const { return Phase==Locked || Phase==Paused || Phase==Resuming || Phase==Results; }
    float Ping[Capacity]={};
    FPlayer P[Capacity];
    FBolt Bolts[ProjectilesMax];
    FTrap Traps[Capacity];
    uint32 Ready[Sites]={};
    uint16 Generation[Sites]={};

};
struct FPeerModel
{
    UProceduralMeshComponent *Shell=nullptr,*Head=nullptr,*Hand[4]={},*Field=nullptr,*Leg[2]={},*Forearm[2]={};
    uint8 Side=0;
    UProceduralMeshComponent* Segments[JointCount]={};
    FRig Rig;
    FGesture Action;
    uint32 KickLife=0,HitLife=0;
    UProceduralMeshComponent* Badge=nullptr;
    void Clear();
    int Mode=-1;
    double Walk=0, Kick=0, Hit=0;
};
struct FPeer
{
    TSharedPtr<FInternetAddr> Addr;
    uint32 Nonce=0, Ticket=0, Echo=0;
    double Heard=0;
    uint32 Event=0;
    FGuid Identity;
    bool Confirmed=false, Leaving=false;
    TArray<FIntent> Queue;
};
struct FFlash
{
    FCue Cue;
    double Time=0;
    bool Attached=false;
};
}

class FDuel
{
    using FPlayer=Tide::FPlayer;
    using FIntent=Tide::FIntent;
    using FState=Tide::FState;
public:
    explicit FDuel(ARunner& In,const Tide::FSession* Options=nullptr);
    void ClearView();
    bool Open=false, Embedded=false;
    ~FDuel();
    void Tick(float Dt);
    ARunner& R;
    FState State;
    FPlayer Local, Other, Remote[Tide::Capacity];
    Tide::FRules Rules;
    Tide::FBasin Basin;
    uint32 Forecast(int Ahead=0) const;
    int WaterDepth(FVector Center,uint32 Step) const;
    bool Submerged(int K,uint32 Step) const;
    void FloodDamage();
    void WaterView(double Dt);
    double Immersion=0, AirWash=0;
    bool Under=false;
    FString Listening;
    void Footfalls(double Dt);
    void DrawSpray(class FPrilivMesh& G);
    void SoundWalk(double Dt);
    void ArsenalWalk(double Dt);
    void CrewWalk(double Dt);
    void CrewChecks();
    void CrewView(int Slot,double Dt);
    bool BadgeVisible(FVector Eye,FVector Body,FVector Label) const;
    bool LegacyCrew=false, CrewChecked=false;
    Tide::FRig Arms;
    Tide::FGesture LocalAction;
    UProceduralMeshComponent* Sleeves[2]={};
    int SleeveTeam=-1;
    int CrewMarker=0;
    int ExhibitStep=-1;
    struct FImpulse { uint32 Life=0, Seq=0; int Mode=-1; };
    FImpulse Predicted[64];
    void Discharge(uint32 Id,uint32 Seq,int Mode);
    int LastMode=-1, Equipped=-1;
    double Mechanism=0, Change=0;
    FVector Muzzle(int Slot,int Mode,int Lane=0) const;
    void ToolsView(double Dt,FVector Eye,double Bob);
    void DrawSignals(FPrilivMesh& G);
    UProceduralMeshComponent* Slide[4]={};
    struct FContact
    {
        FVector Foot=FVector::ZeroVector;
        double Distance=0,Down=0,Cool=0;
        uint32 Life=0;
        bool Ground=false,Wet=false,Active=false;
    };
    FContact Track[Tide::Capacity];
    struct FWake { FVector Point,Direction; double Age,Scale; bool Drop; };
    TArray<FWake> Wakes;
    int WalkMarker=-1;
    double WalkBegin=0;
    uint32 WalkCues=0;
    bool Refused=false;
    int Population() const;
    bool Server=false, Silent=false, Jump=false, Alt=false, Primary=false, Pad=false;
    int Weapon=0, Me=0, Points=0;
    double Kick=0, Mark=0, Hurt=0, Bearing=0, Correction=0, Kill=0;
    FString Status, Receipt;
    double ReceiptTime=0;
    void Choose(int W);
    void Cycle(int Dir);
#if !UE_BUILD_SHIPPING
    TSharedPtr<struct FDrySurvey> Survey;
    FString Contact;
    // Development capture only, selected locally before opening a loopback session.
    bool Review=false;
    void ReviewView();
    void ReviewLine();
    void ReviewStep(double StartAt);
    TArray<float> StepCosts;
    int PeakBurst=0;
    int ReviewSegment=0;
    friend struct FDrySurvey;
#endif
private:
    FSocket* Socket=nullptr;
    TSharedPtr<FInternetAddr> Host;
    Tide::FInputPacket Out;
    Tide::FPeer Peers[Tide::Capacity];
    Tide::FPeerModel Models[Tide::Capacity];
    Tide::FCue Events[512];
    uint32 ConnectedSession=0;
    uint32 LastRoster=0, Assembly=0, WorldSeen=0;
    uint16 Pages=0;
    Tide::FBolt Incoming[Tide::ProjectilesMax];

    int Bytes[5]={};
    void Decode(const uint8* Data,int Size);
    void Reject(const Tide::FInputPacket& In,const FInternetAddr& Addr,bool Version=false);
    void Encode(int I,bool Inspect=false);
    uint8 SideFor(bool Bot,int Preferred=0) const;
    void ClearOwnership(int Slot);
    void Balance();
    void BeginStep();
    void EndStep();
    void ResetArena(bool Staging);
    void SetPhase(Tide::EPhase Phase,int Ticks);
    void Conclude(bool Aborted);
    bool Fighting() const;
    Tide::EPhase BeforePause=Tide::Play;
    int FrozenTime=0;
    double PauseEnd=0;
    uint32 Number=0;
    struct FSeat { FGuid Identity; double Reserved=0; int Source=-1; uint32 At=0; };
    FSeat Reservations[Tide::Capacity];
    TMap<FGuid,Tide::FStats> Ledger;
    struct FHit { int Source, Victim, Points, Mode; FVector From, Push=FVector::ZeroVector; };
    TArray<FHit> Hits;
    void ResolveHits();
    int Trial=0;
    bool Legacy() const { return Lab && !Trial; }
    TArray<FState> History;
    TArray<FIntent> Pending;
    TArray<Tide::FFlash> Flashes;
    double Last=0, Total=0, Start=0, Heard=0, Sample=0;
    double Sent[128]={};
    uint32 Used[14]={};
    double ExitRisk(int Slot,int StartIndex) const;
    FVector Death[Tide::Capacity]={}, Smooth=FVector::ZeroVector;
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
    TSharedPtr<Tide::FBotTeam> Bots;
    void ConfigureBots(const Tide::FSession* Options);
    void SeatBots();
    void BotIntent(int Slot,Tide::FIntent& C);
    void TraceBots();
    bool BotProbe=false;
#if !UE_BUILD_SHIPPING
    bool DryMetrics=false;
    FRandomStream ExerciseDice;
    bool PairedExercise=false, ReferenceRank=false;
    struct FBirth { int Pad=0; uint32 Life=0; bool Repeat=false; };
    FBirth Birth[Tide::Capacity];
    void SampleStarts();
    bool ProbeResult=false, ReturnPhoto=false, ShieldPhoto=false;
    uint32 NextPhoto=0;
    int ProbeLength=0, ProbeSlot=0, ShotCount=0;
    uint32 ProbeBegin=0, ProbeRound=0, ProbePhase=999;
    void DriveProbe(Tide::FIntent& C);
    void WatchProbe();
    void CheckTeams();
#endif
    void ClientFrame();
    void Controls(float Dt);
    void Interpolate(double Dt);
    void Apply(const FPlayer& P);
    void Simulate(int I,FPlayer& P,const FIntent& C,uint32 Step=0);
    void Spawn(int I);
    bool Wall(FVector A,FVector B,double Radius=0,FHitResult* Hit=nullptr) const;
    void Shoot(int I,int Kind);
    void Projectiles();
    void Traps();
    Tide::FSite Site[Tide::Sites];
    void LoadSites();
    void Supplies(const FVector Before[Tide::Capacity]);
    bool Give(FPlayer& P,int Kind);
    void DrawSites(double Dt);
    UProceduralMeshComponent *Bases[Tide::Sites]={}, *Goods[Tide::Sites]={}, *Beacon[Tide::Sites]={}, *Signal[Tide::Sites]={};
    double Drift=0;
    bool Damage(int I,int Victim,int Amount,FVector From,bool Electric=false,int Mode=-1);
    UProceduralMeshComponent *Water=nullptr, *Foam=nullptr, *Signs=nullptr;
    FSoundEdges Alarm;
    uint32 ShockLife=0;
    double SoundGap=0;
    uint32 ShockSeen=0;
#if !UE_BUILD_SHIPPING
    bool TideTest=false, TideDriver=false;
    int TideSeat=0;
    void CheckTide();
    void CheckEscapes();
    void TideFixture();
    void DriveTide(FIntent& Intent);
    void SurveyTide();
    void TraceTide(const FState& S,int Slot);
    uint32 TestShots=0;
    uint32 TestBirth=0;
#endif
    void Cue(int Kind,int I,FVector A,FVector B,int Target=0,int Amount=0);
    void Present(const Tide::FCue& Event);
    void Visuals(double Dt);
    UProceduralMeshComponent *WeaponBody[4]={}, *FX=nullptr;
    void DrawPlayer(int Slot,double Dt);
#if !UE_BUILD_SHIPPING
    int Phase=0, Captured=0, ProbeAge=0, Rejected=0;
    double Highest=0, Furthest=0;
    bool WalkTest=false;
    int WalkStep=0;
    TArray<FVector> Checkpoints;
    void SingleClient(FIntent& C);
    void Scenario();
    void Script(FIntent& C);
    void Observe();
    void TestMatch();
    void WatchMatch();
    void Exercise();
    void FireTrial(FIntent& C);
    int TrialStep=0, Peak=0, SavedFrame=0;
    bool OutageTest=false, LongRun=false, CancelTest=false, Rejoining=false;
    int TrialId=0;
    int LastTest=-1, Runs=0;
    double TestStart=0;
#endif
};
