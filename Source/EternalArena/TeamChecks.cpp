#include "Duel.h"
#include "Harbor.h"
#include "Practice.h"
#include "Engine/World.h"
#include "FlowData.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "IPAddress.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"
#include "Camera/CameraComponent.h"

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
    const bool FullTrial=Test>=200 && FParse::Param(FCommandLine::Get(),TEXT("PresentationFFA"));
    double DelaySeconds=.26;
    switch (Test)
    {
        case 240:
            Expect(R.Prefs.Angle==95 && R.Prefs.Mouse==15 && R.Steady && R.WarningLevel==4);
            Shot(TEXT("Home.png"));break;
        case 241: Mouse(260,590);break;
        case 242:
        {
            Expect(Page==EPage::Options && Category==0);
            if(R.TemporaryVideo)
            {
                Expect(R.Prefs.Quality()==0 && !R.Prefs.Sync && R.Prefs.Window==1 && R.Prefs.Size==2);
                R.SaveOptions();
                Shot(TEXT("Recovery.png"));
            }
            else
            {
                Expect(Draft.Quality()==2 && Draft.Sync==1);
                Shot(TEXT("Original.png"));
            }
            break;
        }
        case 243:
            if(R.TemporaryVideo){ UE_LOG(LogTemp,Display,TEXT("COMPAT safe passed")); FPlatformMisc::RequestExit(false); }
            else Mouse(768,588);
            break;
        case 244: Expect(Draft.Quality()==0 && Focus==PicturePreset);Key(EKeys::Right);break;
        case 245: Expect(Draft.Quality()==1);Key(EKeys::Left);break;
        case 246: Expect(Draft.Quality()==0);Mouse(1135,710);break;
        case 247: Expect(R.Prefs.Quality()==0 && R.Prefs.Sync==1);Shot(TEXT("Low.png"));break;
        case 248: Mouse(1210,590);break;
        case 249: Expect(Draft.Quality()==2); Mouse(1135,710);break;
        case 250: Expect(R.Prefs.Quality()==2); Mouse(1102,429);break;
        case 251: Expect(Draft.Quality()==-1); Mouse(962,588);break;
        case 252: Expect(Draft.Quality()==1); Mouse(1140,710);break;
        case 253:
            Expect(R.Prefs.Quality()==1 && R.Prefs.Sync==1 && R.Prefs.Mouse==15 && R.Steady && R.WarningLevel==4);
            Shot(TEXT("Balanced.png"));break;
        case 254:
        {
            auto Actual=[](const TCHAR* Name){return IConsoleManager::Get().FindConsoleVariable(Name)->GetInt();};
            Expect(Actual(TEXT("t.MaxFPS"))==120 && Actual(TEXT("r.AntiAliasingMethod"))==1 &&
                Actual(TEXT("r.ScreenPercentage"))==85 && Actual(TEXT("r.ShadowQuality"))==3);
            UE_LOG(LogTemp,Display,TEXT("COMPAT profile passed"));
            FPlatformMisc::RequestExit(false);break;
        }
        case 200:
            Expect(Page==EPage::Home && Focus==Quick);
            Shot(TEXT("Demo.png"));break;
        case 201:
            if(FullTrial)
            {
                Choose(Custom,0);
                Teams=false; Bots=7; Skill=2; Cycling=true;
                Choose(Start,0);
            }
            else Key(EKeys::Enter);
            break;
        case 202:
            if(!Host || !R.Duel || Tab!=0){Expect(false);return;}
            // Both fixtures open only loopback. Shorten this test clock
            // during the countdown. All points, deaths and breaks still come from play.
            Host->Rules.Time=(FullTrial?18:12)*60;
            Host->Rules.Overtime=4*60;
            Expect(R.Duel->Population()==(FullTrial?8:4) && R.Duel->State.Phase==Countdown);
            Shot(TEXT("Warm.png"));break;
        case 203:
            if(R.Duel->State.Phase==Countdown)return;
            Expect(R.Duel->State.Phase==Locked);
            Shot(TEXT("Gate.png"));break;
        case 204:
            if(R.Duel->State.Phase==Locked)return;
            Expect(R.Duel->State.Phase==Play);
            Shot(TEXT("Start.png"));DelaySeconds=1.4;break;
        case 205: Shot(TEXT("Live.png")); Key(EKeys::W); break;
        case 206: R.Detail=true; Shot(TEXT("Score.png")); DelaySeconds=.6;break;
        case 207: R.Detail=false;break;
        case 208:
            if(R.Duel->State.Phase==Play)
            {
                if(!R.Duel->Local.Alive()){Shot(TEXT("Return.png"));break;}
                return;
            }
            break;
        case 209:
            if(R.Duel->State.Phase==Play)return;
            if(R.Duel->State.Phase==Extra)Shot(TEXT("Extra.png"));
            break;
        case 210:
            if(R.Duel->State.Phase!=Results)return;
            Expect(!R.Duel->State.Cancelled && R.Duel->State.Winners==Host->State.Winners &&
                R.Duel->State.Finalists==Host->State.Finalists && R.Duel->State.Finalists);
            UE_LOG(LogTemp,Display,TEXT("POLISH board slot=%u winners=%u teams=%d gap=%d"),
                R.Duel->State.Slot,uint32(R.Duel->State.Winners),int(R.Duel->State.Teams),
                R.Duel->State.Points[0]-R.Duel->State.Points[1]);
            Shot(TEXT("Results.png"));DelaySeconds=.7;break;
        case 211:
            UE_LOG(LogTemp,Display,TEXT("POLISH trial passed"));
            FPlatformMisc::RequestExit(false);break;
        case 80: Expect(Page==EPage::Home && Focus==Quick); Shot(TEXT("Front.png"));break;
        case 81: Mouse(260,414);Test=0;break;
        case 85: Mouse(215,465);Test=39;break;
        case 86: Expect(Page==EPage::Confirm && Host);Mouse(840,490);break;
        case 87: Expect(Page==EPage::Home && !Host);Mouse(260,414);Test=20;break;
        case 88: Expect(Page==EPage::Confirm && Host);Key(EKeys::Down);break;
        case 89: Key(EKeys::Enter);Test=30;break;
        case 90: Expect(Page==EPage::Home);Mouse(210,469);Test=46;break;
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
        case 20: Mouse(650,479);Test=85; break;
        case 21: Expect(Page==EPage::Setup && !Host && !R.Duel); Mouse(390,338); break;
        case 22: Expect(!Teams); Key(EKeys::Down); break;
        case 23: Key(EKeys::Down); break;
        case 24: Key(EKeys::Down); break;
        case 25: Expect(Focus==WaterMode); Key(EKeys::Left); break;
        case 26: Expect(!Cycling); Key(EKeys::Down); break;
        case 27: Expect(Focus==Start); Key(EKeys::Enter); DelaySeconds=2; break;
        case 28: Expect(R.Duel && !R.Duel->State.Cycle && !R.Duel->State.Teams && R.Duel->Population()==4); Key(EKeys::Escape); break;
        case 29: Key(EKeys::Down); break;
        case 30: Key(EKeys::Enter);Test=87; break;
        case 31: Expect(Page==EPage::Home && !Host); Mouse(140,540); break;
        case 32: Expect(Page==EPage::Game && !R.Duel && R.TrailsOn); Key(EKeys::Escape); break;
        case 33: Mouse(650,480); break;
        case 34: Expect(Page==EPage::Home && !R.Duel && !Host);
            Mouse(197,647);break;
        case 35: Expect(Page==EPage::Confirm && Pending==Exit);
            UE_LOG(LogTemp,Display,TEXT("MENU checks complete"));Mouse(850,491);break;
        case 40: Mouse(490,227); break;
        case 41: Mouse(387,341); break;
        case 42: Expect(LocalJoin && Tab==2); Mouse(190,642); DelaySeconds=2.; break;
        case 43: Expect(R.Duel && !Host && R.Duel->Local.Active && R.Duel->State.Cycle && R.Duel->State.Teams && R.Duel->Population()==5);
            Key(EKeys::Tab); break;
        case 44: Shot(TEXT("Guest.png")); DelaySeconds=6.; break;
        case 45: Expect(R.Duel && R.Duel->State.Phase==Play); Key(EKeys::Escape); break;
        case 46: Mouse(650,479);Test=89; break;
        case 47: Expect(!R.Duel && !Host && LocalJoin && Tab==2); Key(EKeys::Enter); DelaySeconds=2.; break;
        case 48: Expect(R.Duel && R.Duel->Local.Active && R.Duel->Local.Number==5 &&
                        R.Duel->Local.Deaths>0 && R.Duel->State.Teams); DelaySeconds=10.; break;
        case 49: Expect(!Host); UE_LOG(LogTemp,Display,TEXT("MENU guest complete")); FPlatformMisc::RequestExit(false); break;
        case 50: Expect(R.WarningLevel==8 && !R.Steady); Shot(TEXT("Start.png"));break;
        case 51:
        {
            FPlayerPrefs Probe;
            Probe.Decode(TEXT("Mouse=500\nFov=-100\nWarning=2\nBind0=A\nBind1=A\n"));
            Expect(Probe.Mouse==12 && Probe.Angle==105 && Probe.Warnings==2 && Probe.Keys[0]==EKeys::W);
            for(int I=0;I<19;++I)
            {
                for(int D=-1;D<=1;D+=2)for(int J=0;J<42;++J)
                {
                    Probe.Adjust(I,D);
                    FPlayerPrefs Copy;
                    Copy.Decode(Probe.Encode());
                    Expect(Copy.Encode()==Probe.Encode() && !Copy.Value(I).IsEmpty());
                }
            }
            UE_LOG(LogTemp,Display,TEXT("MENU round trips 1596"));
            Key(EKeys::F1);Test=140;break;
        }
        case 141: Expect(Page==EPage::HelpPage);Shot(TEXT("Guide.png"));break;
        case 142: Key(EKeys::H);break;
        case 143: Expect(Page==EPage::Home);Mouse(260,590);Test=51;break;
        case 52: Expect(Page==EPage::Options);Shot(TEXT("Screen.png"));break;
        case 53: Mouse(1300,214);break;
        case 54: Expect(Draft.Window==1);Mouse(1200,715);break;
        case 55: Expect(Page==EPage::Video);Shot(TEXT("Confirm.png"));break;
        case 56: Key(EKeys::Escape);break;
        case 57: Expect(Page==EPage::Options && Draft.Window==0);Mouse(1098,321);Test=150;break;
        case 151: Mouse(949,429);break;
        case 152: Mouse(1102,483);break;
        case 153: Mouse(1102,534);break;
        case 154: Expect(Draft.Shadows==1 && Draft.AA==1 && Draft.Render==80 && Draft.Limit==4);
            Mouse(250,282);Test=57;break;
        case 58: Expect(Category==1);Mouse(846,375);break;
        case 59: Expect(Draft.Warnings==0 && R.WarningLevel==8);Key(EKeys::Right);break;
        case 60: Expect(Draft.Warnings==1);Key(EKeys::Left);break;
        case 61: Mouse(990,430);break;
        case 62: Expect(Draft.QuietView && !R.Steady);Shot(TEXT("Quiet.png"));break;
        case 63: Mouse(250,340);break;
        case 64: Expect(Category==2);Mouse(1303,214);break;
        case 65: Mouse(1303,320);Test=160;break;
        case 161: Mouse(1303,375);Test=65;break;
        case 66: Mouse(1303,429);break;
        case 67: Expect(Draft.Mouse==13 && Draft.Mark==1 && Draft.Tint==1);Shot(TEXT("Sight.png"));break;
        case 68: Mouse(220,410);Test=100;break;
        case 101: Mouse(1210,424);break;
        case 102: Expect(Capture==4);Key(EKeys::W);break;
        case 103: Expect(Capture==4 && !Note.IsEmpty());Shot(TEXT("Bind.png"));break;
        case 104: Key(EKeys::F);break;
        case 105: Expect(Capture==-1 && Draft.Keys[4]==EKeys::F);Mouse(1140,710);break;
        case 106:
        {
            Expect(R.Steady && !R.WarningLevel && R.Prefs.Keys[4]==EKeys::F && R.Eyes->FieldOfView==110);
            auto CheckVar=[&](const TCHAR* Id,int V)
            {
                auto* Var=IConsoleManager::Get().FindConsoleVariable(Id);
                Expect(Var && Var->GetInt()==V);
            };
            CheckVar(TEXT("t.MaxFPS"),165); CheckVar(TEXT("r.ScreenPercentage"),80);
            CheckVar(TEXT("r.AntiAliasingMethod"),1); CheckVar(TEXT("r.ShadowQuality"),3);
            UE_LOG(LogTemp,Display,TEXT("MENU graphics applied"));
            Key(EKeys::Escape);break;
        }
        case 107: Expect(Page==EPage::Home);Key(EKeys::Escape);break;
        case 108: Expect(Page==EPage::Confirm);Key(EKeys::Escape);break;
        case 109: Expect(Page==EPage::Home);UE_LOG(LogTemp,Display,TEXT("MENU profile written"));
            FPlatformMisc::RequestExit(false);break;
        case 70: Expect(R.WarningLevel==0 && R.Steady && R.Prefs.Keys[4]==EKeys::F &&
                    R.Prefs.Mark==1 && R.Prefs.Tint==1 && R.Eyes->FieldOfView==110 && R.Prefs.Render==80 && FMath::IsNearlyEqual(R.Sensitivity,.052));Mouse(215,590);break;
        case 71: Key(EKeys::Right);break;
        case 72: Expect(Category==1);Shot(TEXT("Restored.png"));break;
        case 73: Mouse(1302,375);break;
        case 74: Key(EKeys::Down);break;
        case 75: Key(EKeys::Enter);break;
        case 76: Expect(!Draft.QuietView && Draft.Warnings==1);Mouse(1190,710);break;
        case 77: Expect(!R.Steady && R.WarningLevel==1);UE_LOG(LogTemp,Display,TEXT("SOUND preferences passed"));
            if(!FParse::Param(FCommandLine::Get(),TEXT("ExtendedMenu"))){FPlatformMisc::RequestExit(false);break;}
            Key(EKeys::Escape);Test=110;break;
        case 111: Mouse(199,335);DelaySeconds=2.;break;
        case 112: Expect(R.Duel && Host && R.Duel->Population()==4 && R.Duel->State.Teams && R.Duel->State.Cycle); Key(EKeys::Escape);break;
        case 113: Expect(Page==EPage::Leave);Mouse(730,625);break;
        case 114: Expect(Page==EPage::Options && R.Duel);Mouse(940,714);break;
        case 115: Expect(Draft.Keys[4]==EKeys::SpaceBar);Key(EKeys::Escape);break;
        case 116: Expect(Page==EPage::Leave && R.Prefs.Keys[4]==EKeys::F);Key(EKeys::Escape);DelaySeconds=7.;break;
        case 117: Expect(R.Duel && R.Duel->State.Phase==Play && Page==EPage::Game);Shot(TEXT("Play.png"));break;
        case 118: Key(EKeys::Escape);break;
        case 119: Mouse(715,478);break;
        case 120: Expect(Page==EPage::Confirm);Mouse(881,495);break;
        case 121: Expect(Page==EPage::Home && !Host);Mouse(210,535);break;
        case 122: Expect(!R.Duel && Page==EPage::Game);Key(EKeys::F);DelaySeconds=.25;break;
        case 123: Expect(!R.Grounded);Key(EKeys::Escape);break;
        case 124: Mouse(680,622);break;
        case 125: Mouse(1300,214);break;
        case 126: Mouse(1200,715);DelaySeconds=15.4;break;
        case 127: Expect(Page==EPage::Options && !Draft.Window && !Note.IsEmpty());Mouse(865,710);break;
        case 128: Mouse(1170,715);break;
        case 129: Expect(R.Prefs.Encode()==FPlayerPrefs{}.Encode());Mouse(1297,267);break;
        case 130: Expect(Draft.Window==1 && Draft.Size==1);Mouse(1140,710);break;
        case 131: Expect(Page==EPage::Video); Mouse(907,500);break;
        case 132: Expect(Page==EPage::Options && R.Prefs.Size==1 && R.Prefs.Window==1);Mouse(880,717);break;
        case 133: Mouse(1093,709);break;
        case 134: Expect(Page==EPage::Video);Mouse(828,494);break;
        case 135: Expect(R.Prefs.Encode()==FPlayerPrefs{}.Encode());UE_LOG(LogTemp,Display,TEXT("MENU extended passed"));
            FPlatformMisc::RequestExit(false);break;
        default: Expect(false); break;
    }
    ++Test;
    Due=Time+DelaySeconds;
}
#endif
