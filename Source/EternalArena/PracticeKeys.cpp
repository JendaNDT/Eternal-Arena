#include "Practice.h"
#include "Duel.h"
#include "Harbor.h"
#include "PrilivArena.h"
#include "Components/InputComponent.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"

namespace
{
    // Resolve EKeys only after InputCore has been initialized, including monolithic builds.
    struct FStartKeys
    {
        FKey Row[9]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
                     EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        FKey Pad[9]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,
                     EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    };
    const FStartKeys& Starts()
    {
        static const FStartKeys Keys;
        return Keys;
    }

    // Only the focused game viewport may claim a shortcut before editor plugins.
    class FPracticeViewportKeys final : public IInputProcessor
    {
        TWeakObjectPtr<ARunner> Owner;
    public:
        explicit FPracticeViewportKeys(ARunner* Runner) : Owner(Runner) {}
        void Tick(float, FSlateApplication&, TSharedRef<ICursor>) override {}
        const TCHAR* GetDebugName() const override { return TEXT("PrilivViewportKeys"); }

        bool HandleKeyDownEvent(FSlateApplication& App,const FKeyEvent& Event) override
        {
            if (Event.IsControlDown() || Event.IsAltDown() || Event.IsCommandDown()) return false;
            FKey Key=Event.GetKey();
            const bool HelpKey=Key==EKeys::F1 && !Event.IsShiftDown();
            // Windows retains VK_1..VK_9 when the printed character is +, ě, š, č, ř, ž, ý, á or í.
#if PLATFORM_WINDOWS
            const uint32 Code=Event.GetKeyCode();
            if (Code>='1' && Code<='9') Key=Starts().Row[Code-'1'];
            else if (Code=='0' && Owner.IsValid() && Owner->InMenu()) Key=EKeys::Zero;
            else if (!HelpKey) return false;
#else
            if (!HelpKey) return false;
#endif
            ARunner* R=Owner.Get();
            if (!R || !R->Plant || !R->IsLocallyControlled() || !R->GetWorld()) return false;
            UGameViewportClient* Game=R->GetWorld()->GetGameViewport();
            if (!Game || Game->IgnoreInput() || (Game->ViewportConsole && Game->ViewportConsole->ConsoleActive())
                || App.GetActiveModalWindow().IsValid()) return false;
            auto View=Game->GetGameViewportWidget();
            if (!View || App.GetUserFocusedWidget(Event.GetUserIndex())!=View) return false;
            if (!Event.IsRepeat()) R->Shortcut(Key);
            return true;
        }
    };
}

void ARunner::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    for(FKey Key:FPlayerPrefs::Choices())Input->BindKey(Key,IE_Pressed,this,&ARunner::Shortcut);
    Input->BindKey(EKeys::R,IE_Pressed,this,&ARunner::ResetRun);
    for (FKey Key : {EKeys::Zero,EKeys::NumPadZero}) Input->BindKey(Key,IE_Pressed,this,&ARunner::Shortcut);
    for (FKey Key : Starts().Row) Input->BindKey(Key,IE_Pressed,this,&ARunner::Shortcut);
    for (FKey Key : Starts().Pad) Input->BindKey(Key,IE_Pressed,this,&ARunner::Shortcut);
    for (FKey Key : {EKeys::F1,EKeys::H,EKeys::Tab,EKeys::L,EKeys::Equals,EKeys::Hyphen,EKeys::Add,EKeys::Subtract})
        Input->BindKey(Key,IE_Pressed,this,&ARunner::Shortcut);
    if (!ViewportKeys && FSlateApplication::IsInitialized())
    {
        ViewportKeys=MakeShared<FPracticeViewportKeys>(this);
        FSlateApplication::Get().RegisterInputPreProcessor(ViewportKeys,EInputPreProcessorType::PreGame);
    }
}

void ARunner::EndPlay(const EEndPlayReason::Type Reason)
{
    if (ViewportKeys && FSlateApplication::IsInitialized())
        FSlateApplication::Get().UnregisterInputPreProcessor(ViewportKeys);
    AudioEnd();
    if (Menu) Menu->Close();
    Menu.Reset();
    Duel.Reset();
    ViewportKeys.Reset();
    Super::EndPlay(Reason);
}

void ARunner::Shortcut(FKey Key)
{
    if (!Plant) return;
    const auto& Keys=Starts();
    if (InMenu())
    {
        if(Key==EKeys::F1 || Key==EKeys::H)Menu->GuideKey();
        if (Key==EKeys::Zero || Key==EKeys::NumPadZero) Menu->Digit(0);
        for (int I=0;I<9;++I) if (Key==Keys.Row[I] || Key==Keys.Pad[I]) Menu->Digit(I+1);
        return;
    }
    if(Key==Prefs.Keys[FPlayerPrefs::Jump]){ JumpDown();return; }
    if(Key==Prefs.Keys[FPlayerPrefs::Alt]){ FireDown();return; }
    for (int32 I=0; I<UE_ARRAY_COUNT(Keys.Row); ++I)
        if (Key==Keys.Row[I] || Key==Keys.Pad[I]) {
            if (!Duel) Select(I);
            else if (I<4) Duel->Choose(I);
            return;
        }
    if (Key==EKeys::F1 || Key==EKeys::H) Help=!Help;
    else if (Key==EKeys::Tab) Detail=!Detail;
    else if (Key==EKeys::L)
    {
        TrailsOn=!TrailsOn;
        Plant->ShowTrails(TrailsOn);
        Feedback=1.; Message=TrailsOn?TEXT("Trasy zapnuté"):TEXT("Trasy vypnuté");
    }
    else if (Key==EKeys::Equals || Key==EKeys::Add || Key==EKeys::Hyphen || Key==EKeys::Subtract)
    {
        const bool Increase=Key==EKeys::Equals || Key==EKeys::Add;
        Sensitivity=FMath::Clamp(Sensitivity+(Increase?.004:-.004),.008,.16);
        SaveOptions();
        Message=FString::Printf(TEXT("Citlivost    %.3f"),Sensitivity);
        Feedback=1.2;
    }
}
