#include "PCProbe.h"
#include "PlayerPrefs.h"
#include "DynamicRHI.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FPrilivProbe::Sample(double Now,double Elapsed,double Duration,FIntPoint Pixels)
{
    if(Done)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("unattended")))
        {
            if(!Shot && Now-Finished>.35)
            {
                Shot=true;
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Kontrola-PC.png")),false,false);
            }
            else if(Shot && Now-Finished>1.3 && !FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
        }
        return;
    }
    Progress=FMath::Clamp(Elapsed/Duration,0.,1.);
    if(Elapsed<1.5)return;
    if(!Last)
    {
        Size=Pixels;
        Last=Now;
        RHI=GDynamicRHI?GDynamicRHI->GetName():TEXT("?");
        Intervals.Reserve(8192);
        return;
    }
    Resized|=Pixels!=Size;
    if(Now>Last)
    {
        double Dt=Now-Last;
        Last=Now;
        Intervals.Add(float(1000.*Dt));
        Total+=Dt;
        if(Dt>.025)++Spikes;
    }
    if(Elapsed<Duration)return;
    Done=true;
    Finished=Now;
    if(!Intervals.IsEmpty())
    {
        Intervals.Sort();
        auto Quantile=[this](double Q){ return Intervals[FMath::CeilToInt(Q*Intervals.Num())-1]; };
        P95=Quantile(.95); P99=Quantile(.99); Peak=Intervals.Last();
        FPS=Intervals.Num()/Total;
        // Leave headroom for the action absent from the fly-through.
        Preset=P95<=5.5 && FPS>=180 ? 2 : P95<=10 && FPS>=90 ? 1 : 0;
    }
    const FString Report=FString::Printf(
        TEXT("Příliv 0.7 M  /  Prohlídka bez boje  /  Plný 100 %%  /  limit 240 FPS\n")
        TEXT("PCPROBE api=%s res=%dx%d valid=%d frames=%d seconds=%.3f fps=%.2f p95=%.3f p99=%.3f max=%.3f over25=%d preset=%d\n")
        TEXT("Časy snímků v ms. Orientační profil pro zápas při stejném rozlišení    %s\n"),
        *RHI,Size.X,Size.Y,int(Valid()),Intervals.Num(),Total,FPS,P95,P99,Peak,Spikes,
        Valid()?Preset:-1,Valid()?FPlayerPrefs::QualityLabel(Preset):TEXT("opakuj měření bez změny okna"));
    Saved=FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Kontrola-PC.txt")),FFileHelper::EEncodingOptions::ForceUTF8);
    UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
}
