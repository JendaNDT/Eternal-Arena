#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

// Local presentation/input only. Nothing here participates in a server move.
struct FPlayerPrefs
{
    enum Action { Ahead, Left, Behind, Right, Jump, Fire, Alt, Cycle, Total };
    FKey Keys[Total]={EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::SpaceBar,
                      EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::Q};
    int Window=0, Size=0, Limit=5, Sync=0, Render=100, AA=2, Shadows=2;
    int Master=10, Effects=10, Surround=10, Warnings=8, QuietView=0;
    int Mouse=12, Reverse=0, Angle=105, Mark=0, Tint=0, ReticleScale=100, Frames=0;
    static constexpr int Caps[]={60,90,120,144,165,240,360,0};
    static const TArray<FKey>& Choices();
    static FString KeyName(FKey Key);
    static FIntPoint Resolution(int Index);
    FLinearColor Color() const;
    FString MoveKeys() const;
    void Adjust(int Index,int Dir);
    FString Value(int Index) const;
    void Decode(const FString& Text);
    FString Encode() const;
    void SetQuality(int Id);
    int Quality() const;
    static const TCHAR* QualityLabel(int Id);
    void ApplyGraphics() const;
    static void Resize(FIntPoint Size,int Mode);
    static bool DisplayOverride();
    static bool Enabled();
    static FString File();
    bool Save() const;
};
