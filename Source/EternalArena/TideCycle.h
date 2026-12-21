#pragma once
#include "CoreMinimal.h"

namespace Tide
{
enum class EWater : uint8 { Low, Alarm, Rise, High, Fall };

// Map coordinates of the three rectangular volumes are stored in UE XY centimetres.
struct FBasin
{
    int Boundary[5]={3300,3600,4200,6600,7200};
    int Top=3000, Deep=1200, Drain=10, Lead=120;
    double Run=500;
    uint32 Version=0;
    FBox2D Area[3];
    void Load();
    int Step(uint32 N) const { return N%Boundary[4]; }
    EWater Phase(uint32 N) const
    {
        const int K=Step(N);
        for (int I=0;I<4;++I) if (K<Boundary[I]) return static_cast<EWater>(I);
        return EWater::Fall;
    }
    int Level(uint32 N) const
    {
        const int K=Step(N);
        if (K<=Boundary[1]) return 0;
        if (K<Boundary[2]) return Top*(K-Boundary[1])/(Boundary[2]-Boundary[1]);
        if (K<Boundary[3]) return Top;
        return Top*(Boundary[4]-K)/(Boundary[4]-Boundary[3]);
    }
    bool Contains(FVector Feet) const
    {
        for (const auto& Box:Area)
            if (Feet.X>=Box.Min.X && Feet.X<=Box.Max.X && Feet.Y>=Box.Min.Y && Feet.Y<=Box.Max.Y)
                return true;
        return false;
    }
    int Depth(int Millimeters,FVector Feet) const
    {
        if (Millimeters<=0 || !Contains(Feet)) return 0;
        return FMath::Max(0,Millimeters-FMath::RoundToInt32(Feet.Z*10.));
    }
    bool Closed(uint32 N,FVector Feet) const
    {
        if (!Contains(Feet) || FMath::RoundToInt32(Feet.Z*10.)>=Top) return false;
        // A floor spawn is closed at the zero-height rising boundary as well.
        if (Step(N)>=Boundary[1]-Lead && Feet.Z<=.05) return true;
        for (int I=0;I<=Lead;++I) if (Depth(Level(N+I),Feet)) return true;
        return false;
    }
};

struct FWaterStep
{
    const FBasin* Basin=nullptr;
    int Height=0;
    double Target(FVector Feet,double Dry) const
    {
        return Height && Basin && Basin->Depth(Height,Feet)>0 ? Basin->Run : Dry;
    }
};
}
