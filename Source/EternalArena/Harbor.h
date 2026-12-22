#pragma once
#include "Duel.h"
#include "PlayerPrefs.h"

class AFlowHUD;
class UCanvas;

// The game owns one front end for the local seat. Even a solo match uses a
// separate authoritative state and a normal UDP client with its own socket.
class FHarbor
{
public:
    explicit FHarbor(ARunner& In);
    bool Showing() const { return Page!=EPage::Game; }
    bool Tick(float Dt);
    void Paint(AFlowHUD& H,UCanvas& Canvas);
    void Digit(int D);
    void Close();
    void GuideKey();
    void PaintDemo(AFlowHUD& H,UCanvas& Canvas) const;
private:
    enum class EPage { Home, Game, Leave, Setup, Options, Confirm, Video, HelpPage, Report };
    enum EChoice { Route, Mode, Count, Level, WaterMode, LocalIp, Address, Pass, Start, Training, Exit, Map, Back, Home, Quick, Custom, Connect, OptionsRow, Return, Approve, Discard, Default, Apply, Guide, Section, PicturePreset, FeedbackRow, Topic, Frequency, IncludeStats, CopyReport, SaveReport, OnlineReport, Setting=50 };
    struct FTarget { int Row, Value; float X,Y,W,H; };
    ARunner& R;
    Tide::FRules Settings;
    FGuid Identity=FGuid::NewGuid();
    TSharedPtr<FDuel> Host;
    EPage Page=EPage::Home;
    EPage Previous=EPage::Home;
    FPlayerPrefs Draft;
    int Category=0, Capture=-1, Pending=0, Drag=-1, OldMode=0;
    FIntPoint OldSize=FIntPoint::ZeroValue;
    double Deadline=0;
    bool InSetup() const { return Page==EPage::Setup; }
    void Edit(int Row,int Value);
    void SaveDraft();
    void RevertVideo();
    void Assign(FKey Key);
    void Slide(float X);
    int First() const { return Category==0?0:Category==1?7:Category==2?12:19; }
    int Length() const { return Category==1?5:Category==3?8:7; }
    int Tab=0, Focus=Quick, Bots=3, Skill=3, Port=28742;
    bool Teams=true, Cycling=true, LocalJoin=false, Details=false, Replace=false, UsingMouse=false;
    FString Local, Remote, Room, Shared, Note;
    TArray<FTarget> Targets;
    FVector2D Pointer=FVector2D(-1,-1);
    float Scale=1, OffsetX=0, OffsetY=0;
    int Hover=-1;
    double Time=0, LastDetent=-1;
    void ChoosePage(EPage To);
    void Handle(FKey K);
    void Click(float X,float Y);
    void Aim(float X,float Y);
    void Choose(int Row,int Value);
    void Begin();
    // Optional local walkthrough uses normal menu choices and client snapshots only.
    enum class EDemo : uint8 { Off, Home, Training, Quick, Team, Reset, Classic, Finish, Error };
    EDemo Demo=EDemo::Off;
    double DemoSince=0;
    bool DemoGuest=false, DemoPair=false, SawAlarm=false, SawWater=false, SawPeer=false;
    FString DemoMessage, DemoReport;
    void LaunchDemo();
    void AdvanceDemo();
    void DemoStep(EDemo Next,const TCHAR* Caption);
    bool DemoCaptured=false;
    void CaptureDemo(const TCHAR* Image);
    void RecordDemo(const FString& Label);
    // Feedback snapshots belong to the local UI. Never serialize a player or session.
    EPage ReportFrom=EPage::Home;
    int ReportTopic=0, ReportFrequency=0;
    bool WithStats=true, ReportTrial=false, PlayingLAN=false;
    FString Scene, Situation, VideoSummary, Timing, SavedReport, GamePlace, SetupNote;
    static constexpr int FrameCount=300;
    float Intervals[FrameCount]={};
    int SampleCount=0, NextSample=0;
    double LastSample=0;
    void SamplePlay();
    void OpenReport();
    void ReportAction(int Row,int Value);
    FString ReportText() const;
    static const TCHAR* ReportLabel(int Index);
    static const TCHAR* FrequencyLabel(int Index);
    bool TryReportDemo(double Age);
    int ReportCheck=0;
    void ConfigureNetwork();
    FString* Field();
    TArray<int> Rows() const;
#if !UE_BUILD_SHIPPING
    FVector2D Simulated=FVector2D(-1,-1);
    bool Guest=false, Paired=false;
    int Test=0;
    double Due=0;
    FString Shots;
    void Trial();
#endif
};
