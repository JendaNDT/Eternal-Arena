#include "AvatarMotion.h"
#include "CurrentEquipment.h"
#include "Practice.h"
#include "GameFramework/PlayerController.h"

using namespace Tide;

void FDuel::CrewChecks()
{
#if !UE_BUILD_SHIPPING
    int Problems=0,Count=0,Contacts=0,Hidden=0,Equal=0,Traversals=0;
    double WorstGrip=0,SlideCm=0,FloorError=0,RateError=0,Stretch=0;
    auto Expect=[&](bool Ok,const TCHAR* Label)
    {
        ++Count;
        if(!Ok && ++Problems<=12)UE_LOG(LogTemp,Error,TEXT("CREW failed %s at %d"),Label,Count);
    };
    const double Half=R.T.Half+.4;
    auto At=[&](double X,double Y,double Z){return V3(-100*Y,100*X,100*Z+Half);};
    auto GroundProbe=[&](V3 A)
    {
        FHitResult H;
        if(Wall(A+AxisZ*37.,A-AxisZ*41.,0,&H) && H.ImpactNormal.Z>.62)
            return FGroundContact{H.ImpactPoint,H.ImpactNormal};
        return FGroundContact{A,AxisZ};
    };
    auto CheckPose=[&](const FRig& Rig,const FPlayer& P)
    {
        for(auto& Joint:Rig.Joint)Expect(Joint.IsValid(),TEXT("finite transform"));
        for(int I=0;I<2;++I)
        {
            V3 Wrist=Rig.Joint[LeftForearm+I].TransformPosition({29,0,0});
            V3 Grip=Rig.Joint[Tool].TransformPosition(Skiff::Cuff(P.Weapon,I));
            WorstGrip=FMath::Max(WorstGrip,V3::Dist(Wrist,Grip));
            Expect(V3::Dist(Wrist,Grip)<.01,TEXT("wrist"));
            V3 Ankle=Rig.Joint[LeftShin+I].TransformPosition({40.5,0,0});
            Expect(V3::Dist(Ankle,Rig.Joint[LeftFoot+I].GetLocation())<.01,TEXT("ankle"));
        }
    };
    const V3 Low[]={At(18,19,0),At(54,37,0),At(46,12,4),At(46,44,4)};
    const V3 High[]={At(6,19,4),At(66,37,4),At(46,20,8),At(46,36,8)};
    Silent=true;
    for(int K=0;K<4;++K)for(int Sign:{1,-1})
    {
        V3 StartPos=Sign==1?Low[K]:High[K],End=Sign==1?High[K]:Low[K];
        V3 Dir=(End-StartPos).GetSafeNormal2D();
        FString Summary;
        TArray<V3> Reference;
        for(int Hz:{60,120,240})
        {
            FPlayer A;
            A.Active=1;A.Number=4;A.Life=10;A.Shield=0;
            A.Pos=A.Spawn=StartPos-Dir*100.;
            A.Weapon=K;A.Owned=15;
            FPlayer B=A;B.Bot=4;
            FRig RA,RB;
            FGesture Empty;
            int Locked=0;
            double Skid=0;
            for(int T=0;T<170;++T)
            {
                FPlayer Before=A;
                FIntent Ctl;Ctl.Yaw=Dir.Rotation().Yaw;Ctl.Forward=1;Ctl.Weapon=K;Ctl.Life=10;Ctl.Seq=T+1;
                Simulate(0,A,Ctl,0); Simulate(1,B,Ctl,0);
                Expect(A.Pos.Equals(B.Pos,.0001) && A.Speed.Equals(B.Speed,.0001) && A.Ground==B.Ground,TEXT("shared physics"));
                for(int Sub=1;Sub<=Hz/60;++Sub)
                {
                    FPlayer Body=A;
                    Body.Pos=FMath::Lerp(Before.Pos,A.Pos,Sub*60./Hz);
                    FPlayer Twin=Body;Twin.Bot=B.Bot;
                    const auto LastPose=RA;
                    FAvatarMotion::Solve(RA,Body,1./Hz,Half,0,0,-1,Empty,false,GroundProbe);
                    FAvatarMotion::Solve(RB,Twin,1./Hz,Half,0,0,-1,Empty,false,GroundProbe);
                    CheckPose(RA,Body);
                    ++Equal;
                    for(int J=0;J<JointCount;++J)
                        Expect(RA.Joint[J].Equals(RB.Joint[J],.0001),TEXT("bot/controller pose"));
                    for(int I=0;I<2;++I)
                    {
                        Stretch=FMath::Max(Stretch,RA.Joint[LeftShin+I].GetScale3D().X);
                        auto& F=RA.Sole[I];
                        if(!F.Locked || !LastPose.Sole[I].Locked || F.Normal.Z>.99)continue;
                        ++Locked;
                        const V3 ContactPoint=RA.Joint[LeftFoot+I].TransformPosition({0,0,-10});
                        const V3 Old=LastPose.Joint[LeftFoot+I].TransformPosition({0,0,-10});
                        Skid=FMath::Max(Skid,V3::Dist(ContactPoint,Old));
                        const double Distance=FMath::Abs((ContactPoint-Low[K]+AxisZ*Half)|F.Normal);
                        FloorError=FMath::Max(FloorError,Distance);
                        Expect(Distance<.8,TEXT("stance on real ramp"));
                    }
                }
                if(Hz==60)Reference.Add(RA.Joint[Spine].GetLocation());
                else if(T<Reference.Num())
                {
                    const double Error=V3::Dist(Reference[T],RA.Joint[Spine].GetLocation());
                    if(Error>RateError && Error>.6)
                        UE_LOG(LogTemp,Display,TEXT("CREW rate R%d dir=%d step=%d hz=%d settle=%.3f drift=%.3f"),
                            K+1,Sign,T,Hz,RA.Settle,Error);
                    RateError=FMath::Max(RateError,Error);
                }
                if(((A.Pos-End)|Dir)>50.)break;
            }
            Expect(((A.Pos-End)|Dir)>50.,TEXT("ramp traversal"));
            Expect(Locked>10,TEXT("stance samples"));
            Expect(Skid<.8,TEXT("support foot drift"));
            Contacts+=Locked;SlideCm=FMath::Max(Skid,SlideCm);
            ++Traversals;
            Summary+=FString::Printf(TEXT(" %dHz=%d/%.3f"),Hz,Locked,Skid);
        }
        UE_LOG(LogTemp,Display,TEXT("CREW ramp=R%d dir=%d contacts/slip%s"),K+1,Sign,*Summary);
    }
    Expect(Stretch<=1.001,TEXT("rigid shin"));
    Expect(RateError<1.,TEXT("common time samples"));
    // Opposite faces of K1..16 and the turbine. Include an unobstructed control.
    const int Blocks[][5]={{10,0,16,6,4},{24,6,30,12,4},{50,0,56,6,4},{62,9,66,16,4},
        {66,21,72,25,4},{56,30,60,34,4},{56,50,62,56,4},{34,44,40,50,4},
        {14,50,20,56,4},{6,39,12,44,4},{0,29,6,33,4},{10,22,14,26,4},
        {20,24,24,30,0},{50,21,54,25,0},{42,23,45,25,8},{47,31,50,33,8},{30,22,42,34,0}};
    for(const auto& Box:Blocks)
    {
        const double X=(Box[0]+Box[2])*.5,Y=(Box[1]+Box[3])*.5;
        bool AlongX=Box[0]>0 && Box[2]<72;
        V3 Eye=(AlongX?At(Box[0]-.65,Y,Box[4]):At(X,Box[1]-.65,Box[4]))+AxisZ*R.T.Eye;
        V3 Target=AlongX?At(Box[2]+.65,Y,Box[4]):At(X,Box[3]+.65,Box[4]);
        bool Visible=BadgeVisible(Eye,Target,Target+AxisZ*124);
        Expect(!Visible,TEXT("badge through cover"));
        Hidden+=!Visible;
    }
    Expect(BadgeVisible(At(25,19,0)+AxisZ*R.T.Eye,At(28,19,0),At(28,19,0)+AxisZ*124.),TEXT("open lane"));
    for(int W=0;W<4;++W)
    {
        FPlayer Body;
        Body.Active=1;Body.Life=80;Body.Number=1;Body.Weapon=W;Body.Pos=At(28,19,0);
        FGesture CueState;
        FRig Rig;
        for(int Angle=-85;Angle<=85;Angle+=5)for(int Speed:{-800,0,800})
        {
            Body.Yaw=Angle;Body.Pitch=Angle;
            Body.Speed=V3(0,Speed,0);
            FAvatarMotion::Solve(Rig,Body,1./60.,Half,.7,.5,Disc,CueState,false,GroundProbe);
            CheckPose(Rig,Body);
        }
        Body.Ground=0;Body.Speed.Z=R.T.Lift;CueState.Launch=1.;
        FAvatarMotion::Solve(Rig,Body,1./60.,Half,1.,0,Boost,CueState,false,GroundProbe);
        Expect(Rig.Air>0,TEXT("launch"));
        Body.Speed.Z=-700.;
        FAvatarMotion::Solve(Rig,Body,1./60.,Half,0.,0,-1,CueState,false,GroundProbe);
        Body.Ground=1;Body.Speed=V3::ZeroVector;
        FAvatarMotion::Solve(Rig,Body,1./60.,Half,0.,0,-1,CueState,false,GroundProbe);
        Expect(Rig.Land>.5,TEXT("impact"));
        Body.HP=0;
        for(int T=0;T<40;++T)FAvatarMotion::Solve(Rig,Body,1./60.,Half,0,0,-1,CueState,false,GroundProbe);
        Expect(Rig.Fall==1.,TEXT("down"));
        Body.HP=100;Body.Life++;Body.Shield=.9;CueState.Identify(Body.Life);
        FAvatarMotion::Solve(Rig,Body,1./60.,Half,0.,0,-1,CueState,false,GroundProbe);
        Expect(!Rig.Dying && Rig.Rise>0. && Rig.Land==0. && CueState.Launch==0.,TEXT("respawn"));
    }
    UE_LOG(LogTemp,Display,TEXT("CREW checks=%d errors=%d ramps=%d samples=%d locked=%d blocked=%d grip_cm=%.6f skid_cm=%.4f floor_cm=%.4f rate_cm=%.4f shin_scale=%.3f"),
        Count,Problems,Traversals,Equal,Contacts,Hidden,WorstGrip,SlideCm,FloorError,RateError,Stretch);
    FPlatformMisc::RequestExitWithStatus(false,Problems?1:0);
#endif
}
