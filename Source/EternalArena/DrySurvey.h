#pragma once
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
// Isolated -unattended -DuelJoin -DrySurvey=<job directory> in a development game.
struct FDrySurvey
{
    explicit FDrySurvey(const FString& Path) : Folder(Path) {}
    void Tick(class FDuel& D);
private:
    struct FView { FString Id; FVector Center; FRotator Rotation; };
    FString Folder;
    TArray<FView> Views;
    int Frame=0;
    void Measure(FDuel& D);
    void Run(FDuel& D,const TSharedPtr<FJsonObject>& Job);
    void Depth(FDuel& D,const FView& View);
};
#endif
