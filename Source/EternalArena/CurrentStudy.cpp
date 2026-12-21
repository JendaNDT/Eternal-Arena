#include "Practice.h"
#include "PrilivArena.h"
#include "FlowData.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

// Solo visual review only. Never called by the multiplayer path. No gameplay clock is advanced here.
void ARunner::CurrentStudy(double Now)
{
    using Flow::P;
    struct FView
    {
        const TCHAR* Label;
        FVector From,To;
        int Step;
        float Fov;
    };
    const FView Views[]={
        {TEXT("01-Odliv"),P(17.42,38.2,5.63),P(25.2,26.4,6.65),0,98},
        {TEXT("02-Stoupani"),P(17.42,38.2,5.63),P(25.2,26.4,6.65),3840,98},
        {TEXT("03-Priliv"),P(17.42,38.2,5.63),P(25.2,26.4,6.65),4800,98},
        {TEXT("04-Rotor"),P(25.9,26.8,8.9),P(30,28.6,9.73),4800,70},
        {TEXT("05-Rampa"),P(19.2,19,1.63),P(6,19,4.27),3410,87},
        {TEXT("06-Ponor"),P(19.2,19,1.63),P(6,19,4.27),4800,87},
        {TEXT("07-Most"),P(46.3,25.9,9.63),P(42.4,35,9.55),4800,105},
        {TEXT("08-B1"),P(26,35.,1.63),P(28,24,5.45),0,105},
        {TEXT("09-Pod-mostem"),P(44.9,34.,1.63),P(46.,18,2.4),0,100},
        {TEXT("10-More"),P(45,42.9,6.2),P(44,55,7.15),0,91},
        {TEXT("11-Sever"),P(19,11,5.63),P(28,24,6.7),4800,95},
        {TEXT("12-Usti"),P(13,19,3.30),P(23,19,1.),4320,105},
        {TEXT("13-Zatoka"),P(18.9,12.35,6.03),P(26,22,6.08),4800,104},
        {TEXT("14-Celo"),P(16.8,33.,5.63),P(24,22,6.45),4800,103},
        {TEXT("15-Stroj"),P(17.4,15.25,5.63),P(27,25.9,6.76),4800,102},
        {TEXT("16-Vyjezd"),P(18.9,19,1.63),P(6,19,4.27),3750,87},
        {TEXT("17-Jih"),P(19.28,44.55,5.63),P(24.4,28,5.76),4800,85},
        {TEXT("18-Osa"),P(21.7,11.44,9.12),P(20.3,25.,6.46),4800,108},
        {TEXT("19-Zapad"),P(17.45,39.7,5.63),P(23.8,26.8,6.05),4800,94},
        {TEXT("20-Vez"),P(21.3,11.17,5.63),P(24.9,25,6.5),4800,101},
        {TEXT("21-Odliv"),P(46.3,25.9,9.63),P(42.4,35,9.55),0,105},
        {TEXT("22-Siroky"),P(21.7,11.44,5.63),P(20.3,25.,6.46),4800,105},
        {TEXT("23-Utes"),P(23.1,43.32,11.2),P(22.,29.,6.67),4800,98},
        {TEXT("24-Cesta"),P(21.7,11.44,9.12),P(20.3,25.,6.46),0,108},
        {TEXT("25-Polovina"),P(21.7,11.44,9.12),P(20.3,25.,6.46),3840,108},
        {TEXT("26-Smer"),P(21.7,11.44,5.63),P(20.3,25.,6.46),0,105},
        {TEXT("27-Lopaty"),P(17.42,38.2,5.63),P(25.2,26.4,6.65),4800,98}
    };
    if(Frames==1)
    {
        StartTime=Now;
        Plant->ShowTrails(false);
        StudyBasin.Load();
    }
    if(Plant->Pool && (Plant->Pool->IsPSOPrecaching() || !Plant->Pool->GetMaterial(0)->IsComplete()))
    {
        if(Now-StartTime>60.)
        {
            UE_LOG(LogTemp,Error,TEXT("WHITE surface timeout"));
            FPlatformMisc::RequestExit(false);
        }
        Frames=1;
        return;
    }
    const bool Tour=ViewShot==8;
    if(Tour)
    {
        auto* PC=Cast<APlayerController>(Controller);
        if(PC && PC->WasInputKeyJustPressed(EKeys::Escape))
        {
            FPlatformMisc::RequestExit(false);
            return;
        }
    }
    const double Age=Now-StartTime;
    int32 I=Tour?int32(Age/3.):FMath::Max(0,Frames-440)/64;
    if(I>=(Tour?10:int(UE_ARRAY_COUNT(Views))))
    {
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& V=Views[I];
    if(Frames==1 || Tour || (Frames>=440 && (Frames-440)%64==0))
    {
        const auto& Basin=StudyBasin;
        const int Tick=Tour && I<=2?int(FMath::Clamp(Age-1.5,0.,6.)*100)+3600:V.Step;
        Plant->FloodView(Basin.Level(Tick)*.1,Basin.Phase(Tick)==Tide::EWater::Alarm);
        FVector Eye=V.From;
        if(Tour && I>=3)
        {
            double Alpha=FMath::SmoothStep(0.,1.,FMath::Fmod(Age,3.)/3.);
            if(I==4 || I==5) Eye+=FVector(0,-1010,296)*Alpha;
            else Eye+=(V.To-V.From).GetSafeNormal()*(I==3?90:168)*Alpha;
        }
        Eyes->SetFieldOfView(V.Fov);
        Look=(V.To-Eye).Rotation();
        Pos=Eye-FVector(0,0,T.Eye);
        SetActorLocation(Pos);
        Controller->SetControlRotation(Look);
    }
    if(!Tour && Frames>=440 && (Frames-440)%64==50)
    {
        auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Study"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        if(auto* Pool=Plant->Pool.Get())
        {
            const double Wanted=StudyBasin.Level(V.Step)*.1;
            const double Z=Pool->GetComponentLocation().Z;
            ensureAlways(Pool->IsVisible() && (Wanted==0 ? Z<0 : FMath::Abs(Z-Wanted)<.01)
                && Pool->Bounds.SphereRadius>2000 && !Pool->IsCollisionEnabled());
            UE_LOG(LogTemp,Display,TEXT("WHITE surface z=%.1f bounds=%.1f compile=%d pso=%d"),
                Z,Pool->Bounds.SphereRadius,Pool->GetMaterial(0)->IsCompiling(),Pool->IsPSOPrecaching());
        }
        FScreenshotRequest::RequestScreenshot(Folder/(FString(V.Label)+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("WHITE frame %s step=%d"),V.Label,V.Step);
    }
}
