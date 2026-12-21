#pragma once
#include "CoreMinimal.h"

namespace Tide
{
// Local rigid skeleton. These are rendering joints, never collision or net state.
enum EJoint : uint8
{
    Pelvis, Spine, Helmet, LeftArm, RightArm, LeftForearm, RightForearm,
    LeftThigh, RightThigh, LeftShin, RightShin, LeftFoot, RightFoot, Tool, JointCount
};
struct FSole
{
    FVector Point=FVector::ZeroVector, Normal=FVector::UpVector;
    bool Locked=false;
};
struct FRig
{
    FTransform Joint[JointCount];
    FSole Sole[2];
    FVector Previous=FVector::ZeroVector;
    uint32 Life=0,Number=0;
    int Weapon=-1;
    double Settle=0,Phase=0, TravelYaw=0, PreviousYaw=0, Run=0, Sway=0, Plant=0;
    double Clock=0, Air=0, Land=0, Fall=0, Rise=0, Switch=0, Take=0, Pitch=0, Turn=0;
    bool WasGround=false, Dying=false, Ready=false;
};
struct FGesture
{
    uint32 Life=0;
    double Pickup=0, Launch=0;
    void Identify(uint32 Id)
    {
        if(Id!=Life){Life=Id;Pickup=Launch=0;}
    }
};
struct FGroundContact { FVector Point,Normal; };
using FFloorProbe=TFunctionRef<FGroundContact(FVector)>;
}
