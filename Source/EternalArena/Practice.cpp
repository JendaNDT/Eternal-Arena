#include "Practice.h"
#include "Duel.h"
#include "Harbor.h"
#include "PrilivArena.h"
#include "FlowData.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

APracticeMode::APracticeMode()
{
    DefaultPawnClass=ARunner::StaticClass();
    HUDClass=AFlowHUD::StaticClass();
}

void FFlowTuning::Load(const TSharedPtr<FJsonObject>& D)
{
    using namespace Flow;
    auto M=At(D,TEXT("movement"));
    auto Read=[&](const TCHAR* Key){ return N(M,Key); };
    Radius=Read(TEXT("radius_cm")); Half=Read(TEXT("half_height_cm")); Eye=Read(TEXT("eye_above_center_cm"));
    Step=Read(TEXT("step_cm")); SlopeZ=FMath::Cos(FMath::DegreesToRadians(Read(TEXT("walkable_deg"))));
    Speed=Read(TEXT("ground_cm_s")); Acceleration=Read(TEXT("accel_cm_s2")); Braking=Read(TEXT("brake_cm_s2"));
    Air=Read(TEXT("air_accel_cm_s2")); Cap=Read(TEXT("cap_cm_s")); Gravity=Read(TEXT("gravity_z_cm_s2"));
    Jump=Read(TEXT("jump_cm_s")); Kill=N(D,TEXT("kill_z_cm"));
    auto Timing=At(M,TEXT("timing"));
    Grace=N(Timing,TEXT("coyote_s")); Buffer=N(Timing,TEXT("buffer_s")); MaxDt=N(Timing,TEXT("max_step_s"));
    auto P=At(M,TEXT("piston"));
    Launch=N(P,TEXT("forward_cm_s")); Lift=N(P,TEXT("up_cm_s")); MinDown=N(P,TEXT("min_down_deg"));
    Lock=N(P,TEXT("steering_lock_s")); Cooldown=N(P,TEXT("cooldown_s"));
    Cost=N(P,TEXT("health_cost")); Charge=N(P,TEXT("ammo_cost"));
    Ammo=N(At(M,TEXT("practice")),TEXT("piston_ammo")); HP=N(At(M,TEXT("practice")),TEXT("health"));
}

ARunner::ARunner()
{
    PrimaryActorTick.bCanEverTick=true;
    SpawnCollisionHandlingMethod=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Capsule=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Body"));
    Capsule->InitCapsuleSize(42,96);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Capsule);
    Eyes=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eyes->SetupAttachment(Capsule);
    Eyes->bUsePawnControlRotation=true;
    Eyes->bOverrideAspectRatioAxisConstraint=true;
    Eyes->AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    bUseControllerRotationYaw=false;
}

void ARunner::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<APrilivArena> It(GetWorld()); It; ++It) { Plant=*It; break; }
    if (!Plant) UE_LOG(LogTemp,Fatal,TEXT("PRILIV: open /Game/Maps/L_Priliv"));
    Plant->Assemble();
    T.Load(Plant->Data);
    Capsule->SetCapsuleSize(T.Radius,T.Half);
    Eyes->SetRelativeLocation(FVector(0,0,T.Eye));
    Eyes->SetFieldOfView(Flow::N(Flow::At(Flow::At(Plant->Data,TEXT("movement")),TEXT("practice")),TEXT("fov_horizontal_16_9_deg")));
    if (auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor=false;
    }
#if !UE_BUILD_SHIPPING
    CheckInputs=FParse::Param(FCommandLine::Get(),TEXT("ArenaInput"));
    MeasureCurrent=FApp::CanEverRender() && FParse::Param(FCommandLine::Get(),TEXT("MeasureCurrent"))
        && FParse::Param(FCommandLine::Get(),TEXT("unattended"));
    Checking=FParse::Param(FCommandLine::Get(),TEXT("ArenaTest"));
    FParse::Value(FCommandLine::Get(),TEXT("ArenaPhoto="),ViewShot);
    FParse::Value(FCommandLine::Get(),TEXT("ArenaBench="),Bench);
#else
    int Tour=0;
    if(FParse::Value(FCommandLine::Get(),TEXT("ArenaPhoto="),Tour) && Tour==8)ViewShot=8;
#endif
    ProbePC.Active=ViewShot==8 && FApp::CanEverRender() && FParse::Param(FCommandLine::Get(),TEXT("PrilivCheck"));
    LoadOptions();
    Select(0);
    if (GetWorld()->WorldType==EWorldType::Game && (Listen || FParse::Param(FCommandLine::Get(),TEXT("DuelHost"))
        || FParse::Param(FCommandLine::Get(),TEXT("DuelJoin"))))
        Duel=MakeShared<FDuel>(*this);
    else if (GetWorld()->WorldType==EWorldType::Game && !Checking && !CheckInputs && !Bench && !ViewShot &&
        !FParse::Param(FCommandLine::Get(),TEXT("Training")))
        Menu=MakeShared<FHarbor>(*this);
    UE_LOG(LogTemp,Display,TEXT("PRILIV PLAY map=%s pawn=%s feet=%s camera=%.1f FOV=%.1f"),*GetWorld()->GetMapName(),*GetName(),*Feet().ToString(),T.Half+T.Eye,Eyes->FieldOfView);
}

void ARunner::Select(int32 Index)
{
    if (Duel) return;
    static const TCHAR* Keys[]={TEXT("run"),TEXT("flat"),TEXT("gap"),TEXT("gap_fast"),TEXT("chain"),
        TEXT("piston_run"),TEXT("piston"),TEXT("loop_low"),TEXT("bridge")};
    const auto D=Flow::At(Flow::At(Plant->Data,TEXT("drills")),Keys[Index]);
    IndexNow=Index;
    Look=FRotator(Flow::N(D,TEXT("pitch_deg")),Flow::N(D,TEXT("yaw_deg")),0);
    Pos=Flow::V(D,TEXT("center_cm"))+FVector(0,0,.4);
    Speed=Flow::V(D,TEXT("velocity_cm_s"));
    Grounded=true; Waiting=!Speed.IsNearlyZero();
    FloorN=FVector::UpVector;
    Locked=NextFire=Stride=Clock=Feedback=LastHeight=LastSpan=0;
    Edge=Queue=-100;
    HP=T.HP; Ammo=T.Ammo; Fire=false; Hops=Landings=0;
    LaunchPoint=Pos;
    Apex=AirStartZ=Pos.Z;
    SetActorLocation(Pos,false,nullptr,ETeleportType::TeleportPhysics);
    if (Controller) Controller->SetControlRotation(Look);
}

bool ARunner::InMenu() const { return Menu && Menu->Showing(); }
void ARunner::ResetRun(){ if (Plant && !InMenu()) Select(IndexNow); }
void ARunner::JumpDown(){ if (InMenu()) return; if (Duel) { Duel->Jump=true; return; } Queue=Clock; Waiting=false; }
void ARunner::FireDown(){ if (InMenu()) return; if (Duel) { Duel->Alt=true; return; } Fire=true; Waiting=false; }
bool ARunner::Ready() const { return Grounded && -Look.Pitch>=T.MinDown && Clock>=NextFire && HP>T.Cost && Ammo>=T.Charge; }
FVector ARunner::Feet() const { return Pos-FVector(0,0,T.Half+.4); }

bool ARunner::Sweep(const FVector& A,const FVector& B,FHitResult& Hit) const
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PrilivBody),false,this);
    return GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(T.Radius,T.Half),Query);
}

bool ARunner::Support(FVector& Base,FVector& Normal,double Lift,double Drop) const
{
    FHitResult Hit;
    if (!Sweep(Base+FVector(0,0,Lift),Base-FVector(0,0,Drop),Hit) || Hit.bStartPenetrating ||
        Hit.ImpactNormal.Z<T.SlopeZ || Hit.Normal.Z<T.SlopeZ) return false;
    Base.Z=Hit.Location.Z+.4;
    Normal=Hit.ImpactNormal;
    return true;
}

void ARunner::LaunchNow(bool Boost)
{
    if (Boost)
    {
        Speed=FRotator(0,Look.Yaw,0).Vector()*T.Launch;
        HP-=T.Cost; Ammo-=T.Charge; NextFire=Clock+T.Cooldown; Locked=Clock+T.Lock;
        Message=TEXT("IMPULZ"); Feedback=.46;
    }
    Speed.Z=Boost?T.Lift:T.Jump;
    Grounded=false;
    LaunchPoint=Pos; Apex=AirStartZ=Pos.Z;
    Queue=Edge=-100; ++Hops;
    if (!Boost || !Duel) Tone(Boost?2:1);
}

void ARunner::Touch(double Impact)
{
    ++Landings;
    LastHeight=(Apex-AirStartZ)*.01;
    LastSpan=FVector::Dist2D(Pos,LaunchPoint)*.01;
    Speed.Z=0; Grounded=true; Stride=0;
    if (Impact>200) Tone(Impact>950?4:3);
}

void ARunner::Step(double Dt,FVector Wish,bool Hold,Tide::FWaterStep Water)
{
    constexpr double Eps=1.e-7;
    bool Boost=Fire && Ready();
    if (Fire && !Boost)
    {
        Message=(!Grounded || Clock<NextFire)?TEXT("VYČKEJ NA DOPAD"):Ammo<T.Charge?TEXT("R   •   DOPLNIT"):TEXT("ZAMIŘ NÍŽ");
        Feedback=.9; Tone(5);
    }
    Fire=false;
    const auto WantsHop=[&](){return Hold || Clock-Queue<=T.Buffer+Eps;};
    if (Boost || ((Grounded || Clock-Edge<=T.Grace+Eps) && WantsHop())) LaunchNow(Boost);
    Wish=Wish.GetSafeNormal2D();
    FVector Move;
    if (Grounded)
    {
        // Velocity is stored in the horizontal plane. Speed along an incline is the run speed.
        FVector Tangent=Wish;
        Tangent.Z=-FVector::DotProduct(Wish,FloorN)/FloorN.Z;
        const FVector Change=Tangent.GetSafeNormal()*Water.Target(Feet(),T.Speed)-Speed;
        const double Rate=Wish.IsZero()?T.Braking:T.Acceleration;
        const double Moving=FMath::Min(Dt,Change.Size()/Rate);
        FVector NewV=Speed+Change.GetClampedToMaxSize(Rate*Dt);
        Move=(Speed+NewV)*(.5*Moving)+NewV*(Dt-Moving);
        Speed=NewV;
    }
    else
    {
        const double Available=FMath::Clamp(Clock+Dt-Locked,0.,Dt);
        const double Add=FMath::Clamp(T.Speed-FVector::DotProduct(Speed,Wish),0.,T.Air*Available);
        const FVector Prev=Speed;
        Speed=(Speed+Wish*Add).GetClampedToMaxSize2D(T.Cap);
        Speed.Z=Prev.Z+T.Gravity*Dt;
        Move=(Prev+Speed)*(.5*Dt);
    }
    const FVector Origin=Pos;
    bool Land=false;
    double Impact=-Speed.Z;
    for (int32 Pass=0; Pass<3 && !Move.IsNearlyZero(.00001); ++Pass)
    {
        FHitResult Hit;
        if (!Sweep(Pos,Pos+Move,Hit)) { Pos+=Move; break; }
#if !UE_BUILD_SHIPPING
        if (Duel && Duel->Survey && (Hit.bStartPenetrating || Hit.ImpactNormal.Z<T.SlopeZ))
        {
            const auto* Body=Hit.GetComponent();
            if (!Duel->Contact.IsEmpty()) Duel->Contact+=TEXT("+");
            Duel->Contact+=Body && Body->ComponentTags.Num()?Body->ComponentTags[0].ToString():TEXT("?");
        }
#endif
        if (Hit.bStartPenetrating)
        {
            Pos+=Hit.Normal*(Hit.PenetrationDepth+.15);
            continue;
        }
        Pos=Hit.Location+Hit.Normal*.07;
        Move*=1.-Hit.Time;
        if (Hit.Normal.Z>=T.SlopeZ && Hit.ImpactNormal.Z>=T.SlopeZ && Speed.Z<=0)
        {
            Land=!Grounded;
            FloorN=Hit.ImpactNormal;
            Pos.Z+=.33;
            Move=FVector::VectorPlaneProject(Move,FloorN);
            if (Land) Speed.Z=0;
        }
        else if (Grounded && Hit.ImpactNormal.Z>=T.SlopeZ)
        {
            FloorN=Hit.ImpactNormal;
            Move=FVector::VectorPlaneProject(Move,FloorN);
        }
        else
        {
            // A legal small curb must also have room for the whole capsule above it.
            FVector Up(0,0,T.Step+.5);
            FHitResult Block;
            FVector Over=Pos+Up+FVector(Move.X,Move.Y,0);
            FVector N;
            if (Grounded && !Sweep(Pos,Pos+Up,Block) && !Sweep(Pos+Up,Over,Block)
                && Support(Over,N,0,T.Step+1.) && Over.Z-Pos.Z<=T.Step+.1)
            {
                Pos=Over; FloorN=N; break;
            }
            Move=FVector::VectorPlaneProject(Move,Hit.Normal);
            Speed-=Hit.Normal*FMath::Min(0.,FVector::DotProduct(Speed,Hit.Normal));
        }
    }
    Clock+=Dt;
    Apex=FMath::Max(Apex,Pos.Z);
    // Snap through the skin only on a real descent. Never reacquire the lip just left.
    if (!Grounded && !Land && Speed.Z< -120 && Support(Pos,FloorN,.6,.44)) Land=true;
    if (Grounded || Land)
    {
        const bool Found=Support(Pos,FloorN,2.,6.);
        if (Land && Found)
        {
            Touch(Impact);
            if (WantsHop()) LaunchNow(false);
        }
        else if (!Found)
        {
            if (Grounded) { Edge=Clock; Speed.Z=0; LaunchPoint=Pos; AirStartZ=Apex=Pos.Z; }
            Grounded=false;
        }
        if (Grounded)
        {
            Stride+=FVector::Dist2D(Origin,Pos);
            if (Stride>238) { Tone(0); Stride-=238; }
        }
    }
    if (!Duel && Pos.Z<T.Kill) ResetRun();
}

void ARunner::Advance(double Dt,FVector Wish,bool Hold,Tide::FWaterStep Water)
{
    if (Waiting && Wish.IsNearlyZero() && !Hold) return;
    Waiting=false;
    while (Dt>1.e-8)
    {
        double Slice=FMath::Min(Dt,T.MaxDt);
        Step(Slice,Wish,Hold,Water);
        Dt-=Slice;
    }
    SetActorLocation(Pos,false);
}

void ARunner::Controls(float Dt)
{
    auto* PC=Cast<APlayerController>(Controller);
    if (!PC) return;
    if (!Menu && PC->WasInputKeyJustPressed(EKeys::Escape))
    {
        if (Help) Help=false;
        else if (GetWorld()->WorldType==EWorldType::Game) FPlatformMisc::RequestExit(false);
    }
    double MX,MY;
    PC->GetInputMouseDelta(MX,MY);
    Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+MX*Sensitivity);
    Look.Pitch=FMath::Clamp(Look.Pitch+MY*Sensitivity*(Prefs.Reverse?-1:1),-90.,89.);
    PC->SetControlRotation(Look);
    FVector Wish(PC->IsInputKeyDown(Prefs.Keys[0])-PC->IsInputKeyDown(Prefs.Keys[2]),
                 PC->IsInputKeyDown(Prefs.Keys[3])-PC->IsInputKeyDown(Prefs.Keys[1]),0);
    Advance(Dt,FRotator(0,Look.Yaw,0).RotateVector(Wish),PC->IsInputKeyDown(Prefs.Keys[4]));
}

void ARunner::Tick(float Dt)
{
    Super::Tick(Dt);
    SmoothFrame=SmoothFrame>0?FMath::Lerp(SmoothFrame,Dt,FMath::Clamp(Dt*5.f,0.f,1.f)):Dt;
    if (!Plant || !Controller) return;
    ++Frames;
    Feedback-=Dt;
    if (Menu && Menu->Tick(Dt)) return;
    if (Duel)
    {
        Duel->Tick(Dt);
#if !UE_BUILD_SHIPPING
        if(MeasureCurrent && Duel) SampleCurrent();
#endif
        return;
    }
    if (ViewShot==8) { CurrentStudy(FPlatformTime::Seconds()); return; }
#if !UE_BUILD_SHIPPING
    if (Checking) { RunChecks(); return; }
    if (ViewShot || Bench) { CaptureFrame(); return; }
#endif
    Controls(FMath::Min(.08f,Dt));
    AudioFrame(Dt);
#if !UE_BUILD_SHIPPING
    if (CheckInputs) InputChecks();
#endif
}
