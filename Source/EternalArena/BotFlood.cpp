#include "Bots.h"
#include "Algo/Reverse.h"

namespace Tide
{
// Follow strictly decreasing distances to an open mouth. Both directed trees
// are public map data. No movement, collision or animation state is written here.
FAction FBotBrain::Evacuate(const FBotCourse& M,const FSkill& Skill,const FPlayer& P,const FObservation& S)
{
    const bool Fresh=!Evacuating;
    const auto& Nodes=M.Nodes;
    const uint32 Now=S.Tick;
    if (Fresh)
    {
        Door=-1; Goal=-1; Index=-1; Failed=0; LastNode=-1;
        Evacuating=true; Task=ETask::Evacuate;
        EscapeUntil=0; RampExit=-1; Best=1.e8; BestAt=Now;
        Alert=Forget=0; Last=FSighting{};
    }
    const bool NoMotion=!Fresh && Now>=CheckAt && FVector::Dist2D(S.Feet,Check)<65;
    if (Fresh || Now>=CheckAt) { CheckAt=Now+M.Recover; Check=S.Feet; }
    const bool Stalled=NoMotion || Now-BestAt>=uint32(M.Recover);
    const bool Redirect=Fresh || Stalled || S.Blocked || Phase!=S.Phase || Index<0 ||
        (S.OnSlope>=0 && Door!=S.OnSlope);
    Phase=S.Phase;
    if (Redirect)
    {
        if (Stalled) { ++Failed; ++Recoveries; BestAt=Now; }
        const int Old=Door;
        double Winner=1.e20;
        int Join=-1;
        for (int I=0;I<2;++I)
        {
            if (I==S.ClosedExit || (S.OnSlope>=0 && S.OnSlope!=I)) continue;
            const auto& Gate=M.Mouth[I];
            const FVector Lip=Nodes[Gate.Low].Feet, Top=Nodes[Gate.High].Feet;
            const double Incline=FVector::Distance(Top,Lip);
            auto Consider=[&](int J)
            {
                const FVector V=Nodes[J].Feet-S.Feet;
                double Flat=V.Size2D()+Nodes[J].Remaining[I]-Incline;
                Flat=FMath::Max(0.,Flat);
                // The horizontal floor and the two ramp thresholds have different
                // exposure. Before the high phase some of this trip is still dry.
                const int Start=S.Water->Step(S.Step);
                const double Speed=M.Run, Wet=S.Water->Run;
                const double Accelerate=FMath::Max(0.,Speed-P.Speed.Size2D())/M.Acceleration;
                const double Turning=FMath::Abs(FRotator::NormalizeAxis(V.Rotation().Yaw-P.Yaw))/Skill.TurnRate;
                const double TurnLoss=Turning*.2+Accelerate;
                double Time=TurnLoss, Exposure=0;
                auto Leg=[&](double Length,double Altitude)
                {
                    if (Length<=0) return;
                    const int At=Start+int(Time*60);
                    const bool Under=S.Water->Level(At)>Altitude;
                    const double Seconds=Length/(Under?Wet:Speed);
                    const int Mid=Start+int(60*(Time+.5*Seconds));
                    if (S.Water->Level(Mid)>Altitude+S.Water->Deep) Exposure+=Seconds;
                    Time+=Seconds;
                };
                const int Pieces=FMath::Max(1,FMath::CeilToInt(Flat/225.));
                for (int K=0;K<Pieces;++K) Leg(Flat/Pieces,0);
                const double Base=FMath::Max(0.,S.Feet.Z*10);
                const double Rise=(Top.Z-Lip.Z)*10;
                double From=S.OnSlope==I?FMath::Clamp(Base/Rise,0.,1.):0.;
                for (double To:{Gate.Deep,Gate.Wet,1.})
                {
                    if (To>From) Leg((To-From)*Incline,(From+To)*.5*Rise);
                    From=FMath::Max(To,From);
                }
                double Price=Time+Exposure*(P.HP<=M.LowHealth?.6:.24);
                if (S.Visible.Id>=0 && FVector::Dist(S.Visible.Center,Lip)<M.Avoid) Price+=.45;
                if (Old>=0 && Old!=I) Price+=M.Switch;
                if (J==LastNode && !Stalled) Price+=1.;
                if (Stalled && Failed%2==0 && Old==I) Price+=100;
                if ((Stalled || S.Blocked) && Index>=0 && Path[Index].To==J) Price+=40.;
                if (Price>=Winner) return;
                Winner=Price; Join=J; Door=I; Budget=Time;
            };
            if (S.OnSlope==I) Consider(Gate.Low);
            else for (int J:S.Connect) Consider(J);
        }
        if (Join>=0 && (Fresh || S.Blocked || Stalled || Old!=Door || S.OnSlope>=0 || Index<0))
        {
            Goal=M.Mouth[Door].High;
            Path.Reset();
            if (S.OnSlope<0)
                for (int J=Join;J!=Goal && Path.Num()<Nodes.Num();J=Nodes[J].Next[Door])
                    Path.Add({J,ETravel::Run,0});
            Path.Add({Goal,ETravel::Ramp,0});
            Algo::Reverse(Path);
            Index=Path.Num()-1;
            Best=1.e8;
        }
    }
    FAction A;
    A.Task=Task; A.Weapon=P.Weapon;
    if (Index<0)
    {
        // Airborne or touching an obstacle without a valid capsule sweep.
        // Pull away from contact and acquire a fresh anchor next step.
        A.Move=(S.Anchor>=0?Nodes[S.Anchor].Feet-S.Feet:-P.Speed).GetSafeNormal2D();
        A.Aim=A.Move.Rotation();
        return A;
    }
    while (Index>0 && FVector::Dist2D(S.Feet,Nodes[Path[Index].To].Feet)<48)
    {
        LastNode=Path[Index].To;
        --Index; Best=1.e8; BestAt=Now;
    }
    A.Travel=Path[Index].Via;
    FVector Dest=Nodes[Path[Index].To].Feet;
    if (Index==0)
    {
        const auto Axis=(Dest-Nodes[M.Mouth[Door].Low].Feet).GetSafeNormal2D();
        Dest+=Axis*M.Clearance;
    }
    const auto Delta=Dest-S.Feet;
    if (Delta.Size2D()+35<Best) { Best=Delta.Size2D(); BestAt=Now; }
    A.Move=(Delta-P.Speed.GetSafeNormal2D()*FMath::Min(P.Speed.Size2D()*.115,Delta.Size2D()*.45)).GetSafeNormal2D();
    A.Aim=A.Move.Rotation();
    return A;
}
}
