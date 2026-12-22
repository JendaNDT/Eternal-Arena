#include "Harbor.h"
#include "Practice.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UnrealClient.h"

void FHarbor::Assign(FKey Key)
{
    for(int I=0;I<FPlayerPrefs::Total;++I)
        if(I!=Capture && Draft.Keys[I]==Key)
        {
            Note=FPlayerPrefs::KeyName(Key)+TEXT(" už má jinou funkci. Zkus jinou klávesu.");
            return;
        }
    Draft.Keys[Capture]=Key;
    Note.Reset();
    Capture=-1;
}
void FHarbor::Slide(float X)
{
    const int Percent=FMath::Clamp(FMath::RoundToInt((X-846)*100.f/206),0,100);
    Draft.Adjust(Drag-Setting,1000+Percent);
}
void FHarbor::SaveDraft()
{
    const auto Old=R.Prefs;
    R.AdoptPrefs(Draft,true);
    if(!R.SaveOptions(true))
    {
        R.AdoptPrefs(Old,true);
        if(Page==EPage::Video)RevertVideo();
        Note=TEXT("Profil nelze uložit. Zkontroluj zápis do složky Saved.");
        return;
    }
    ChoosePage(EPage::Options);
    Focus=Apply;
    Note=TEXT("Nastavení je uložené.");
}
void FHarbor::RevertVideo()
{
    FPlayerPrefs::Resize(OldSize,OldMode);
    Draft.Size=R.Prefs.Size;
    Draft.Window=R.Prefs.Window;
    ChoosePage(EPage::Options);
    Category=0; Focus=Setting;
    Note=TEXT("Obnoven původní režim obrazovky.");
}
void FHarbor::Edit(int Row,int Value)
{
    if(Row==Section)
    {
        Category=Value; Focus=Section;
    }
    else if(Row==PicturePreset && !Category)
    {
        Draft.SetQuality(Value);
        Note=TEXT("Profil mění limit FPS, rozlišení scény, vyhlazování a stíny. Potvrď tlačítkem Použít.");
    }
    else if(Row==Default)
    {
        Draft=FPlayerPrefs{};
        Note=TEXT("Výchozí volby pro všechny karty. Ulož je tlačítkem Použít.");
    }
    else if(Row==Discard)
    {
        ChoosePage(Previous);
        Focus=OptionsRow;
    }
    else if(Row==Apply)
    {
        if((Draft.Window!=R.Prefs.Window || (Draft.Window==1 && Draft.Size!=R.Prefs.Size)))
        {
            auto* V=R.GetWorld()->GetGameViewport();
            if(!V || !V->Viewport){Note=TEXT("Herní okno není dostupné.");return;}
            OldSize=V->Viewport->GetSizeXY();
            auto ModeNow=V->Viewport->GetWindowMode();
            OldMode=ModeNow==EWindowMode::Windowed?4:ModeNow==EWindowMode::Fullscreen?3:2;
            ChoosePage(EPage::Video);
            Deadline=FPlatformTime::Seconds()+15.;
            FPlayerPrefs::Resize(FPlayerPrefs::Resolution(Draft.Size),Draft.Window);
        }
        else SaveDraft();
    }
    else if(Row>=Setting)
    {
        if(Category==3)Capture=Row-Setting-19;
        else if(Value==100){ Drag=Row; Slide(Pointer.X); }
        else Draft.Adjust(Row-Setting,Value);
    }
}
