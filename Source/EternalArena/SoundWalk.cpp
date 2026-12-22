#include "Practice.h"
#include "Duel.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Engine/World.h"

using namespace Tide;

#include "Camera/CameraComponent.h"

void ARunner::AdoptPrefs(const FPlayerPrefs& Value,bool Graphics)
{
    Prefs=Value;
    Sensitivity=.004*Prefs.Mouse;
    WarningLevel=Prefs.Warnings;
    Steady=Prefs.QuietView!=0;
    Eyes->SetFieldOfView(Prefs.Angle);
    if(Graphics && GetWorld()->WorldType==EWorldType::Game)Prefs.ApplyGraphics();
}

void ARunner::LoadOptions()
{
    auto* Args=FCommandLine::Get();
    ShowCrew=FParse::Param(Args,TEXT("CrewWalk"));
    ShowArsenal=FParse::Param(Args,TEXT("ArsenalWalk"));
    Listen=(ShowCrew || ShowArsenal || FParse::Param(Args,TEXT("SoundWalk"))) && !FParse::Param(Args,TEXT("DuelHost"))
        && !FParse::Param(Args,TEXT("DuelJoin")) && GetWorld()->WorldType==EWorldType::Game;
    FString Data;
    if(FPlayerPrefs::Enabled() && (FFileHelper::LoadFileToString(Data,*FPlayerPrefs::File()) ||
       FFileHelper::LoadFileToString(Data,*(FPaths::ProjectSavedDir()/TEXT("Priliv-audio.ini")))))
    {
        FPlayerPrefs ProfileData;
        ProfileData.Decode(Data);
        const bool Display=!FPlayerPrefs::DisplayOverride() && !Listen && !FParse::Param(Args,TEXT("DuelHost"));
        AdoptPrefs(ProfileData,Display);
        if(Display && ProfileData.Window)FPlayerPrefs::Resize(FPlayerPrefs::Resolution(ProfileData.Size),ProfileData.Window);
    }
    // Never reapply a bad saved screen mode while recovering a profile.
    TemporaryVideo=FParse::Param(Args,TEXT("SafeVideo"));
    if(TemporaryVideo || ProbePC.Active)
    {
        FPlayerPrefs Local=Prefs;
        Local.SetQuality(ProbePC.Active?2:0);
        Local.Window=1; Local.Size=2; Local.Sync=0;
        AdoptPrefs(Local,true);
    }
#if !UE_BUILD_SHIPPING
    if(FParse::Param(Args,TEXT("unattended")))
    {
        AudioTest=FParse::Param(Args,TEXT("SoundCheck"));
        if(FParse::Param(Args,TEXT("Gentle"))) Steady=true;
        int Level;
        if(FParse::Value(Args,TEXT("WarningLevel="),Level))WarningLevel=FMath::Clamp(Level,0,10);
        if(AudioTest)AudioCheck();
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("SOUND options warning=%d steady=%d walk=%d"),WarningLevel,Steady,Listen);
}
bool ARunner::SaveOptions(bool Explicit)
{
    Prefs.Mouse=FMath::Clamp(FMath::RoundToInt(Sensitivity/.004),2,40);
    Prefs.Warnings=WarningLevel; Prefs.QuietView=Steady;
    if(ProbePC.Active || (TemporaryVideo && !Explicit))return true;
    if(!Prefs.Save()){UE_LOG(LogTemp,Warning,TEXT("SOUND settings unavailable"));return false;}
    TemporaryVideo=false;
    UE_LOG(LogTemp,Display,TEXT("SOUND saved warning=%d steady=%d"),WarningLevel,Steady);
    return true;
}

// A short local presentation on the real map. No transport, scores, AI or input
// replay. Camera cuts sample normal client poses and the same mixer and cues.
void FDuel::SoundWalk(double Dt)
{
    auto* PC=Cast<APlayerController>(R.GetController());
    Last=FPlatformTime::Seconds();
    if(!WalkBegin) WalkBegin=Last+.75;
    const double t=FMath::Max(0.,Last-WalkBegin);
    if(t>=35. || (PC && PC->WasInputKeyJustPressed(EKeys::Escape)))
    {
        FPlatformMisc::RequestExit(false);return;
    }
    const uint32 N=uint32((t<30?44.+t:111.+t-30.)*60.);
    State.ActiveSteps=State.Frame=N;State.Remaining=36000-N;State.Goal=35;
    const FVector Offset(0,0,R.T.Half+.4);
    auto At=[&](double X,double Y,double Z){return FVector(-100*Y,100*X,100*Z)+Offset;};
    auto View=[&](FVector Center,double Yaw,double Pitch,const TCHAR* Caption)
    {
        Local.Active=1;Local.Team=1;Local.Number=1;Local.Shield=0;Local.Life=1;Local.Clock=t;
        Local.Pos=Center; Local.Yaw=Yaw;Local.Pitch=Pitch;Local.Speed=FVector::ZeroVector;
        R.Look=Local.Aim();Listening=Caption;
    };
    auto& Guest=Remote[1];
    Guest=FPlayer{};
    auto Runner=[&](FVector Center,FVector Velocity,double Yaw)
    {
        Guest.Active=1;Guest.Team=2;Guest.Number=2;Guest.Shield=0;Guest.Life=2;Guest.Clock=t;
        Guest.Pos=Center;Guest.Speed=Velocity;Guest.Yaw=Yaw;Guest.Stride=600*t;
    };
    if(t<3)
    {
        View(At(46,28,0),-25,30,TEXT("Kovové kroky nad hlavou"));
        Runner(At(46,20+5.33*t,8),{-533,0,0},180);
    }
    else if(t<5)
    {
        View(At(46,34-6*(t-3),8),0,-5,TEXT("Most   /   kov pod nohama"));
        Local.Speed={600,0,0};Local.Stride=600*t;
    }
    else if(t<9) View(At(26,28,0),t<7?0:180,3,t<7?TEXT("Za turbínou   /   zprava"):TEXT("Po otočení   /   zleva"));
    else if(t<16)
    {
        View(At(26,19,0),-90,6,t<11?TEXT("Přímá palba   /   bez překážky"):TEXT("R1   /   dvojtón a poslední impuls"));
        if(t<11) Runner(At(18.9,22.9-3.85*(t-9),0),{385,0,0},62);
    }
    else if(t<23)
    {
        View(At(26,19,0),-90,t<20?-8:9,t<20?TEXT("Dopad do vody a brodění"):t<21.52?TEXT("Proud   /   výboje u nohou"):TEXT("Ponor   /   potvrzení zásahu"));
        const double d=FMath::Clamp(t-17.,0.,.61);
        if(t>17 && t<20.1)
        {
            Runner(At(20.3,21.6-FMath::Max(0.,t-17.61)*3.65,FMath::Max(0.,4.-10.75*d*d)),{365,0,-2150*d},0);
            Guest.Ground=t>=17.61;
            if(Guest.Ground)Guest.Speed.Z=0;
        }
    }
    else if(t<30)
    {
        const bool West=t<26.;
        const double a=FMath::Clamp(West?t-23.:t-26.9,0.,2.85);
        const double Distance=a*4.55;
        View(At(West?18-Distance:54+Distance,West?19:37,FMath::Min(4.,Distance/3.)),
            West?-90:90,14,West?TEXT("Výstup po rampě R1"):TEXT("R2   /   výstup na východě"));
        if(a>0 && a<2.85) Local.Speed={0.,West?-455.:455.,0.};
        Local.Stride=a*455;
    }
    else View(At(14.5,14,4),130,-12,TEXT("Odtok   /   levá vpusť"));
    if(WaterDepth(Local.Pos,N)>Basin.Deep && N>=Local.LastShock+6)
    {
        Local.LastShock=N; Local.HP=FMath::Max(1,Local.HP-1);
    }
    State.P[0]=Local;State.P[1]=Guest;
    Apply(Local);
    R.SetActorLocation(Local.Pos);
    R.GetController()->SetControlRotation(R.Look);
    WaterView(Dt);
    Footfalls(Dt);
    R.AudioFrame(Dt);
    auto Once=[&](int Id,double Time)
    {
        if(t<Time || (WalkCues&(1u<<Id)))return false;
        WalkCues|=1u<<Id;
        return true;
    };
    for(int I=0;I<3;++I)
        for(int J=0;J<3;++J)
            if(Once(I*3+J,5.55+I*2.+J*.167))
            {
                const auto A=I==2?Guest.Pos:At(45,28,0);
                const auto B=I==2?At(29,20,0):At(42,28,0);
                Present({FVector3f(A+FVector(0,0,55)),FVector3f(B),N,Beam,1,0,0});
            }
    if(Once(9,22.38))Present({{}, {},N,Hit,0,1,14});
    Visuals(Dt);
#if !UE_BUILD_SHIPPING
    constexpr double Times[]={1.63,3.98,9.78,12.41,15.54,17.72,18.99,21.24,22.41,23.99,26.67,28.96,32.2};
    if(R.AudioTest && WalkMarker+1<int(UE_ARRAY_COUNT(Times)) && t>=Times[WalkMarker+1])
    {
        ++WalkMarker;
        FString Folder;
        if(FParse::Value(FCommandLine::Get(),TEXT("WalkShots="),Folder))
        {
            IFileManager::Get().MakeDirectory(*Folder,true);
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("Poslech-%02d.png"),WalkMarker+1),false,false);
        }
    }
#endif
}
