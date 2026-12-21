#include "Duel.h"
#if !UE_BUILD_SHIPPING
#include "Practice.h"
#include "FlowData.h"
#include "UnrealClient.h"
using namespace Tide;

// These fixtures only live on an unattended loopback authority with its own handshake.
// They never consume commands or test outcomes from a player.
void FDuel::Exercise()
{
    auto Saved=State;
    auto Peer=Peers[0];
    auto Place=[&](int I,double X,double Y)
    {
        auto& P=State.P[I];
        P=FPlayer{}; P.Active=1; P.Number=P.Life=I+1; P.Shield=0;
        P.Pos=P.Spawn=Flow::P(X,Y,4)+FVector(0,0,R.T.Half+.4);
        P.Yaw=90;
    };
    auto Check=[](bool Ok,const TCHAR* Label)
    {
        if (!Ok) UE_LOG(LogTemp,Fatal,TEXT("FFA exercise failed %s"),Label);
        UE_LOG(LogTemp,Display,TEXT("FFA verified %s"),Label);
    };
    State.Phase=Play;
    Place(0,4,9); Place(1,7,9); Place(2,9,9); Place(3,8,10);
    Shoot(0,Needle); ResolveHits();
    Check(State.P[1].HP==30 && State.P[2].HP==100,TEXT("first-ray"));
    Shoot(0,Pressure); ResolveHits();
    Check(State.P[1].HP==12 && State.P[2].HP==82 && State.P[3].HP==82,TEXT("cone-three"));
    State.Traps[0]={FVector3f(State.P[3].Pos),State.Frame+84,0};
    Traps(); Traps();
    Check(State.Traps[0].Spent==14 && !State.P[1].Alive() && State.P[2].HP==42 && State.P[3].HP==42,TEXT("zone-three-once"));
    Place(1,7,9); Place(2,8,9); Place(3,8,10);
    Shoot(0,Rocket);
    for (int K=0;K<12;++K) Projectiles();
    Check(State.P[1].HP==24 && State.P[2].HP<100 && State.P[3].HP<100,TEXT("first-rocket-splash"));
    Place(0,4,9); Place(1,7,9);
    Damage(0,1,14,State.P[0].Pos); State.Frame+=Rules.Credit;
    Damage(1,1,100,State.P[1].Pos);
    Check(State.P[0].Score==1 && State.P[1].Score==0,TEXT("credit-at-four"));
    Place(1,7,9); Damage(0,1,14,State.P[0].Pos); State.Frame+=Rules.Credit+1;
    Damage(1,1,100,State.P[1].Pos);
    Check(State.P[1].Score==-1,TEXT("credit-expired"));
    Place(0,4,9); Place(1,7,9);
    State.P[0].HP=State.P[1].HP=10;
    State.P[0].Score=State.P[1].Score=24;
    State.P[1].Yaw=-90;
    Shoot(0,Beam); Shoot(1,Beam); ResolveHits();
    State.Remaining=500;
    EndStep();
    Check(State.Phase==Extra && State.P[0].Score==25 && State.P[1].Score==25,TEXT("simultaneous-limit"));
    for (int I=0;I<Capacity;++I)
    {
        Place(I,4,9);
        State.Traps[I]={FVector3f(0),State.Frame+84,0};
        Shoot(I,Shard); Shoot(I,Shard);
    }
    int N=0;
    for (auto& V:State.Bolts)
    {
        if (V.Id) ++N;
        else V={FVector3f(0),FVector3f(0),++Serial,0,Shard,0,72};
    }
    Check(N==96,TEXT("sixteen-double-salvos"));
    Peers[0].Confirmed=true;
    for (int J=0;J<60;++J) Cue(Leap,0,FVector::ZeroVector,FVector::ZeroVector);
    Encode(0,true);
    UE_LOG(LogTemp,Display,TEXT("FFA capacity rows=16 bolts=128 zones=16 bytes=%d,%d,%d"),Bytes[1],Bytes[2],Bytes[3]);
    State=Saved; Peers[0]=Peer;
    for (auto& V:Reservations) V=FSeat{};
    Rules.Board=150; Rules.Overtime=150;
    State.Stage=1;
}

void FDuel::FireTrial(FIntent& C)
{
    C.Keys=0; C.Right=C.Forward=0;
    if (State.Stage==2)
    {
        C.Weapon=2;
        if ((State.Age>=12 && !TrialStep) || (State.Age>=77 && TrialStep==1))
        {
            C.Keys=Alternate;
            ++TrialStep;
        }
    }
    if (State.Stage==3 && !Me && State.Age<30) C.Keys=Trigger;
}

void FDuel::TestMatch()
{
    auto Next=[&](int K)
    {
        UE_LOG(LogTemp,Display,TEXT("FFA stage=%d tick=%u frame=%u players=%d"),K,State.Tick,State.Frame,Population());
        State.Stage=K; State.Age=0;
    };
    auto& A=State.P[0]; auto& B=State.P[1];
    if (!State.Stage) { Exercise(); return; }
    int Stage=State.Stage, T=++State.Age;
    if (Stage==1)
    {
        if (State.Phase!=Play || Population()!=Trial) { State.Age=0; return; }
        if (T==1)
        {
            int Clean=0;
            double Closest=1.e6;
            for (int I=0;I<Trial;++I)
                for (int J=0;J<I;++J)
                    Closest=FMath::Min(Closest,FVector::Dist(State.P[I].Pos,State.P[J].Pos));
            UE_LOG(LogTemp,Display,TEXT("FFA spawn minimum=%.1f"),Closest);
            for (auto& P:State.P) if (P.Alive() && P.Owned==1 && !P.Armor && P.HP==100 && !P.Score) ++Clean;
            UE_LOG(LogTemp,Display,TEXT("FFA live clean=%d expected=%d"),Clean,Trial);
        }
        if (T<(Trial==8?600:90)) return;
        for (int I=0;I<Trial;++I)
        {
            auto& P=State.P[I];
            P.Pos=P.Spawn=Flow::P(3,7.2+.63*I,4)+FVector(0,0,R.T.Half+.4);
            P.Life=++Life; P.Ack=0; P.Yaw=90; P.Pitch=12; P.Shield=0;
            P.Weapon=2; Give(P,2); Peers[I].Queue.Reset();
        }
        Next(2); return;
    }
    if (Stage==2)
    {
        int Active=0;
        for (auto& V:State.Bolts) if (V.Id) ++Active;
        Peak=FMath::Max(Peak,Active);
        if (T<165) return;
        UE_LOG(LogTemp,Display,TEXT("FFA overlap peak=%d"),Peak);
        for (int I=0;I<Trial;++I) UE_LOG(LogTemp,Display,TEXT("FFA sample ping=%.1f"),State.Ping[I]);
        for (int I=0;I<Trial;++I)
        {
            auto& P=State.P[I];
            P.Pos=P.Spawn=Flow::P(I?11+(I%2)*2:4,I?6.6+I*.71:9,4)+FVector(0,0,R.T.Half+.4);
            P.Life=++Life; P.Ack=0; P.Yaw=I?-90:90; P.Pitch=0; P.Weapon=0;
            P.Next=0; Peers[I].Queue.Reset();
        }
        Next(3); return;
    }
    if (Stage==3 && T>=220) { Next(4); return; }
    if (Stage==4)
    {
        if (T==1)
        {
            for (auto& V:State.Bolts) V={FVector3f(-1500,3000,1300),FVector3f(0,100,0),++Serial,0,Shard,0,72};
            for (auto& Z:State.Traps) Z={FVector3f(-1500,3000,1300),State.Frame+84,0};
        }
        if (T>=100)
        {
            A.Score=24; A.Kills=24;
            B.HP=10; B.Armor=0;
            Damage(0,1,14,A.Pos); Next(5);
        }
        return;
    }
    if (Stage==5 && State.Phase==Results && T==60)
        UE_LOG(LogTemp,Display,TEXT("FFA locked score=%d deaths=%d"),A.Score,B.Deaths);
    if (Stage==5 && State.Phase==Play && A.Score==0)
    {
        Rules.Count=120; Rules.Lock=60;
        State.Remaining=90; A.Score=B.Score=3; A.Kills=B.Kills=3;
        Next(6); return;
    }
    if (Stage==6 && State.Phase==Extra) { Next(7); return; }
    if (Stage==7 && State.Phase==Play)
    {
        A.Score=1; A.Kills=1; State.Remaining=90;
        Next(8); return;
    }
    if (Stage==8 && State.Phase==Play && !A.Score && T>95)
    {
        A.Score=B.Score=4; State.Remaining=90;
        Next(9); return;
    }
    if (Stage==9 && State.Phase==Extra)
    {
        A.Shield=0; B.Shield=0;
        Damage(1,0,100,A.Pos); Next(10); return;
    }
    if (Stage==10 && State.Phase==Play)
    {
        Rules.Reconnect=25;
        B.Score=7; B.Kills=7;
        Give(B,1); B.Shield=0;
        Damage(0,1,14,A.Pos);
        Shoot(1,Disc);
        Next(11); return;
    }
    if (Stage==11 && State.Phase==Paused)
    {
        SavedFrame=State.Frame;
        UE_LOG(LogTemp,Display,TEXT("FFA pause score=%d deaths=%d"),B.Score,B.Deaths);
        Next(12); return;
    }
    if (Stage==12 && State.Phase==Resuming)
    {
        UE_LOG(LogTemp,Display,TEXT("FFA resume frozen=%d score=%d deaths=%d hp=%d owned=%d"),int(State.Frame)==SavedFrame,B.Score,B.Deaths,B.HP,int(B.Owned));
        Next(13); return;
    }
    if (Stage==13 && State.Phase==Play && T>110)
    {
        Rules.Reconnect=2; Next(14); return;
    }
    if (Stage==14 && State.Phase==Results && State.Cancelled) { Next(15); return; }
    if (Stage==15 && State.Phase==Warmup) Next(16);
}

void FDuel::WatchMatch()
{
    auto PhaseId=State.Phase;
    const int K=State.Stage, T=State.Age;
    if (!Local.Active) return;
    if (LastTest!=int(PhaseId))
    {
        LastTest=PhaseId;
        UE_LOG(LogTemp,Display,TEXT("FFA client slot=%d phase=%d tick=%u round=%u n=%d score=%d deaths=%d winners=%d"),
            Me,int(PhaseId),State.Tick,State.Round,Population(),Local.Score,Local.Deaths,int(State.Winners));
        if (PhaseId==Results || (OutageTest && PhaseId==Resuming)) ++Runs;
    }
    if (OutageTest) { if (Runs && PhaseId==Play) FPlatformMisc::RequestExit(false); return; }
    if (LongRun)
    {
        if (Runs && PhaseId!=Results) FPlatformMisc::RequestExit(false);
        return;
    }
    auto Shot=[&](int Code,const TCHAR* Label)
    {
        if (Captured==Code || TrialId) return;
        Captured=Code;
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("DuelShots="),Folder))
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("FFA-%s.png"),Label),false,false);
    };
    if (PhaseId==Locked && K==1) Shot(1,TEXT("start"));
    if (K==3 && T>=60 && T<122 && !Me && !SavedFrame)
    {
        int Visible=0;
        for (int J=0;J<Seats;++J) if (J!=Me && Models[J].Shell && Remote[J].Alive()) ++Visible;
        UE_LOG(LogTemp,Display,TEXT("FFA models=%d"),Visible);
        SavedFrame=1;
    }
    if (K==3 && !Me)
    {
        R.Detail=T>=65 && T<122;
        R.Help=T>=122 && T<190;
        if (T>=21 && T<45) Shot(2,TEXT("fight"));
        if (T>=83 && T<108) Shot(3,TEXT("board"));
        if (T>=145 && T<170) Shot(4,TEXT("help"));
    }
    if (K==4)
    {
        int Bolts=0,Zones=0;
        for (auto& V:State.Bolts) if (V.Id) ++Bolts;
        for (auto& V:State.Traps) if (V.Until) ++Zones;
        if (Bolts==128 && Zones==16 && Peak!=128)
        {
            Peak=128;
            UE_LOG(LogTemp,Display,TEXT("FFA received bolts=%d zones=%d n=%d"),Bolts,Zones,Population());
        }
    }
    if (K==5 && PhaseId==Results && T>=30) Shot(5,TEXT("winner"));
    if (K==7 && PhaseId==Results) Shot(6,TEXT("tie"));
    if ((CancelTest && PhaseId==Countdown) || (K==11 && Me>0 && !Rejoining) ||
        (K==14 && Me>0) || K==16)
    {
        UE_LOG(LogTemp,Display,TEXT("FFA done slot=%d stage=%d results=%d"),Me,K,Runs);
        FPlatformMisc::RequestExit(false);
    }
}
#endif
