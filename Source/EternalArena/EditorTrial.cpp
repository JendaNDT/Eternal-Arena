#include "Practice.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "PrilivArena.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrilivEditorSmoke,"EternalArena.Priliv.EditorPlay",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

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
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
