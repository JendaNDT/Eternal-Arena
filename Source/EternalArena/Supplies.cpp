#include "Duel.h"
#include "Practice.h"
#include "PrilivArena.h"
#include "FlowData.h"

using namespace Tide;

void FDuel::Choose(int W)
{
    if (!Local.Alive()) return;
    if (Local.Has(W)) Weapon=W;
    else if (W>0 && W<=3)
    {
        static const TCHAR* Where[]={TEXT(""),TEXT("Píst   /   W1 nebo W2"),TEXT("Hřeben   /   W4 nebo W5"),TEXT("Vřeteno   /   W3 na ochozu")};
        R.Message=Where[W]; R.Feedback=1.3;
    }
}

void FDuel::Cycle(int Dir)
{
    for (int Step=1;Step<=4;++Step)
    {
        int W=(Weapon+Dir*Step+4)%4;
        if (Local.Has(W)) { Choose(W); break; }
    }
}

void FDuel::LoadSites()
{
    auto Data=Flow::At(R.Plant->Data,TEXT("markers"));
    static const TCHAR* Names[]={TEXT("W1"),TEXT("W2"),TEXT("W3"),TEXT("W4"),TEXT("W5"),
        TEXT("B1"),TEXT("B2"),TEXT("B3"),TEXT("H1"),TEXT("H2"),TEXT("H3"),TEXT("H4"),
        TEXT("M1"),TEXT("M2"),TEXT("M3"),TEXT("M4")};
    static_assert(UE_ARRAY_COUNT(Names)==Sites);
    const TCHAR* Types[]={TEXT(""),TEXT("piston"),TEXT("comb"),TEXT("spindle"),
        TEXT("plate50"),TEXT("plate25"),TEXT("health25"),TEXT("ammo")};
    for (int K=0;K<Sites;++K)
    {
        auto& S=Site[K];
        auto D=Flow::At(Data,Names[K]);
        S.Id=Names[K];
        S.Pos=Flow::V(D,TEXT("feet_cm"));
        S.Respawn=FMath::RoundToInt(Flow::N(D,TEXT("respawn_s"))*60.);
        for (int T=1;T<UE_ARRAY_COUNT(Types);++T)
            if (D->GetStringField(TEXT("kind"))==Types[T]) S.Type=T;
        if (!S.Type || S.Respawn<=0 || S.Respawn>1800)
            UE_LOG(LogTemp,Fatal,TEXT("Invalid stand %s"),*S.Id);
        State.Generation[K]=1;
    }
}

bool FDuel::Give(FPlayer& P,int Kind)
{
    auto Add=[](int& Value,int Amount,int Max)
    {
        if (Value>=Max) return false;
        Value=FMath::Min(Max,Value+Amount);
        return true;
    };
    if (Kind==4 || Kind==5) return Add(P.Armor,Kind==4?50:25,75);
    if (Kind==6) return Add(P.HP,25,100);
    if (Kind==7)
    {
        bool Changed=false;
        for (int W=1;W<=3;++W) if (P.Has(W)) Changed|=Add(P.Stock(W),Refill[W],Limit[W]);
        return Changed;
    }
    if (P.Has(Kind)) return Add(P.Stock(Kind),Refill[Kind],Limit[Kind]);
    P.Owned|=1<<Kind;
    P.Stock(Kind)=Initial[Kind];
    return true;
}

namespace
{
// Time interval of intersection with a vertical pickup cylinder, including grazing contacts.
bool Reach(FVector From,FVector To,double& Start)
{
    FVector Delta=To-From;
    Start=0; double End=1;
    if (FMath::Abs(Delta.Z)<1.e-7)
    {
        if (FMath::Abs(From.Z)>45) return false;
    }
    else
    {
        double A=(-45-From.Z)/Delta.Z,B=(45-From.Z)/Delta.Z;
        Start=FMath::Max(Start,FMath::Min(A,B)); End=FMath::Min(End,FMath::Max(A,B));
    }
    From.Z=Delta.Z=0;
    double A=Delta.SizeSquared(), B=Delta|From, C=From.SizeSquared()-85*85;
    if (A<1.e-7) return C<=0 && Start<=End;
    double Disc=B*B-A*C;
    if (Disc<0) return false;
    double Root=FMath::Sqrt(Disc);
    Start=FMath::Max(Start,(-B-Root)/A);
    return Start<=FMath::Min(End,(-B+Root)/A);
}
}

bool FDuel::Submerged(int K,uint32 Step) const
{
    return State.Cycle && Basin.Depth(Basin.Level(Step),Site[K].Pos)>0;
}

void FDuel::Supplies(const FVector Before[Capacity])
{
    for (int K=0;K<Sites;++K)
    {
        const auto& S=Site[K];
        auto& Ready=State.Ready[K];
        if (Ready>State.Frame) continue;
        if (Ready)
        {
            Ready=0; ++State.Generation[K];
            if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL restore site=%s frame=%u gen=%d"),*S.Id,State.Frame,int(State.Generation[K]));
        }
        if (Submerged(K,State.ActiveSteps)) continue;
        int Winner=-1;
        double Time=2,Distance=1.e10;
        FPlayer Award;
        for (int I=0;I<Capacity;++I)
        {
            const auto& P=State.P[I];
            if (!P.Alive()) continue;
            const FVector Z(0,0,R.T.Half+.4);
            // Never sweep from the death position across the whole arena on respawn.
            const auto A=(P.Clock<.001?P.Pos:Before[I])-Z;
            const auto B=P.Pos-Z;
            double T;
            if (!Reach(A-S.Pos,B-S.Pos,T)) continue;
            const FVector Crossing=FMath::Lerp(A,B,T);
            if (Wall(Crossing+FVector(0,0,65),S.Pos+FVector(0,0,65))) continue;
            FPlayer Candidate=P;
            if (!Give(Candidate,S.Type)) continue;
            double D=FVector::DistSquared2D(Crossing,S.Pos);
            if (Time<T || (Time==T && (Distance<D || (D==Distance && !FMath::RandBool())))) continue;
            Time=T; Distance=D; Winner=I; Award=Candidate;
        }
        if (Winner<0) continue;
        Award.Shield=0; ++Award.SupplySeq; Award.LastSite=K;
        State.P[Winner]=Award;
#if !UE_BUILD_SHIPPING
        if (DryMetrics && Fighting())
            UE_LOG(LogTemp,Display,TEXT("DRY pickup %u %u %s"),State.Frame,Award.Life,*S.Id);
#endif
        Ready=State.Frame+S.Respawn;
        Cue(Collect,Winner,S.Pos,S.Pos,Winner,K);
        if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL take stage=%d site=%s slot=%d frame=%u gen=%d next=%u hp=%d armor=%d mask=%d ammo=%d,%d,%d weapon=%d safe=%d"),
            State.Stage,*S.Id,Winner,State.Frame,int(State.Generation[K]),Ready,Award.HP,Award.Armor,
            int(Award.Owned),Award.Ammo,Award.Comb,Award.Spindle,int(Award.Weapon),Award.Safe());
    }
}

void FDuel::Traps()
{
    for (int I=0;I<Capacity;++I)
    {
        auto& Z=State.Traps[I];
        if (!Z.Until) continue;
        if (State.Frame>=Z.Until)
        {
            if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL expire stage=%d frame=%u"),State.Stage,State.Frame);
            Z=FTrap{};
            continue;
        }
        FVector From(Z.Pos);
        for (int J=0;J<Capacity;++J)
        {
            const auto& Target=State.P[J];
            if (J==I || !Target.Alive() || (Z.Spent&(1u<<J))) continue;
            if (FVector::DistSquared(From,Target.Pos)<=250*250 && !Wall(From,Target.Pos)
                && Damage(I,J,40,From,false,Dart)) Z.Spent|=1u<<J;
        }
    }
}
