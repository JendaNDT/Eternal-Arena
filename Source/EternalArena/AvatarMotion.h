#pragma once
#include "Duel.h"

namespace Tide
{
// Presentation-only sample, identical for remote humans and bots.
// The phase belongs to the displayed model, never to prediction or the server.
struct FAvatarMotion
{
    double Phase;
    double Swing;
    FVector Center;
    double Forward,Side,Vertical;
    bool Contact;
    int Action;
    static void Solve(FRig& Rig,const FPlayer& Body,double Seconds,double Half,
        double Kick,double Hit,int Action,const FGesture& Gesture,bool Calm,FFloorProbe Floor);
    static FVector Hinge(FVector Base,FVector End,FVector Bend,double Upper,double Lower);
    static FAvatarMotion Sample(const FPlayer& Body,double Previous,double Seconds,int Action=-1)
    {
        const double Speed=Body.Speed.Size2D();
        const double Phase=Previous+Speed*Seconds*.023;
        const double Swing=Body.Ground?sin(Phase)*FMath::Min(1.,Speed/300.):.68;
        const FVector Relative=FRotator(0,Body.Yaw,0).UnrotateVector(Body.Speed);
        return {Phase,Swing,Body.Pos+FVector(0,0,4*FMath::Abs(Swing)),
            Relative.X,Relative.Y,Body.Speed.Z,Body.Ground!=0,Action};
    }
};
}
