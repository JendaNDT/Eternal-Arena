#pragma once
#include "CoreMinimal.h"

// Rendered tour, never ticked by a match or a server. Real frame intervals,
// including camera cuts. No identifiers, hardware inventory or telemetry.
struct FPrilivProbe
{
    bool Active=false, Done=false, Resized=false, Saved=false;
    int Spikes=0, Preset=0;
    float FPS=0, P95=0, P99=0, Peak=0, Progress=0;
    FString RHI;
    FIntPoint Size=FIntPoint::ZeroValue;
    void Sample(double Now,double Elapsed,double Duration,FIntPoint Pixels);
    bool Valid() const { return Done && !Resized && Intervals.Num()>=60 && Size.X>0 && Size.Y>0; }
private:
    TArray<float> Intervals;
    double Last=0, Total=0, Finished=0;
    bool Shot=false;
};
