#include "PlayerPrefs.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

const TArray<FKey>& FPlayerPrefs::Choices()
{
    static const TArray<FKey> Allowed={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,
        EKeys::I,EKeys::J,EKeys::K,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::S,EKeys::T,
        EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z,EKeys::SpaceBar,EKeys::LeftShift,
        EKeys::LeftControl,EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::LeftMouseButton,
        EKeys::RightMouseButton,EKeys::MiddleMouseButton,EKeys::ThumbMouseButton,EKeys::ThumbMouseButton2};
    return Allowed;
}
FString FPlayerPrefs::KeyName(FKey K)
{
    if(K==EKeys::SpaceBar) return TEXT("Mezerník");
    if(K==EKeys::LeftControl) return TEXT("L Ctrl");
    if(K==EKeys::LeftShift) return TEXT("L Shift");
    if(K==EKeys::Up) return TEXT("↑");
    if(K==EKeys::Down) return TEXT("↓");
    if(K==EKeys::Left) return TEXT("←");
    if(K==EKeys::Right) return TEXT("→");
    if(K==EKeys::LeftMouseButton) return TEXT("Myš 1");
    if(K==EKeys::RightMouseButton) return TEXT("Myš 2");
    if(K==EKeys::MiddleMouseButton) return TEXT("Myš 3");
    if(K==EKeys::ThumbMouseButton) return TEXT("Myš 4");
    if(K==EKeys::ThumbMouseButton2) return TEXT("Myš 5");
    return K.ToString();
}
FString FPlayerPrefs::MoveKeys() const
{
    FString Move;
    for(int I=0;I<4;++I)
    {
        const auto Name=KeyName(Keys[I]);
        if(Name.Len()>1) return TEXT("Pohyb");
        Move+=Name;
    }
    return Move;
}
FLinearColor FPlayerPrefs::Color() const
{
    static const FLinearColor Paint[]={{.94f,.99f,1},{.01f,1,.84f},{1,.76f,.04f},{1,.085f,.41f}};
    return Paint[Tint];
}
FIntPoint FPlayerPrefs::Resolution(int Index)
{
    static const FIntPoint Presets[]={{0,0},{960,540},{1280,720},{1600,900},{1920,1080},
        {1920,1200},{2560,1440},{3440,1440},{3840,2160}};
    return Presets[Index];
}

namespace
{
struct FOption {const TCHAR* Id; int FPlayerPrefs::* Member; int Min,Max,Step=1;};
const FOption Table[]={
    {TEXT("Window"),&FPlayerPrefs::Window,0,2},{TEXT("Size"),&FPlayerPrefs::Size,0,8},
    {TEXT("Limit"),&FPlayerPrefs::Limit,0,7},{TEXT("Sync"),&FPlayerPrefs::Sync,0,1},
    {TEXT("Render"),&FPlayerPrefs::Render,60,100,5},{TEXT("AA"),&FPlayerPrefs::AA,0,2},
    {TEXT("Shadows"),&FPlayerPrefs::Shadows,0,2},{TEXT("Master"),&FPlayerPrefs::Master,0,10},
    {TEXT("Effects"),&FPlayerPrefs::Effects,0,10},{TEXT("Surround"),&FPlayerPrefs::Surround,0,10},
    {TEXT("Warning"),&FPlayerPrefs::Warnings,0,10},{TEXT("Gentle"),&FPlayerPrefs::QuietView,0,1},
    {TEXT("Mouse"),&FPlayerPrefs::Mouse,2,40},{TEXT("Reverse"),&FPlayerPrefs::Reverse,0,1},
    {TEXT("Fov"),&FPlayerPrefs::Angle,90,115,5},{TEXT("Mark"),&FPlayerPrefs::Mark,0,2},
    {TEXT("Tint"),&FPlayerPrefs::Tint,0,3},{TEXT("ReticleScale"),&FPlayerPrefs::ReticleScale,75,150,25},
    {TEXT("Frames"),&FPlayerPrefs::Frames,0,1}
};
}
void FPlayerPrefs::Decode(const FString& Text)
{
    *this=FPlayerPrefs{};
    TArray<FString> Lines;
    Text.ParseIntoArrayLines(Lines);
    TMap<FString,FString> Fields;
    for(const FString& L:Lines)
    {
        FString Name,Value;
        if(L.Split(TEXT("="),&Name,&Value))Fields.Add(Name.TrimStartAndEnd(),Value.TrimStartAndEnd());
    }
    for(const auto& Field:Table)
    {
        const auto* V=Fields.Find(Field.Id);
        if(!V || V->IsEmpty() || V->Len()>3 || !V->IsNumeric())continue;
        int N=FCString::Atoi(**V);
        if(FString::FromInt(N)==*V && N>=Field.Min && N<=Field.Max && (N-Field.Min)%Field.Step==0)
            this->*Field.Member=N;
    }
    TArray<FKey> Next;
    for(int I=0;I<Total;++I)
    {
        auto Id=Fields.FindRef(FString::Printf(TEXT("Bind%d"),I));
        auto* Key=Choices().FindByPredicate([&](FKey K){return K.ToString()==Id;});
        if(!Key || Next.Contains(*Key))return; // reject a partial or conflicting key set
        Next.Add(*Key);
    }
    for(int I=0;I<Total;++I)Keys[I]=Next[I];
}
FString FPlayerPrefs::Encode() const
{
    FString Data=TEXT("[Priliv]\n");
    for(const auto& Field:Table)Data+=FString::Printf(TEXT("%s=%d\n"),Field.Id,this->*Field.Member);
    for(int I=0;I<Total;++I)Data+=FString::Printf(TEXT("Bind%d=%s\n"),I,*Keys[I].ToString());
    return Data;
}
bool FPlayerPrefs::Enabled()
{
    const TCHAR* Args=FCommandLine::Get();
    FString Root;
    if(FParse::Param(Args,TEXT("PrilivDemo")) && FParse::Param(Args,TEXT("NoSound")))return false;
    return !FParse::Param(Args,TEXT("unattended")) ||
        (FParse::Param(Args,TEXT("OptionTrial")) && FParse::Value(Args,TEXT("UserDir="),Root));
}
FString FPlayerPrefs::File(){return FPaths::ProjectSavedDir()/TEXT("Priliv-player.ini");}
bool FPlayerPrefs::Save() const
{
    if(!Enabled())return true;
    const auto Dest=File(),Tmp=Dest+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".tmp");
    if(!FFileHelper::SaveStringToFile(Encode(),*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return false;
    if(IFileManager::Get().Move(*Dest,*Tmp,true,false,false,true))return true;
    IFileManager::Get().Delete(*Tmp);
    return false;
}
// A preset only edits scene quality and frame pacing. Window, sync,
// accessibility and all input preferences remain independent.
void FPlayerPrefs::SetQuality(int Id)
{
    static constexpr int Limits[]={0,2,5};
    Id=FMath::Clamp(Id,0,2);
    Limit=Limits[Id]; Render=70+15*Id; Shadows=Id; AA=Id==2?2:1;
}
int FPlayerPrefs::Quality() const
{
    FPlayerPrefs Trial;
    for(int I=0;I<3;++I)
    {
        Trial.SetQuality(I);
        if(Trial.Limit==Limit && Trial.Render==Render && Trial.Shadows==Shadows && Trial.AA==AA)return I;
    }
    return -1;
}
const TCHAR* FPlayerPrefs::QualityLabel(int Id)
{
    return Id==0?TEXT("Úsporný"):Id==1?TEXT("Vyvážený"):Id==2?TEXT("Plný"):TEXT("Vlastní");
}
void FPlayerPrefs::ApplyGraphics() const
{
    auto Set=[](const TCHAR* Id,int N)
    {
        if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Id))Var->Set(N,ECVF_SetByConsole);
    };
    Set(TEXT("t.MaxFPS"),Caps[Limit]);
    Set(TEXT("r.VSync"),Sync);
    Set(TEXT("r.ScreenPercentage"),Render);
    Set(TEXT("r.AntiAliasingMethod"),AA);
    Set(TEXT("r.ShadowQuality"),Shadows==2?5:Shadows==1?3:0);
}
bool FPlayerPrefs::DisplayOverride()
{
    const TCHAR* Args=FCommandLine::Get();
    return FParse::Param(Args,TEXT("windowed")) || FParse::Param(Args,TEXT("fullscreen")) ||
        FParse::Param(Args,TEXT("RenderOffscreen")) || FParse::Param(Args,TEXT("SafeVideo")) ||
        FParse::Param(Args,TEXT("unattended")) || FParse::Param(Args,TEXT("ForceRes"));
}
void FPlayerPrefs::Resize(FIntPoint Size,int Mode)
{
    // Do not touch the user's desktop resolution or the editor viewport.
    if(!GEngine || GIsEditor || FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))return;
    if(auto* Settings=GEngine->GetGameUserSettings())
    {
        const auto Desktop=Settings->GetDesktopResolution();
        if(Mode==1 && Desktop.X>640 && Desktop.Y>400)
        {
            const FIntPoint Fit(FMath::Max(640,Desktop.X-32),FMath::Max(360,Desktop.Y-90));
            if(Size.X<=0 || Size.Y<=0)Size=FIntPoint(1280,720);
            const float Factor=FMath::Min(1.f,FMath::Min(float(Fit.X)/Size.X,float(Fit.Y)/Size.Y));
            Size=FIntPoint(int(Size.X*Factor),int(Size.Y*Factor));
        }
        else if(Mode!=3 && Mode!=4)Size=Desktop;
        if(Size.X<640 || Size.Y<360)return;
        UGameUserSettings::RequestResolutionChange(Size.X,Size.Y,
            Mode==1 || Mode==4?EWindowMode::Windowed:Mode==3?EWindowMode::Fullscreen:EWindowMode::WindowedFullscreen,false);
    }
}

void FPlayerPrefs::Adjust(int Index,int Dir)
{
    if(Index<0 || Index>=int(UE_ARRAY_COUNT(Table)))return;
    const auto& F=Table[Index];
    auto& V=this->*F.Member;
    if(Dir>=1000)V=F.Min+F.Step*FMath::RoundToInt((F.Max-F.Min)*(Dir-1000)/(100.f*F.Step));
    else if(Index==4 || (Index>=7 && Index<=10) || Index==12 || Index==14 || Index==17)
        V=FMath::Clamp(V+Dir*F.Step,F.Min,F.Max);
    else V=V+Dir>F.Max?F.Min:V+Dir<F.Min?F.Max:V+Dir;
    if(Index==1)Window=1;
}
FString FPlayerPrefs::Value(int Index) const
{
    if(Index>=19)return KeyName(Keys[Index-19]);
    int V=this->*Table[Index].Member;
    if(Index==0)return V==0?TEXT("Automaticky"):V==1?TEXT("V okně"):TEXT("Bez okrajů");
    if(Index==1)
    {
        if(Window!=1)return Window==2?TEXT("Plocha"):TEXT("Automaticky");
        const auto Pixels=Resolution(V);
        return V?FString::Printf(TEXT("%d × %d"),Pixels.X,Pixels.Y):TEXT("Automaticky");
    }
    if(Index==2)return Caps[V]?FString::Printf(TEXT("%d FPS"),Caps[V]):TEXT("Bez limitu");
    if(Index==5)return V==0?TEXT("Vypnuto"):V==1?TEXT("FXAA"):TEXT("TAA");
    if(Index==6)return V==0?TEXT("Vypnuto"):V==1?TEXT("Střední"):TEXT("Vysoké");
    if(Index==4 || Index==17 || (Index>=7 && Index<=10))
        return FString::Printf(TEXT("%d %%"),V*(Index>=7 && Index<=10?10:1));
    if(Index==12)return FString::Printf(TEXT("%.3f"),V*.004).Replace(TEXT("."),TEXT(","));
    if(Index==14)return FString::Printf(TEXT("%d°"),V);
    if(Index==15)return V==0?TEXT("Kříž"):V==1?TEXT("Bod"):TEXT("Kruh");
    if(Index==16)return V==0?TEXT("Bílá"):V==1?TEXT("Tyrkysová"):V==2?TEXT("Žlutá"):TEXT("Růžová");
    return V?TEXT("Zapnuto"):TEXT("Vypnuto");
}
