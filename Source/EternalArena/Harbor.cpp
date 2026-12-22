#include "Harbor.h"
#include "MatchSignals.h"
#include "Practice.h"
#include "PrilivArena.h"
#include "GameFramework/PlayerController.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
#include "Camera/CameraComponent.h"

using namespace Tide;

FHarbor::FHarbor(ARunner& In) : R(In)
{
    Settings.Load();
    ChoosePage(EPage::Home);
    LaunchDemo();
    if(Demo!=EDemo::Off)return;
#if !UE_BUILD_SHIPPING
    const auto* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("unattended")) && FParse::Param(Args,TEXT("MenuCheck")))
    {
        Guest=FParse::Param(Args,TEXT("MenuGuest"));
        Paired=FParse::Param(Args,TEXT("MenuPair"));
        Test=Guest?85:80;
        FString Root;
        if(FParse::Param(Args,TEXT("OptionTrial")) && FParse::Value(Args,TEXT("UserDir="),Root))
            Test=FParse::Param(Args,TEXT("ReadOptions"))?70:50;
        if(FParse::Param(Args,TEXT("PresentationTrial")) && FParse::Param(Args,TEXT("NoSound")) &&
           FParse::Param(Args,TEXT("RenderOffscreen")) && FParse::Value(Args,TEXT("UserDir="),Root))
            Test=200;
        if(Test==50 && FParse::Param(Args,TEXT("CompatTrial")) && FParse::Param(Args,TEXT("NoSound")) &&
           FParse::Param(Args,TEXT("RenderOffscreen"))) Test=240;
        FParse::Value(Args,TEXT("DuelShots="),Shots);
        FParse::Value(Args,TEXT("DuelPort="),Port);
        Due=.7;
    }
    int ReviewPort=0;
    if(FParse::Param(Args,TEXT("unattended")) && FParse::Param(Args,TEXT("NoSound")) &&
       FParse::Param(Args,TEXT("PrilivReview")) && FParse::Param(Args,TEXT("ReviewHost")) &&
       FParse::Value(Args,TEXT("DuelPort="),ReviewPort) && ReviewPort>=1024 && ReviewPort<=65535)
    {
        Port=ReviewPort; Bots=7; Teams=false; Cycling=true; Tab=0;
        Begin();
    }
#endif
}

void FHarbor::Close()
{
    if (R.Duel) R.Duel->ClearView();
    R.Duel.Reset();
    Host.Reset();
    Shared.Reset();
    Room.Reset();
    R.Detail=R.Help=false;
}

void FHarbor::ChoosePage(EPage To)
{
    if(To==EPage::Game && (Page==EPage::Home || InSetup()))SampleCount=NextSample=0;
    LastSample=0;
    Page=To;
    Targets.Reset();
    Hover=-1;
    UsingMouse=false;
    Note.Reset();
    Details=false;
    R.Detail=R.Help=false;
    Drag=Capture=-1;
    Focus=To==EPage::Leave?Back:To==EPage::Home?Quick:To==EPage::Options?Section:
        To==EPage::Video || To==EPage::Confirm?Return:Start;
    auto* PC=Cast<APlayerController>(R.GetController());
    if (PC)
    {
        PC->FlushPressedKeys();
        PC->bShowMouseCursor=Showing();
        if (Showing()) PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        else PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
    if (To==EPage::Home)
    {
        Close();
        R.Select(0);
        R.TrailsOn=false;
        R.Plant->ShowTrails(false);
        R.Plant->TrainingMarks(false);
        R.Pos=FVector(-3820,1742,563);
        R.SetActorLocation(R.Pos);
        R.Look=FRotator(-9,29,0);
        if (PC) PC->SetControlRotation(R.Look);
    }
    UE_LOG(LogTemp,Display,TEXT("MENU page=%d"),int(To));
}

void FHarbor::ConfigureNetwork()
{
    // Discover local addresses only after the player selects LAN. Never bind a wildcard.
    if (!Local.IsEmpty()) return;
    TArray<TSharedPtr<FInternetAddr>> Addresses;
    ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->GetLocalAdapterAddresses(Addresses);
    for (auto& Addr:Addresses)
    {
        uint32 Ip=0;
        if (Addr && PrivateAddress(Addr->ToString(false),Ip)) { Local=Addr->ToString(false); break; }
    }
}

TArray<int> FHarbor::Rows() const
{
    if(Page==EPage::Home)return {Quick,Custom,Connect,Training,OptionsRow,Exit,Map,Guide,FeedbackRow};
    if(Page==EPage::Report)
    {
        TArray<int> Items{Topic};
        if(ReportTopic!=5)Items.Add(Frequency);
        Items.Append({IncludeStats,CopyReport,SaveReport,OnlineReport,Return});
        return Items;
    }
    if(Page==EPage::HelpPage)return {Return,Training,Quick};
    if(Page==EPage::Leave)return {Back,Home,Exit,OptionsRow,FeedbackRow};
    if(Page==EPage::Confirm || Page==EPage::Video)return {Return,Approve};
    if(Page==EPage::Options)
    {
        TArray<int> Fields{Section};
        for(int I=0;I<Length();++I)Fields.Add(Setting+First()+I);
        if(!Category)Fields.Add(PicturePreset);
        Fields.Append({Apply,Default,Discard});
        return Fields;
    }
    TArray<int> List{Route,Mode};
    if (Tab!=2)
    {
        List.Add(Count);
        if (Bots) List.Add(Level);
    }
    if (Tab==1 || (Tab==2 && !LocalJoin)) List.Add(LocalIp);
    if (Tab==2 && !LocalJoin) {List.Add(Address); List.Add(Pass);}
    if (Tab!=2) List.Add(WaterMode);
    List.Append({Start,Training,Return,Map,FeedbackRow});
    return List;
}

FString* FHarbor::Field()
{
    if (Focus==LocalIp) return &Local;
    if (Focus==Address) return &Remote;
    if (Focus==Pass) return &Room;
    return nullptr;
}

void FHarbor::Digit(int D)
{
    if (auto* S=Field())
    {
        if (Replace) S->Reset();
        Replace=false;
        Note.Reset();
        if (S->Len()<(Focus==Pass?12:15)) S->AppendChar(TCHAR('0'+D));
    }
}

void FHarbor::Begin()
{
    const bool Joining=Tab==2;
    FSession S;
    S.Port=Port;
    S.Identity=Identity;
    S.Network=Tab==1 || (Joining && !LocalJoin);
    S.Local=Local;
    S.Destination=Joining?Remote:Local;
    S.Teams=Teams;
    S.Cycle=Cycling && !Joining;
    S.Bots=Bots; S.Level=Skill;
    if (S.Network)
    {
        uint32 A=0,B=0;
        if (!PrivateAddress(Local,A))
        { Note=TEXT("Zadej soukromou IPv4 tohoto počítače."); Focus=LocalIp; Replace=true; return; }
        if (!PrivateAddress(S.Destination,B) || (A>>8)!=(B>>8) || (Joining && A==B))
        { Note=TEXT("Hostitel musí mít jinou IP ve stejné síti /24."); Focus=Address; Replace=true; return; }
        if (Joining && (Room.Len()!=12 || Room[0]=='0' || !Room.IsNumeric()))
        { Note=TEXT("Zadej 12 číslic od hostitele."); Focus=Pass; Replace=true; return; }
        if (!Joining)
        {
            uint64 V=FGuid::NewGuid().A;
            V=(V<<32)|FGuid::NewGuid().B;
            S.Code=FString::Printf(TEXT("%llu"),100000000000ull+V%900000000000ull);
        }
        else S.Code=Room;
    }
    if (!Joining)
    {
        S.Host=true;
        Host=MakeShared<FDuel>(R,&S);
        if (!Host->Open)
        { Host.Reset(); Note=TEXT("Port je obsazený nebo adresa není dostupná."); return; }
        S.Host=false;
    }
    R.Select(0);
    R.Duel=MakeShared<FDuel>(R,&S);
    if (!R.Duel->Open)
    {
        ChoosePage(EPage::Home);
        Note=TEXT("Připojení se nezdařilo. Ověř místní IPv4.");
        return;
    }
    PlayingLAN=S.Network;
    if (Tab==1) Shared=Local+TEXT("    /    ")+S.Code;
    ChoosePage(EPage::Game);
    if (Host) UE_LOG(LogTemp,Display,TEXT("MENU cycle=%d"),Host->State.Cycle);
    UE_LOG(LogTemp,Display,TEXT("MENU play host=%d teams=%d bots=%d level=%d lan=%d"),Host.IsValid(),Teams,Bots,Skill,S.Network);
}

void FHarbor::Choose(int Row,int Value)
{
    Focus=Row;
    Note.Reset();
    Replace=true;
    const bool Adjusting=Value!=0 || (Page==EPage::Options && Row>=Setting);
    if(!Adjusting || Time-LastDetent>=.078)
    {
        R.Tone(Row==Back || Row==Discard || Row==Return?PrilivSignal::Back:
            Adjusting?PrilivSignal::Adjust:PrilivSignal::Select);
        if(Adjusting)LastDetent=Time;
    }
    if(Page==EPage::Report){ ReportAction(Row,Value);return; }
    if(Row==FeedbackRow){OpenReport();return;}
    if(Page==EPage::Options){ Edit(Row,Value);return; }
    if(Page==EPage::Video){ if(Row==Approve)SaveDraft();else RevertVideo();return; }
    if(Page==EPage::Confirm)
    {
        if(Row==Approve)
        {
            if(Pending==Exit) FPlatformMisc::RequestExit(false);
            else ChoosePage(EPage::Home);
        }
        else { ChoosePage(Previous);Focus=Pending; }
        return;
    }
    switch (Row)
    {
        case Guide: GuideKey();break;
        case Quick:
        {
            TGuardValue<int> KeepTab(Tab,0),KeepBots(Bots,3),KeepSkill(Skill,2);
            TGuardValue<bool> KeepTeams(Teams,true),KeepWater(Cycling,true);
            Begin(); break;
        }
        case Custom: Tab=0; ChoosePage(EPage::Setup);break;
        case Connect: Tab=2; if(!LocalJoin)ConfigureNetwork(); ChoosePage(EPage::Setup);break;
        case OptionsRow:
            Draft=R.Prefs;
            Previous=Page;
            Category=0; ChoosePage(EPage::Options);break;
        case Return: if(Page==EPage::HelpPage)GuideKey();else{ChoosePage(EPage::Home);Focus=Custom;}break;
        case Route:
            Tab=Value;
            if (Tab==1) Bots=FMath::Min(Bots,6);
            if (Tab==1 || (Tab==2 && !LocalJoin)) ConfigureNetwork();
            break;
        case Mode:
            if (Tab!=2) Teams=Value==0;
            else { LocalJoin=Value!=0; if (!LocalJoin) ConfigureNetwork(); }
            break;
        case WaterMode: Cycling=Value==1; break;
        case Count: Bots=FMath::Clamp(Bots+Value,0,Tab?6:7); break;
        case Level: Skill=FMath::Clamp(Skill+Value,1,5); break;
        case Start: Begin(); break;
        case Map: Details=!Details; break;
        case Training:
            R.TrailsOn=true; R.Plant->ShowTrails(true); R.Plant->TrainingMarks(true);
            R.Select(0); ChoosePage(EPage::Game); break;
        case Back: ChoosePage(EPage::Game); break;
        case Home: case Exit:
            if(Row==Home && !Host){ChoosePage(EPage::Home);break;}
            Previous=Page; Pending=Row; ChoosePage(EPage::Confirm);break;
    }
}

void FHarbor::GuideKey()
{
    if(Page==EPage::Home){ChoosePage(EPage::HelpPage);Focus=Return;}
    else if(Page==EPage::HelpPage){ChoosePage(EPage::Home);Focus=Guide;}
}

void FHarbor::Handle(FKey Key)
{
    UsingMouse=false;
    if (Key==EKeys::Escape)
    {
        if (R.Help) { R.Help=false; return; }
        if (Page==EPage::Report){ Choose(Return,0);return; }
        if (Page==EPage::Game) ChoosePage(EPage::Leave);
        else if (Page==EPage::Leave) ChoosePage(EPage::Game);
        else if(Page==EPage::Options)
        {
            if(Capture>=0){ Capture=-1;Note.Reset(); }
            else Choose(Discard,0);
        }
        else if(Page==EPage::Video || Page==EPage::Confirm) Choose(Return,0);
        else if(Details){Details=false;Focus=Map;}
        else if(InSetup() || Page==EPage::HelpPage)Choose(Return,0);
        else Choose(Exit,0);
        return;
    }
    if (!Showing()) return;
    const bool Select=Key==EKeys::Enter || Key==EKeys::SpaceBar;
    if (Field() && (Key==EKeys::BackSpace || Key==EKeys::Delete))
    {
        if (Replace || Key==EKeys::Delete) Field()->Reset();
        else if (!Field()->IsEmpty()) Field()->LeftChopInline(1);
        Replace=false;
        Note.Reset();
        return;
    }
    if (Field() && Focus!=Pass && (Key==EKeys::Period || Key==EKeys::Decimal || Key==EKeys::Comma))
    {
        if (Field()->Len()<15) Field()->AppendChar('.');
        Replace=false; return;
    }
    if (Key==EKeys::Up || Key==EKeys::Down || Key==EKeys::Tab || (Field() && Select))
    {
        auto List=Rows();
        int I=List.IndexOfByKey(Focus);
        Focus=List[(I+(Key==EKeys::Up?-1:1)+List.Num())%List.Num()];
        Replace=true;
        return;
    }
    int Dir=Key==EKeys::Left?-1:1;
    if (!Select && Key!=EKeys::Right && Key!=EKeys::Left) return;
    if(Focus==Topic)Choose(Topic,(ReportTopic+6+Dir)%6);
    else if(Focus==Frequency)Choose(Frequency,(ReportFrequency+3+Dir)%3);
    else if(Focus==Section)Choose(Section,(Category+4+Dir)%4);
    else if(Focus==PicturePreset)
    {
        const int I=Draft.Quality();
        Choose(PicturePreset,I<0?1:(I+3+Dir)%3);
    }
    else if(Focus>=Setting){if(Select || Category!=3)Choose(Focus,Dir);}
    else if (Focus==Route) Choose(Route,(Tab+3+Dir)%3);
    else if (Focus==Mode) Choose(Mode,Tab==2?!LocalJoin:Teams);
    else if (Focus==WaterMode) Choose(WaterMode,!Cycling);
    else if (Focus==Count || Focus==Level) Choose(Focus,Dir);
    else if (Select) Choose(Focus,0);
}

void FHarbor::Aim(float X,float Y)
{
    UsingMouse=true;
    Hover=-1;
    for (int I=0;I<Targets.Num();++I)
    {
        auto& A=Targets[I];
        if (X>=A.X && X<A.X+A.W && Y>=A.Y && Y<A.Y+A.H) Hover=I;
    }
}

void FHarbor::Click(float X,float Y)
{
    Aim(X,Y);
    if (Targets.IsValidIndex(Hover))
    {
        const auto V=Targets[Hover];
        Choose(V.Row,V.Value);
    }
}

bool FHarbor::Tick(float Dt)
{
    Time+=Dt;
    if(Page==EPage::Game)SamplePlay();
    auto* PC=CastChecked<APlayerController>(R.GetController());
    if (Page==EPage::Home && !PC->bShowMouseCursor) ChoosePage(EPage::Home);
    auto Was=Page;
#if !UE_BUILD_SHIPPING
    if (Test) Trial();
#endif
    if(Demo!=EDemo::Off)
    {
        if(PC->WasInputKeyJustPressed(EKeys::Escape))
        {
            FPlatformMisc::RequestExit(false);
            return true;
        }
        AdvanceDemo();
    }
    else if(PC->WasInputKeyJustPressed(EKeys::F8) && Capture<0 &&
        (Page==EPage::Home || InSetup() || Page==EPage::Leave || Page==EPage::Game || Page==EPage::Report))
    {
        if(Page==EPage::Report) Choose(Return,0);
        else Choose(FeedbackRow,0);
    }
    else if(Page==EPage::Video && FPlatformTime::Seconds()>=Deadline)RevertVideo();
    else if(PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))Handle(EKeys::Escape);
    else if(Capture>=0)
    {
        for(auto K:FPlayerPrefs::Choices())
            if(PC->WasInputKeyJustPressed(K)){Assign(K);break;}
    }
    else if (Showing() && Was==Page)
    {
        float X=0,Y=0;
        bool Located=PC->GetMousePosition(X,Y);
#if !UE_BUILD_SHIPPING
        if (Test && Simulated.X>=0)
        {
            Located=true;
            X=Simulated.X*Scale+OffsetX; Y=Simulated.Y*Scale+OffsetY;
        }
#endif
        if (Located)
        {
            FVector2D V((X-OffsetX)/Scale,(Y-OffsetY)/Scale);
            if (!V.Equals(Pointer,.1)) { Pointer=V; Aim(V.X,V.Y); }
            if(Drag>=0 && PC->IsInputKeyDown(EKeys::LeftMouseButton))Slide(V.X);
            else Drag=-1;
            if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))Click(V.X,V.Y);
        }
        if(Was==Page)
        {
            const FKey From[]={EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down,EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_FaceButton_Bottom};
            const FKey To[]={EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::Enter};
            for(int I=0;I<5;++I)if(PC->WasInputKeyJustPressed(From[I])){Handle(To[I]);break;}
        }
        if (Was==Page && Capture<0)
            for (auto K:{EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::Tab,EKeys::Enter,
                         EKeys::SpaceBar,EKeys::BackSpace,EKeys::Delete,EKeys::Period,EKeys::Decimal,EKeys::Comma})
                if (PC->WasInputKeyJustPressed(K)) { Handle(K); break; }
    }
    if (Was!=Page) return true;
    if (Host)
    {
        // The shared movement integrator uses the runner as scratch storage.
        // Silent server steps must never leak a trigger, camera or HUD message.
        TGuardValue<TSharedPtr<FDuel>> Role(R.Duel,Host);
        TGuardValue<double> Feedback(R.Feedback,0.);
        TGuardValue<FString> Message(R.Message,FString());
        const FVector View=R.GetActorLocation();
        Host->Tick(Dt);
        R.SetActorLocation(View);
    }
    if(Showing() && !R.Duel && Page!=EPage::Leave && (Page==EPage::Home || InSetup() || (Page==EPage::Report?(ReportFrom==EPage::Home || ReportFrom==EPage::Setup):Previous==EPage::Home)))
    {
        R.Look.Yaw=R.Steady?29:29+2*FMath::Sin(Time*.12);
        PC->SetControlRotation(R.Look);
        R.AudioFrame(Dt);
        return true;
    }
    if(Showing() && !R.Duel)R.AudioFrame(Dt);
    return Showing() && !R.Duel;
}
