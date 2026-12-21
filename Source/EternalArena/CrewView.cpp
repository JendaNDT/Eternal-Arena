#include "AvatarMotion.h"
#include "Practice.h"
#include "PrilivArena.h"
#include "CrewSuit.h"
#include "PrilivView.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Tide;

bool FDuel::BadgeVisible(FVector Eye,FVector Body,FVector Label) const
{
    // Test the torso, visor and the actual billboard. No projection over cover.
    return !Wall(Eye,Body) && !Wall(Eye,Body+AxisZ*60.) && !Wall(Eye,Label,3.);
}

void FDuel::CrewView(int Slot,double Dt)
{
    const FPlayer& P=Remote[Slot];
    FPeerModel& M=Models[Slot];
    const bool Alive=P.Alive();
    if(M.Shell && (M.Side!=P.Team || (P.Active && M.Rig.Number!=P.Number)))M.Clear();
    if(!M.Shell && !Alive)return;
    if(!M.Shell)
    {
        M.Side=P.Team;
        const Breaker::FLivery L(P.Team);
        Strait::FCasing Parts[JointCount];
        Breaker::Harness(Parts[Spine],L);
        Breaker::Helmet(Parts[Helmet],L);
        Breaker::Belt(Parts[Pelvis],L);
        for(int I=0;I<2;++I)
        {
            double Side=I?1.:-1.;
            Breaker::Upper(Parts[LeftArm+I],L,Side);
            Breaker::Bracer(Parts[LeftForearm+I],L,false);
            Breaker::Thigh(Parts[LeftThigh+I],L,Side);
            Breaker::Shin(Parts[LeftShin+I],L,Side);
            Breaker::Shoe(Parts[LeftFoot+I],L);
        }
        auto Skin=[&](Strait::FCasing& G){return R.Plant->Current?R.Plant->Finish(G):R.Plant->Mesh(G,false);};
        for(int I=0;I<Tool;++I)M.Segments[I]=Skin(Parts[I]);
        M.Shell=M.Segments[Spine]; // legacy render test counts visible torsos
        for(int W=0;W<4;++W)
        {
            Strait::FCasing Gun;
            Skiff::Carbine(Gun,W,false,true);
            M.Hand[W]=Skin(Gun);
        }
        FPrilivMesh Field;
        for(int Row:{-1,1})
        {
            for(int J=0;J<6;++J)
            {
                double A=Circle*J/6.;
                V3 U=Strait::Radial(AxisX,AxisY,A),V=AxisZ^U;
                V3 Q=U*43.+AxisZ*(Row*59.);
                Field.Bar(Q-AxisZ*6.,Q+AxisZ*6.,2.,2.,Ice);
                Field.Bar(Q+AxisZ*(Row*6.),Q+V*8.+AxisZ*(Row*6.),1.8,1.8,Ice);
            }
            Field.Ring(AxisZ*Row*83.,AxisX,AxisY*Row,40.,2.2,Ice,32);
        }
        M.Field=R.Plant->Mesh(Field,true);
        M.Field->SetCastShadow(false);
        if(P.Team)
        {
            Strait::FCasing Badge;
            C Tone=RGB(P.Team==1?0x56deff:0xff9a22)*1.45f;
            if(P.Team==1)
            {
                Badge.Ring({0,0,0},AxisY,AxisZ,14.,6.,Dark,24);
                Badge.Ring({1,0,0},AxisY,AxisZ,13.,3.8,Tone,24);
                Badge.Ring({1,0,0},AxisY,AxisZ,4.,4.,Tone,16);
                Badge.Box({.3,0,-18},{2,25,3},Tone);
            }
            else
            {
                for(double S:{-1.,1.})
                {
                    Badge.Bar({0,0,15},{0,S*15.,-11},7,7,Dark);
                    Badge.Bar({2,0,15},{2,S*15.,-11},4,4,Tone);
                }
                Badge.Box({0,0,-11},{6,35,6},Dark);
                Badge.Box({2,0,-11},{4,34,4},Tone);
                Badge.Bar({1,-11,-21},{1,11,-16},3,3,Tone);
            }
            M.Badge=R.Plant->Mesh(Badge,true);
            M.Badge->SetCastShadow(false);
        }
    }
    FRig& Rig=M.Rig;
    if(!P.Active || P.Waiting || (!Alive && (P.Life!=Rig.Life || Rig.Fall>=1.)))
    {
        for(auto* Part:M.Segments) if(Part) PrilivView::Show(Part,false);
        for(auto* Part:M.Hand) PrilivView::Show(Part,false);
        if(M.Badge) PrilivView::Show(M.Badge,false);
        PrilivView::Show(M.Field,false);
        Rig.Ready=false;
        return;
    }
    if(State.Frozen() && !R.Listen) Dt=0.;
    if(M.KickLife!=P.Life){M.Mode=-1;M.Kick=0.;}
    if(M.HitLife!=P.Life) M.Hit=0.;
    M.Action.Identify(P.Life);
    M.Kick=FMath::Max(0.,M.Kick-7*Dt);
    M.Hit=FMath::Max(0.,M.Hit-5*Dt);
    M.Action.Pickup=FMath::Max(0.,M.Action.Pickup-3.1*Dt);
    M.Action.Launch=FMath::Max(0.,M.Action.Launch-2.6*Dt);
    auto GroundProbe=[&](V3 A)
    {
        FHitResult H;
        if(Wall(A+AxisZ*37.,A-AxisZ*41.,0,&H) && H.ImpactNormal.Z>.62)
            return FGroundContact{H.ImpactPoint,H.ImpactNormal};
        return FGroundContact{A,AxisZ};
    };
    FAvatarMotion::Solve(Rig,P,Dt,R.T.Half+.4,M.Kick,M.Hit,M.Mode,M.Action,R.Steady,GroundProbe);
    for(int K=0;K<Tool;++K)
    {
        auto* Part=M.Segments[K];
        PrilivView::Show(Part,true);
        Part->SetWorldTransform(Rig.Joint[K]);
    }
    for(int W=0;W<4;++W)PrilivView::Show(M.Hand[W],Alive && W==P.Weapon);
    if(Alive) M.Hand[P.Weapon]->SetWorldTransform(Rig.Joint[Tool]);
    PrilivView::Show(M.Field,P.Safe());
    if(P.Safe())M.Field->SetWorldLocationAndRotation(P.Pos,FRotator(0,P.Yaw+(R.Steady?0.:Rig.Clock*65.),0));
    if(M.Badge)
    {
        const V3 Eye=R.GetActorLocation()+AxisZ*R.T.Eye;
        const V3 Point=P.Pos+AxisZ*124.;
        PrilivView::Show(M.Badge,Alive && Local.Alive() && BadgeVisible(Eye,P.Pos,Point));
        M.Badge->SetWorldLocationAndRotation(Point,(Eye-Point).Rotation());
        M.Badge->SetWorldScale3D(V3(FMath::Clamp(V3::Dist(Eye,Point)/1250.,.75,3.2)));
    }
    UMaterialInterface* Suit=R.Plant->Current?static_cast<UMaterialInterface*>(R.Plant->Shell.Get()):R.Plant->Metal.Get();
    auto* Wanted=M.Hit>.68 && !R.Steady?R.Plant->Beam.Get():Suit;
    if(M.Shell->GetMaterial(0)!=Wanted)M.Shell->SetMaterial(0,Wanted);
}
