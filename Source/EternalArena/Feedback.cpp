#include "Harbor.h"
#include "Practice.h"
#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

const TCHAR* FHarbor::ReportLabel(int Index)
{
    static const TCHAR* Labels[]={TEXT("Hratelnost"),TEXT("Plynulost"),TEXT("Obraz"),TEXT("Zvuk"),TEXT("Připojení"),TEXT("Námět")};
    return Labels[FMath::Clamp(Index,0,5)];
}

const TCHAR* FHarbor::FrequencyLabel(int Index)
{
    static const TCHAR* Labels[]={TEXT("Jednou"),TEXT("Občas"),TEXT("Vždy")};
    return Labels[FMath::Clamp(Index,0,2)];
}

void FHarbor::SamplePlay()
{
    const double Now=FPlatformTime::Seconds();
    if(LastSample>0 && Now>LastSample)
    {
        Intervals[NextSample]=float((Now-LastSample)*1000.);
        NextSample=(NextSample+1)%FrameCount;
        SampleCount=FMath::Min(FrameCount,SampleCount+1);
    }
    LastSample=Now;
}

void FHarbor::OpenReport()
{
    ReportFrom=Page;
    const bool InMenu=Page==EPage::Home || InSetup();
    SetupNote=InSetup()?Note:FString();
    GamePlace.Reset();
    Scene=InMenu?TEXT("Hlavní nabídka"):TEXT("Trénink");
    Situation=InMenu?TEXT("Před vstupem do hry"):TEXT("Sucho");
    if(InSetup())
    {
        Scene=Tab==2?TEXT("Připojení"):TEXT("Nový zápas");
        Situation=(Tab==1 || (Tab==2 && !LocalJoin))?TEXT("Domácí LAN"):TEXT("Na tomto PC");
        if(Tab==2)ReportTopic=4;
    }
    if(!InMenu && (!R.Duel || R.Duel->Local.Active))
    {
        const auto Point=R.Feet()*.01;
        GamePlace=FString::Printf(TEXT("Mapa XYZ (m)    %.1f / %.1f / %.1f"),Point.X,Point.Y,Point.Z);
    }
    if(R.Duel)
    {
        const auto& S=R.Duel->State;
        int Participants=0, CPUs=0;
        for(const auto& P:S.P)if(P.Active){++Participants;CPUs+=P.Bot?1:0;}
        Scene=FString::Printf(TEXT("%s / %s / hráči %d, boti %d"),
            S.Teams?TEXT("Týmy"):TEXT("Classic"),
            PlayingLAN?(Host?TEXT("host LAN"):TEXT("klient LAN")):(Host?TEXT("hostitel"):TEXT("klient")),Participants-CPUs,CPUs);
        static const TCHAR* Stages[]={TEXT("Rozcvičení"),TEXT("Odpočet"),TEXT("Start"),TEXT("Hra"),
            TEXT("Prodloužení"),TEXT("Pauza"),TEXT("Obnovení"),TEXT("Výsledky")};
        static const TCHAR* Water[]={TEXT("odliv"),TEXT("výstraha"),TEXT("vzestup"),TEXT("příliv"),TEXT("pokles")};
        const int W=FMath::Clamp(int(R.Duel->Basin.Phase(S.ActiveSteps)),0,4);
        Situation=FString::Printf(TEXT("%s %02u:%02u / %s"),Stages[FMath::Clamp(int(S.Phase),0,7)],
            S.ActiveSteps/3600,S.ActiveSteps/60%60,S.Cycle?Water[W]:TEXT("sucho"));
        if(R.Duel->Local.Active)
        {
            static const TCHAR* Arms[]={TEXT("Spona"),TEXT("Píst"),TEXT("Hřeben"),TEXT("Vřeteno")};
            Situation+=FString(TEXT(" / "))+Arms[FMath::Clamp(int(R.Duel->Local.Weapon),0,3)];
        }
    }
    FIntPoint Size=FIntPoint::ZeroValue;
    if(const auto* V=R.GetWorld()->GetGameViewport(); V && V->Viewport)Size=V->Viewport->GetSizeXY();
    VideoSummary=FString::Printf(TEXT("%s / %d × %d / %s / %s"),
        GDynamicRHI?GDynamicRHI->GetName():TEXT("RHI"),Size.X,Size.Y,FPlayerPrefs::QualityLabel(R.Prefs.Quality()),
        FApp::CanEverRenderAudio() && R.Prefs.Master?TEXT("zvuk zapnutý"):TEXT("bez zvuku"));
    Timing.Reset();
    if(!InMenu && SampleCount>=30)
    {
        TArray<float> Sorted;
        Sorted.Append(Intervals,SampleCount);
        Sorted.Sort();
        Timing=FString::Printf(TEXT("%d snímků / p95 %.1f ms / max %.1f ms"),SampleCount,
            Sorted[(SampleCount*95+99)/100-1],Sorted.Last());
    }
    SavedReport.Reset();
    ChoosePage(EPage::Report);
    Focus=Topic;
}

FString FHarbor::ReportText() const
{
    // Allow-list only. Never copy logs, hardware identifiers, addresses, room codes,
    // paths, names, account data, clipboard inputs or user-provided command lines.
    FString Body=FString::Printf(TEXT("Eternal Arena / Příliv 0.7 O / Windows x64\r\nTéma: %s\r\n"),ReportLabel(ReportTopic));
    if(ReportTopic!=5)Body+=FString(TEXT("Výskyt: "))+FrequencyLabel(ReportFrequency)+TEXT("\r\n");
    Body+=Scene+TEXT("\r\n")+Situation+TEXT("\r\n");
    if(!GamePlace.IsEmpty())Body+=GamePlace+TEXT("\r\n");
    if(WithStats)
    {
        Body+=VideoSummary+TEXT("\r\n");
        if(!Timing.IsEmpty())Body+=Timing+TEXT("\r\n");
    }
    Body+=ReportTopic==5?
        TEXT("\r\nCo bych změnil(a):\r\n\r\nProč by to pomohlo:\r\n"):
        TEXT("\r\nJak chybu vyvolat:\r\n1. \r\n2. \r\n\r\nCo se stalo:\r\n\r\nCo se mělo stát:\r\n");
    return Body;
}

void FHarbor::ReportAction(int Row,int Value)
{
    if(Row==Return)
    {
        ChoosePage(ReportFrom);
        if(Showing())Focus=FeedbackRow;
        if(InSetup())Note=SetupNote;
        return;
    }
    if(Row==Topic || Row==Frequency || Row==IncludeStats)
    {
        if(Row==Topic)ReportTopic=FMath::Clamp(Value,0,5);
        if(Row==Frequency)ReportFrequency=FMath::Clamp(Value,0,2);
        if(Row==IncludeStats)WithStats=!WithStats;
        SavedReport.Reset();
        return;
    }
    if(Row==SaveReport)
    {
        const auto Folder=FPaths::ProjectSavedDir()/TEXT("Hlaseni");
        const auto Name=FString(TEXT("Priliv-"))+FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12)+TEXT(".txt");
        if(IFileManager::Get().MakeDirectory(*Folder,true) &&
           FFileHelper::SaveStringToFile(ReportText(),*(Folder/Name),FFileHelper::EEncodingOptions::ForceUTF8,
                                        &IFileManager::Get(),FILEWRITE_NoReplaceExisting))
        {
            SavedReport=Name;
            Note=FString(TEXT("Uloženo    /    "))+Name;
        }
        else Note=TEXT("Soubor nelze uložit. Zkus Kopírovat.");
        return;
    }
    // Never touch the desktop, clipboard or browser during automated runs.
    if(FApp::IsUnattended() || FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))return;
    if(Row==CopyReport)
    {
        FPlatformApplicationMisc::ClipboardCopy(*ReportText());
        Note=TEXT("Vlož text přes Ctrl + V a doplň vlastní popis.");
    }
    if(Row==OnlineReport)
    {
        FString Error;
        FPlatformProcess::LaunchURL(TEXT("https://github.com/JendaNDT/Eternal-Arena/issues/new"),nullptr,&Error);
        Note=Error.IsEmpty()?TEXT("Na GitHubu vyplň název a popis. Odeslání je na tobě."):
                             TEXT("Prohlížeč nelze otevřít. Odkaz najdeš v Hlaseni.txt.");
    }
}
