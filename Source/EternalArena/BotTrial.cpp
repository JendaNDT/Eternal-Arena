#include "Bots.h"
#if !UE_BUILD_SHIPPING
#include "Practice.h"
#include "UnrealClient.h"
using namespace Tide;

// Unattended loopback client. Generates ordinary human-side input through prediction.
void FDuel::DriveProbe(FIntent& C)
{
    C.Forward=1;
    C.Right=0;
    C.Keys=0;
    const auto& Self=Local;
    double Distance=1.e9;
    int Target=-1;
    FVector Eye=Self.Pos+FVector(0,0,R.T.Eye);
    for (int I=0;I<Seats;++I) if (I!=Me && !State.Allies(Me,I) && Remote[I].Alive())
    {
        double Range=FVector::Dist(Eye,Remote[I].Pos);
        if (Range<Distance && !Wall(Eye,Remote[I].Pos))
        {
            Distance=Range;
            Target=I;
        }
    }
    if (Target>=0)
    {
        FRotator Aim=(Remote[Target].Pos-Eye).Rotation();
        Aim.Yaw+=3*FMath::Sin(State.Frame*.036);
        R.Look=Aim;
        C.Forward=Distance>850?1:-1; C.Right=(State.Frame/54)%2?1:-1;
        if ((State.Frame/60)%3!=0) C.Keys=Trigger;
    }
    else
    {
        R.Look.Pitch=0;
        if (Self.Speed.Size2D()<180 || State.Frame%97==0) R.Look.Yaw=FRotator::NormalizeAxis(R.Look.Yaw+47.);
    }
    if (State.Frame%117==0) C.Keys|=Hop;
    C.Yaw=R.Look.Yaw; C.Pitch=R.Look.Pitch;
    C.Weapon=0;
}

void FDuel::WatchProbe()
{
    if (!Local.Active) return;
    if (State.Phase!=ProbePhase)
    {
        ProbePhase=State.Phase;
        UE_LOG(LogTemp,Display,TEXT("BOT client phase=%u frame=%u n=%d id=%u score=%d deaths=%d winners=%u"),
            ProbePhase,State.Frame,Population(),Local.Number,Local.Score,Local.Deaths,uint32(State.Winners));
    }
    if (State.Teams && State.Phase==Results && !ProbeResult)
    {
        ProbeResult=true;
        UE_LOG(LogTemp,Display,TEXT("TDM result a=%d b=%d winners=%d"),State.Points[0],State.Points[1],int(State.Winners));
    }
    if (!ProbeBegin && State.Phase==Play) ProbeBegin=State.Frame;
    if (!ProbeBegin) return;
    const uint32 Elapsed=State.Frame-ProbeBegin;
    if (State.Frame/60!=ProbeRound || State.Phase==Results)
    {
        ProbeRound=State.Frame/60;
        FString Board;
        for (auto& V:State.P) if (V.Active)
            Board+=FString::Printf(TEXT(" %u,%d,%d,%d,%d"),V.Number,int(V.Bot),V.Score,V.Kills,V.Deaths);
        if (State.Teams)
        {
            Board+=FString::Printf(TEXT(" | %d %d"),State.Points[0],State.Points[1]);
            for (auto& V:State.P) if (V.Active) Board+=FString::Printf(TEXT(" %d"),int(V.Team));
        }
        UE_LOG(LogTemp,Display,TEXT("BOT view %u%s"),State.Frame,*Board);
    }
    FString Folder;
    if (ProbeSlot==0 && FParse::Value(FCommandLine::Get(),TEXT("DuelShots="),Folder))
    {
        R.Detail=Elapsed>=240 && Elapsed<365;
        if (Elapsed>270 && !Captured) {FScreenshotRequest::RequestScreenshot(Folder/TEXT("Bots-board.png"),false,false); Captured=1;}
        if (Captured==1 && Elapsed>410 && (Mark>0 || Hurt>0) && Local.Alive())
        {FScreenshotRequest::RequestScreenshot(Folder/TEXT("Bots-play.png"),false,false); Captured=2; NextPhoto=Elapsed+140;}
        if (State.Teams && Elapsed>=600 && State.Phase==Play && Local.Alive() && ShotCount<6 &&
            Elapsed>=NextPhoto && (Hurt>0 || Mark>0))
        {
            const FString Title=FString::Printf(TEXT("Team-%d.png"),++ShotCount);
            FScreenshotRequest::RequestScreenshot(Folder/Title,false,false);
            NextPhoto=Elapsed+220;
        }
        if (Elapsed>410 && State.Phase==Play && Local.Deaths>0 && !FScreenshotRequest::IsScreenshotRequested())
        {
            if (!ReturnPhoto && !Local.Alive() && Local.Return>.6)
            {
                FScreenshotRequest::RequestScreenshot(Folder/TEXT("Bots-return.png"),false,false);
                ReturnPhoto=true;
            }
            else if (ReturnPhoto && !ShieldPhoto && Local.Safe() && Local.Clock>.12)
            {
                FScreenshotRequest::RequestScreenshot(Folder/TEXT("Bots-protection.png"),false,false);
                ShieldPhoto=true;
            }
        }
        if (State.Phase==Results && Captured!=3)
        {FScreenshotRequest::RequestScreenshot(Folder/TEXT("Bots-end.png"),false,false); Captured=3;}
    }
    if ((ProbeLength>0 && int64(Elapsed)>=ProbeLength) ||
        (State.Phase==Results && State.Remaining<600))
    {
        UE_LOG(LogTemp,Display,TEXT("BOT probe done elapsed=%u"),Elapsed);
        FPlatformMisc::RequestExit(false);
    }
}
#endif
