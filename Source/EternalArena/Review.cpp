#include "Duel.h"
#if !UE_BUILD_SHIPPING
#include "Practice.h"
#include "FlowData.h"
#include "GameFramework/PlayerController.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

using namespace Tide;

// Private local workload. No network field selects the fixture or its timing.
// Keep all eight identities; the two salvos go through the ordinary weapon code.
void FDuel::ReviewLine()
{
    if(!Review || !Server || BindIp!=0x7f000001)return;
    for(int I=0;I<Seats;++I)
    {
        auto& P=State.P[I];
        if(!P.Active)continue;
        // Reset the whole life, including ammunition of discarded weapons.
        // The network receiver rejects an unowned weapon with a nonzero stock.
        const FStats Stats=P;
        const uint8 Level=P.Bot;
        P=FPlayer{};
        static_cast<FStats&>(P)=Stats;
        P.Bot=Level; P.Active=1; P.Life=++Life;
        P.Pos=P.Spawn=Flow::P(42.85+.9*I,28.,0)+FVector(0,0,R.T.Half+.4);
        P.Shield=0;
        P.Weapon=2; P.Yaw=180; P.Pitch=7; P.Owned=5; P.Comb=10;
        Peers[I].Queue.Reset();
    }
    UE_LOG(LogTemp,Display,TEXT("REVIEW line step=%u seats=%d"),State.ActiveSteps,Population());
}

void FDuel::ReviewStep(double StartAt)
{
    StepCosts.Add(float((FPlatformTime::Seconds()-StartAt)*1000.));
    const auto N=State.ActiveSteps;
    if(N%7200>=1260 && N%7200<1420)
    {
        int BurstCount=0;
        for(auto& B:State.Bolts)if(B.Id && B.Kind==Shard) ++BurstCount;
        PeakBurst=FMath::Max(PeakBurst,BurstCount);
    }
    if(N%7200 || !StepCosts.Num())return;
    StepCosts.Sort();
    const int Count=StepCosts.Num();
    UE_LOG(LogTemp,Display,TEXT("REVIEW server period=%u steps=%d seats=%d shards=%d p95=%.4f p99=%.4f worst=%.4f"),
        N/7200,Count,Population(),PeakBurst,StepCosts[FMath::CeilToInt(.95*Count)-1],
        StepCosts[FMath::CeilToInt(.99*Count)-1],StepCosts.Last());
    StepCosts.Reset(); PeakBurst=0;
}

// A moving camera follows the confirmed match clock, never a client's FPS.
// This is applied after prediction and is restored before the next player command.
void FDuel::ReviewView()
{
    using Flow::P;
    struct FShot {int End; FVector From,To,Aim;};
    const FShot Shots[]={
        {1100,P(19,19,1.63),P(6,19,5.63),P(3,19,5.2)},
        {1500,P(46,21,1.64),P(46,23,1.64),P(46,30,1.48)},
        {2750,P(46,24,9.64),P(46,31,9.64),P(43,54,6.35)},
        {3300,P(18,39,5.63),P(17,35,5.63),P(29.8,27,6.8)},
        {4200,P(12,19,3.63),P(21,19,1.63),P(27,24,2.4)},
        {5400,P(19,19,1.63),P(6,19,5.63),P(4,19,5.5)},
        {6600,P(46,32,9.63),P(46,24,9.63),P(40,28,8.5)},
        {7200,P(44.9,34,1.63),P(46,26,1.63),P(45,18,2.4)}};
    const int Step=State.ActiveSteps%7200;
    int First=0;
    for(const auto& Shot:Shots)
    {
        if(Step<Shot.End)
        {
            if(ReviewSegment!=Shot.End)
            {
                ReviewSegment=Shot.End;
                TRACE_BOOKMARK(TEXT("Priliv review %u segment %d"),State.ActiveSteps,Shot.End);
                UE_LOG(LogTemp,Display,TEXT("REVIEW view step=%u segment=%d"),State.ActiveSteps,Shot.End);
            }
            const auto Eye=FMath::Lerp(Shot.From,Shot.To,(Step-First)/double(Shot.End-First));
            R.SetActorLocation(Eye-FVector(0,0,R.T.Eye));
            R.Look=(Shot.Aim-Eye).Rotation();
            R.GetController()->SetControlRotation(R.Look);
            break;
        }
        First=Shot.End;
    }
}
#endif
