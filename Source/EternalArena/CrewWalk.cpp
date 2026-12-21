#include "Practice.h"
#include "Duel.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"
using namespace Tide;

// Standalone exhibition. Never opens a socket or supplies poses to a client.
void FDuel::CrewWalk(double Dt)
{
    auto* PC=Cast<APlayerController>(R.GetController());
#if !UE_BUILD_SHIPPING
    if(!CrewChecked && FParse::Param(FCommandLine::Get(),TEXT("CrewCheck")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")))
    {
        CrewChecked=true;
        CrewChecks();
        return;
    }
#endif
    Last=FPlatformTime::Seconds();
    if(!WalkBegin) WalkBegin=Last+.55;
    const double t=FMath::Max(0.,Last-WalkBegin);
    if(t>=36. || (PC && PC->WasInputKeyJustPressed(EKeys::Escape)))
    {
        FPlatformMisc::RequestExit(false);
        return;
    }
    const int Scene=int(t/3.);
    const double U=t-Scene*3.;
    const uint32 N=uint32(t*60.);
    const double Half=R.T.Half+.4;
    auto At=[&](double X,double Y,double Z=0.){return FVector(-100*Y,100*X,100*Z+Half);};
    static const TCHAR* Captions[]={
        TEXT("Vlna    /    průzor a znak"),TEXT("Žár    /    otočení a výstroj"),TEXT("Každý proti všem    /    běh"),
        TEXT("Úhyb    /    krok do strany"),TEXT("Skok    /    let a dopad"),TEXT("Píst    /    odraz"),
        TEXT("R1    /    došlap ve sklonu"),TEXT("R3    /    náběh na most"),TEXT("Příliv    /    cesta ven"),
        TEXT("Hřeben    /    sběr a palba"),TEXT("Vřeteno    /    výměna a zásah"),TEXT("Návrat    /    ochrana")};
    Listening=Captions[Scene];
    State.Teams=Scene!=2;
    State.ActiveSteps=Scene==8?4300+int(U*60):540+N;
    State.Frame=State.Tick=N+1;State.Goal=State.Teams?35:25;State.Remaining=36000-State.ActiveSteps;
    FPlayer& A=State.P[0];
    FPlayer& B=State.P[1];
    A=B=FPlayer{};
    A.Active=B.Active=1;A.Number=1;B.Number=2;
    A.Team=Scene==2?0:Scene==0?2:1; B.Team=Scene==2?0:Scene==0?1:2;
    A.Shield=B.Shield=0;
    A.Life=1; B.Life=10+Scene;
    A.Owned=B.Owned=15;A.Ammo=8;A.Comb=10;A.Spindle=5;
    A.Weapon=B.Weapon=Scene%4;
    A.Clock=B.Clock=t;
    B.Yaw=-90;B.Pitch=-3;
    A.Pos=At(25.5,19);
    B.Pos=At(27.92,19);
    double AimHeight=11;
    if(Scene==0) {A.Pos=At(25.73,19.1);AimHeight=18;}
    if(Scene==1) A.Pos=At(25.38,18.64);
    auto Once=[&](int Id,double Time)
    {
        if(U<Time || (WalkCues&(1u<<Id)))return false;
        WalkCues|=1u<<Id;
        return true;
    };
    auto Effect=[&](uint8 Mode,int I,int J,uint8 Amount=0)
    {
        auto& From=State.P[I];
        Present({FVector3f(From.Pos+FVector(0,0,44)),FVector3f(State.P[J].Pos+FVector(0,0,24)),
            ++State.LastCue,Mode,uint8(I),uint8(J),Amount,From.Life,N,State.P[J].Life,N});
    };
    if(Scene==0)
    {
        B.Yaw=-120+25.*sin(U*1.6); B.Pitch=7.*sin(2.2*U);
        if(Once(0,1.4)) Effect(Beam,1,0);
    }
    if(Scene==1)B.Yaw=-55.+U*112.;
    if(Scene==2)
    {
        const double D=FMath::Min(1.,U/.32);
        const double X=FMath::Max(0.,(U-.16)*8.);
        B.Pos=At(37.-X,19,0.);
        if(U>1.92)B.Pos.Z+=FMath::Min(400.,100.*(18.-(37.-X))/3.);
        A.Pos=B.Pos+FVector(65.,-328.,0.);
        if(U>1.52)A.Pos.Z+=FMath::Clamp((18.-(37.-X-3.28))*100./3.,0.,400.)-(B.Pos.Z-Half);
        B.Speed={0.,-800.*D,0}; B.Stride=X*100.;
    }
    if(Scene==3)
    {
        const double V=sin(UE_PI*U/1.5);
        B.Pos=At(29.3+.68*cos(UE_PI*U),19.+V*2.7);
        B.Speed={-270.*UE_PI*cos(UE_PI*U/1.5)/1.5,-68.*UE_PI*sin(UE_PI*U),0.};
        B.Yaw=(A.Pos-B.Pos).Rotation().Yaw;
        B.Stride=U*440.;
    }
    if(Scene==4 || Scene==5)
    {
        const bool Push=Scene==5;
        B.Weapon=Push?1:0;
        const double V=Push?R.T.Lift:R.T.Jump;
        const double Age=FMath::Max(0.,U-.64);
        const double Flight=FMath::Min(Age,-2.*V/R.T.Gravity);
        const double Brake=FMath::Min(Age-Flight,R.T.Launch/R.T.Braking);
        const double Meters=Push?.01*(R.T.Launch*(Flight+Brake)-.5*R.T.Braking*Brake*Brake):0.;
        const double Z=Age*(V+.5*R.T.Gravity*Age);
        B.Pos=At(24.+Meters,19.);
        B.Yaw=90;
        B.Pitch=Push && U<.81?-65:-6;
        A.Pos=At(25.3+Meters,Push?13.5:15.);
        if(Z>0.)
        {
            B.Ground=0; B.Speed.Z=V+R.T.Gravity*Age; B.Pos.Z+=Z;
            AimHeight=-Z*.07;
        }
        if(Push && Age>0.) B.Speed.Y=R.T.Launch-R.T.Braking*Brake;
        if(Once(Scene,.64))Effect(Push?Boost:Leap,1,1);
    }
    if(Scene==6 || Scene==7 || Scene==8)
    {
        const double S=.5-.5*cos(U*UE_PI/3.);
        const double Speed=sin(U*UE_PI/3.)*UE_PI/6.;
        if(Scene==7)
        {
            B.Pos=At(46.,12.8+6.6*S,4.4+3.3*S);
            B.Speed={-660.*Speed,0.,330.*Speed};B.Yaw=180;
            A.Pos=At(44.8,16.3+6.6*S,FMath::Min(8.,6.15+3.3*S));
        }
        else
        {
            double X=17.2-9.7*S;
            B.Pos=At(X,19.5,(18.-X)/3.);
            B.Speed={0.,-970.*Speed,970.*Speed/3.};B.Yaw=-90.;
            A.Pos=At(X+3.1,18.3,FMath::Max(0.,(18.-X-3.1)/3.));
        }
        B.Stride=S*(Scene==7?660.:970.);
    }
    if(Scene==9)
    {
        A.Weapon=U<.6?0:2;B.Weapon=2;
        if(Once(10,.2))Effect(Collect,0,0,3);
        if(Once(11,1.2))Effect(Fan,0,1);
        if(Once(12,1.86))Effect(Shard,1,0);
    }
    if(Scene==10)
    {
        B.Weapon=A.Weapon=U<.36?2:3;
        if(Once(13,.91))Effect(Needle,0,1);
        if(Once(14,.93))Effect(Hit,0,1,70);
        if(Once(15,1.51))Effect(Needle,1,0);
        if(Once(16,2.18))Effect(Needle,0,1);
        if(Once(17,2.19))Effect(Down,0,1);
        if(U>2.19)B.HP=0;
    }
    if(Scene==11)
    {
        B.Pos=At(29.,19.4);
        B.Weapon=0;A.Weapon=3;
        B.Clock=U; B.Shield=.9;
        if(Once(18,1.2))Effect(Beam,1,0);
        if(Once(19,1.38))Effect(Beam,1,0);
    }
    R.Look=(B.Pos-A.Pos+FVector(0,0,AimHeight-R.T.Eye)).Rotation();
    A.Pitch=R.Look.Pitch;A.Yaw=R.Look.Yaw;
    Local=A;Remote[1]=B;
    Apply(Local);R.SetActorLocation(A.Pos);
    if(PC) PC->SetControlRotation(R.Look);
    WaterView(Dt);Footfalls(Dt);R.AudioFrame(Dt);Visuals(Dt);
#if !UE_BUILD_SHIPPING
    static const double Times[]={.67,1.44,2.82,3.54,4.29,5.06,6.91,7.56,8.68,9.42,10.03,11.3,
        12.52,12.95,13.43,15.61,15.9,16.24,17.00,18.46,19.42,20.36,21.88,22.69,23.55,
        24.36,25.46,26.67,27.75,28.24,28.92,30.96,31.54,32.53,33.23,34.4,35.6};
    FString Folder;
    if(CrewMarker<int(UE_ARRAY_COUNT(Times)) && t>=Times[CrewMarker] &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        FParse::Value(FCommandLine::Get(),TEXT("WalkShots="),Folder))
    {
        IFileManager::Get().MakeDirectory(*Folder,true);
        ++CrewMarker;
        UE_LOG(LogTemp,Display,TEXT("CREW frame=%d t=%.3f tool=%d side=%d safe=%d alive=%d wet=%d"),
            CrewMarker,t,B.Weapon,B.Team,B.Safe(),B.Alive(),Under);
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("Posadka-%02d.png"),CrewMarker),false,false);
    }
#endif
}
