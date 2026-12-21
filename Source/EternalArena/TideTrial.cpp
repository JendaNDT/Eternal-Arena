#include "Duel.h"
#if !UE_BUILD_SHIPPING
#include "Practice.h"
#include "FlowData.h"
#include "Engine/GameViewportClient.h"

using namespace Tide;

// These fixtures require two explicit command-line switches on an unattended
// loopback server. A network client can neither select them nor move a pawn.
void FDuel::TideFixture()
{
    const int N=State.ActiveSteps;
    if (N>7250 || !State.P[0].Alive()) return;
    auto& Body=State.P[0];
    auto Place=[&](double X,double Y,double Z)
    {
        Body.Pos=Flow::P(X,Y,Z)+FVector(0,0,R.T.Half+.4);
        Body.Speed=FVector::ZeroVector; Body.Ground=1; Body.Normal=FVector::UpVector;
        UE_LOG(LogTemp,Display,TEXT("TIDE place %d"),N);
    };
    if (N==180 || N==3990) Place(26,32,0);
    if (N==3240 || N==3570 || N==6800) Place(26,28,0);
    if (N==4170) Place(19,9,4);
    if (N==3300 || N==4300) Place(18,19,0);
    if (N==4550) Place(54,37,0);
    if (N==4800) Place(42.4,35.2,8);
    if (N==5100) Place(25,19,0);
#if WITH_EDITOR
    // Optional sight and masking fixture. Editor-only unattended loopback host.
    // Two unmodified game clients get ordinary snapshots and hit confirmation.
    if (N>=3290 && N<=4670 && State.P[1].Alive() && FParse::Param(FCommandLine::Get(),TEXT("TideSight")))
    {
        auto& Guest=State.P[1];
        auto SetTarget=[&](double X,double Y,double Z)
        {
            Guest.Pos=Flow::P(X,Y,Z)+FVector(0,0,R.T.Half+.4);
            Guest.Speed=FVector::ZeroVector;Guest.Ground=1;Guest.Normal=FVector::UpVector;
        };
        if(N==3290)SetTarget(14,19,4./3);
        if(N==3880)SetTarget(28.1,24.363,0);
        if(N==3990 || N==4500 || N==4670)SetTarget(14,19,4./3);
        if(N==4290)SetTarget(13.45,20.36,4.55/3.);
        if(N==4540)SetTarget(59.45,35.67,5.45/3.);
        if(N==3309 || N==3936)
        {
            Shoot(0,Beam);
            UE_LOG(LogTemp,Display,TEXT("TIDE sight step=%d queued=%d"),N,Hits.Num());
        }
    }
#endif
    if (N==6900 && State.P[1].Alive())
    {
        auto& Second=State.P[1];
        Second.Pos=Flow::P(26,28,0)+FVector(0,0,R.T.Half+.4);
        Second.Speed=FVector::ZeroVector; Second.Ground=1; Second.Normal=FVector::UpVector;
    }
}

void FDuel::DriveTide(FIntent& Intent)
{
    if (!TideDriver || TideSeat) return;
    const auto N=Forecast(1);
    Intent.Yaw=0; Intent.Pitch=0;
    if ((N>=220 && N<313) || (N>=4030 && N<4123))
        Intent.Forward=1;
    if (N>=3300 && N<3570) { Intent.Yaw=-90; Intent.Pitch=14; }
    if (N>=3570 && N<3990) { Intent.Yaw=30; Intent.Pitch=-10; }
    if (N>=4300 && N<4800)
    {
        Intent.Yaw=N<4550?-90:90;
        Intent.Pitch=12;
        if ((N>=4340 && N<4485) || (N>=4590 && N<4735)) Intent.Forward=1;
    }
    if (N>=4800 && N<5100) { Intent.Yaw=-108; Intent.Pitch=-29; }
    if (N>=5100 && N<6800) Intent.Yaw=-90;
    if (N>=6800) { Intent.Yaw=16; Intent.Pitch=-12; }
    R.Look=FRotator(Intent.Pitch,Intent.Yaw,0);
}

void FDuel::TraceTide(const FState& S,int Slot)
{
    const auto& Body=S.P[Slot];
    // Compare every confirmed state, including all cooldowns, generations and score.
    uint32 Digest=0;
    auto Mix=[&](uint32 V){Digest=Digest*16777619u^V;};
    for (int I=0;I<Sites;++I) { Mix(S.Ready[I]); Mix(S.Generation[I]); }
    for (int I=0;I<Seats;++I)
    {
        const auto& V=S.P[I];
        Mix(V.Life); Mix(V.Team); Mix(V.Score); Mix(V.Kills); Mix(V.Deaths); Mix(V.HP); Mix(V.Armor);
    }
    int Mask=0;
    for (int I=0;I<Sites;++I) if (Submerged(I,S.ActiveSteps)) Mask|=1<<I;
    UE_LOG(LogTemp,Display,TEXT("TIDE snap %u %u %u %d %u %d %d %d %d %d %d %d %d %d %d %u %u %u %d %d %d %d %u %.3f %.3f %.2f"),
        S.Tick,S.Round,S.ActiveSteps,Slot,Body.Life,Basin.Level(S.ActiveSteps),WaterDepth(Body.Pos,S.ActiveSteps),
        Body.HP,Body.Armor,Body.Dose,FMath::RoundToInt32(Body.Pos.X*10),FMath::RoundToInt32(Body.Pos.Y*10),
        FMath::RoundToInt32(Body.Pos.Z*10),FMath::RoundToInt32(Body.Speed.Size2D()),Mask,S.Ready[5],
        uint32(S.Generation[5]),Body.LastShock,S.Points[0],S.Points[1],int(S.Teams),int(S.Cycle),Digest,
        Server?0.:Correction,Server?0.:FVector::Dist(Local.Pos,Body.Pos),S.Ping[Slot]);
}

void FDuel::SurveyTide()
{
    if (!Fighting()) return;
    const auto N=State.ActiveSteps;
    if (!TestBirth && Local.Active)
    {
        TestBirth=N;
        UE_LOG(LogTemp,Display,TEXT("TIDE first n=%u cycle=%d"),N,State.Cycle);
    }
    if (FApp::CanEverRender() && TideDriver && !TideSeat)
    {
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("TideShots="),Folder))
        {
            const int At[]={3410,3730,3940,4380,4650,4890,5200,7110,7250};
            const TCHAR* Labels[]={TEXT("Alarm"),TEXT("Rise"),TEXT("Deep"),TEXT("R1"),TEXT("R2"),
                TEXT("W3"),TEXT("Pit"),TEXT("Fall"),TEXT("Low")};
            if (TestShots<UE_ARRAY_COUNT(At) && N>=uint32(At[TestShots]))
            {
                FScreenshotRequest::RequestScreenshot(Folder/(FString(Labels[TestShots])+TEXT(".png")),false,false);
                ++TestShots;
            }
        }
    }
    int Until=7350;
    FParse::Value(FCommandLine::Get(),TEXT("TideUntil="),Until);
    if (TestBirth && N>=uint32(Until))
    {
        UE_LOG(LogTemp,Display,TEXT("TIDE finished n=%u"),N);
        FPlatformMisc::RequestExit(false);
    }
}
#endif
