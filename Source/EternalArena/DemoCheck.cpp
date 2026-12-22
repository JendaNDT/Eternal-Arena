#include "Harbor.h"
#include "Practice.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "CanvasItem.h"
#include "DynamicRHI.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace Tide;

// Optional, silent end-to-end walkthrough of the same packaged menu and local
// sockets the player uses. No edits to timers, players, inventory or scoring.
void FHarbor::LaunchDemo()
{
    const TCHAR* Args=FCommandLine::Get();
    if(!FParse::Param(Args,TEXT("PrilivDemo")) || !FParse::Param(Args,TEXT("NoSound")) ||
       FApp::CanEverRenderAudio() || !FApp::CanEverRender() || R.GetWorld()->WorldType!=EWorldType::Game)return;
    const bool TestSeat=FParse::Param(Args,TEXT("unattended")) && FParse::Param(Args,TEXT("RenderOffscreen"));
    int LocalPort=0;
    if(TestSeat && FParse::Value(Args,TEXT("DemoPort="),LocalPort) && LocalPort>=1024 && LocalPort<=65535)
    {
        Port=LocalPort;
        ReportTrial=FParse::Param(Args,TEXT("DemoFeedback")) && FParse::Param(Args,TEXT("DemoFrames")) &&
                    !FParse::Param(Args,TEXT("DemoPartner"));
        DemoGuest=FParse::Param(Args,TEXT("DemoPartner"));
        DemoPair=DemoGuest || FParse::Param(Args,TEXT("DemoPair"));
    }
    DemoStep(EDemo::Home,TEXT("Nabídka    /    zkouška bez zvuku"));
}

void FHarbor::DemoStep(EDemo Next,const TCHAR* Caption)
{
    Demo=Next;
    DemoSince=Time;
    DemoCaptured=false;
    DemoMessage=Caption;
}

void FHarbor::RecordDemo(const FString& Label)
{
    DemoReport+=Label+TEXT("\n");
    const auto Folder=FPaths::ProjectSavedDir();
    IFileManager::Get().MakeDirectory(*Folder,true);
    const auto Report=Folder/(DemoGuest?TEXT("Priliv-peer.txt"):TEXT("Priliv-demo.txt"));
    FFileHelper::SaveStringToFile(DemoReport,*Report,FFileHelper::EEncodingOptions::ForceUTF8);
}
void FHarbor::CaptureDemo(const TCHAR* Image)
{
    DemoCaptured=true;
    const auto Folder=FPaths::ProjectSavedDir();
    // Only the isolated, explicitly offscreen run saves views. Never capture
    // windows or the desktop. Names and folder are fixed by the game.
    const auto* Args=FCommandLine::Get();
    if(Image && FParse::Param(Args,TEXT("RenderOffscreen")) && FParse::Param(Args,TEXT("DemoFrames")))
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Folder/Image),false,false);
}

void FHarbor::AdvanceDemo()
{
    const double Age=Time-DemoSince;
    auto Fail=[&](const TCHAR* Why)
    {
        ChoosePage(EPage::Home);
        DemoStep(EDemo::Error,Why);
        RecordDemo(FString(TEXT("FAIL "))+Why);
    };
    auto Leave=[&]()
    {
        Handle(EKeys::Escape);
        Choose(Home,0);
        if(Page==EPage::Confirm)Choose(Approve,0);
        return Page==EPage::Home && !Host && !R.Duel;
    };
    if(Demo==EDemo::Finish || Demo==EDemo::Error)
    {
        if(Age>4.)FPlatformMisc::RequestExit(false);
        return;
    }
    if(Age>110.)return Fail(TEXT("Čas vypršel. Zkontroluj místní spojení."));
    if(ReportTrial && TryReportDemo(Age))return;
    if(Demo==EDemo::Home)
    {
        if(Age>.75 && !DemoCaptured){ CaptureDemo(TEXT("01-Nabidka.png")); return; }
        if(Age<1.5)return;
        auto* Client=R.GetWorld()->GetGameViewport();
        if(!Client || !Client->Viewport || Page!=EPage::Home || Targets.IsEmpty())
            return Fail(TEXT("Nabídku nelze zobrazit."));
        FIntPoint Res=Client->Viewport->GetSizeXY();
        RecordDemo(FString::Printf(TEXT("Eternal Arena 0.7 O / Příliv\n%s %s %dx%d audio=off map=%s\nMENU"),
            UE_BUILD_SHIPPING?TEXT("Shipping"):TEXT("Development"),GDynamicRHI->GetName(),
            Res.X,Res.Y,*R.GetWorld()->GetMapName()));
        if(DemoGuest)
        {
            LocalJoin=true;
            Choose(Connect,0);
            Choose(Start,0);
            DemoStep(EDemo::Team,TEXT("Připojení k místnímu zápasu"));
        }
        else
        {
            Choose(Training,0);
            DemoStep(EDemo::Training,TEXT("1 / 3    Suchý trénink    •    pohyb a skoky"));
        }
        return;
    }
    if(Demo==EDemo::Training)
    {
        if(Age>1.5 && !DemoCaptured){ CaptureDemo(TEXT("02-Trenink.png")); return; }
        if(Age<3.)return;
        if(Page!=EPage::Game || R.Duel || Host || R.Pos.ContainsNaN() || R.Pos.Z<R.T.Kill)
            return Fail(TEXT("Trénink se nespustil správně."));
        RecordDemo(TEXT("TRAINING"));
        if(!Leave())return Fail(TEXT("Nelze opustit trénink."));
        DemoStep(EDemo::Quick,TEXT("Příprava rychlé hry"));
        return;
    }
    if(Demo==EDemo::Quick)
    {
        if(Age<.8)return;
        Handle(EKeys::Enter);
        if(!Host || !R.Duel)return Fail(TEXT("Zavři ostatní místní zápasy a zkus to znovu."));
        RecordDemo(TEXT("LOCAL"));
        DemoStep(EDemo::Team,TEXT("2 / 3    Týmy    •    sleduj výstrahu před přílivem"));
        return;
    }
    if(Demo==EDemo::Reset)
    {
        if(Age<1.2)return;
        Choose(Custom,0);
        Choose(Mode,1);
        Choose(Count,4);
        Choose(WaterMode,0);
        Choose(Start,0);
        if(!Host || !R.Duel)return Fail(TEXT("Druhý zápas se nepodařilo spustit."));
        DemoStep(EDemo::Classic,TEXT("3 / 3    Classic    •    osm hráčů za sucha"));
        return;
    }
    if(!R.Duel || !R.Duel->Open || Page!=EPage::Game)
        return Fail(TEXT("Hra ztratila místní spojení."));
    const auto& S=R.Duel->State;
    if(S.Phase!=Play || !S.ActiveSteps || !R.Duel->Local.Active)return;
    int Participants=0, CPUs=0;
    for(const auto& P:S.P)if(P.Active){ ++Participants; if(P.Bot)++CPUs; }
    if(Demo==EDemo::Team)
    {
        if(!S.Teams || !S.Cycle)return Fail(TEXT("Nelze ověřit týmovou hru."));
        if(Participants==5 && CPUs==3 && !SawPeer)
        {
            SawPeer=true;
            RecordDemo(TEXT("PAIR 5"));
            CaptureDemo(TEXT("03-Druhy-klient.png"));
        }
        if(!DemoCaptured && !DemoPair && S.ActiveSteps>=120)
            CaptureDemo(TEXT("03-Tymy.png"));
        if(DemoGuest)
        {
            if(SawPeer && S.ActiveSteps>=300)
            {
                if(!Leave())return Fail(TEXT("Odpojení se nezdařilo."));
                DemoStep(EDemo::Finish,TEXT("Druhé připojení je v pořádku."));
                RecordDemo(TEXT("PASS GUEST"));
            }
            return;
        }
        const auto Water=R.Duel->Basin.Phase(S.ActiveSteps);
        if(Water==EWater::Alarm && !SawAlarm)
        {
            SawAlarm=true;
            RecordDemo(FString::Printf(TEXT("ALARM %u"),S.ActiveSteps));
            CaptureDemo(TEXT("04-Vystraha.png"));
        }
        if(Water==EWater::High && !SawWater)
        {
            SawWater=true;
            RecordDemo(FString::Printf(TEXT("HIGH %u"),S.ActiveSteps));
            CaptureDemo(TEXT("05-Priliv.png"));
        }
        if(!SawWater || S.ActiveSteps<4320)return;
        if(!SawAlarm || (DemoPair && !SawPeer) || Participants!=4 || CPUs!=3)
            return Fail(TEXT("Zkontroluj počet hráčů a průběh přílivu."));
        RecordDemo(TEXT("TDM 4"));
        if(!Leave())return Fail(TEXT("Nelze zavřít týmový zápas."));
        DemoStep(EDemo::Reset,TEXT("Návrat do nabídky    •    příprava Classic"));
        return;
    }
    if(!DemoCaptured && S.ActiveSteps>=95){ CaptureDemo(TEXT("06-Classic.png")); return; }
    if(S.ActiveSteps<240)return;
    if(S.Teams || S.Cycle || Participants!=8 || CPUs!=7)
        return Fail(TEXT("Osm míst v Classic se nepodařilo ověřit."));
    RecordDemo(TEXT("CLASSIC 8"));
    if(!Leave())return Fail(TEXT("Nelze zavřít Classic."));
    DemoStep(EDemo::Finish,TEXT("Hotovo    •    obě hry proběhly v pořádku"));
    RecordDemo(TEXT("PASS MENU"));
}

// Automated visits use menu hit targets and ordinary focus navigation. The
// unattended check only writes TXT into its private profile. It never uses
// the clipboard, launches a browser, submits an issue or changes the match.
bool FHarbor::TryReportDemo(double Age)
{
    if(ReportCheck>=24)return false;
    const int Stage=ReportCheck/6,Action=ReportCheck%6;
    if(Action==0)
    {
        const bool Ready=Stage==0 ? Demo==EDemo::Home && DemoCaptured && Age>=.95 :
            Stage==1 ? Demo==EDemo::Training && Age>=1.8 && DemoCaptured :
            Stage==2 ? Demo==EDemo::Team && SawWater && R.Duel && R.Duel->State.ActiveSteps>=4218 :
            Demo==EDemo::Classic && DemoCaptured && R.Duel && R.Duel->State.ActiveSteps>=112;
        if(!Ready || FScreenshotRequest::IsScreenshotRequested())return false;
        if(Stage==0)Click(880,75);
        else if(Stage==1){Handle(EKeys::Escape);Choose(FeedbackRow,0);}
        else Choose(FeedbackRow,0);
        if(Page!=EPage::Report)return false;
        ++ReportCheck;
        return true;
    }
    if(Page!=EPage::Report)return false;
    if(Targets.IsEmpty())return true;
    if(Action==1)
    {
        if(Stage==0)Handle(EKeys::Right);
        if(Stage==1)Click(1160,210);
        if(Stage==2)Click(255,215);
        if(Stage==3)Click(990,210);
        ++ReportCheck;
        return true;
    }
    if(Action==2)
    {
        if(Stage==0)
        {
            Handle(EKeys::Down);
            Handle(EKeys::Right);
        }
        else if(Stage==1 || Stage==2)Click(880,312);
        ++ReportCheck;
        return true;
    }
    if(Action==3)
    {
        if(Stage==2)Click(619,312);
        ++ReportCheck;
        return true;
    }
    if(Action==4)
    {
        Click(714,658);
        const TCHAR* Screens[]={TEXT("07-Hlaseni.png"),TEXT("08-Namet.png"),TEXT("09-Voda.png"),TEXT("10-Classic.png")};
        CaptureDemo(Screens[Stage]);
        RecordDemo(SavedReport.IsEmpty()?TEXT("REPORT FAIL"):TEXT("REPORT SAVED"));
        ++ReportCheck;
        return true;
    }
    if(FScreenshotRequest::IsScreenshotRequested())return true;
    Handle(EKeys::Escape);
    if(Stage==1)Handle(EKeys::Escape);
    ++ReportCheck;
    return true;
}

void FHarbor::PaintDemo(AFlowHUD& H,UCanvas& Canvas) const
{
    if(Demo==EDemo::Off || Page==EPage::Report)return;
    const float K=FMath::Min(Canvas.SizeX/1440.f,Canvas.SizeY/810.f);
    const float X=Canvas.SizeX*.5f+(Showing()?-65:-326)*K;
    const float Y=Showing()?Canvas.SizeY*.5f+86*K:Canvas.SizeY-118*K;
    const FLinearColor Hue=Demo==EDemo::Error?FLinearColor(1,.46f,.14f):FLinearColor(.24f,.94f,.87f);
    H.DrawRect(FLinearColor(.002f,.014f,.033f,.96f),X,Y,652*K,45*K);
    H.DrawRect(Hue,X,Y,4*K,45*K);
    FSlateFontInfo Font(GEngine->GetLargeFont(),FMath::Max(9,FMath::RoundToInt(12*K)));
    FCanvasTextItem Caption(FVector2D(X+18*K,Y+11*K),FText::FromString(DemoMessage),Font,Hue);
    FCanvasTextItem Hint(FVector2D(X+528*K,Y+11*K),FText::FromString(TEXT("Esc   Ukončit")),Font,FLinearColor::White);
    Canvas.DrawItem(Caption);
    Canvas.DrawItem(Hint);
}
