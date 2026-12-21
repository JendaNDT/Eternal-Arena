#include "Practice.h"
#if !UE_BUILD_SHIPPING
#include "Duel.h"
#include "RenderTimer.h"
#include "Async/Async.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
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
        if(Duel->Review)
        {
            if (MS>WorstMs){ WorstMs=MS; WorstAt=S.ActiveSteps; }
            DrawCounts.Add(float(GNumDrawCallsRHI[0]));
            PrimitiveCounts.Add(float(GNumPrimitivesDrawnRHI[0]));
        }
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
        // Never bill the next frame for sorting the previous 120 seconds.
        // The background job owns the samples and does not touch the actor.
        auto Summarise=[Data=MoveTemp(Values),Label,Period=NextPeriod,Res]() mutable
        {
            Data.Sort();
            const int Count=Data.Num();
            double Total=0.;
            for(auto Value:Data) Total+=Value;
            if (FCString::Strcmp(Label,TEXT("frame"))==0)
            {
                auto Above=[&](float Limit)
                {
                    int I=Count;
                    while(I && Data[I-1]>Limit) --I;
                    return Count-I;
                };
                UE_LOG(LogTemp,Display,TEXT("REVIEW tail period=%u p999=%.3f over12_5=%d over25=%d over50=%d"),
                    Period,Data[FMath::CeilToInt(Count*.999)-1],Above(12.5f),Above(25.f),Above(50.f));
            }
            UE_LOG(LogTemp,Display,TEXT("WHITE_STATS period=%u %dx%d %s samples=%d total=%.1f mean=%.3f p50=%.3f p95=%.3f p99=%.3f worst=%.3f"),
                Period,Res.X,Res.Y,Label,Count,Total,Total/Count,Data[Count/2],
                Data[FMath::CeilToInt(Count*.95)-1],Data[FMath::CeilToInt(Count*.99)-1],Data.Last());
        };
        if (Duel->Review) AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,MoveTemp(Summarise));
        else Summarise();
    };
    Report(FrameTimes,TEXT("frame"));
    Report(WaterTimes,TEXT("flood"));
    Report(GameTimes,TEXT("game"));
    Report(DrawTimes,TEXT("draw"));
    Report(GpuTimes,TEXT("gpu"));
    if(Duel->Review)
    {
        Report(DrawCounts,TEXT("drawcalls"));
        Report(PrimitiveCounts,TEXT("primitives"));
        UE_LOG(LogTemp,Display,TEXT("REVIEW worst period=%u step=%u ms=%.3f"),NextPeriod,WorstAt,WorstMs);
        WorstMs=0;
    }
    ++NextPeriod;
}
#endif
