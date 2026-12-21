#include "Practice.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "PrilivArena.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrilivEditorSmoke,"EternalArena.Priliv.EditorPlay",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// Exercise the actual Slate routing before PlayerController, including editor shortcuts.
class FPrilivKeysInPlay final : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;
    int32 Index=0;
    int32 SentAt=-1;
    double Deadline=0;
public:
    explicit FPrilivKeysInPlay(FAutomationTestBase* InTest) : Test(InTest) {}
    bool Update() override
    {
        UWorld* W=GEditor->PlayWorld;
        auto* PC=W?W->GetFirstPlayerController():nullptr;
        auto* Player=PC?Cast<ARunner>(PC->GetPawn()):nullptr;
        UGameViewportClient* Game=W?W->GetGameViewport():nullptr;
        auto View=Game?Game->GetGameViewportWidget():nullptr;
        if (!Player || !View) {Test->AddError(TEXT("Missing PIE viewport"));return true;}
        auto& Slate=FSlateApplication::Get();
        if (SentAt<0 && Index==0) Slate.SetKeyboardFocus(View);
        if (Slate.GetUserFocusedWidget(0)!=View)
        {
            Test->AddError(TEXT("PIE keyboard focus lost"));
            return true;
        }
        struct FStroke {uint32 Code,Character;};
        static constexpr FStroke Others[]={
            {0x70,0},{'H','H'},{'H','H'},{0x70,0},{9,0},{9,0},{'L','L'},{'L','L'},
            {0x6B,0},{0x6D,0},{0xBB,'='},{0xBD,'-'},{'R','R'}
        };
        const int32 Slot=Index%9;
        const int32 Extra=Index-27;
        const FStroke Stroke=Index<9?FStroke{uint32('1'+Slot),uint32(TEXT("+ěščřžýáí")[Slot])}:
            Index<18?FStroke{uint32(0x61+Slot),uint32('1'+Slot)}:
            Index<27?FStroke{uint32('1'+Slot),uint32('1'+Slot)}:Others[Extra];
        if (SentAt<0)
        {
            if (Index==0) Player->Select(8);
            const FKey Key=FInputKeyManager::Get().GetKeyFromCodes(Stroke.Code,Stroke.Character);
            auto Event=[&](bool Repeat){return FKeyEvent(Key,FModifierKeysState(),0u,Repeat,Stroke.Character,Stroke.Code);};
            SentAt=Player->Frames;
            Deadline=FPlatformTime::Seconds()+3.;
            Slate.ProcessKeyDownEvent(Event(false));
            if (Extra==0) Slate.ProcessKeyDownEvent(Event(true));
            Slate.ProcessKeyUpEvent(Event(false));
            return false;
        }
        if (Player->Frames<SentAt+2)
        {
            if (FPlatformTime::Seconds()<Deadline) return false;
            Test->AddError(TEXT("PIE stalled during keyboard check"));
            return true;
        }
        bool OK=false;
        if (Index<27) OK=Player->IndexNow==Slot;
        else if (Extra<4) OK=Player->Help==(Extra%2==0);
        else if (Extra<6) OK=Player->Detail==(Extra==4);
        else if (Extra<8) OK=Player->TrailsOn==(Extra==7);
        else if (Extra<12) OK=FMath::IsNearlyEqual(Player->Sensitivity,Extra%2==0?.052:.048,1.e-6);
        else OK=Player->Clock<.5 && Player->IndexNow==8 && Player->HP==100;
        Test->TestTrue(FString::Printf(TEXT("PIE key %d, VK %02x, char U+%04x"),Index,Stroke.Code,Stroke.Character),OK);
        SentAt=-1;
        if (++Index<27+int32(UE_ARRAY_COUNT(Others))) return false;
        UE_LOG(LogTemp,Display,TEXT("PRILIV PIE keyboard: %d checks"),Index);
        return true;
    }
};

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FPrilivCheckPlay,FAutomationTestBase*,Test);
bool FPrilivCheckPlay::Update()
{
    UWorld* W=GEditor->PlayWorld;
    if (!W) {Test->AddError(TEXT("No PIE world")); return true;}
    ARunner* Player=Cast<ARunner>(W->GetFirstPlayerController()?W->GetFirstPlayerController()->GetPawn():nullptr);
    if (!Player || !Player->Plant)
    {
        Test->AddError(TEXT("No live runner in PIE"));
        return true;
    }
    Test->TestEqual(TEXT("PIE body count"),Player->Plant->BodyCount,37);
    Test->TestTrue(TEXT("Spawn above deck"),Player->Grounded && FMath::Abs(Player->Feet().Z-400)<1);
    Player->Select(6);
    Player->FireDown();
    Player->Advance(1.11,FVector::ZeroVector,false);
    Test->TestTrue(TEXT("W3 reached in PIE"),Player->Grounded && Player->Ammo==6 && FMath::Abs(Player->Feet().Z-800)<1);
    return true;
}
bool FPrilivEditorSmoke::RunTest(const FString& Parameters)
{
    UWorld* W=GEditor->GetEditorWorldContext().World();
    if (!W || W->GetMapName()!=TEXT("L_Priliv") || GEditor->PlayWorld)
    {
        AddError(TEXT("Open L_Priliv with Play stopped."));
        return false;
    }
    TActorIterator<APrilivArena> It(W);
    if (!It || It->BodyCount!=37) { AddError(TEXT("No editor geometry")); return false; }
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
    ADD_LATENT_AUTOMATION_COMMAND(FPrilivCheckPlay(this));
    ADD_LATENT_AUTOMATION_COMMAND(FPrilivKeysInPlay(this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
