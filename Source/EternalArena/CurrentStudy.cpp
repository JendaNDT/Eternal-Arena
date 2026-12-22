#include "Practice.h"
#include "PrilivArena.h"
#include "FlowData.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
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
        {TEXT("27-Lopaty"),P(17.42,38.2,5.63),P(25.2,26.4,6.65),4800,98},
        {TEXT("28-Velin"),P(17.5,31.75,5.63),P(11.9,24.5,8.),4800,92},
        {TEXT("29-Sklo"),P(19.2,7.25,8.5),P(26.9,8.4,9.3),0,74},
        {TEXT("30-Severni-trasa"),P(7.6,8.7,5.63),P(27.,9.,6.4),0,100},
        {TEXT("31-Zapad"),P(11.6,35.8,5.63),P(7.,23.,7.14),0,100},
        {TEXT("32-Vychod"),P(65,40.5,5.63),P(63,20.,6.),0,102},
        {TEXT("33-Podpera"),P(48.15,34.9,1.63),P(42.4,24,5.1),0,102},
        {TEXT("34-Ochoz"),P(51,50,5.63),P(36.,46,6.1),0,97},
        {TEXT("35-Paluba"),P(45.75,21.,9.63),P(46.,42.,7.8),4800,100},
        {TEXT("36-Spoj"),P(15.88,27.3,5.63),P(14.,25.95,4.27),0,77},
        {TEXT("37-Brevy"),P(39.,54.5,5.63),P(42,143,12.),0,72},
        {TEXT("38-Pobrezi"),P(50.,52.55,5.63),P(32.,134.,10.4),0,85},
        {TEXT("39-Odliv-W3"),P(42.4,35.,9.63),P(49.,26.,2.8),6910,100},
        {TEXT("40-Dno"),P(27.,14.,1.63),P(26.,30.,2.4),7180,101},
        {TEXT("41-Vetrani"),P(54.,15.,5.63),P(68.,8.,8.1),0,102},
        {TEXT("42-Most-od-more"),P(46.,50.,5.63),P(46.,28.,9.6),0,89},
        {TEXT("43-Jih"),P(22.,50.,5.63),P(7.,48.,6.41),0,101},
        {TEXT("44-Vjezd"),P(60.,37.,3.63),P(69.,37.,5.68),3940,90},
        {TEXT("45-Velin-noc"),P(16.2,41.5,5.63),P(10.,42.,7.85),3440,79},
        {TEXT("46-Podlaha"),P(6.,46.5,5.63),P(7.,43.9,4.2),0,88},
        {TEXT("47-Velin-R1"),P(16.9,15.2,5.63),P(11.9,22.64,8.3),0,89},
        {TEXT("48-R1"),P(23,19,1.63),P(18,19,2.1),3420,100},
        {TEXT("49-R2"),P(49,37,1.63),P(54,37,2.1),3420,100},
        {TEXT("50-R2-voda"),P(49,37,4.7),P(54,37,3.8),4600,100},
        {TEXT("51-R3"),P(46,8,5.63),P(46,15,6.45),0,98},
        {TEXT("52-R4"),P(46,48,5.63),P(46,41,6.45),0,98}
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
    constexpr int Cuts[]={0,1,2,3,47,4,5,48,49,50,51,6,8,27,28,30,32,34,35,38,36};
    const double Age=(Now-StartTime)*(ProbePC.Active?2.:1.);
    if(ProbePC.Active)
    {
        auto* Client=GetWorld()->GetGameViewport();
        const FIntPoint Res=Client && Client->Viewport?Client->Viewport->GetSizeXY():FIntPoint::ZeroValue;
        ProbePC.Sample(Now,Now-StartTime,1.5*UE_ARRAY_COUNT(Cuts),Res);
        if(ProbePC.Done)return;
    }
    const int32 Cut=Tour?int32(Age/3.):FMath::Max(0,Frames-440)/64;
    if(Cut>=(Tour?int(UE_ARRAY_COUNT(Cuts)):int(UE_ARRAY_COUNT(Views))))
    {
        FPlatformMisc::RequestExit(false);
        return;
    }
    const int32 I=Tour?Cuts[Cut]:Cut;
    const auto& V=Views[I];
    if(Frames==1 || Tour || (Frames>=440 && (Frames-440)%64==0))
    {
        const auto& Basin=StudyBasin;
        const int Tick=Tour && I<=2?int(FMath::Clamp(Age-1.5,0.,6.)*100)+3600:V.Step;
        Plant->FloodView(Basin.Level(Tick)*.1,Basin.Phase(Tick)==Tide::EWater::Alarm,Basin.Phase(Tick)==Tide::EWater::Fall);
        FVector Eye=V.From;
        if(Tour && I>=3)
        {
            double Alpha=FMath::SmoothStep(0.,1.,FMath::Fmod(Age,3.)/3.);
            if(I==4 || I==5) Eye+=FVector(0,-1010,296)*Alpha;
            else Eye+=(V.To-V.From).GetSafeNormal()*(I==3?90:I==35?50:I==36?56:145)*Alpha;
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
