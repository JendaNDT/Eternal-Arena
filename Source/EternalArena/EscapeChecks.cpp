#include "Bots.h"
#if !UE_BUILD_SHIPPING
#include "Practice.h"
#include "FlowData.h"
using namespace Tide;

// Unattended local harness. No socket reads. Only the initial conditions are
// prescribed. All movement goes through the same intent and sweeps as a match.
void FDuel::CheckEscapes()
{
    const int I=Seats-1;
    const auto& M=Bots->Map;
    const FVector Offset(0,0,R.T.Half+.4);
    int Trials=0,Errors=0;
    auto Run=[&](int Kind,int Id,FVector Feet,int Gate,uint32 Start,double Yaw,FVector Velocity=FVector::ZeroVector)
    {
        State=FState{}; State.Phase=Play; State.Cycle=true;
        State.Frame=800; State.ActiveSteps=Start-1;
        auto& P=State.P[I]; auto& B=Bots->Mind[I];
        B=FBotBrain{};
        P.Active=1; P.Bot=Bots->Level; P.Pos=P.Spawn=Feet+Offset; P.Yaw=Yaw;
        P.Life=++Life; P.Shield=0;
        P.Ground=Velocity.IsZero(); P.Speed=Velocity;
        Bots->ClosedExit=Gate>=0?1-Gate:-1;
        auto& Opponent=State.P[0];
        if (Kind==4 || Kind==5)
        {
            Opponent.Active=1; Opponent.Life=++Life; Opponent.Shield=0;
            Opponent.Pos=P.Pos+FVector(-310,0,0);
            if (Kind==4)
            {
                P.HP=18; // Visible enemy and a useful H4 close to the route.
                Opponent.Pos=P.Pos+FVector(250,0,0);
            }
            else
            {
                Opponent.Yaw=0;
                Shoot(0,Pressure); ResolveHits();
                if (P.Ground || P.HP!=82) ++Errors;
            }
        }
        const int Health=P.HP;
        int End=-1,Chosen=-1,FirstSafe=-1,MinHP=P.HP;
        int Reversals=0,Previous=-1,Older=-1;
        bool Good=true;
        for (int Step=1;Step<=780 && P.Alive();++Step)
        {
            ++State.Frame; ++State.ActiveSteps;
            FVector Before[Capacity]{};
            Before[I]=P.Pos; Before[0]=Opponent.Pos;
            FIntent Input;
            BotIntent(I,Input);
            if (B.Door>=0) Chosen=B.Door;
            if (B.Index>=0)
            {
                const int Next=B.Path[B.Index].To;
                if (Previous!=Next)
                {
                    if (Older==Next) ++Reversals;
                    Older=Previous; Previous=Next;
                }
            }
            Good&=FMath::Abs(int(Input.Forward))<=1 && FMath::Abs(int(Input.Right))<=1 && Input.Life==P.Life && Input.Seq==P.Ack+1 &&
                !(Input.Keys&(Trigger|Alternate)) && B.Task==ETask::Evacuate;
            P.Ack=Input.Seq;
            Simulate(I,P,Input,State.ActiveSteps);
            FloodDamage();
            MinHP=FMath::Min(MinHP,P.HP);
            Supplies(Before);
            const auto At=P.Pos-Offset;
            if (At.Z<=300) FirstSafe=-1;
            if (FirstSafe<0 && At.Z>300) FirstSafe=Step;
            if (P.Ground && At.Z>=396)
            {
                End=Step;
                break;
            }
        }
        const auto At=P.Pos-Offset;
        Good&=End>0 && P.Alive() && Chosen>=0 && Reversals<2 &&
              (Gate<0 || Chosen==Gate) && (Start>=4200 || MinHP>=Health);
        if (!Good) ++Errors;
        ++Trials;
        UE_LOG(LogTemp,Display,TEXT("ESC route %d %d %d %d %d %d %d %d %d %d %d %.1f %.1f %.1f %d"),
            Bots->Level,Kind,Id,Gate,Chosen,End,FirstSafe,MinHP,B.Recoveries,Reversals,int(Good),
            At.Y,-At.X,At.Z,int(P.HP));
    };
    for (int J=0;J<M.Nodes.Num();++J)
    {
        const auto& N=M.Nodes[J];
        if (!N.Low()) continue;
        for (int Gate=0;Gate<2;++Gate)
        {
            const double Face=(M.Nodes[N.Next[Gate]].Feet-N.Feet).Rotation().Yaw;
            for (int Facing=0;Facing<2;++Facing)
                Run(Facing,J,N.Feet,Gate,3300,Face+180*Facing);
        }
        Run(2,J,N.Feet,-1,4200,167);
        Run(3,J,N.Feet,-1,3300,167);
    }
    Run(4,0,Flow::P(23,37,0),-1,3300,0);
    Run(5,0,Flow::P(27,30,0),-1,4200,180);
    Run(5,1,Flow::P(48,33,0),-1,4200,180);
    Run(6,1,Flow::P(32,12.05,4),-1,4200,180,FVector(-475,0,0));
    Run(6,2,Flow::P(41.95,35.2,8),-1,4200,-90,FVector(0,-500,0));
    Run(6,3,Flow::P(31,43.95,4),-1,4200,0,FVector(475,0,0));
    int Id=0;
    for (FVector V:{Flow::P(18.5,12.5,0),Flow::P(53.5,43.5,0),Flow::P(24.5,29.9,0),
            Flow::P(49.5,21.5,0),Flow::P(20,30.6,0),Flow::P(42.6,26,0),
            Flow::P(29.5,33.8,0),Flow::P(53.4,12.6,0),Flow::P(18.6,43.4,0)})
        Run(7,++Id,V,-1,4200,23);
    // Dry landings. At the seam the capsule can still be supported by
    // the slope even though the runner has reached the endpoint in XY.
    // Reconstruct the R3 retreat and mirror across the bridge at R4.
    for (int Side=0;Side<2;++Side)
    for (int K=0;K<8;++K)
    {
        State=FState{}; State.Phase=Play; State.Cycle=true; State.Round=2;
        State.Frame=495; State.ActiveSteps=191;
        auto& P=State.P[I]; auto& B=Bots->Mind[I];
        B=FBotBrain{}; Bots->ClosedExit=-1;
        P.Active=1; P.Bot=Bots->Level; P.Life=12; P.Shield=0; P.HP=16;
        P.Yaw=45*K; P.Ground=true;
        const double Sign=Side?-1.:1.;
        P.Pos=P.Spawn=Flow::P(K%2?46.4:46.8,Side?43.99:12.01,4.05)+Offset;
        P.Speed=FVector(0,K<4?245.:-245.,0);
        int Flat=0,Heal=0,Drawn=0,Locked=0,First=-1;
        for (int Step=1;Step<=420;++Step)
        {
            ++State.Frame; ++State.ActiveSteps;
            FVector Before[Capacity]{}; Before[I]=P.Pos;
            FIntent Input;
            BotIntent(I,Input);
            if (Step==1) First=B.Goal;
            if (P.Normal.Z<.999) ++Drawn;
            if (B.RampExit==(Side?56:53)) ++Locked;
            P.Ack=Input.Seq;
            Simulate(I,P,Input,State.ActiveSteps);
            Supplies(Before);
            if (!Flat && P.Ground && P.Normal.Z>.999 && (P.Pos.X-(Side?-4400.:-1200.))*Sign>50) Flat=Step;
            if (P.HP>16) { Heal=Step; break; }
        }
        const bool Ok=Drawn>0 && Flat>0 && Flat<=75 &&
            (Side || (First==9 && Heal>0 && Heal<240 && Site[P.LastSite].Id==TEXT("H2")));
        UE_LOG(LogTemp,Display,TEXT("ESC seam %d %d %d %d %d %d %d %d %d %d %.1f %.1f"),
            Bots->Level,Side+3,K,First,Flat,Heal,Drawn,Locked,B.Recoveries,int(Ok),P.Pos.Y,-P.Pos.X);
    }
    UE_LOG(LogTemp,Display,TEXT("ESC trials=%d errors=%d skill=%d"),Trials,Errors,Bots->Level);
}
#endif
