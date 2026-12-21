#include "Duel.h"

#if !UE_BUILD_SHIPPING
#include "Practice.h"
#include "PrilivArena.h"
#include "FlowData.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"

using namespace Tide;

// These fixtures only run on a separate -unattended -DuelLab host.
// A normal host never accepts a lab connection. No test RPCs or console commands.
void FDuel::Scenario()
{
    if (!State.P[0].Active || !State.P[1].Active || State.Stage>=36) return;
    auto& A=State.P[0]; auto& B=State.P[1];
    const auto Stage=State.Stage;
    const int Duration=Stage==3?264:Stage==2?140:Stage==12?296:Stage==19?212:
        Stage==18?160:Stage==32?210:Stage==31?1840:Stage>=21 && Stage<=29?35:115;
    if (Stage && ++State.Age<Duration)
    {
        if (Stage==18 && (State.Age==57 || State.Age==88 || State.Age==116))
            UE_LOG(LogTemp,Display,TEXT("DUEL crossing age=%d distance=%.0f hp=%d"),State.Age,
                FVector::Dist(B.Pos,FVector(State.Traps[0].Pos)),B.HP);
        if (Stage==32 && State.Age==98)
            UE_LOG(LogTemp,Display,TEXT("DUEL below W3 ready=%d mask=%d xy=%.1f z=%.1f"),
                !State.Ready[2],int(B.Owned),FVector::Dist2D(B.Pos,Site[2].Pos),B.Pos.Z);
        if (Stage==31 && State.Age==1839)
        {
            int Restored=0;
            for (int K=0;K<Sites;++K) if (!State.Ready[K] && State.Generation[K]==2) ++Restored;
            UE_LOG(LogTemp,Display,TEXT("DUEL restored=%d"),Restored);
        }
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
    if (State.Stage==36) return;
    if (State.Stage==21)
    {
        // Start a separate item circuit. All sixteen clocks run continuously from here to rejoin.
        for (int K=0;K<Sites;++K) { State.Generation[K]=1; State.Ready[K]=0; }
    }
    for (auto& Trap:State.Traps) Trap=FTrap{};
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
    auto At=[&](int I,int K)
    {
        Place(I,0,0,I?-90:90);
        auto& P=State.P[I];
        P.Pos=P.Spawn=Site[K].Pos+FVector(0,0,R.T.Half+.4);
        P.Shield=.9;
    };
    auto All=[&](FPlayer& P)
    {
        for (int W=1;W<=3;++W) Give(P,W);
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
    case 14: Place(0,5,9,90,-12); Place(1,7.5,9,-90); Give(A,2); B.Armor=75; break;
    case 15: Place(0,5,9,90); Place(1,7,9,-90,-10); Give(B,2); A.Armor=25; break;
    case 16: Place(0,5,9,90); Place(1,14,9,-90); Give(A,3); break;
    case 17: Place(0,5,9,90); Place(1,14,9,-90); Give(B,3); break;
    case 18: Place(0,5,9,90,-14); Place(1,14.2,9,-90); Give(A,3); break;
    case 19: Place(0,17,10,-56.31f); Place(1,9.4,5.25,120); Give(A,3); break;
    case 20: Place(0,2,14,90,9); Place(1,2,10,90,9); Give(A,3); Give(B,2); break;
    case 21: At(0,0); At(1,0); break;
    case 22: At(0,1); At(1,13); break;
    case 23: At(0,2); At(1,5); break;
    case 24: At(0,3); At(1,4); break;
    case 25: At(0,6); At(1,7); A.Armor=70; break;
    case 26: At(0,8); At(1,9); A.HP=40; B.HP=92; break;
    case 27: At(0,10); At(1,11); A.HP=B.HP=30; break;
    case 28: At(0,12); At(1,13); All(A); Give(B,2); break;
    case 29: At(0,14); At(1,15); All(A); A.Ammo=15; A.Spindle=9; A.Comb=19; Give(B,1); break;
    case 30: Place(0,46.5,24,180); A.Pos.Z=A.Spawn.Z=R.T.Half+.4; Place(1,52,10,0); break;
    case 31: At(0,5); A.Armor=75; At(1,1); Give(B,1); B.Ammo=16; break;
    case 32:
        Place(0,46,10,180); Give(A,3);
        Place(1,46.5,24,180); B.Pos.Z=B.Spawn.Z=R.T.Half+.4;
        break;
    case 33: At(0,1); Give(A,1); At(1,3); Give(B,2); break;
    case 34: At(0,8); At(1,13); All(B); B.Ammo=16; B.Comb=20; B.Spindle=10; break;
    case 35: Place(0,5,9,90); Place(1,11,9,-90); All(A); All(B); A.Armor=50; break;
    default: Place(0,5,9,90); Place(1,14,9,-90); break;
    }
    if (State.Stage==2) { Give(A,1); A.Armor=25; }
    if (State.Stage==3) All(B);
    if ((State.Stage>=5 && State.Stage<=8) || State.Stage==12) Give(A,1);
    if (State.Stage==9) Give(B,1);
    if (State.Stage==3 || State.Stage==21 || State.Stage==32)
        UE_LOG(LogTemp,Display,TEXT("DUEL start stage=%d armor=%d mask=%d"),State.Stage,A.Armor,int(B.Owned));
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
    case 14: case 15: case 16: case 17: case 18: case 19: case 20:
        if (State.Stage==20 || Me==(State.Stage==15 || State.Stage==17))
        {
            C.Weapon=State.Stage<=15 || (Me && State.Stage==20)?2:3;
            if (N==27) C.Keys=State.Stage==14 || State.Stage==16?Trigger:Alternate;
            if (State.Stage==19 && N>=108)
            {
                C.Pitch=R.Look.Pitch=-82;
                if (N==108) C.Keys=Alternate;
            }
        }
        if (State.Stage==18 && Me)
            C.Forward=N<22?0:N<39?1:N<73?-1:N<117?1:0;
        break;
    case 30: if (!Me && N<49) C.Forward=1; break;
    case 32: if (N<=(Me?29:142)) C.Forward=1; break;
    case 35: C.Weapon=Weapon; break;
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

// A solo client follows fixed test directions from its assigned spawn. The host
// runs with no test flags and no knowledge of the route, loadout or destination.
void FDuel::SingleClient(FIntent& C)
{
    if (Checkpoints.IsEmpty())
    {
        auto Starts=Flow::At(R.Plant->Data,TEXT("spawns"));
        int StartId=0;
        for (int I=1;I<=14;++I)
            if (FVector::Dist2D(Local.Spawn,Flow::V(Flow::At(Starts,*FString::Printf(TEXT("S%d"),I)),TEXT("center_cm")))<1) StartId=I;
        auto Via=[&](double X,double Y){ Checkpoints.Add(Flow::P(X,Y,0)); };
        int K=1;
        switch (StartId)
        {
        case 2: Via(17,9); break;
        case 3: Via(34,4); Via(21,4); Via(21,9); break;
        case 4: Via(60,18); K=0; break;
        case 5: Via(68,18); Via(61,18); K=0; break;
        case 6: K=0; break;
        case 7: Via(68,44); Via(68,28); K=0; break;
        case 8: Via(46,46); K=2; break;
        case 9: Via(23,47); K=3; break;
        case 10: Via(4,47); K=3; break;
        case 11: Via(14,47); K=3; break;
        case 12: Via(4,9); break;
        case 13: K=4; break;
        case 14: Via(27,39); Via(27,16); K=4; break;
        default: break;
        }
        Checkpoints.Add(Site[K].Pos);
        UE_LOG(LogTemp,Display,TEXT("DUEL solo start=S%d target=%s mask=%d armor=%d"),StartId,*Site[K].Id,int(Local.Owned),Local.Armor);
    }
    if (Local.Owned==1)
    {
        auto V=Checkpoints[WalkStep]-Local.Pos;
        if (V.Size2D()<135 && WalkStep+1<Checkpoints.Num())
        {
            if (Local.Speed.Size2D()>1) return;
            V=Checkpoints[++WalkStep]-Local.Pos;
        }
        C.Yaw=R.Look.Yaw=V.Rotation().Yaw;
        C.Forward=1;
    }
    else
    {
        const int W=Local.Has(1)?1:Local.Has(2)?2:3;
        if (++ProbeAge==1)
        {
            UE_LOG(LogTemp,Display,TEXT("DUEL solo take site=%s weapon=%d stock=%d active=%d other=%d"),
                *Site[Local.LastSite].Id,W,Local.Count(W),int(Local.Weapon),Other.Active);
            Choose(W);
        }
        C.Weapon=Weapon;
        if (ProbeAge==32) C.Keys=Trigger;
        if (ProbeAge==107) C.Keys=Alternate;
        if (ProbeAge==140)
        {
            UE_LOG(LogTemp,Display,TEXT("DUEL solo done weapon=%d stock=%d ack=%u"),int(Local.Weapon),Local.Count(W),Local.Ack);
            FPlatformMisc::RequestExit(false);
        }
    }
}

void FDuel::Observe()
{
    if (WalkTest) return;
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
    if (State.Stage==35 && !Me)
    {
        static const FKey Keys[]={EKeys::Two,EKeys::NumPadThree,EKeys::Four,EKeys::Q,EKeys::MouseScrollUp,
            EKeys::NumPadOne,EKeys::Three,EKeys::NumPadFour,EKeys::NumPadTwo,EKeys::One,EKeys::MouseScrollDown};
        int Index=ProbeAge/6;
        if (Index<UE_ARRAY_COUNT(Keys))
        {
            auto* PC=CastChecked<APlayerController>(R.GetController());
            int T=ProbeAge%6;
            if (T==0 || T==3) PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Keys[Index],
                T==0?IE_Pressed:IE_Released,T==0?1.f:0.f,false,FPlatformTime::Cycles64()));
            if (T==5) UE_LOG(LogTemp,Display,TEXT("DUEL select step=%d wanted=%d active=%d"),Index,Weapon,int(Local.Weapon));
            ++ProbeAge;
        }
    }
    if (State.Stage!=Phase)
    {
        if (Phase) UE_LOG(LogTemp,Display,TEXT("DUEL observed slot=%d stage=%d apex=%.1f travel=%.1f"),Me,Phase,Highest,Furthest);
        Phase=State.Stage; Highest=Furthest=0;
        if (Phase==13 && !Me)
            UE_LOG(LogTemp,Display,TEXT("DUEL fresh hud=%d"),R.Feedback<=0 && R.Message.IsEmpty());
    }
    if ((State.Stage==36 && Me==1) || State.Stage==37)
    {
        UE_LOG(LogTemp,Display,TEXT("DUEL sync stage=%d w2=%d gen=%d mask=%d armor=%d"),
            State.Stage,State.Ready[1]>State.Frame,int(State.Generation[1]),int(Local.Owned),Local.Armor);
        UE_LOG(LogTemp,Display,TEXT("DUEL finished slot=%d other=%d"),Me,Other.Active);
        FPlatformMisc::RequestExit(false);
        return;
    }
    Highest=FMath::Max(Highest,Other.Pos.Z-Other.Spawn.Z);
    Furthest=FMath::Max(Furthest,FVector::Dist2D(Other.Pos,Other.Spawn));
    if (Phase==1 && !Me && Correction>=20)
        UE_LOG(LogTemp,Display,TEXT("DUEL correction cm=%.1f"),Correction);
    if (Phase==1 && State.Age>=99 && State.Age<114)
        UE_LOG(LogTemp,Display,TEXT("DUEL settle slot=%d cm=%.3f other_yaw=%.1f"),Me,FVector::Dist(Local.Pos,State.P[Me].Pos),Other.Yaw);
    const int CaptureAge=Phase==13?26:Phase==1?(Me?50:108):Phase==2?62:Phase==3?48:Phase==5?48:
        Phase==10?48:Phase==15?31:Phase==18?(Me?139:43):Phase==19?137:Phase==32?113:Phase==35?19:Phase>20?17:36;
    if (Captured!=Phase && Phase>0 && Phase<=35 && State.Age>=CaptureAge)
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
