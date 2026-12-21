#include "Practice.h"
#if !UE_BUILD_SHIPPING
#include "Duel.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

// Optional development telemetry. One sample per client frame. The GPU and
// thread counters are the latest available values and need not be phase-locked.
void ARunner::SampleCurrent()
{
    const auto& S=Duel->State;
    if(S.Phase!=Tide::Play || !S.Cycle || !S.ActiveSteps) return;
    const auto Now=FPlatformTime::Seconds();
    const float MS=float((Now-LastTime)*1000.);
    if(LastTime>0 && MS>0)
    {
        FrameTimes.Add(MS);
        GameTimes.Add(float(FPlatformTime::ToMilliseconds(GGameThreadTime)));
        DrawTimes.Add(float(FPlatformTime::ToMilliseconds(GRenderThreadTime)));
        GpuTimes.Add(float(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())));
        if(Duel->Basin.Level(S.ActiveSteps)>0) WaterTimes.Add(MS);
    }
    LastTime=Now;
    if (S.ActiveSteps<NextPeriod*7200) return;
    const auto Res=GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
    auto Report=[&](TArray<float>& Values,const TCHAR* Label)
    {
        if(Values.Num()<2) return;
        Values.Sort();
        const int Count=Values.Num();
        double Total=0.;
        for(auto Value:Values) Total+=Value;
        UE_LOG(LogTemp,Display,TEXT("WHITE_STATS period=%u %dx%d %s samples=%d total=%.1f mean=%.3f p50=%.3f p95=%.3f p99=%.3f worst=%.3f"),
            NextPeriod,Res.X,Res.Y,Label,Count,Total,Total/Count,Values[Count/2],
            Values[FMath::CeilToInt(Count*.95)-1],Values[FMath::CeilToInt(Count*.99)-1],Values.Last());
        Values.Reset();
    };
    Report(FrameTimes,TEXT("frame"));
    Report(WaterTimes,TEXT("flood"));
    Report(GameTimes,TEXT("game"));
    Report(DrawTimes,TEXT("draw"));
    Report(GpuTimes,TEXT("gpu"));
    ++NextPeriod;
}
#endif
