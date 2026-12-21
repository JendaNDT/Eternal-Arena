#include "Bots.h"

Tide::FIntent Tide::ToInput(const FPlayer& Self,const FAction& Action,const FSkill& Skill)
{
    FIntent C;
    C.Seq=Self.Ack+1;
    C.Life=Self.Life;
    C.Weapon=Action.Weapon;
    const double Angle=Skill.TurnRate*StepTime;
    C.Yaw=FRotator::NormalizeAxis(FMath::FixedTurn(double(Self.Yaw),Action.Aim.Yaw,Angle));
    C.Pitch=FMath::Clamp(double(Self.Pitch)+FMath::Clamp(Action.Aim.Pitch-Self.Pitch,-Angle,Angle),-90.,89.);
    const FVector Local=FRotator(0,C.Yaw,0).UnrotateVector(Action.Move.GetSafeNormal2D());
    auto Axis=[](double V){return int8((V>.382683)-(V<-.382683));};
    C.Forward=Axis(Local.X);
    C.Right=Axis(Local.Y);
    if (Action.Travel==ETravel::Jump && Self.Ground) C.Keys|=Hop;
    if (Action.Shoot && Self.Clock+1.e-7>=Self.Next && C.Weapon==Self.Weapon &&
        FMath::Abs(FRotator::NormalizeAxis(C.Yaw-Action.Aim.Yaw))<2.5 &&
        FMath::Abs(C.Pitch-Action.Aim.Pitch)<2.5)
        C.Keys|=Action.Alt?Alternate:Trigger;
    return C;
}
