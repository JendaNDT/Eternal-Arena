#include "PrilivArena.h"
#if WITH_EDITOR
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "UObject/SavePackage.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/World.h"

namespace
{
bool WriteAsset(UObject* Object, bool Map)
{
    auto* Pkg = Object->GetOutermost();
    FAssetRegistryModule::AssetCreated(Object);
    const auto Filename = FPackageName::LongPackageNameToFilename(Pkg->GetName(),
        Map?FPackageName::GetMapPackageExtension():FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename),true);
    FSavePackageArgs Save;
    Save.TopLevelFlags = RF_Public|RF_Standalone;
    Save.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Pkg,Object,*Filename,Save);
}

UMaterial* Paint(const FString& Name, bool Glow, bool Surface=false)
{
    const FString Path = TEXT("/Game/Art/")+Name;
    if (FPackageName::DoesPackageExist(Path))
        return LoadObject<UMaterial>(nullptr,*(Path+TEXT(".")+Name));
    auto* Pkg = CreatePackage(*Path);
    auto* Mat = NewObject<UMaterial>(Pkg,*Name,RF_Public|RF_Standalone);
    Mat->SetShadingModel(Glow?MSM_Unlit:MSM_DefaultLit);
    auto* Color = NewObject<UMaterialExpressionVertexColor>(Mat);
    auto* Scale = NewObject<UMaterialExpressionMultiply>(Mat);
    Mat->GetExpressionCollection().AddExpression(Color);
    Mat->GetExpressionCollection().AddExpression(Scale);
    Scale->A.Connect(0,Color);
    Scale->ConstB = Glow?2.0f:0.38f;
    Mat->GetEditorOnlyData()->EmissiveColor.Connect(0,Scale);
    if (Surface)
    {
        Mat->BlendMode=BLEND_Translucent;
        Mat->TwoSided=true;
        Mat->GetEditorOnlyData()->Opacity.Connect(4,Color);
        Scale->ConstB=1.1f;
    }
    if (!Glow)
    {
        Mat->GetEditorOnlyData()->BaseColor.Connect(0,Color);
        Mat->GetEditorOnlyData()->Roughness.UseConstant = true;
        Mat->GetEditorOnlyData()->Roughness.Constant = .68f;
    }
    Color->MaterialExpressionEditorX=-560;
    Scale->MaterialExpressionEditorX=-290;
    Scale->MaterialExpressionEditorY=180;
    Mat->PostEditChange();
    return WriteAsset(Mat,false)?Mat:nullptr;
}
}
#endif

int32 UMakePrilivCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    if (FParse::Param(*Params,TEXT("WhiteCurrent")))
    {
        extern int32 BakeWhiteCurrent(bool Refresh);
        return BakeWhiteCurrent(FParse::Param(*Params,TEXT("RefreshWhite")));
    }
    if (FParse::Param(*Params,TEXT("WaterOnly")))
        return Paint(TEXT("M_Tide"),true,true)?0:4;
    FString Manifest;
    if (!FFileHelper::LoadFileToString(Manifest,*(FPaths::ProjectDir()/TEXT("Generated/Priliv.ue.json"))))
        return 2;
    const FString Map = TEXT("/Game/Maps/L_Priliv");
    if (FPackageName::DoesPackageExist(Map) && !FParse::Param(*Params,TEXT("ReplacePriliv")))
        return 3;
    auto* Metal = Paint(TEXT("M_Alloy"),false);
    auto* Glow = Paint(TEXT("M_Signal"),true);
    if (!Metal||!Glow) return 4;
    auto* Pkg = CreatePackage(*Map);
    Pkg->MarkAsFullyLoaded();
    auto* World = UWorld::CreateWorld(EWorldType::Editor,false,FName(TEXT("L_Priliv")),Pkg,true);
    World->SetFlags(RF_Public|RF_Standalone);
    auto* Arena = World->SpawnActor<APrilivArena>();
    Arena->Manifest = MoveTemp(Manifest);
    Arena->Metal = Metal;
    Arena->Beam = Glow;
    Arena->SetActorLabel(TEXT("Příliv / Elektrárna"));
    World->SpawnActor<APlayerStart>(FVector(-900,300,500),FRotator(0,90,0));
    const bool OK = WriteAsset(World,true);
    UE_LOG(LogTemp,Display,TEXT("PRILIV BAKE %d"),int(OK));
    World->DestroyWorld(false);
    return OK?0:5;
#else
    return 1;
#endif
}
