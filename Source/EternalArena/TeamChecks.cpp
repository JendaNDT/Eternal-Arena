#include "Duel.h"
#include "Harbor.h"
#include "Practice.h"
#include "Engine/World.h"
#include "FlowData.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "IPAddress.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
using namespace Tide;

// Private process, runs before socket reads. No client command can activate the checks.
void FDuel::CheckTeams()
{
    int Checks=0,Errors=0;
    auto Expect=[&](bool OK,const TCHAR* Label)
    {
        ++Checks;
        if (!OK) { ++Errors; UE_LOG(LogTemp,Error,TEXT("TDM check failed %s"),Label); }
    };
    // Real map, 14 starts and two independent sight samples per start.
    const FVector Up(0,0,1), Center(0,0,R.T.Half+.4);
    for (const auto& Pair:Rules.Exits) for (const FVector& Feet:Pair)
    {
        Expect(Wall(Feet+Up*2,Feet-Up*2),TEXT("exit has a floor"));
        Expect(!R.GetWorld()->OverlapBlockingTestByChannel(Feet+Center,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(R.T.Radius,R.T.Half),FCollisionQueryParams(NAME_None,false,&R)),
            TEXT("exit admits capsule"));
    }
    {
        auto& Runner=State.P[0];
        auto& Guard=State.P[1];
        Runner.Active=Guard.Active=1;
        Runner.Team=1; Guard.Team=2;
        Guard.Pos=Flow::P(61,18,4)+Center;
        Runner.Pos=Runner.Spawn=Flow::P(69,13,4)+Center;
        Expect(Wall(Guard.Pos+Up*R.T.Eye,Runner.Pos),TEXT("K4 screens S5"));
        Guard.Yaw=90;
        const double Watching=ExitRisk(0,4);
        Guard.Yaw=-90;
        Expect(Watching>ExitRisk(0,4) && ExitRisk(0,4)>0,TEXT("S5 watched turn"));
        Guard.Team=1;
        Expect(!ExitRisk(0,4),TEXT("no risk from teammate"));
        Guard.Team=2; Guard.HP=0;
        Expect(!ExitRisk(0,4),TEXT("no risk from dead enemy"));
        Guard.HP=100; Guard.Pos=Flow::P(4,43,4)+Center;
        Expect(!ExitRisk(0,4),TEXT("no distant pressure"));
        Runner.Clock=.4; Runner.Pos.Y+=120;
        Expect(FMath::IsNearlyEqual(Runner.RadiusLeft(Rules.ProtectionRadius),Rules.ProtectionRadius-120.) &&
            FMath::IsNearlyEqual(Runner.ShieldLeft(),.5),TEXT("protection counters"));
        Runner.Clock=.9;
        Expect(!Runner.Safe() && !Runner.RadiusLeft(Rules.ProtectionRadius) && !Runner.ShieldLeft(),TEXT("protection expired"));
        Runner.Clock=0;
        Runner.Pos=Runner.Spawn+FVector(-Rules.ProtectionRadius+2,0,0);
        FIntent Idle;
        Simulate(0,Runner,Idle,0);
        Expect(Runner.Safe(),TEXT("protected inside the runout"));
        Runner.Pos=Runner.Spawn+FVector(-Rules.ProtectionRadius-2,0,0);
        Simulate(0,Runner,Idle,0);
        Expect(!Runner.Safe(),TEXT("runout ends protection"));
        Runner.Pos=Runner.Spawn;
        Simulate(0,Runner,Idle,0);
        Expect(!Runner.Safe(),TEXT("no protection on backtracking"));
        Runner=Guard=FPlayer{};
    }
    for (int I=0;I<Seats;++I) { Peers[I].Confirmed=true; State.P[I].Number=I+1; }
    ResetArena(true);
    int Counts[]={0,0,0};
    for (int I=0;I<Seats;++I)
    {
        auto& V=State.P[I];
        ++Counts[V.Team];
        Expect(V.Alive() && V.Team>0,TEXT("spawned"));
        for (int J=0;J<I;++J) Expect(FVector::Dist(V.Pos,State.P[J].Pos)>=200,TEXT("separation"));
    }
    Expect(Counts[1]==4 && Counts[2]==4,TEXT("balanced"));
    State.P[1].Active=State.P[3].Active=0;
    State.P[6].Bot=3;
    Balance();
    Expect(State.P[6].Team==2 && State.P[0].Team==1,TEXT("switch bot first"));
    auto Place=[&]()
    {
        for (auto& V:State.P) V=FPlayer{};
        for (int J=0;J<3;++J)
        {
            auto& V=State.P[J];
            V.Active=1; V.Number=J+1; V.Life=++Life;
            V.Team=J==2?2:1;
            V.Pos={-900.,500.+J*175.,496.4};
            V.Yaw=90; V.Shield=0;
        }
        State.Winners=State.Finalists=0;
        State.Phase=Play; State.Remaining=Rules.Time;
    };
    Place();
    auto& A=State.P[0]; auto& Friend=State.P[1]; auto& Enemy=State.P[2];
    Shoot(0,Beam); ResolveHits();
    Expect(Friend.HP==100 && Enemy.HP==86,TEXT("beam through ally"));
    Shoot(0,Pressure); ResolveHits();
    Expect(Friend.Speed.IsZero() && Friend.HP==100 && Enemy.HP==68 && !Enemy.Speed.IsZero(),TEXT("pressure"));
    Place();
    Shoot(0,Rocket);
    for (int J=0;J<10;++J) Projectiles();
    Expect(Friend.HP==100 && Enemy.HP==24,TEXT("rocket and splash"));
    State.Traps[0]={FVector3f(Friend.Pos),State.Frame+84,0};
    Traps();
    Expect(Friend.HP==100 && !Enemy.HP && State.Points[0]==1,TEXT("zone"));
    Expect(!Damage(0,1,100,Friend.Pos) && Friend.HP==100,TEXT("friendly shield"));
    Damage(0,0,200,A.Pos);
    Expect(State.Points[0]==0 && A.Score==0,TEXT("self penalty"));
    Place();
    Damage(2,0,10,Enemy.Pos); Damage(0,0,200,A.Pos);
    Expect(State.Points[1]==1 && Enemy.Kills==1,TEXT("credit"));
    Place();
    State.Points[0]=State.Points[1]=Rules.TeamGoal-1;
    Damage(0,2,100,A.Pos); Damage(2,0,100,Enemy.Pos); EndStep();
    Expect(State.Phase==Extra && !State.Winners,TEXT("trade to overtime"));
    Damage(2,1,100,Enemy.Pos); EndStep();
    Expect(State.Phase==Results && State.Winners==4,TEXT("golden point"));
    Place();
    State.Remaining=1; EndStep();
    Expect(State.Phase==Results && State.Winners==4,TEXT("time"));
    Place();
    State.Remaining=1; State.Points[0]=State.Points[1]; EndStep();
    State.Remaining=1; EndStep();
    Expect(State.Phase==Results && State.Winners==7,TEXT("draw"));
    // The test fixtures have no sockets. Reserve the inactive slots of the
    // other virtual participants so the handshake must use the last seat.
    for (int I=3;I<7;++I) Reservations[I].Reserved=Last+Rules.Reconnect;
    Peers[7]=FPeer{};
    Reservations[7]=FSeat{};
    FInputPacket Hello;
    Hello.RulesVersion=Basin.Version;
    Hello.Nonce=7; Hello.Identity=FGuid::NewGuid();
    Accept(Hello,Host.ToSharedRef());
    Hello.Ticket=Peers[7].Ticket; Hello.Round=State.Round; Hello.Session=State.Session;
    Accept(Hello,Host.ToSharedRef());
    Expect(State.P[7].Active && State.P[7].Team && State.P[7].Waiting && !(State.Finalists&128),
        TEXT("join behind results"));
    ResetArena(false);
    Expect(State.P[7].Alive() && State.P[7].Team,TEXT("joined next round"));
    Expect(State.Points[0]==0 && State.Points[1]==0 && !State.Winners,TEXT("next round"));
    // Same identity, but the previous team already has one more player.
    Place();
    Peers[7].Confirmed=false;
    FStats Saved;
    Saved.Number=10; Saved.Score=9; Saved.Team=1;
    Ledger.Add(Hello.Identity,Saved);
    Reservations[7].Identity=Hello.Identity;
    Reservations[2].Source=7;
    State.Bolts[0].Owner=7; State.Bolts[0].Id=42;
    State.Traps[7].Until=State.Frame+60;
    Hello.Round=State.Round;
    Accept(Hello,Host.ToSharedRef());
    Expect(State.P[7].Team==2 && State.P[7].Score==9,TEXT("rejoin on smaller side"));
    Expect(!State.Bolts[0].Id && !State.Traps[7].Until,TEXT("discard previous team attacks"));
    Expect(Reservations[2].Source<0,TEXT("no credit against new ally"));
    UE_LOG(LogTemp,Display,TEXT("TDM checks=%d errors=%d"),Checks,Errors);
}

void FHarbor::Trial()
{
    if (Time<Due) return;
    auto* PC=CastChecked<APlayerController>(R.GetController());
    auto Key=[&](FKey K)
    {
        for (bool Press:{true,false})
            PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,Press?IE_Pressed:IE_Released,Press?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Mouse=[&](int X,int Y){ Simulated=FVector2D(X,Y); Key(EKeys::LeftMouseButton); };
    auto Shot=[&](const TCHAR* Name)
    {
        if (!Shots.IsEmpty()) FScreenshotRequest::RequestScreenshot(Shots/Name,false,false);
    };
    auto Expect=[&](bool OK)
    {
        if (!OK) { UE_LOG(LogTemp,Error,TEXT("MENU test failed at %d"),Test); FPlatformMisc::RequestExit(false); }
    };
    double DelaySeconds=.26;
    switch (Test)
    {
        case 1: Expect(PC->bShowMouseCursor && !Targets.IsEmpty()); Shot(TEXT("Home.png")); break;
        case 2: Mouse(1250,655); break;
        case 3: Expect(Details); Shot(TEXT("Map.png")); break;
        case 4: Mouse(1290,492); break;
        case 5: Expect(!Details); Mouse(464,417); break;
        case 6: Expect(Bots==2); Key(EKeys::Right); break;
        case 7: Expect(Bots==3); Mouse(490,227); break;
        case 8: Expect(Tab==2); Local.Reset(); Mouse(381,415); break;
        case 9: Key(EKeys::NumPadOne); break;
        case 10: Expect(Local==TEXT("1")); Mouse(333,635); break;
        case 11: Expect(!Note.IsEmpty() && !R.Duel && !Host); Shot(TEXT("Address.png")); break;
        case 12: Mouse(149,231); break;
        case 13: Expect(Tab==0); Mouse(223,647); DelaySeconds=2.; break;
        case 14: Expect(Host && R.Duel && R.Duel->State.Cycle && R.Duel->State.Teams && R.Duel->Population()>=4 && !PC->bShowMouseCursor);
            DelaySeconds=Paired?17.:8.; break;
        case 15: Expect(R.Duel && R.Duel->State.Phase==Play && (!Paired || R.Duel->Population()==5)); Key(EKeys::Tab); break;
        case 16: Expect(R.Detail); Shot(TEXT("Roster.png")); break;
        case 17: Key(EKeys::Tab); break;
        case 18: Key(EKeys::Escape); break;
        case 19: Expect(Page==EPage::Leave); Shot(TEXT("Leave.png")); break;
        case 20: Mouse(650,479); break;
        case 21: Expect(Page==EPage::Home && !Host && !R.Duel); Mouse(390,338); break;
        case 22: Expect(!Teams); Key(EKeys::Down); break;
        case 23: Key(EKeys::Down); break;
        case 24: Key(EKeys::Down); break;
        case 25: Expect(Focus==WaterMode); Key(EKeys::Left); break;
        case 26: Expect(!Cycling); Key(EKeys::Down); break;
        case 27: Expect(Focus==Start); Key(EKeys::Enter); DelaySeconds=2; break;
        case 28: Expect(R.Duel && !R.Duel->State.Cycle && !R.Duel->State.Teams && R.Duel->Population()==4); Key(EKeys::Escape); break;
        case 29: Key(EKeys::Down); break;
        case 30: Key(EKeys::Enter); break;
        case 31: Expect(Page==EPage::Home && !Host); Mouse(140,711); break;
        case 32: Expect(Page==EPage::Game && !R.Duel && R.TrailsOn); Key(EKeys::Escape); break;
        case 33: Mouse(650,480); break;
        case 34: Expect(Page==EPage::Home && !R.Duel && !Host);
            UE_LOG(LogTemp,Display,TEXT("MENU checks complete")); Mouse(413,719); break;
        case 40: Mouse(490,227); break;
        case 41: Mouse(387,341); break;
        case 42: Expect(LocalJoin && Tab==2); Mouse(190,642); DelaySeconds=2.; break;
        case 43: Expect(R.Duel && !Host && R.Duel->Local.Active && R.Duel->State.Cycle && R.Duel->State.Teams && R.Duel->Population()==5);
            Key(EKeys::Tab); break;
        case 44: Shot(TEXT("Guest.png")); DelaySeconds=6.; break;
        case 45: Expect(R.Duel && R.Duel->State.Phase==Play); Key(EKeys::Escape); break;
        case 46: Mouse(650,479); break;
        case 47: Expect(!R.Duel && !Host && LocalJoin && Tab==2); Key(EKeys::Enter); DelaySeconds=2.; break;
        case 48: Expect(R.Duel && R.Duel->Local.Active && R.Duel->Local.Number==5 &&
                        R.Duel->Local.Deaths>0 && R.Duel->State.Teams); DelaySeconds=10.; break;
        case 49: Expect(!Host); UE_LOG(LogTemp,Display,TEXT("MENU guest complete")); FPlatformMisc::RequestExit(false); break;
        case 50: Expect(R.WarningLevel==8 && !R.Steady); Mouse(1265,320); break;
        case 51: Expect(R.WarningLevel==7 && Focus==Volume);Key(EKeys::Right);break;
        case 52: Expect(R.WarningLevel==8);Key(EKeys::Left);break;
        case 53: case 54: case 55: case 56: case 57: case 58: case 59: case 60:
            Key(EKeys::Left);break;
        case 61: Expect(R.WarningLevel==0);Mouse(996,370);break;
        case 62: Expect(R.Steady);Shot(TEXT("Quiet.png"));break;
        case 63: FPlatformMisc::RequestExit(false);break;
        case 70: Expect(R.WarningLevel==0 && R.Steady);Shot(TEXT("Restored.png"));break;
        case 71: Mouse(1325,320);break;
        case 72: Expect(R.WarningLevel==1);Key(EKeys::Down);break;
        case 73: Expect(Focus==Gentle);Key(EKeys::Enter);break;
        case 74: Expect(!R.Steady);UE_LOG(LogTemp,Display,TEXT("SOUND preferences passed"));
            FPlatformMisc::RequestExit(false);break;
        default: Expect(false); break;
    }
    ++Test;
    Due=Time+DelaySeconds;
}
#endif
