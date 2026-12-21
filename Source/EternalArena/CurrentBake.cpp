// Editor-only source for the five cooked White Current materials. No map write.
#if WITH_EDITOR
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionSceneDepth.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"

namespace
{
bool CurrentMaterial(const FString& Name, bool Refresh)
{
    const FString Root=FPaths::ProjectDir()/TEXT("Tools/WhiteCurrent");
    FString Common,Program;
    if (!FFileHelper::LoadFileToString(Common,*(Root/TEXT("Noise.hlsl"))) ||
        !FFileHelper::LoadFileToString(Program,*(Root/(Name+TEXT(".hlsl"))))) return false;
    const bool Lit=Name==TEXT("Shell"), Water=Name==TEXT("Lagoon"), Glass=Name==TEXT("Glass");
    const FString Asset=TEXT("M_Current")+Name, Path=TEXT("/Game/Art/")+Asset;
    const FString Label=TEXT("Priliv.D.")+Name;
    UMaterial* M=nullptr;
    UMaterialExpressionCustom* H=nullptr;
    if (FPackageName::DoesPackageExist(Path))
    {
        if (!Refresh) return false;
        M=LoadObject<UMaterial>(nullptr,*(Path+TEXT(".")+Asset));
        if (!M) return false;
        for (UMaterialExpression* Expr:M->GetExpressions())
            if (auto* Node=Cast<UMaterialExpressionCustom>(Expr);Node && Node->Description==Label) H=Node;
        if (!H) return false; // Do not touch unrelated materials.
        M->GetOutermost()->FullyLoad();
        M->PreEditChange(nullptr);
    }
    else
    {
        auto* Package=CreatePackage(*Path);
        M=NewObject<UMaterial>(Package,*Asset,RF_Public|RF_Standalone);
        M->SetShadingModel(Lit?MSM_DefaultLit:MSM_Unlit);
        M->bTangentSpaceNormal=false;
        if (Water || Glass)
        {
            M->BlendMode=BLEND_Translucent;
            M->TwoSided=true;
        }
        H=NewObject<UMaterialExpressionCustom>(M);
        H->Description=Label;
        H->Inputs.Reset();
        H->OutputType=CMOT_Float3;
        M->GetExpressionCollection().AddExpression(H);
        auto In=[&](const TCHAR* Pin, UMaterialExpression* Expr,int32 Output=0)
        {
            M->GetExpressionCollection().AddExpression(Expr);
            Expr->MaterialExpressionEditorX=-730;
            Expr->MaterialExpressionEditorY=H->Inputs.Num()*150;
            auto& Slot=H->Inputs.AddDefaulted_GetRef();
            Slot.InputName=FName(Pin);
            Slot.Input.Connect(Output,Expr);
        };
        auto Out=[&](const TCHAR* Pin, ECustomMaterialOutputType Type)
        {
            auto& Slot=H->AdditionalOutputs.AddDefaulted_GetRef();
            Slot.OutputName=FName(Pin);
            Slot.OutputType=Type;
        };
        In(TEXT("WorldCm"),NewObject<UMaterialExpressionWorldPosition>(M));
        In(TEXT("EyeDir"),NewObject<UMaterialExpressionCameraVectorWS>(M));
        In(TEXT("Sec"),NewObject<UMaterialExpressionTime>(M));
        if (Lit)
        {
            In(TEXT("Paint"),NewObject<UMaterialExpressionVertexColor>(M));
            In(TEXT("Kind"),NewObject<UMaterialExpressionVertexColor>(M),4);
            In(TEXT("Basis"),NewObject<UMaterialExpressionVertexNormalWS>(M));
            auto* Flood=NewObject<UMaterialExpressionScalarParameter>(M);
            Flood->ParameterName=TEXT("FloodCm");
            In(TEXT("FloodCm"),Flood);
            Out(TEXT("AmbientFill"),CMOT_Float3);
            Out(TEXT("Grain"),CMOT_Float1);
            Out(TEXT("Conduct"),CMOT_Float1);
            Out(TEXT("BumpWS"),CMOT_Float3);
        }
        if (Water)
        {
            In(TEXT("OpaqueDepth"),NewObject<UMaterialExpressionSceneDepth>(M));
            In(TEXT("SurfaceDepth"),NewObject<UMaterialExpressionPixelDepth>(M));
        }
        if (Water || Glass) Out(TEXT("Coverage"),CMOT_Float1);
        H->RebuildOutputs();
        H->MaterialExpressionEditorX=-360;
        auto* D=M->GetEditorOnlyData();
        D->EmissiveColor.Connect(Lit?1:0,H);
        if (Lit)
        {
            D->BaseColor.Connect(0,H);
            D->Roughness.Connect(2,H);
            D->Metallic.Connect(3,H);
            D->Normal.Connect(4,H);
        }
        if (Water || Glass) D->Opacity.Connect(1,H);
        FAssetRegistryModule::AssetCreated(M);
    }
    if(Water && !H->Inputs.ContainsByPredicate([](const auto& Slot){return Slot.InputName==TEXT("FlowSign");}))
    {
        auto* Dir=NewObject<UMaterialExpressionScalarParameter>(M);
        Dir->ParameterName=TEXT("FlowSign");
        M->GetExpressionCollection().AddExpression(Dir);
        auto& Value=H->Inputs.AddDefaulted_GetRef();
        Value.InputName=TEXT("FlowSign");
        Value.Input.Connect(0,Dir);
    }
    H->Code=Common+TEXT("\n")+Program;
    M->PostEditChange();
    const auto Filename=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(M->GetOutermost(),M,*Filename,Save);
}
}

int32 BakeWhiteCurrent(bool Refresh)
{
    for (const TCHAR* Name:{TEXT("Shell"),TEXT("Lagoon"),TEXT("Sky"),TEXT("Ocean"),TEXT("Glass")})
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("TidalOnly")) && FCString::Strcmp(Name,TEXT("Lagoon")) && FCString::Strcmp(Name,TEXT("Shell")))continue;
        if (!CurrentMaterial(Name,Refresh))
        {
            UE_LOG(LogTemp,Error,TEXT("WHITE: material not written: %s"),Name);
            return 5;
        }
        UE_LOG(LogTemp,Display,TEXT("WHITE: saved %s"),Name);
    }
    return 0;
}
#endif
