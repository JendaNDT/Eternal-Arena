#include "AvatarMotion.h"
#include "CurrentEquipment.h"

namespace Tide
{
namespace
{
constexpr double Tau=2.*UE_PI;
double Ease01(double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);}
FTransform Link(FVector A,FVector B,FVector Up,double Length)
{
    return FTransform(FRotationMatrix::MakeFromXZ(B-A,Up).ToQuat(),A,FVector(FVector::Dist(A,B)/Length,1,1));
}
}

// Analytic two-link IK. The pole specifies the side of the bend, including
// when the target is very close to the shoulder. Keep the end socket exact.
FVector FAvatarMotion::Hinge(FVector Base,FVector End,FVector Bend,double Upper,double Lower)
{
    const FVector Span=End-Base;
    const double L=Span.Size();
    if(L<.01)return Base+Bend.GetSafeNormal()*Upper;
    const FVector D=Span/L;
    FVector Pole=(Bend-D*(D|Bend)).GetSafeNormal();
    if(Pole.IsNearlyZero()) { FVector Other; D.FindBestAxisVectors(Pole,Other); }
    const double X=FMath::Clamp((L*L+Upper*Upper-Lower*Lower)/(2.*L),0.,L);
    return Base+D*X+Pole*sqrt(FMath::Max(1.,Upper*Upper-X*X));
}

void FAvatarMotion::Solve(FRig& S,const FPlayer& P,double Seconds,double Half,
    double Kick,double Hit,int Action,const FGesture& Gesture,bool Calm,FFloorProbe Floor)
{
    const bool Fresh=!S.Ready || S.Life!=P.Life || S.Number!=P.Number ||
        FVector::DistSquared(P.Pos,S.Previous)>180.*180.;
    if(Fresh)
    {
        S=FRig{};
        S.Ready=true; S.Life=P.Life; S.Number=P.Number;
        S.Previous=P.Pos; S.PreviousYaw=S.TravelYaw=P.Yaw;
        S.WasGround=P.Ground!=0; S.Weapon=P.Weapon; S.Rise=P.Safe()?1.:0.;
    }
    const FAvatarMotion Input=Sample(P,S.Phase,Seconds,Action);
    const double Dt=FMath::Clamp(Seconds,0.,.10);
    auto Smooth=[Dt](double A,double B,double Rate){return FMath::Lerp(A,B,1.-exp(-Rate*Dt));};
    auto Fade=[Dt](double& A,double Duration){A=FMath::Max(0.,A-Dt/Duration);};
    S.Clock+=Dt;
    const FVector Up=FVector::UpVector;
    const FVector Front=FRotator(0,P.Yaw,0).Vector(),SideDir=Up^Front;
    const double Velocity=P.Speed.Size2D();
    const double Travel=(P.Pos-S.Previous).Size2D();
    const bool Dead=!P.Alive();
    if(Dead) S.Fall=FMath::Min(1.,S.Fall+Dt/.58);
    S.Dying=Dead;
    const double Fold=Ease01(S.Fall);
    const double Delta=FMath::FindDeltaAngleDegrees(S.PreviousYaw,double(P.Yaw));
    S.Turn=Smooth(S.Turn,FMath::Clamp(Delta/FMath::Max(.001,Dt)/250.,-1.,1.),13.);
    S.PreviousYaw=P.Yaw;
    S.Previous=P.Pos;
    if(P.Weapon!=S.Weapon){ S.Weapon=P.Weapon; S.Switch=1; }
    if(!S.WasGround && Input.Contact) S.Land=FMath::Clamp(S.Plant/780.,.28,1.);
    S.Plant=Input.Contact?0.:FMath::Max(S.Plant,-Input.Vertical);
    S.Air=Smooth(S.Air,Input.Contact?0.:1.,21.);
    S.WasGround=Input.Contact;
    Fade(S.Land,.24);Fade(S.Rise,.39);Fade(S.Switch,.30);
    S.Take=Gesture.Pickup;
    const double Speed=FMath::Clamp(Velocity/570.,0.,1.);
    S.Run=Smooth(S.Run,Dead?0.:Speed,19.);
    const double Run=S.Run*(1.-S.Air);
    const double Jump=FMath::Clamp(Input.Vertical/730.,-1.,1.)*S.Air;
    const double Breath=sin(4.1*S.Clock)*.48;
    const double Stride=FMath::Clamp(95.+Velocity*.175,115.,285.);
    const double Advance=FMath::Min(Travel,Velocity*Dt*1.6+1.);
    if(Input.Contact && !Dead)S.Phase=FMath::Frac(S.Phase+Advance/Stride);
    const FVector Move=Velocity>1.?P.Speed.GetSafeNormal2D():Front;
    double Pivot=Velocity>1.?FMath::RadiansToDegrees(atan2(Input.Side,FMath::Abs(Input.Forward)+1.)):0.;
    Pivot=FMath::Clamp(Pivot,-35.,35.)*Run*(Input.Forward< -130.?-1.:1.);
    const double HipTurn=Pivot-9.*S.Turn+6.*Run*sin(Tau*S.Phase);
    S.TravelYaw=P.Yaw+HipTurn;
    const FQuat Waist=FRotator(0,S.TravelYaw,0).Quaternion();
    const double Dip=8.*S.Land+8.*S.Rise+4.*S.Take;
    const double Rock=sin(Tau*S.Phase)*Run;
    const double Recoil=Kick*(Calm?.22:1.);
    const double Flinch=Hit*(Calm?.15:1.);
    const double Thrust=Gesture.Launch;
    FVector Root=P.Pos+Up*(-9.5+Breath-Dip-46.*Fold-Run*(4.+3.1*cos(2*Tau*S.Phase))-
        S.Air*3.)+SideDir*(Rock*2.2+6.*Fold)-Front*(2.*Run+8.*Fold);
    const double Lean=FMath::Clamp(Input.Forward*.011,-6.,10.)*Run;
    S.Pitch=FMath::Clamp(double(P.Pitch),-80.,80.);
    const double Stoop=-5.-Lean-6.*S.Land+Flinch*10.+Recoil*3.-10.*S.Take-50.*Fold;
    FQuat Back=FRotator(Stoop+S.Pitch*.20,P.Yaw+HipTurn*.26+5.*Flinch,
        -3.*Rock+5.*S.Turn+FMath::Clamp(Input.Side*.008,-7.,7.)-17.*Fold).Quaternion();
    const FVector Chest=Root+Back.RotateVector({0,0,14});
    S.Joint[Pelvis]=FTransform(Waist,Root);
    S.Joint[Spine]=FTransform(Back,Chest);
    const FVector Neck=Chest+Back.RotateVector({2,0,48});
    const FQuat Look=FRotator(S.Pitch*.76-4.*S.Land-16.*Fold,P.Yaw+S.Turn*5.,-Flinch*8.-18.*Fold).Quaternion();
    S.Joint[Helmet]=FTransform(Look,Neck+Look.RotateVector({2.,0,14.}));

    // The trigger hand leads. Both wrists solve against the shared G sockets.
    const double Raise=Ease01(S.Switch)+.46*S.Rise+.35*S.Take;
    const bool Alt=Action==Disc || Action==Pressure || Action==Shard || Action==Dart;
    const FQuat Aim=FRotator(S.Pitch-Recoil*(Action==Boost?-9.:Alt?6.:3.)-33.*Raise-42.*Fold,
        P.Yaw+10.*Raise,Raise*32.+(Alt?Recoil*7.:0.)-32.*Fold).Quaternion();
    const FVector PivotPoint=Chest+Back.RotateVector({2,10,37});
    const FVector Mount=PivotPoint+Aim.RotateVector({32.-Recoil*5.-3.*Raise,0,1.})-
        Up*(3.*Raise+4.*Thrust);
    S.Joint[Tool]=FTransform(Aim,Mount,FVector(1.09));
    for(int I=0;I<2;++I)
    {
        const double Sign=I?1.:-1.;
        const FVector Shoulder=Chest+Back.RotateVector({0,Sign*22.2,34.});
        const FVector Wrist=S.Joint[Tool].TransformPosition(Skiff::Cuff(P.Weapon,I));
        const FVector Elbow=Hinge(Shoulder,Wrist,SideDir*(Sign*.64)-Up-Front*.42,30.,29.);
        S.Joint[LeftArm+I]=Link(Shoulder,Elbow,Front,30.);
        S.Joint[LeftForearm+I]=Link(Elbow,Wrist,Up,29.);

        // A planted shoe stores a world point until toe-off. During swing it
        // follows the next tread. Only the rendered bones follow these probes.
        FSole& Foot=S.Sole[I];
        const double T=FMath::Frac(S.Phase+.5*I);
        const double Stand=FMath::Clamp(45./Stride,.15,.44);
        const double U=FMath::Clamp((T-Stand)/(1.-Stand),0.,1.);
        const double Step=Stride*Stand*.5;
        const double Sweep=T<Stand?Step-T*Stride:Step*(2.*Ease01(U)-1.)-10.*sin(Tau*U);
        const double Lift=sin(UE_PI*U)*Run*(17.+11.*Speed);
        const FVector Feet=P.Pos-Up*Half;
        FVector Target=Feet+Waist.RotateVector({Sign*5.*(1.-Run),Sign*(13.-3.*Run),0});
        Target+=Move*(Sweep*Run)+Front*(Fold*13.);
        const bool Contact=Input.Contact && !Dead && T<Stand && Run>.55 && Velocity>60.;
        const bool Keep=Contact && Foot.Locked && (Foot.Point-Target).Size2D()<13.;
        if(!Keep)
        {
            FGroundContact GroundAt=Input.Contact?Floor(Target):FGroundContact{Target,Up};
            Foot.Point=GroundAt.Point;
            Foot.Normal=GroundAt.Normal;
        }
        Foot.Locked=Contact;
        const double KneeLift=(I?1.:-1.)*(Jump*9.+Thrust*7.);
        const double TurnStep=FMath::Abs(S.Turn)*(1.-Run)*FMath::Max(0.,Sign*sin(S.Clock*14.))*6.;
        FVector Pad=Foot.Point+Up*(Lift+TurnStep+S.Air*(16.+KneeLift+5.*Thrust));
        Pad+=Front*(S.Air*(Sign*14.-6.+Jump*6.));
        const FVector Toe=FRotator(0,S.TravelYaw+Sign*(9.-6.*Run),0).Vector();
        const FQuat Surface=FRotationMatrix::MakeFromZX(Foot.Normal,Toe).ToQuat();
        const FQuat Shoe=Surface*FRotator(-Lift*.85-S.Air*(17.+Sign*9.),0,0).Quaternion();
        const FVector Ankle=Pad+Shoe.RotateVector({0,0,10.});
        S.Joint[LeftFoot+I]=FTransform(Shoe,Ankle);
    }
    // Grounding pass. Move the visual pelvis down when a trailing shoe
    // needs more reach on a ramp. Never stretch a boot to reach a lower deck.
    double Settle=0.;
    constexpr double Femur=41.5,Tibia=40.5;
    for(int I=0;I<2;++I)
    {
        const V3 D=Root+Waist.RotateVector({0,I?10.:-10.,0})-S.Joint[LeftFoot+I].GetLocation();
        const double Reach=Femur+Tibia-.38;
        const double Spare=FMath::Max(0.,Reach*Reach-D.SizeSquared2D());
        Settle=FMath::Max(Settle,D.Z-sqrt(Spare));
    }
    // Continuous height envelope, including both sides of a ramp lip. Point
    // normals jump at the seam. Distances to two treads vary continuously.
    double Clearance=0.;
    if(Input.Contact && Run>.01)
    {
        const V3 Base=P.Pos-Up*Half;
        const V3 Reach=Move*(26.*Run);
        double Below=Base.Z-FMath::Min(Floor(Base+Reach).Point.Z,Floor(Base-Reach).Point.Z);
        Clearance=FMath::Clamp(Below-1.,0.,16.);
    }
    S.Settle=FMath::Clamp(FMath::Max(Settle,Clearance),0.,18.);
    const FVector Offset=-Up*S.Settle;
    for(int K=0;K<LeftThigh;++K)S.Joint[K].AddToTranslation(Offset);
    S.Joint[Tool].AddToTranslation(Offset);
    for(int I=0;I<2;++I)
    {
        const double Sign=I?1.:-1.;
        const V3 Hip=Root+Offset+Waist.RotateVector({0,Sign*10.,0});
        auto& Boot=S.Joint[LeftFoot+I];
        const V3 Span=Boot.GetLocation()-Hip;
        const V3 Ankle=Hip+Span.GetClampedToMaxSize(Femur+Tibia-.12);
        Boot.SetLocation(Ankle);
        const V3 Knee=Hinge(Hip,Ankle,Boot.GetUnitAxis(EAxis::X)+SideDir*Sign*.18,Femur,Tibia);
        const V3 Out=Waist.GetAxisY();
        S.Joint[LeftThigh+I]=Link(Hip,Knee,(Knee-Hip)^Out,Femur);
        S.Joint[LeftShin+I]=Link(Knee,Ankle,(Ankle-Knee)^Out,Tibia);
    }
}
}
