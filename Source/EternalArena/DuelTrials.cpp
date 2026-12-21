#include "Duel.h"

#if !UE_BUILD_SHIPPING
#include "Practice.h"
#include "FlowData.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"

using namespace Tide;

// These fixtures only run on a separate -unattended -DuelLab host.
// A normal host never accepts a lab connection. No test RPCs or console commands.
void FDuel::Scenario()
{
    if (!State.P[0].Active || !State.P[1].Active || State.Stage>=14) return;
    auto& A=State.P[0]; auto& B=State.P[1];
    if (State.Stage && ++State.Age<(State.Stage==3?264:State.Stage==2?140:State.Stage==12?296:115))
    {
        if (State.Stage==13 && State.Age==45)
            UE_LOG(LogTemp,Display,TEXT("DUEL protected hp=%d shooter_safe=%d target_safe=%d"),B.HP,A.Safe(),B.Safe());
        if (State.Stage==3 && State.Age==216 && B.Safe())
        {
            bool Blocked=!Damage(0,1,14,A.Pos);
            UE_LOG(LogTemp,Display,TEXT("DUEL shield blocked=%d hp=%d"),Blocked,B.HP);
        }
        return;
    }
    if (State.Stage)
        UE_LOG(LogTemp,Display,TEXT("DUEL result stage=%d hp=%d,%d ammo=%d,%d score=%d,%d a=%.2f,%.2f,%.2f b=%.2f,%.2f,%.2f ping=%.1f,%.1f stale=%d"),
            State.Stage,A.HP,B.HP,A.Ammo,B.Ammo,A.Score,B.Score,A.Pos.Y,-A.Pos.X,A.Pos.Z,B.Pos.Y,-B.Pos.X,B.Pos.Z,State.Ping[0],State.Ping[1],Rejected);
    ++State.Stage; State.Age=0;
    if (State.Stage==14) return;
    for (auto& Bolt:State.Bolts) Bolt=FBolt{};
    auto Place=[&](int I,double X,double Y,float Yaw,float Pitch=0)
    {
        auto& P=State.P[I];
        P=FPlayer{};
        P.Life=++Life; P.Active=1;
        P.Pos=P.Spawn=Flow::P(X,Y,4)+FVector(0,0,R.T.Half+.4);
        P.Yaw=Yaw; P.Pitch=Pitch; P.Shield=0;
        Peers[I].Queue.Reset();
    };
    switch(State.Stage)
    {
    case 1: Place(0,5,9,90); Place(1,16,9,-90); break;
    case 2: Place(0,56.5,28,-90,-60); Place(1,61,28,-90,12); break;
    case 4: Place(1,3,3,45); Place(0,9,3,-90); break;
    case 6: Place(0,5,9,90,-13); Place(1,14,9,-90); break;
    case 7: Place(0,5,9,90,-8); Place(1,9,9,-90); break;
    case 8: Place(0,14,8,-56.31f); Place(1,9.4,5.25,120); break;
    case 9: Place(1,5,9,90,-89); Place(0,13,9,-90); break;
    case 10: Place(0,5,9,90); Place(1,14,6,-90); break;
    case 11: Place(0,18,4,-90); Place(1,8,4,90); break;
    case 13: Place(0,5,9,90); Place(1,14,9,-90); A.Shield=B.Shield=.9; break;
    default: Place(0,5,9,90); Place(1,14,9,-90); break;
    }
}

void FDuel::Script(FIntent& C)
{
    C.Keys=0; C.Right=C.Forward=C.Weapon=0;
    int N=C.Seq;
    switch(State.Stage)
    {
    case 1:
        if (!Me)
        {
            C.Forward=N<=60;
            if (N==24) C.Keys=Hop;
            if (N==39)
            {
                Local.Pos.X+=25;
                UE_LOG(LogTemp,Display,TEXT("DUEL injected offset=25"));
            }
            if (N>=72) C.Yaw=R.Look.Yaw=125;
        }
        break;
    case 2: if (!Me) { C.Weapon=1; if (N==34) C.Keys=Alternate; } break;
    case 3:
        if (!Me && N>=24 && N<=78) C.Keys=Trigger;
        if (Me && State.Age>170 && N==4)
        {
            Out.Input[2]=C;
            Out.Input[2].Life--;
            Out.Input[2].Seq=9;
            Out.Input[2].Keys=Trigger;
        }
        break;
    case 4: if (Me && N==28) C.Keys=Alternate; break;
    case 5: case 6: case 7: case 8: case 9:
        if (Me==(State.Stage==9))
        {
            C.Weapon=1;
            if (N==28) C.Keys=State.Stage==7?Alternate:Trigger;
        }
        break;
    case 11: if (!Me && N==30) C.Keys=Trigger; break;
    case 12:
        if (!Me)
        {
            C.Weapon=1;
            if (N>=24 && N%6==0) C.Keys=Alternate;
        }
        break;
    case 13: if (!Me && (N==20 || N==83)) C.Keys=Trigger; break;
    case 10:
        if (Me) C.Right=N>=12 && N<=62?-1:0;
        if (!Me && N==45)
        {
            C.Yaw=R.Look.Yaw=(Other.Pos-Local.Pos).Rotation().Yaw;
            C.Keys=Trigger;
        }
        break;
    }
}

void FDuel::Observe()
{
    if (!Lab && Probe)
    {
        auto* PC=CastChecked<APlayerController>(R.GetController());
        auto Key=[&](FKey K,bool Down)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        if (!ProbeAge && !Other.Active) return;
        switch (++ProbeAge)
        {
        case 5: Key(EKeys::W,true); Key(EKeys::Two,true); Key(EKeys::H,true); break;
        case 12: Key(EKeys::W,false); Key(EKeys::Two,false); Key(EKeys::H,false);
            Key(EKeys::SpaceBar,true); Key(EKeys::R,true); Key(EKeys::Nine,true); break;
        case 20: Key(EKeys::SpaceBar,false); Key(EKeys::R,false); Key(EKeys::Nine,false); break;
        case 25:
            UE_LOG(LogTemp,Display,TEXT("DUEL input help=%d weapon=%d speed=%.1f z=%.1f practice=%d"),R.Help,Weapon,Local.Speed.Size2D(),Local.Speed.Z,R.IndexNow);
            break;
        case 28: Key(EKeys::H,true); break;
        case 30: Key(EKeys::H,false); break;
        case 65: Key(EKeys::LeftMouseButton,true); break;
        case 78: Key(EKeys::LeftMouseButton,false); break;
        case 100: UE_LOG(LogTemp,Display,TEXT("DUEL primary ammo=%d help=%d"),Local.Ammo,R.Help); break;
        case 130: Key(EKeys::RightMouseButton,true); break;
        case 135: Key(EKeys::RightMouseButton,false); break;
        case 166: Key(EKeys::NumPadOne,true); break;
        case 171: Key(EKeys::NumPadOne,false); break;
        case 186:
            UE_LOG(LogTemp,Display,TEXT("DUEL normal ammo=%d weapon=%d peer=%d"),Local.Ammo,Weapon,Other.Active);
            FPlatformMisc::RequestExit(false);
            break;
        }
        return;
    }
    if (!Lab) return;
    if (State.Stage!=Phase)
    {
        if (Phase) UE_LOG(LogTemp,Display,TEXT("DUEL observed slot=%d stage=%d apex=%.1f travel=%.1f"),Me,Phase,Highest,Furthest);
        Phase=State.Stage; Highest=Furthest=0;
        if (Phase==13 && !Me)
            UE_LOG(LogTemp,Display,TEXT("DUEL fresh hud=%d"),R.Feedback<=0 && R.Message.IsEmpty());
    }
    if ((State.Stage==14 && Me==1) || State.Stage==15)
    {
        UE_LOG(LogTemp,Display,TEXT("DUEL finished slot=%d other=%d"),Me,Other.Active);
        FPlatformMisc::RequestExit(false);
        return;
    }
    Highest=FMath::Max(Highest,Other.Pos.Z-Other.Spawn.Z);
    Furthest=FMath::Max(Furthest,FVector::Dist2D(Other.Pos,Other.Spawn));
    if (Phase==1 && !Me && Correction>=20)
        UE_LOG(LogTemp,Display,TEXT("DUEL correction cm=%.1f"),Correction);
    if (Phase==1 && State.Age>=97 && State.Age<103)
        UE_LOG(LogTemp,Display,TEXT("DUEL settle slot=%d cm=%.3f other_yaw=%.1f"),Me,FVector::Dist(Local.Pos,State.P[Me].Pos),Other.Yaw);
    if (Captured!=Phase && Phase>0 && Phase<=13 && State.Age>=(Phase==13?26:Phase==1?50:Phase==2?62:Phase==3?48:Phase==5?48:Phase==10?48:36))
    {
        Captured=Phase;
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("DuelShots="),Folder))
        {
            FString File=Folder/FString::Printf(TEXT("Duel-%02d-%d.png"),Phase,Me+1);
            FScreenshotRequest::RequestScreenshot(File,false,false);
        }
    }
}
#endif
