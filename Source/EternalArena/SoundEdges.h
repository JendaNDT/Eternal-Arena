#pragma once
#include "TideCycle.h"

// Presentation latch keyed by round and tide, independent of player lives.
struct FSoundEdges
{
    uint32 Session=0,Round=0;
    int64 Warn=-1,End=-1,Observed=-1;
    int Advance(const Tide::FBasin& B,uint32 Server,uint32 Game,uint32 Step,bool Active)
    {
        if(!Server || !Game || !Active)return 0;
        if(Session!=Server || Round!=Game)
        {
            Session=Server;Round=Game;Warn=End=Observed=-1;
        }
        const int64 Period=Step/B.Boundary[4];
        int K=B.Step(Step);
        if(K<B.Boundary[0]){Observed=FMath::Max(Period,Observed);return 0;}
        if(K>=B.Boundary[1]){Warn=FMath::Max(Period,Warn);End=FMath::Max(Period,End);return 0;}
        if(Warn<Period)
        {
            Warn=Period;
            if(Observed!=Period && K>B.Boundary[0]+6)
            {
                End=Period;return 35;
            }
            if(K>=B.Boundary[1]-48)End=Period;
            return 25;
        }
        if(End<Period && K>=B.Boundary[1]-30){End=Period;return 26;}
        return 0;
    }
    static bool Eyes(bool Old,double Delta){ return Old?Delta>=-3.:Delta>3.; }
};
