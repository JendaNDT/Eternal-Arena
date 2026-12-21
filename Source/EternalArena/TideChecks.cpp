#include "Duel.h"
#if !UE_BUILD_SHIPPING
#include "Practice.h"
#include "FlowData.h"
#include "PrilivArena.h"

using namespace Tide;

void FDuel::CheckTide()
{
    int Checks=0,Errors=0;
    auto Expect=[&](bool Ok,const TCHAR* Label)
    {
        ++Checks;
        if (!Ok)
        {
            ++Errors;
            UE_LOG(LogTemp,Error,TEXT("TIDE failed %s n=%u"),Label,State.ActiveSteps);
        }
    };
    State.Cycle=true;
    const auto Offset=FVector(0,0,R.T.Half+.4);
    auto Place=[&](int I,double X,double Y,double Z)
    {
        auto& V=State.P[I];
        V=FPlayer{};
        V.Active=1; V.Life=++Life; V.Pos=V.Spawn=Flow::P(X,Y,Z)+Offset;
        V.Team=State.Teams?1+I%2:0;
        Reservations[I]=FSeat{};
    };
    for (int K=-1;K<=7201;++K)
    {
        State.ActiveSteps=7200+K;
        const int T=State.ActiveSteps%7200;
        const int H=FMath::Clamp(FMath::Min((T-3600)*5,(7200-T)*5),0,3000);
        Expect(Basin.Level(State.ActiveSteps)==H,TEXT("millimeters"));
        Expect(int(Basin.Phase(State.ActiveSteps))==(T<3300?0:T<3600?1:T<4200?2:T<6600?3:4),TEXT("phase"));
        for (int I=0;I<Sites;++I)
            Expect(Submerged(I,State.ActiveSteps)==(H>0 && (I==4 || I==5 || I==11 || I==14)),TEXT("rack"));
        for (int I:{13,14})
        {
            const auto Node=Flow::At(Flow::At(R.Plant->Data,TEXT("spawns")),*FString::Printf(TEXT("S%d"),I));
            Expect(Basin.Closed(State.ActiveSteps,Flow::V(Node,TEXT("feet_cm")))==(T>=3480),TEXT("spawn lock"));
        }
    }
    State.ActiveSteps=4200;
    for (int Depth:{-1,0,1,1199,1200,1201}) for (int Side:{-1,1})
    {
        double Z=(3000-Depth)*.001;
        auto A=Flow::P((Side<0?18:54)+Side*3*Z,Side<0?19:37,Z);
        Expect(WaterDepth(A+Offset,4200)==FMath::Max(0,Depth),TEXT("ramp depth"));
        Expect(FWaterStep{&Basin,3000}.Target(A,800)==(Depth>0?500:800),TEXT("ramp speed"));
        Expect(WaterDepth(A+Offset+FVector(400,0,0),4200)==0,TEXT("outside ramp"));
    }
    for (int Armor:{0,75})
    {
        State.Phase=Play;
        Place(0,26,28,0);
        auto& P=State.P[0];
        P.Armor=Armor;
        for (int I=1;I<=120;++I)
        {
            State.ActiveSteps=3840+I; FloodDamage();
            Expect(P.HP==100-I/6 && P.Armor==Armor && P.Safe(),TEXT("shield and armor"));
        }
        State.ActiveSteps=4200;
        for (int I=0;I<12;++I) { P.Pos.Z=Offset.Z+(I%2?180:0); FloodDamage(); }
        Expect(P.HP==79 && !P.Dose,TEXT("carry dose across shallows"));
    }
    // Real ground acceleration, carries and a jump while fully submerged.
    FIntent Move;
    Move.Forward=1;
    auto& A=State.P[0];
    Place(0,26,32,0);
    for (int I=0;I<40;++I) { State.ActiveSteps=3720; Simulate(0,A,Move,3720); FloodDamage(); }
    Expect(A.HP==100 && FMath::Abs(A.Speed.Size2D()-500)<.01,TEXT("shallow acceleration"));
    for (int I=0;I<40;++I) Simulate(0,A,Move,0);
    Expect(FMath::Abs(A.Speed.Size2D()-800)<.01,TEXT("dry speed"));
    for (int I=0;I<20;++I) Simulate(0,A,Move,4200);
    Expect(FMath::Abs(A.Speed.Size2D()-500)<.01,TEXT("deceleration"));
    Place(0,26,28,0);
    FIntent Jumping;
    Jumping.Keys=Held;
    double PeakZ=0;
    for (int I=0;I<120;++I)
    {
        State.ActiveSteps=4200+I;
        Simulate(0,A,Jumping,State.ActiveSteps);
        PeakZ=FMath::Max(PeakZ,A.Pos.Z-Offset.Z); FloodDamage();
    }
    Expect(A.HP==80 && FMath::Abs(PeakZ-122.5)<.2,TEXT("chain exposure"));

    // Legal W1 pickup, a ground impulse on the southern floor and failure conditions.
    FVector Before[Capacity]{};
    State.Frame=9100; State.ActiveSteps=4300;
    Place(0,61,28,4);
    Supplies(Before);
    Expect(A.Has(1) && A.Ammo==8,TEXT("piston pickup"));
    FIntent Shot;
    Shot.Yaw=180; Shot.Pitch=-60; Shot.Keys=Alternate; Shot.Weapon=1;
    A.Pos=Flow::P(31,38,0)+Offset;
    A.Weapon=1;
    const auto Original=A;
    for (int I=0;I<65;++I)
    {
        Shot.Keys=I?0:Alternate;
        Simulate(0,A,Shot,4300+I); FloodDamage();
    }
    UE_LOG(LogTemp,Display,TEXT("TIDE flight %.3f %.3f %.3f hp=%d ammo=%d"),A.Pos.X,A.Pos.Y,A.Pos.Z-Offset.Z,A.HP,A.Ammo);
    Expect(A.Ground && FVector::Dist(A.Pos,Flow::P(31,48,4)+Offset)<10 && A.HP==91 && A.Ammo==6,TEXT("impulse escape"));
    Shot.Keys=Alternate;
    for (int I=0;I<4;++I)
    {
        A=Original;
        if (I==0) A.HP=8;
        if (I==1) A.HP=9;
        if (I==2) A.Ammo=1;
        Shot.Pitch=I==3?-54:-60;
        Simulate(0,A,Shot,4200);
        Expect((A.Speed.Z>1000)==(I==1) && (I!=1 || A.HP==1),TEXT("boost limits"));
    }
    Shot.Pitch=-60;
    for (int I=0;I<2;++I)
    {
        A=Original;
        // Turbine wall and low clearance under the inclined bridge entrance.
        A.Pos=I?Flow::P(46,15,0)+Offset:Flow::P(35,21,0)+Offset;
        Shot.Keys=Alternate;
        double Top=0;
        for (int J=0;J<36;++J)
        {
            Simulate(0,A,Shot,4200);
            Shot.Keys=0;
            Top=FMath::Max(Top,A.Pos.Z-Offset.Z);
        }
        Expect(I?Top<520:-A.Pos.X<=2159,TEXT("solid obstacles"));
    }

    for (int Mode=0;Mode<2;++Mode) for (int Age:{239,240,241})
    {
        State=FState{}; State.Teams=Mode!=0; State.Cycle=true; State.Phase=Play;
        State.Frame=1000; State.ActiveSteps=4200;
        Place(0,26,28,0); Place(1,21,15,0);
        A.Shield=0;
        Expect(Damage(1,0,99,A.Pos),TEXT("first attack"));
        State.Frame+=Age;
        A.Dose=50;
        FloodDamage(); FloodDamage();
        Expect(!A.Alive() && A.Deaths==1 && A.Score==(Age>240?-1:0) && State.P[1].Score==(Age<=240?1:0),
            TEXT("last attacker"));
        if (Mode) Expect(State.Points[0]==A.Score && State.Points[1]==State.P[1].Score,TEXT("team credit"));
        Spawn(0);
        Expect(A.Alive() && A.HP==100 && A.Dose==0 && !A.LastShock && A.Pos.Z>400,TEXT("dry respawn"));
        A.Shield=0; A.Dose=50;
        Damage(1,0,100,A.Pos); FloodDamage();
        Expect(A.Deaths==2 && !A.LastShock,TEXT("single final shot"));
    }
    State=FState{}; State.Teams=State.Cycle=true; State.Phase=Play; State.ActiveSteps=4200;
    Place(0,26,28,0); Place(1,20,16,0);
    A.Shield=0;
    Damage(1,0,99,A.Pos); A.Dose=50;
    Place(2,61,28,4); Place(3,10,9,4);
    State.P[3].Team=1;
    A.Number=7;
    Balance();
    Expect(A.Team==2 && Reservations[0].Source<0 && !Damage(1,0,1,A.Pos),TEXT("switch sides"));
    FloodDamage();
    Expect(State.P[1].Score==0 && A.Score==-1 && A.Deaths==1,TEXT("no ally credit"));
    State=FState{}; State.Cycle=true; State.Phase=Play; State.ActiveSteps=4200;
    Place(0,26,28,0); Place(1,20,16,0);
    A.Shield=0; Damage(1,0,99,A.Pos); A.Dose=50;
    Peers[1].Confirmed=true; Peers[1].Identity=FGuid::NewGuid();
    Reservations[1].Identity=Peers[1].Identity;
    const FGuid Disconnected=Peers[1].Identity;
    Disconnect(1);
    FloodDamage();
    Expect(Ledger.Contains(Disconnected) && Ledger[Disconnected].Kills==1,TEXT("departed attacker ledger"));
    ClearOwnership(1);

    // Every phase, both teams, varying occupancy.
    State=FState{}; State.Cycle=State.Teams=true;
    int Picks=0;
    for (uint32 N:{3100u,3400u,3480u,3600u,3890u,4300u,6700u,7199u,7200u})
    {
        State.ActiveSteps=N;
        for (int Side=1;Side<=2;++Side) for (int I=0;I<100;++I)
        {
            for (int J=1;J<Seats;++J)
            {
                const auto Node=Flow::At(Flow::At(R.Plant->Data,TEXT("spawns")),
                    *FString::Printf(TEXT("S%d"),1+(I+J*3)%14));
                auto& Q=State.P[J];
                Q=FPlayer{}; Q.Active=J<=I%8; Q.Team=1+J%2; Q.Pos=Flow::V(Node,TEXT("center_cm"));
            }
            A=FPlayer{}; A.Team=Side; Spawn(0);
            Expect(A.Alive() && !Basin.Closed(N,A.Pos-Offset) && !WaterDepth(A.Pos,N),TEXT("safe spawn"));
            for (int J=1;J<Seats;++J)
                if (State.P[J].Alive()) Expect(FVector::Dist(A.Pos,State.P[J].Pos)>=200,TEXT("separation"));
            ++Picks;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("TIDE safe selections=%d"),Picks);
    // Pickup timers run even under water. Claim the same stand twice in one frame.
    for (int Stand:{4,5,11,14})
    {
        State=FState{}; State.Cycle=true; State.Phase=Play;
        auto Eligible=[&](int I)
        {
            Place(I,26,28,0);
            auto& Player=State.P[I];
            Player.Pos=Site[Stand].Pos+Offset;
            Player.HP=65; Player.Owned=3;
            Before[I]=Player.Pos;
        };
        Eligible(0);
        State.Frame=State.ActiveSteps=3240;
        Supplies(Before);
        Expect(State.Ready[Stand]==3240u+Site[Stand].Respawn && A.SupplySeq==1,TEXT("dry pickup"));
        const uint16 Gen=State.Generation[Stand];
        Eligible(0); Eligible(1);
        State.Frame=State.ActiveSteps=State.Ready[Stand];
        Supplies(Before);
        Expect(State.Generation[Stand]==Gen+1 && !State.Ready[Stand] && !A.SupplySeq &&
            !State.P[1].SupplySeq,TEXT("hidden restoration"));
        State.Frame=State.ActiveSteps=7199; Supplies(Before);
        Expect(State.Generation[Stand]==Gen+1 && !State.Ready[Stand],TEXT("underwater"));
        State.Frame=State.ActiveSteps=7200;
        Supplies(Before); Supplies(Before);
        Expect(State.Generation[Stand]==Gen+1 && State.Ready[Stand]==7200u+Site[Stand].Respawn && A.SupplySeq+State.P[1].SupplySeq==1,TEXT("one award"));
    }
    State=FState{}; State.Cycle=true; State.Phase=Play;
    Place(0,26,28,0); Place(1,21,15,0);
    State.ActiveSteps=3480; State.Remaining=32520;
    State.P[1].Active=0; A.Dose=40;
    BeginStep();
    Expect(State.Phase==Paused && State.ActiveSteps==3480,TEXT("pause"));
    State.P[1].Active=1; BeginStep(); FloodDamage();
    Expect(State.Phase==Resuming && A.Dose==40,TEXT("resume lock"));
    State.Remaining=1; BeginStep();
    Expect(State.Remaining==32520 && Fighting() && State.ActiveSteps==3480,TEXT("resume"));
    State.Remaining=1; State.ActiveSteps=36000;
    EndStep();
    Expect(State.Phase==Extra && !Basin.Level(State.ActiveSteps),TEXT("timed draw"));
    State.Phase=Play; State.Remaining=1234; State.ActiveSteps=4123;
    A.Score=Rules.Frags; State.P[1].Score=Rules.Frags;
    EndStep();
    Expect(State.Phase==Extra && State.ActiveSteps==4123,TEXT("early draw"));
    ++A.Score; EndStep();
    Expect(State.Phase==Results && State.ActiveSteps==4123,TEXT("results"));
    ResetArena(false);
    Expect(State.Phase==Warmup && !State.ActiveSteps && !A.Dose,TEXT("new round"));
    Place(0,26,28,0); Place(1,10,9,4);
    State.Phase=Play; State.ActiveSteps=4123; State.P[1].Active=0;
    BeginStep(); PauseEnd=Last-1; BeginStep();
    Expect(State.Phase==Results && State.Cancelled && State.ActiveSteps==4123,TEXT("timeout"));
    State.Phase=Play; State.Cycle=false;
    for (int J=0;J<180;++J) FloodDamage();
    Expect(A.HP==100 && !A.Dose && !Submerged(5,4200),TEXT("dry profile"));
    UE_LOG(LogTemp,Display,TEXT("TIDE checks=%d errors=%d"),Checks,Errors);
}
#endif
