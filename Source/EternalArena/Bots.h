#pragma once
#include "Duel.h"

namespace Tide
{
// The planner only sees an observation, private memory and the public arena graph.
// Distances use UE centimetres, times use simulation frames.
enum class ETravel : uint8 { Run, Ramp, Drop, Jump };
enum class ETask : uint8 { Patrol, Loot, Hunt, Retreat, Evade, Escape, Evacuate };

struct FLink
{
    int To;
    ETravel Via;
    double Cost;
};
struct FNode
{
    FVector Feet;
    TArray<FLink> Links;
    int Site=-1;
    int Next[2]={-1,-1};
    double Remaining[2]={};
    bool Low() const { return Next[0]>=0; }
};
struct FBotCourse
{
    TArray<FNode> Nodes;
    TArray<FIntPoint> Slopes;
    int Types[Sites]={};
    struct FMouth { int Low=-1,High=-1; double Wet=0,Deep=0; };
    FMouth Mouth[2];
    double Reserve=0, Switch=0, Dwell=0, Clearance=0;
    double Run=0, Acceleration=0;
    int Think=0, Memory=0, Recover=0;
    double Arrival=0, Sight=0, ViewCos=0, Avoid=0;
    int LowHealth=0;
};
struct FSkill
{
    int Reaction=0, PredictItems=0;
    double Error=0, TurnRate=0, Aggression=0, Lead=0;
};
struct FSighting
{
    int Id=-1;
    uint32 Life=0;
    FVector Center=FVector::ZeroVector, Speed=FVector::ZeroVector;
};
struct FObservation
{
    uint32 Tick=0;
    FVector Feet=FVector::ZeroVector, Eye=FVector::ZeroVector;
    FSighting Visible;
    int Anchor=-1;
    const FBasin* Water=nullptr;
    uint32 Step=0;
    int Phase=-1, Depth=0, Deadline=0;
    bool Emergency=false, Blocked=false, JumpSafe=true;
    uint8 SafeMask=255;
    int OnSlope=-1, ClosedExit=-1;
    TArray<int,TInlineAllocator<24>> Connect;
    bool Closed() const { return Phase>0; }
};
struct FAction
{
    ETask Task=ETask::Patrol;
    ETravel Travel=ETravel::Run;
    FVector Move=FVector::ZeroVector;
    FRotator Aim=FRotator::ZeroRotator;
    int Weapon=0;
    bool Shoot=false, Alt=false;
};
struct FBotBrain
{
    uint32 Life=0, PlanAt=0, Alert=0, Forget=0, ErrorAt=0, NextJump=0;
    uint32 Depleted[Sites]={}, SeenGen[Sites]={};
    FSighting Last;
    FRandomStream Dice;
    TArray<FLink> Path;
    int Index=0, Goal=-1, AvoidNode=-1, RampExit=-1;
    ETask Task=ETask::Patrol;
    FVector Check=FVector::ZeroVector, LongCheck=FVector::ZeroVector, Exit=FVector::ZeroVector;
    double YawError=0, PitchError=0, Best=1.e8;
    uint32 Progress=0, CheckAt=0, LongAt=0, EscapeUntil=0, Reconsider=0;
    int Recoveries=0, Picks=0, Heals=0, Attacks=0, AltShots=0, Jumps=0;
    uint32 SupplySeq=0;
    int Phase=-1, Door=-1, Failed=0, LastNode=-1;
    uint32 BestAt=0;
    bool Evacuating=false;
    double Budget=0;
    FAction Evacuate(const FBotCourse&,const FSkill&,const FPlayer&,const FObservation&);
    void Plan(const FBotCourse& Map,const FSkill& Skill,const FPlayer& Self,const FObservation& Sense);
    FAction Decide(const FBotCourse& Map,const FSkill& Skill,const FPlayer& Self,const FObservation& Sense);
};

// Only this adapter knows movement/trigger key representation.
FIntent ToInput(const FPlayer& Self,const FAction& Action,const FSkill& Skill);

struct FBotTeam
{
    FBotCourse Map;
    FSkill Skill;
    FBotBrain Mind[Seats];
    int Count=0, Level=0;
    bool Trace=false, Accelerated=false;
    void Load(const FSite* Stands);
#if !UE_BUILD_SHIPPING
    int ClosedExit=-1;
#endif
};
}
