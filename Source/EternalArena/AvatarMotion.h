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
    static FAvatarMotion Sample(const FPlayer& Body,double Previous,double Seconds)
    {
        const double Speed=Body.Speed.Size2D();
        const double Phase=Previous+Speed*Seconds*.023;
        const double Swing=Body.Ground?sin(Phase)*FMath::Min(1.,Speed/300.):.68;
        return {Phase,Swing,Body.Pos+FVector(0,0,4*FMath::Abs(Swing))};
    }
};
}
