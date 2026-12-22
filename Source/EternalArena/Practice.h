#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "TideCycle.h"
#include "PlayerPrefs.h"
#include "PCProbe.h"
#include "Practice.generated.h"

UCLASS()
class APracticeMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    APracticeMode();
};
UCLASS()
class AFlowHUD final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

struct FFlowTuning
{
    double Radius, Half, Eye, Step, SlopeZ, Speed, Acceleration, Braking, Air, Cap, Gravity, Jump, MaxDt;
    double Grace, Buffer, Launch, Lift, MinDown, Lock, Cooldown, Kill;
    int32 HP, Ammo, Cost, Charge;
    void Load(const TSharedPtr<FJsonObject>& D);
};

UCLASS()
class ARunner final : public APawn
{
    GENERATED_BODY()
public:
    ARunner();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    FVector Feet() const;
    void Select(int32 Index);
    void ResetRun();
    void Shortcut(FKey Key);
    void JumpDown();
    void FireDown();
    void Step(double Dt, FVector Wish, bool Hold, Tide::FWaterStep Water={});
    void Advance(double Dt, FVector Wish, bool Hold, Tide::FWaterStep Water={});
    void Tone(int32 Type,bool Presented=false);
    void AudioFrame(float Dt);
    void WorldTone(int Type,FVector Point,float Gain=1.f);
    void AudioEnd();
    void LoadOptions();
    FPrilivProbe ProbePC;
    FPlayerPrefs Prefs;
    float SmoothFrame=0;
    void AdoptPrefs(const FPlayerPrefs& Value,bool Graphics);
    bool TemporaryVideo=false;
    bool SaveOptions(bool Explicit=false);
    void AudioCheck();
    TSharedPtr<class FPlantAudio> SoundStage;
    int WarningLevel=8;
    bool ShowCrew=false,ShowArsenal=false,Steady=false,Listen=false,AudioTest=false;
    void RunChecks();
    void InputChecks();
    bool CheckInputs=false, TrailsOn=true;
    int32 InputErrors=0;
    void Photo(int32 View);
    bool Ready() const;
    UPROPERTY() TObjectPtr<class UCapsuleComponent> Capsule;
    UPROPERTY() TObjectPtr<class UCameraComponent> Eyes;
    UPROPERTY() TObjectPtr<class APrilivArena> Plant;
    UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Voices;
    TSharedPtr<class FDuel> Duel;
    TSharedPtr<class FHarbor> Menu;
    bool InMenu() const;
    FFlowTuning T;
    FVector Pos,Speed,FloorN;
    FRotator Look;
    double Sensitivity=.048;
    double Clock=0, Queue=-100, Edge=-100, Locked=0, NextFire=0, Stride=0;
    double AirStartZ=0, Apex=0, LastHeight=0, LastSpan=0, Feedback=0;
    FVector LaunchPoint;
    int32 IndexNow=0,HP=0,Ammo=0, Hops=0, Landings=0, ViewShot=0, Frames=0;
    bool Grounded=true, Fire=false, Waiting=false, Help=false, Detail=false, Checking=false;
    FString Message;
private:
    TSharedPtr<class IInputProcessor> ViewportKeys;
    bool Sweep(const FVector& A,const FVector& B,FHitResult& Hit) const;
    bool Support(FVector& Base, FVector& Normal, double Lift, double Drop) const;
    void LaunchNow(bool Boost);
    void Touch(double Impact);
    void Controls(float Dt);
    void CaptureFrame();
    void CurrentStudy(double Now);
    Tide::FBasin StudyBasin;
#if !UE_BUILD_SHIPPING
    void SampleCurrent();
    bool MeasureCurrent=false;
    uint32 NextPeriod=1;
    TArray<float> DrawCounts,PrimitiveCounts;
    float WorstMs=0;
    uint32 WorstAt=0;
    TArray<float> FrameTimes,DrawTimes,GameTimes,GpuTimes,WaterTimes;
#endif
    int32 Bench=0;
    double StartTime=0;
    TArray<double> Intervals;
    double LastTime=0;
};
