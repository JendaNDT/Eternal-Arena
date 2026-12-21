#include "Duel.h"
#include "Practice.h"
#include "FlowData.h"
#include "PrilivArena.h"
#include "Engine/World.h"

using namespace Tide;

namespace
{
// First entry into the vertical capsule inflated by the projectile radius.
double Entry(FVector A,FVector Unit,FVector Center,double Extra,const FFlowTuning& T)
{
    const FVector Offset=A-Center;
    const double Half=T.Half-T.Radius, Radius=T.Radius+Extra;
    double Best=1.e9;
    auto Solve=[&](FVector D,FVector V,bool Cylinder)
    {
        const double a=V.SizeSquared(), b=D|V, c=D.SizeSquared()-Radius*Radius;
        if (a<1.e-10 && c>0) return;
        const double Discriminant=b*b-a*c;
        if (Discriminant<0) return;
        const double Hit=c<=0?0:(-b-FMath::Sqrt(Discriminant))/a;
        if (Hit>=0 && (!Cylinder || FMath::Abs(Offset.Z+Unit.Z*Hit)<=Half)) Best=FMath::Min(Best,Hit);
    };
    Solve(FVector(Offset.X,Offset.Y,0),FVector(Unit.X,Unit.Y,0),true);
    for (int Sign:{-1,1}) Solve(Offset+FVector(0,0,Sign*Half),Unit,false);
    return Best;
}

double Surface(FVector Point,FVector Center,const FFlowTuning& T)
{
    const double Half=T.Half-T.Radius;
    Center.Z+=FMath::Clamp(Point.Z-Center.Z,-Half,Half);
    return FMath::Max(0.,FVector::Dist(Point,Center)-T.Radius);
}
}

bool FDuel::Wall(FVector A,FVector B,double Radius,FHitResult* Hit) const
{
    FHitResult Temp;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DuelWall),false,&R);
    if (Radius>0) return R.GetWorld()->SweepSingleByChannel(Hit?*Hit:Temp,A,B,FQuat::Identity,
        ECC_Visibility,FCollisionShape::MakeSphere(Radius),Q);
    return R.GetWorld()->LineTraceSingleByChannel(Hit?*Hit:Temp,A,B,ECC_Visibility,Q);
}

void FDuel::Spawn(int I)
{
    auto& P=State.P[I];
    auto& Enemy=State.P[1-I];
    const auto Starts=Flow::At(R.Plant->Data,TEXT("spawns"));
    double Best=-1.e6;
    int Index=-1;
    FVector Place{};
    float Yaw=0;
    for (int J=0;J<14;++J)
    {
        auto D=Flow::At(Starts,*FString::Printf(TEXT("S%d"),J+1));
        FVector A=Flow::V(D,TEXT("center_cm"))+FVector(0,0,.4);
        double Range=Enemy.Alive()?FVector::Dist(A,Enemy.Pos)*.01:24.;
        if (Range<2 || R.GetWorld()->OverlapBlockingTestByChannel(A,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(R.T.Radius,R.T.Half),FCollisionQueryParams(NAME_None,false,&R))) continue;
        FVector Eyes=FVector(0,0,R.T.Eye);
        bool Visible=Enemy.Alive() && (!Wall(Enemy.Pos+Eyes,A) || !Wall(Enemy.Pos+Eyes,A+Eyes));
        bool Threat=false;
        for (auto& B:State.Bolts) if (B.Id)
        {
            FVector From(B.Pos);
            if (FMath::PointDistToSegment(A,From,From+FVector(B.Velocity)*.5)<300) Threat=true;
        }
        double Rank=FMath::Min(Range,24.)-12*Visible-8*Threat-6*(Last-Used[J]<6)
            -4*(P.Life && FVector::Dist(A,Death[I])<800)+FMath::FRand()*.1;
        if (Range>=10 && !Visible && !Threat) Rank+=50;
        if (Rank>Best) { Best=Rank; Place=A; Yaw=Flow::N(D,TEXT("yaw_deg")); Index=J; }
    }
    if (Index<0) { P.Active=1; P.HP=0; P.Return=.15; return; }
    Used[Index]=Last;
    auto Score=P.Score;
    P=FPlayer{};
    P.Active=1; P.Life=++Life; P.Score=Score;
    P.Pos=P.Spawn=Place; P.Yaw=Yaw;
    Peers[I].Queue.Reset();
    UE_LOG(LogTemp,Display,TEXT("DUEL spawn slot=%d S%d life=%u hp=%d ammo=%d shield=%.1f range=%.1f"),
        I,Index+1,P.Life,P.HP,P.Ammo,P.Shield,Enemy.Alive()?FVector::Dist(Place,Enemy.Pos)*.01:0.);
}

void FDuel::Apply(const FPlayer& P)
{
    R.Pos=P.Pos; R.Speed=P.Speed; R.FloorN=P.Normal;
    R.Clock=P.Clock; R.Edge=P.Edge; R.Queue=P.Queue; R.Locked=P.Locked; R.NextFire=P.Next;
    R.Stride=P.Stride; R.Grounded=P.Ground!=0; R.HP=P.HP; R.Ammo=P.Ammo;
    R.Waiting=R.Fire=false;
}

void FDuel::Simulate(int I,FPlayer& P,const FIntent& C)
{
    if (!P.Alive()) return;
    P.Yaw=C.Yaw; P.Pitch=C.Pitch;
    if (C.Weapon!=P.Weapon)
    {
        P.Weapon=C.Weapon;
        if (!Silent) R.Feedback=0;
        P.Next=FMath::Max(P.Clock+.30,P.Next);
    }
    const bool B=(C.Keys&Alternate)!=0;
    const int Mode=P.Weapon?(B?Pressure:Rocket):(B?Disc:Beam);
    bool Boosting=false;
    if ((B || (C.Keys&Trigger)) && P.Clock+1.e-7>=P.Next)
    {
        Boosting=Mode==Pressure && P.Ground && -P.Pitch>=R.T.MinDown;
        if ((!P.Weapon || P.Ammo>=(B?2:1)) && (!Boosting || P.HP>R.T.Cost))
        {
            P.Shield=0;
            if (!Boosting)
            {
                if (P.Weapon) P.Ammo-=B?2:1;
                // Preserve the fractional remainder for continuous automatic fire.
                double At=P.Clock;
                if (Mode==Beam && P.Next>0 && At-P.Next<StepTime) At=P.Next;
                P.Next=At+(Mode==Beam?.12:Mode==Disc?.65:Mode==Rocket?.82:.95);
                if (Server) Shoot(I,Mode);
                else if (!Silent) R.Tone(7+Mode);
            }
            else if (Server) Cue(Boost,I,P.Pos,P.Pos-FVector(0,0,94));
            if (!Silent) Kick=1;
        }
        else
        {
            Boosting=false;
            if (!Silent && (B || R.Feedback<=0))
            {
                R.Message=P.Ammo<(B?2:1)?TEXT("Chybí nálože   /   1   Spona"):TEXT("Málo zdraví na odraz");
                R.Feedback=.8; R.Tone(5);
            }
        }
    }
    Apply(P);
    const auto Look=R.Look;
    R.Look=P.Aim();
    if (C.Keys&Hop) R.Queue=R.Clock;
    R.Fire=Boosting;
    int Hops=R.Hops;
    auto Wish=FRotator(0,P.Yaw,0).RotateVector(FVector(C.Forward,C.Right,0));
    R.Advance(StepTime,Wish,(C.Keys&Held)!=0);
    R.Look=Look;
    P.Pos=R.Pos; P.Speed=R.Speed; P.Normal=R.FloorN;
    P.Clock=R.Clock; P.Edge=R.Edge; P.Queue=R.Queue; P.Locked=R.Locked; P.Next=R.NextFire;
    P.Stride=R.Stride; P.Ground=R.Grounded; P.HP=R.HP; P.Ammo=R.Ammo;
    if (FVector::Dist(P.Pos,P.Spawn)>300) P.Shield=0;
    if (Server && R.Hops>Hops && !Boosting) Cue(Leap,I,P.Pos,P.Pos);
}

void FDuel::Cue(int Kind,int I,FVector A,FVector B,int Target,int Amount)
{
    const uint32 Id=++State.LastCue;
    State.Cues[(Id-1)%UE_ARRAY_COUNT(State.Cues)]={FVector3f(A),FVector3f(B),Id,uint8(Kind),uint8(I),uint8(Target),uint8(Amount)};
    if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL event stage=%d t=%d kind=%d from=%d to=%d amount=%d"),State.Stage,State.Age,Kind,I,Target,Amount);
}

bool FDuel::Damage(int I,int Victim,int Amount,FVector From)
{
    auto& P=State.P[Victim];
    if (!P.Alive() || P.Safe() || Amount<=0) return false;
    P.HP=FMath::Max(0,P.HP-Amount);
    Cue(Hit,I,From,P.Pos,Victim,Amount);
    if (!P.HP)
    {
        P.Return=2; P.Speed=FVector::ZeroVector; Death[Victim]=P.Pos;
        Peers[Victim].Queue.Reset();
        State.P[I].Score+=Victim==I?-1:1;
        Cue(Down,I,From,P.Pos,Victim);
    }
    return true;
}

void FDuel::Shoot(int I,int Kind)
{
    auto& P=State.P[I]; auto& Target=State.P[1-I];
    FVector A=P.Pos+FVector(0,0,R.T.Eye), Unit=P.Aim().Vector();
    FVector Muzzle=A+Unit*55+P.Aim().RotateVector(FVector(0,13,-12));
    if (Kind==Beam)
    {
        // Only rewind the other capsule. Never trust a client-provided timestamp or target.
        // The displayed snapshot has travelled to the player AND the intent has travelled back.
        // Include display interpolation and bound the whole history search to 250 ms.
        int Frames=Delay+FMath::Clamp(FMath::RoundToInt(State.Ping[I]*.06)+Peers[I].Queue.Num(),0,11);
        const auto& Past=History.Num()>=Frames?History[History.Num()-Frames].P[1-I]:Target;
        double Distance=4800;
        FHitResult Cover;
        if (Wall(A,A+Unit*Distance,0,&Cover)) Distance=Cover.Distance;
        double D=Entry(A,Unit,Past.Pos,0,R.T);
        if (Past.Alive() && Past.Life==Target.Life && D<Distance)
        {
            Distance=D;
            if (!Past.Safe()) Damage(I,1-I,14,A);
        }
        Cue(Beam,I,Muzzle,A+Unit*Distance);
        if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL rewind frames=%d ping=%.1f live_hit=%d past_hit=%d"),
            Frames,State.Ping[I],Entry(A,Unit,Target.Pos,0,R.T)<4800,D<4800);
    }
    else if (Kind==Pressure)
    {
        FVector V=Target.Pos-A;
        Cue(Pressure,I,Muzzle,A+Unit*600);
        if (Target.Alive() && V.Size()<=600 && (V.GetSafeNormal()|Unit)>=.8660254 &&
            !Wall(A,Target.Pos) && Damage(I,1-I,18,A) && Target.Alive())
        {
            Target.Speed=(Target.Speed+Unit.GetSafeNormal2D()*880).GetClampedToMaxSize2D(R.T.Cap);
            Target.Speed.Z=FMath::Max(360.,Target.Speed.Z);
            Target.Ground=0; Target.Edge=-100;
        }
    }
    else
    {
        for (auto& B:State.Bolts) if (!B.Id)
        {
            B={FVector3f(A),FVector3f(Unit*(Kind==Disc?2500:3200)),++Serial,uint8(I),uint8(Kind),0,uint8(Kind==Disc?96:120)};
            Cue(Kind,I,Muzzle,A+Unit*80);
            break;
        }
    }
}

void FDuel::Projectiles()
{
    for (auto& B:State.Bolts)
    {
        if (!B.Id) continue;
        const int I=B.Owner;
        double Time=StepTime;
        for (int Segment=0;Segment<2 && Time>0;++Segment)
        {
            FVector A(B.Pos), V(B.Velocity), End=A+V*Time, Unit=V.GetSafeNormal();
            auto& Target=State.P[1-I];
            FHitResult Cover;
            bool Block=Wall(A,End,10,&Cover);
            double Distance=Block?Cover.Distance:V.Size()*Time;
            double D=Entry(A,Unit,Target.Pos,10,R.T);
            bool Direct=Target.Alive() && D<Distance;
            if (!Direct && !Block) { B.Pos=FVector3f(End); break; }
            FVector Point=Direct?A+Unit*D:FVector(Cover.Location);
            if (B.Kind==Disc && !Direct && !B.Banked && FMath::Abs(Cover.Normal.Z)<.5)
            {
                B.Banked=1;
                B.Pos=FVector3f(Point+Cover.Normal*.3);
                B.Velocity=FVector3f(V.MirrorByVector(Cover.Normal));
                Time*=1-Cover.Time;
                Cue(Bounce,I,Point,Point+FVector(B.Velocity)*.04);
                continue;
            }
            B.Id=0;
            if (B.Kind==Disc)
            {
                if (Direct) Damage(I,1-I,38,A);
                Cue(Fizzle,I,Point,A);
            }
            else
            {
                Cue(Burst,I,Point,A);
                for (int J:{0,1})
                {
                    if (Direct && J!=I) { Damage(I,J,76,A); continue; }
                    auto& Victim=State.P[J];
                    double Range=Surface(Point,Victim.Pos,R.T);
                    if (!Victim.Alive() || Range>=350) continue;
                    bool Occluded=Wall(Point,Victim.Pos);
                    if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL splash stage=%d victim=%d cm=%.1f blocked=%d"),State.Stage,J,Range,Occluded);
                    if (!Occluded) Damage(I,J,FMath::RoundToInt((1-Range/350)*(J==I?30:60)),Point);
                }
            }
            break;
        }
        if (--B.Ticks==0) B.Id=0;
    }
}
