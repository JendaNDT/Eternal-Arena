#pragma once
#include "Duel.h"

// Presentation only. No extra message, local timer or inference from a predicted frag.
namespace PrilivSignal
{
enum EVoice { None=-1, Select=44, Adjust, Back, Pulse, Gate, Continue, Overtime, Win, Draw, Loss, Stop, Count };
inline int Outcome(const Tide::FState& S)
{
    if(S.Cancelled || !(S.Finalists&(1u<<S.Slot)) || !S.Winners)return Stop;
    if(S.Teams && S.Points[0]==S.Points[1])return Draw;
    if(!(S.Winners&(1u<<S.Slot)))return Loss;
    return !S.Teams && (S.Winners&(S.Winners-1))?Draw:Win;
}
inline int Change(const Tide::FState& Prev,const Tide::FState& S,bool Connected)
{
    if(!Connected || Prev.Session!=S.Session || int32(S.Tick-Prev.Tick)<=0)return None;
    const bool Entry=Prev.Phase!=S.Phase || Prev.Round!=S.Round;
    if(S.Phase==Tide::Locked || S.Phase==Tide::Resuming)
    {
        const int T=(S.Remaining+59)/60;
        return T>0 && T<=3 && (Entry || T<(Prev.Remaining+59)/60)?Pulse:None;
    }
    if(!Entry)return None;
    if(S.Phase==Tide::Results)return Outcome(S);
    if(S.Phase!=Tide::Play && S.Phase!=Tide::Extra)return None;
    if(Prev.Phase==Tide::Resuming || Prev.Phase==Tide::Paused)return Continue;
    return S.Phase==Tide::Extra?Overtime:Gate;
}
}
