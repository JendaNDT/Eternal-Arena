#include "Duel.h"
#include "AvatarMotion.h"
#include "Practice.h"
#include "PrilivArena.h"
#include "CrewSuit.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
using namespace Tide;

void FPeerModel::Clear()
{
    for(auto* Component:Segments) if(Component!=Shell && IsValid(Component))Component->DestroyComponent();
    for (auto* Cmp:{Shell,Head,Leg[0],Leg[1],Forearm[0],Forearm[1],Field,Badge,Hand[0],Hand[1],Hand[2],Hand[3]})
        if (IsValid(Cmp)) Cmp->DestroyComponent();
    *this=FPeerModel{};
}

// Remove only the runtime pieces created for this client, leaving the station intact.
void FDuel::ClearView()
{
    if (IsValid(R.Plant)) R.Plant->FloodView(0.,false);
    for (auto& M:Models) M.Clear();
    for(auto* Cuff:Sleeves)if(IsValid(Cuff))Cuff->DestroyComponent();
    for (auto* V:WeaponBody) if (IsValid(V)) V->DestroyComponent();
    for (auto* V:Slide) if (IsValid(V)) V->DestroyComponent();
    if (IsValid(FX)) FX->DestroyComponent();
    for (auto* V:{Water,Foam,Signs}) if (IsValid(V)) V->DestroyComponent();
    for (int I=0;I<Sites;++I)
        for (auto* V:{Bases[I],Goods[I],Beacon[I],Signal[I]}) if (IsValid(V)) V->DestroyComponent();
}

namespace
{
bool IsShot(int Mode){return Mode<=Boost || (Mode>=Fan && Mode<=Dart);}
int ShotVoice(int Mode){return Mode==Boost?2:Mode>=Fan?16+Mode-Fan:7+Mode;}
int ShotTool(int Mode){return Mode<=Disc?0:Mode<=Boost?1:Mode<=Shard?2:3;}
}

void FDuel::Discharge(uint32 Id,uint32 Seq,int Mode)
{
    // One tactile response per accepted trigger. Network replay is silent. If
    // prediction missed a shot, the ordered authoritative stream can supply it.
    FImpulse& Key=Predicted[Seq%UE_ARRAY_COUNT(Predicted)];
    if (Key.Life==Id && Key.Seq==Seq && Key.Mode==Mode) return;
    Key={Id,Seq,Mode};
    R.Tone(ShotVoice(Mode));
    Kick=Mechanism=1;
    LastMode=Mode;
    if(Mode==Boost){ LocalAction.Identify(Id); LocalAction.Launch=1.; }
    if (Lab || R.ShowArsenal) UE_LOG(LogTemp,Display,TEXT("GEAR impulse life=%u seq=%u mode=%d"),Id,Seq,Mode);
}

FVector FDuel::Muzzle(int Slot,int Mode,int Lane) const
{
    const int W=ShotTool(Mode);
    const auto* Gun=Slot==Me?WeaponBody[W]:Models[Slot].Hand[W];
    return Gun?Gun->GetComponentTransform().TransformPosition(
        Skiff::Tip(W,Mode==Disc || Mode==Pressure || Mode==Dart || Mode==Shard,Lane)):FVector::ZeroVector;
}

void FDuel::ToolsView(double Dt,FVector Eye,double Bob)
{
    const int W=Local.Weapon;
    if (W!=Equipped)
    {
        if(Equipped>=0) Change=1.;
        Equipped=W;
    }
    Change=FMath::Max(0.,Change-Dt/.29);
    Mechanism=FMath::Max(0.,Mechanism-Dt/(LastMode==Disc?.57:.28));
    const double Ease=Change*Change*(3.-2.*Change);
    double Pull=Kick*Kick*(R.Steady?.16:1.);
    const double Dip=Ease*(R.Steady?.12:1.);
    for(int I=0;I<4;++I)
    {
        bool Visible=Local.Alive() && I==W;
        WeaponBody[I]->SetVisibility(Visible);
        Slide[I]->SetVisibility(Visible);
    }
    for(auto* Cuff:Sleeves)if(Cuff)Cuff->SetVisibility(Local.Alive());
    if(!Local.Alive())return;
    if(Arms.Life!=Local.Life || !Arms.Ready)
    {
        Arms=FRig{};Arms.Ready=true;Arms.Life=Local.Life;
        Arms.WasGround=Local.Ground!=0; Arms.Rise=Local.Safe()?1.:0.;
    }
    LocalAction.Identify(Local.Life);
    if(Local.Ground && !Arms.WasGround)Arms.Land=FMath::Clamp(Arms.Plant/700.,.25,1.);
    Arms.Plant=Local.Ground?0.:FMath::Max(Arms.Plant,-Local.Speed.Z);
    Arms.WasGround=Local.Ground!=0;
    Arms.Clock+=Dt;
    Arms.Sway=FMath::Lerp(Arms.Sway,FMath::Clamp(FRotator(0,Local.Yaw,0).UnrotateVector(Local.Speed).Y/800.,-1.,1.),1.-exp(-Dt*14.));
    Arms.Land=FMath::Max(0.,Arms.Land-Dt*4.);
    Arms.Rise=FMath::Max(0.,Arms.Rise-Dt*2.7);
    LocalAction.Pickup=FMath::Max(0.,LocalAction.Pickup-Dt*3.);
    LocalAction.Launch=FMath::Max(0.,LocalAction.Launch-Dt*2.6);
    const double Weight=(R.Steady || LegacyCrew)?0.:1.;
    const double Offset=Weight*(Arms.Land*2.2+Arms.Rise*3.8+LocalAction.Pickup*2.9+
        FMath::Clamp(Local.Speed.Z/700.,-1.,1.)+LocalAction.Launch*.85+sin(Arms.Clock*4.1)*.14);
    // Keep an identical projection in the near field. The model stays inside
    // the camera's free space even if the player leans into a corner.
    const FQuat Look=R.Look.Quaternion();
    const FQuat Aim=Look*FRotator(4+Pull*3.-Dip*12,-8,Dip*21+Weight*(3.8*Arms.Sway-LocalAction.Pickup*7.)).Quaternion();
    V3 Shift=Look.RotateVector({42-Pull*3.4,21.5+Bob-.8*Weight*Arms.Sway,-23.3+.59*Bob-Dip*7-Offset});
    FHitResult Block;
    const V3 Reach=Shift+Aim.RotateVector(Skiff::Tip(W,false));
    const double Scale=Wall(Eye,Eye+Reach*.64,10,&Block)?
        FMath::Clamp(.64*Block.Time,.235,.64):.64;
    const FTransform Pose(Aim,Eye+Shift*Scale,V3(Scale));
    WeaponBody[W]->SetWorldTransform(Pose);
    if(!LegacyCrew)
    {
        for(int I=0;I<2;++I)
        {
            if(SleeveTeam!=Local.Team || !Sleeves[I])
            {
                if(IsValid(Sleeves[I]))Sleeves[I]->DestroyComponent();
                Strait::FCasing Mesh;
                Breaker::Bracer(Mesh,Breaker::FLivery(Local.Team),true);
                Sleeves[I]=R.Plant->Finish(Mesh);
                Sleeves[I]->SetCastShadow(false);
            }
            const FVector Elbow=Eye+Look.RotateVector(V3(13.,I?35.:-9.,-31.-Weight*Bob))*Scale;
            const FVector Wrist=Pose.TransformPosition(Skiff::Cuff(W,I));
            auto Q=FRotationMatrix::MakeFromXZ(Wrist-Elbow,Look.GetAxisZ()).ToQuat();
            Sleeves[I]->SetWorldTransform(FTransform(Q,Elbow,V3((Wrist-Elbow).Size()/29.,Scale*.84,Scale*.84)));
        }
        SleeveTeam=Local.Team;
    }
    double Drive=sin(UE_PI*Mechanism)*Mechanism*(R.Steady?.21:1.);
    double Spin=(1.-Mechanism*Mechanism)*(LastMode==Disc?720.:W==3?90.:30.);
    if (R.Steady) Spin=0.;
    const double Back=W==1?-5.:W==2?-6.:W==3?5.3:-2.;
    Slide[W]->SetWorldTransform(FTransform(FRotator(0,0,W==2?0.:Spin),
        Skiff::Sockets(W).Carrier+AxisX*(Back*Drive))*Pose);
}

void FDuel::Present(const FCue& Event)
{
    const bool Mine=Event.Owner==Me;
    if(Event.Life && State.P[Event.Owner].Life!=Event.Life &&
        (IsShot(Event.Kind) || Event.Kind==Petal || Event.Kind==Leap))return;
    if ((Event.Kind==Hit || Event.Kind==Down) && Event.TargetLife &&
        State.P[Event.Victim].Life!=Event.TargetLife)return;
    if (Lab || R.ShowArsenal) UE_LOG(LogTemp,Display,TEXT("GEAR accepted id=%u kind=%d owner=%d life=%u seq=%u"),
        Event.Id,Event.Kind,Event.Owner,Event.Life,Event.Input);
    Flashes.Add({Event,Last});
    if (IsShot(Event.Kind))
    {
        if (Mine) Discharge(Event.Life,Event.Input,Event.Kind);
        else
        {
            auto& Model=Models[Event.Owner];
            Model.KickLife=Event.Life?Event.Life:Remote[Event.Owner].Life;
            Model.Action.Identify(Model.KickLife);
            if(Event.Kind==Boost)Model.Action.Launch=1.;
            Models[Event.Owner].Mode=Event.Kind;
            Models[Event.Owner].Kick=1;
            R.WorldTone(ShotVoice(Event.Kind),FVector(Event.A));
        }
    }
    if (Event.Kind==Leap && !Mine) R.WorldTone(1,FVector(Event.A));
    if (Event.Kind==Anchor) R.WorldTone(24,FVector(Event.A));
    if (Event.Kind==Bounce) R.WorldTone(40,FVector(Event.A));
    if (Event.Kind==Fizzle) R.WorldTone(Event.Amount==Shard?41:Event.Amount==Dart?42:43,FVector(Event.A),.78f);
    if (Event.Kind==Burst) R.WorldTone(13,FVector(Event.A));
    if(Event.Kind==Collect && Event.Amount<Sites && Site[Event.Amount].Type<=3)
    {
        auto& Gesture=Mine?LocalAction:Models[Event.Owner].Action;
        Gesture.Identify(Event.Life);
        Gesture.Pickup=1.;
    }
    if (Event.Kind==Collect && !Mine)
    {
        const auto Point=FVector(Event.A)+AxisZ*65;
        if(!Wall(Local.Pos+AxisZ*R.T.Eye,Point)) R.WorldTone(20,Point,.52f);
    }
    if (Event.Kind==Hit)
    {
        if (Event.Victim==Me)
        {
            Hurt=1; Bearing=(FVector(Event.A)-Local.Pos).Rotation().Yaw;
            R.Tone(12);
        }
        else
        {
            Models[Event.Victim].HitLife=Event.TargetLife?Event.TargetLife:Remote[Event.Victim].Life;
            Models[Event.Victim].Hit=1;
            if (Mine) { Mark=1; Points=Event.Amount; R.Tone(11); }
        }
    }
    if (Event.Kind==Down)
    {
        if (Event.Victim==Me) R.Tone(15);
        else if (Mine) { Kill=1; R.Tone(14); }
    }
}

void FDuel::Visuals(double Dt)
{
    auto Fade=[Dt](double& Value,double Rate){ Value=FMath::Max(0.,Value-Rate*Dt); };
    Fade(Kick,7); Fade(Mark,3.8); Fade(Hurt,2); Fade(Kill,.75);
    Flashes.RemoveAll([&](const FFlash& F){return Last-F.Time>.42;});
    if (IsRunningCommandlet() || !FApp::CanEverRender()) return;
    const C Red=RGB(0xff3926), Amber=RGB(0xff9538), White=RGB(0xf9fcff);
    DrawSites(Dt);
    if (!FX)
    {
        auto Part=[&](FPrilivMesh& G,bool Light=false){ return R.Plant->Mesh(G,Light); };
        for (int I=0;I<4;++I)
        {
            Strait::FCasing Gun;
            Skiff::Carbine(Gun,I,true,false,!LegacyCrew);
            WeaponBody[I]=R.Plant->Current?R.Plant->Finish(Gun):Part(Gun);
            WeaponBody[I]->SetCastShadow(false);
            Strait::FCasing Mechanic;
            Skiff::Carrier(Mechanic,I);
            Slide[I]=R.Plant->Current?R.Plant->Finish(Mechanic):Part(Mechanic);
            Slide[I]->SetCastShadow(false);
        }
        FPrilivMesh Empty;
        FX=Part(Empty,true);
    }
    for (int Slot=0;Slot<Seats;++Slot) if (Slot!=Me) DrawPlayer(Slot,Dt);
    const V3 Eye=R.GetActorLocation()+AxisZ*R.T.Eye;
    const double Bob=!R.Steady && Local.Ground?sin(Local.Stride*.0264)*FMath::Min(1.,Local.Speed.Size2D()/600.):0;
    ToolsView(Dt,Eye,Bob);
    FPrilivMesh G;
    auto Spark=[&](V3 P,double Size,C Color)
    {
        if (R.Steady || FVector::DistSquared(P,Eye)<38*38) return;
        G.Box(P,V3(Size*.62),Color);
        for (V3 Axis:{AxisX,AxisY,AxisZ}) G.Bar(P-Axis*Size,P+Axis*Size,Size*.16,Size*.16,Color);
    };
    const C Mint=RGB(0x50ff8c), Lilac=RGB(0xce6eff);
    const C Palette[]={Ice,Gold,Mint,Lilac};
    DrawSignals(G);
    auto Flash=[&](int Slot,int W,int Mode,double Power)
    {
        if(Mode<0 || Mode==Boost || W!=ShotTool(Mode) || Power<.53 || R.Steady)return;
        auto& Gun=Slot==Me?WeaponBody[W]:Models[Slot].Hand[W];
        auto Pose=Gun->GetComponentTransform();
        const int Count=W==2?1:0;
        for(int I=-Count;I<=Count;++I)
        {
            V3 Point=Muzzle(Slot,Mode,I);
            auto End=Point+Pose.TransformVector({(W==2?10.:16.)*Power,0,0});
            if(V3::DistSquared(Eye,Point)<225.) continue;
            G.Bar(Point,End,1.7,1.7,White);
            for(double S:{-1.,1.})G.Bar(Point,End+Pose.TransformVector({-4,S*(W==2?3.:1.3),0}),1.1,1.1,Palette[W]);
        }
    };
    if(Local.Alive()) Flash(Me,Local.Weapon,LastMode,Kick);
    for(int J=0;J<Seats;++J)
        if(Me!=J && Remote[J].Alive())Flash(J,Remote[J].Weapon,Models[J].Mode,Models[J].Kick);
    for (auto& B:State.Bolts) if (B.Id)
    {
        V3 P(B.Pos), D=V3(B.Velocity).GetSafeNormal();
        C Tint=B.Kind==Shard?Mint:B.Kind==Dart?Lilac:B.Kind==Disc?Ice:Amber;
        V3 U=(AxisZ^D).GetSafeNormal(); if(U.IsZero())U=AxisX;
        V3 V=D^U;
        if(FVector::DistSquared(P,Eye)<38*38) continue;
        if(B.Kind==Disc)
        {
            V3 Tilt=(V+D*.48+U*(R.Steady?.3:.36*sin(Drift*27))).GetSafeNormal();
            for(double S:{-1.,1.})
            {
                V3 Across=(Tilt^D).GetSafeNormal();
                G.Ring(P,(Across^Tilt)*S,Across,22,6,Tint,24);
                G.Ring(P,(Across^Tilt)*S,Across,12,3,White,16);
            }
            G.Bar(P-U*13,P+U*13,3,3,White);
            for(double S:{-1.,1.})G.Bar(P+U*15*S,P+U*15*S-D*51,1.35,1.35,Tint);
        }
        else if(B.Kind==Rocket)
        {
            G.Block(P,D*12,U*5,V*5,Amber);
            for(auto A:{U,V,-U,-V})G.Bar(P+A*5,P-D*16+A*10,3,3,Gold);
            G.Bar(P-D*12,P-D*54,6,6,White);
            for(int J=1;J<6;++J)G.Bar(P-D*(40+15*J),P-D*(51+15*J),(6-J)*.82,(6-J)*.82,Amber);
        }
        else
        {
            const bool Long=B.Kind==Dart;
            G.Bar(P-D*(Long?59:27),P,4,4,White);
            for(double S:{-1.,1.})
                G.Bar(P-D*(Long?36:0),P-D*(Long?55:18)+U*S*(Long?7:10),3.7,3.7,Tint);
            G.Bar(P-D*84,P-D*23,1.8,1.8,Tint);
        }
    }
    for (int I=0;I<Capacity;++I)
    {
        const auto& Z=State.Traps[I];
        if (Z.Until<=State.Frame) continue;
        V3 P(Z.Pos);
        C Shade=(Z.Spent&(1u<<Me))?Hull:I==Me?Lilac:Red;
        const double Left=FMath::Clamp((Z.Until-State.Frame)/84.,0.,1.);
        const double Pulse=R.Steady?.6:.6+.28*sin(Drift*14);
        Spark(P,16.,Shade);
        // Keep the true 2.5 m perimeter until the final authoritative frame.
        // The separate inner dial indicates remaining duration.
        for(auto Axis:{AxisX,AxisY,AxisZ})
        {
            auto U=Axis==AxisX?AxisY:AxisX,V=Axis^U;
            for(int J=0;J<24;++J)
            {
                double T=J*Circle/24;
                auto Ray=[&](double A){return U*cos(A)+V*sin(A);};
                V3 Q=P+Ray(T)*250;
                G.Bar(Q,P+Ray(T+.17)*250,2.4,2.4,Shade);
                if(J%3==0)G.Bar(Q,Q-Ray(T)*(10+18*Pulse),3,3,White);
            }
            G.Ring(P,U,V,54+181*Left,5,Shade,36,Left);
            G.Ring(P,U,-V,54+181*Left,5,Shade,36,Left);
            if(Axis==AxisZ) for(int J=0;J<10;++J)
            {
                auto Q=P+Strait::Radial(U,V,Circle*J/10.)*225;
                G.Bar(Q,Q+AxisZ*(15+42*Left),2.6,2.6,Shade);
            }
        }
    }
    for (auto& F:Flashes)
    {
        auto& E=F.Cue;
        V3 B(E.B);
        const double Age=Last-F.Time;
        if(!F.Attached && (IsShot(E.Kind) || E.Kind==Petal))
        {
            const int Mode=E.Kind==Petal?Fan:E.Kind;
            const auto& Body=E.Owner==Me?Local:Remote[E.Owner];
            const int Lane=E.Kind==Petal?(E.Amount<=2 || E.Amount==8?1:E.Amount>=4 && E.Amount<=6?-1:0):0;
            if(Body.Alive() && Body.Weapon==ShotTool(Mode) && Mode!=Boost)
                E.A=FVector3f(Muzzle(E.Owner,Mode,Lane));
            F.Attached=true;
        }
        V3 A(E.A);
        if(E.Kind==Beam || E.Kind==Fan || E.Kind==Petal || E.Kind==Needle)
        {
            const bool Long=E.Kind==Needle, Spread=E.Kind==Fan || E.Kind==Petal;
            double Span=Long?.35:Spread?.102:.062;
            if(Age>=Span)continue;
            double Size=(1.-Age/Span)*(R.Steady?.68:1.);
            if(E.Owner!=Me && FVector::DistSquared(Eye,B)<115*115) B+=(A-B).GetClampedToMaxSize(104.);
            if(FVector::DistSquared(A,B)<25.)continue;
            V3 Tail=A;
            if(E.Kind==Beam)Tail=FMath::Lerp(A,B,FMath::Clamp(Age*9.,0.,1.));
            if(Long)
            {
                G.Bar(A,B,1.15+1.6*Size,1.15+1.6*Size,Lilac);
                G.Bar(A,B,.4+.9*Size,.4+.9*Size,White);
            }
            else G.Bar(Tail,B,.36+Size*(Spread?.74:1.55),.36+Size*(Spread?.74:1.55),
                E.Kind==Petal?Mint:White);
            if(FVector::DistSquared(Eye,B)>175*175) Spark(B,(Spread?4.:7.)*Size,Long?Lilac:Spread?Mint:Gold);
        }
        if(E.Kind==Pressure && Age<.22)
        {
            V3 U=(B-A).GetSafeNormal(), V=(U^AxisZ).GetSafeNormal();
            if (V.IsZero()) V=AxisY;
            const double T=Age/.22;
            for(int L=0;L<2;++L)
            {
                double Q=T-.09*L;
                if(Q<.01)continue;
                double Radius=16+287*Q;
                V3 Center=A+(B-A)*Q;
                for(double S:{-1.,1.})G.Ring(Center,V,(U^V)*S,Radius,L?2.8:6,L?White:Gold,36);
                if(L==0)for(int J=0;J<10;++J)
                {
                    V3 Dir=Strait::Radial(V,U^V,J*Circle/10.);
                    G.Bar(Center+Dir*Radius,Center+Dir*(Radius-24.)-U*32,3.8,3.8,Gold);
                }
            }
        }
        if(E.Kind==Collect && Age<.32 && FVector::DistSquared(Eye,A)<1400*1400)
            G.Ring(A+AxisZ*(4+130*Age),AxisX,AxisY,82.-205*Age,3,White,24);
        if ((E.Kind==Burst || E.Kind==Down || E.Kind==Fizzle || E.Kind==Bounce || E.Kind==Boost) && Age<.32)
        {
            double Size=(E.Kind==Burst?268:E.Kind==Down?121:E.Kind==Boost?137:54);
            V3 P=(E.Kind==Down || E.Kind==Boost)?B:A;
            C Tint=E.Kind==Burst?Amber:E.Kind==Down?Red:E.Kind==Boost?Gold:E.Kind==Fizzle && E.Amount==Shard?Mint:E.Kind==Fizzle && E.Amount==Dart?Lilac:Ice;
            double T=Age/.32;
            G.Ring(P,AxisX,AxisY,Size*(.1+.9*T),9*(1-T),Tint,36);
            if(E.Kind==Burst)
            {
                G.Ring(P,AxisY,AxisZ,Size*T,7*(1-T),Gold,32);
                if(T<.49 && V3::DistSquared(P,Eye)>160*160)
                {
                    if(!R.Steady)Spark(P,42*(1.-2*T),White);
                    G.Ring(P,AxisX,AxisZ,26+150*T,18*(1.-2*T),White,20);
                }
            }
            if(E.Kind==Boost)
            {
                G.Ring(P+AxisZ*(2+54*T),AxisX,AxisY,Size*(.1+.73*T),5*(1-T),White,28);
                for(double J:{-1.,1.})G.Bar(P+AxisY*J*24,P+AxisY*J*24+AxisZ*116*(1-T),5,5,Gold);
            }
            for (int J=0;J<(R.Steady?2:16);J++)
            {
                V3 U=FRotator(J*53%117-42,J*137,0).Vector();
                G.Bar(P+U*Size*T,P+U*Size*(T+.18),5*(1-T),5*(1-T),J%3?Tint:White);
            }
        }
    }
    DrawSpray(G);
    FX->ClearAllMeshSections();
    if (G.Points.Num()) FX->CreateMeshSection_LinearColor(0,G.Points,G.Indices,G.Normals,{},G.Colors,{},false,false);
}

void FDuel::DrawSignals(FPrilivMesh& G)
{
    const V3 Eye=Local.Pos+AxisZ*R.T.Eye;
    for(int K=0;K<Sites;++K)
    {
        auto& S=Site[K];
        if(!S.Covered || V3::DistSquared(Eye,S.Pos)>2200*2200)continue;
        V3 P=S.Pos+AxisZ*65;
        if(V3::DistSquared(Eye,P)<120*120)continue;
        V3 N=(Eye-P).GetSafeNormal(),U=(AxisZ^N).GetSafeNormal();
        if(U.IsZero())U=AxisX;
        V3 V=N^U;
        G.Ring(P,U,V,33,33,Dark,32);
        G.Ring(P+N,U,V,31,3,Gold,32);
        for(int I=-1;I<=1;++I)
            G.Bar(P+N*2-U*16+V*I*7,P+N*2+U*16+V*I*7,2.4,2.4,Ice);
        G.Bar(P+N*5-(U+V)*23,P+N*5+(U+V)*23,6.,6.,Gold);
    }
}

void FDuel::DrawSites(double Dt)
{
    Drift+=Dt;
    const C SiteTints[]={Ice,Gold,RGB(0x56fa92),RGB(0xd078ff),RGB(0x599fff),RGB(0x599fff),RGB(0xff5151),Ice};
    for (int K=0;K<Sites;++K)
    {
        auto& S=Site[K];
        const C Tint=SiteTints[S.Type];
        if (!Goods[K])
        {
            Strait::FCasing Body;
            FPrilivMesh Base,Light;
            Base.Ring({0,0,2},AxisX,AxisY,84,17,Dark);
            Base.Ring({0,0,2.4},AxisX,AxisY,80,2,Chalk);
            Base.Ring({0,0,2},AxisX,AxisY,50,5,Hull);
            for(int I=0;I<8;++I)
            {
                V3 U=Strait::Radial(AxisX,AxisY,I*Circle/8.);
                Base.Bar(U*65+AxisZ*2,U*85+AxisZ*2,9,3,Hull);
                Base.Bar(U*67+AxisZ*4,U*76+AxisZ*4,4,1,Chalk);
            }
            Bases[K]=R.Plant->Mesh(Base,false);
            Bases[K]->SetWorldLocation(S.Pos);
            Light.Ring({0,0,3},AxisX,AxisY,84,5,Tint,48,.85);
            Light.Ring({0,0,3.8},AxisX,AxisY,55,2,Tint);
            for (int J:{-1,1})
            {
                Light.Bar({0,66.*J,4},{0,66.*J,19},4,4,Tint);
                Light.Bar({66.*J,0,4},{66.*J,0,19},4,4,Tint);
            }
            Beacon[K]=R.Plant->Mesh(Light,true);
            Beacon[K]->SetWorldLocation(S.Pos);
            FPrilivMesh Halo;
            Halo.Ring({0,0,0},AxisX,AxisY,81,8,Tint);
            Signal[K]=R.Plant->Mesh(Halo,true);
            if (S.Type<=3)
            {
                Skiff::Carbine(Body,S.Type,false);
                for (auto& V:Body.Points) V=(V-V3(10,0,0))*2.15;
            }
            else if (S.Type<=5)
            {
                // One inlaid chevron per 25 points. Outline stays legible at range.
                using namespace Skiff;
                for(double J:{-1.,1.})
                {
                    Body.Bar({0,0,-29},{0,25.*J,-6},10,12,Ivory);
                    Piece(Body,{0,25*J,9},{12,9,35},3,Ivory);
                    Body.Bar({0,25*J,24},{0,0,30},10,10,Titanium);
                    Body.Bar({7,25*J,21},{7,25*J,10},2,3,Lit(0x54bdff));
                }
                Piece(Body,{0,0,7},{10,44,37},8,Rib);
                Piece(Body,{0,0,-8},{10,31,23},9,Rib);
                Piece(Body,{0,0,-18},{10,17,15},7,Rib);
                for(double J:{-1.,1.})for(int I=0;I<(S.Type==4?2:1);++I)
                {
                    double H=(S.Type==4?8.:1.)-I*13.;
                    Body.Bar({7,0,H},{7,16*J,H+8},4,7,Lit(0x51b5ff));
                }
                if(S.Type==5) for(auto& V:Body.Points)V*=.84;
            }
            else if (S.Type==6)
            {
                using namespace Skiff;
                Piece(Body,{0,0,0},{22,56,45},9,Ivory);
                Piece(Body,{10,0,0},{5,44,39},8,Black);
                Piece(Body,{12,0,0},{4,41,36},7,Coat(0xd91e37));
                Piece(Body,{14,0,0},{4,9,29},1.6,Lit(0xffffff));
                Piece(Body,{14,0,0},{4,29,9},1.6,Lit(0xffffff));
                for(int J:{-1,1})Piece(Body,{0,J*23.,0},{24,5,13},1.6,Titanium);
                Piece(Body,{0,0,21},{11,23,6},1.4,Rib);
                Piece(Body,{0,0,24},{8,14,2},.8,Black);
            }
            else
            {
                using namespace Skiff;
                Piece(Body,{0,0,-11},{22,57,20},4,Rib);
                Piece(Body,{0,0,-11},{23,59,5},1.7,Ivory);
                for(double J:{-1.,0.,1.})
                {
                    V3 P(0,J*18.,0);
                    Sleeve(Body,P-AxisZ*3,P+AxisZ*19,7.6,7.6,Black);
                    Sleeve(Body,P,P+AxisZ*14,7.9,7.9,Tints[0]);
                    Sleeve(Body,P+AxisZ*16,P+AxisZ*20,7.9,6.8,Titanium);
                    Sleeve(Body,P+AxisZ*20,P+AxisZ*23,4.6,4.6,Paints[0]);
                    Piece(Body,P+V3(10,0,-10),{5,7,10},2,Tints[0]);
                }
            }
            Goods[K]=R.Plant->Current?R.Plant->Finish(Body):R.Plant->Mesh(Body,false);
            Goods[K]->SetCastShadow(false);
        }
        auto Ready=State.Ready[K];
        const bool Covered=Submerged(K,Forecast());
        const bool Available=!Covered && Ready==0;
        if(S.Round!=State.Round){ S.Round=State.Round; S.Warned=S.DryAt=0; }
        if(Covered)S.DryAt=State.Frame+60;
        S.Covered=Covered;
        const bool Soon=!Covered && Ready>State.Frame && Ready<=State.Frame+60 &&
            !Submerged(K,Forecast(int(Ready-State.Frame)));
        Bases[K]->SetVisibility(true);
        const bool Near=FVector::DistSquared(Local.Pos,S.Pos)<1400*1400;
        if (Soon && S.Warned!=Ready && Near && State.Frame>=S.DryAt && !State.Frozen() &&
            Local.Alive() && !Wall(Local.Pos+AxisZ*R.T.Eye,S.Pos+AxisZ*65))
        {
            S.Warned=Ready;
            R.WorldTone(23,S.Pos+AxisZ*65,.84f);
#if !UE_BUILD_SHIPPING
            if (Lab) UE_LOG(LogTemp,Display,TEXT("DUEL warning site=%s left=%u"),*S.Id,Ready-State.Frame);
#endif
        }
        Beacon[K]->SetVisibility(Available);
        Goods[K]->SetVisibility(Available && FVector::DistSquared2D(Local.Pos,S.Pos)>95*95);
        Signal[K]->SetVisibility(Near && Soon);
        if (Soon)
        {
            double T=FMath::Clamp((double(Ready)-State.Frame)/60.,0.,1.);
            Signal[K]->SetWorldScale3D(V3(.35+.65*T));
            Signal[K]->SetWorldLocation(S.Pos+AxisZ*(4+44*(1.-T)));
        }
        if (Available)
        {
            FRotator Yaw=(Local.Pos-S.Pos).Rotation();
            Yaw.Pitch=0;
            Yaw.Yaw+=(S.Type<=3?-68:0)+(R.Steady?0:15*sin(Drift*1.7+K));
            Goods[K]->SetWorldLocationAndRotation(S.Pos+AxisZ*(72+(R.Steady?0:5*sin(Drift*2.7+K))),Yaw);
        }
    }
}

void FDuel::DrawPlayer(int Slot,double Dt)
{
    if(!LegacyCrew){CrewView(Slot,Dt);return;}
    auto& M=Models[Slot];
    const auto& Body=Remote[Slot];
    M.Kick=FMath::Max(0.,M.Kick-7*Dt);
    M.Hit=FMath::Max(0.,M.Hit-5*Dt);
    if (M.Shell && M.Side!=Body.Team) M.Clear();
    if (!M.Shell && !Body.Alive()) return;
    if (!M.Shell)
    {
        M.Side=Body.Team;
        auto Part=[&](FPrilivMesh& G,bool Light=false){ return R.Plant->Mesh(G,Light); };
        auto Skin=[&](Strait::FCasing& G){return R.Plant->Current?R.Plant->Finish(G):Part(G);};
        Strait::FCasing Chest,Helm;
        FPrilivMesh Shield;
        Skiff::Diver(Chest,Helm,M.Side);
        Shield.Ring({0,0,0},AxisY,AxisZ,107,2,Ice,32);
        Shield.Ring({0,0,0},AxisX,AxisZ,107,2,Ice,32);
        for (int I=0;I<2;++I)
        {
            double S=I?1:-1;
            Strait::FCasing Limb;
            Skiff::Boot(Limb,M.Side,S);
            M.Leg[I]=Skin(Limb);
            Strait::FCasing Sleeve;
            Skiff::Gauntlet(Sleeve,M.Side);
            M.Forearm[I]=Skin(Sleeve);
            Shield.Ring({0,0,81*S},AxisX,AxisY,50,5,Ice,32);
        }
        if (M.Side)
        {
            FPrilivMesh Marking;
            const C Tint=RGB(M.Side==1?0x54f7ff:0xff9731)*1.6f;
            if (M.Side==1)
            {
                Marking.Ring({0,0,0},AxisY,AxisZ,14,5,Dark,20);
                Marking.Ring({1,0,0},AxisY,AxisZ,14,3,Tint,20);
                Marking.Box({2,0,0},{4,7,7},Tint);
            }
            else
            {
                for (int S:{-1,1})
                {
                    Marking.Bar({0,0,14},{0,S*15.,-12},7,7,Dark);
                    Marking.Bar({2,0,14},{2,S*15.,-12},4,4,Tint);
                }
                Marking.Box({1,0,-12},{6,35,6},Dark);
                Marking.Box({3,0,-12},{4,34,4},Tint);
            }
            M.Badge=Part(Marking,true);
            M.Badge->SetCastShadow(false);
        }
        M.Shell=Skin(Chest); M.Head=Skin(Helm); M.Field=Part(Shield,true);
        for (int I=0;I<4;++I)
        {
            Strait::FCasing Gun;
            Skiff::Carbine(Gun,I,false,true);
            M.Hand[I]=Skin(Gun);
            M.Hand[I]->SetWorldScale3D(V3(1.24));
        }
    }
    const bool Enemy=Body.Alive();
    for (auto* Section:{M.Shell,M.Head,M.Leg[0],M.Leg[1],M.Forearm[0],M.Forearm[1]}) Section->SetVisibility(Enemy);
    M.Field->SetVisibility(Body.Safe());
    if (M.Badge)
    {
        const auto Eye=R.GetActorLocation()+AxisZ*R.T.Eye;
        const auto Point=Body.Pos+AxisZ*136.;
        M.Badge->SetVisibility(Enemy && BadgeVisible(Eye,Body.Pos,Point));
        M.Badge->SetWorldLocationAndRotation(Point,(Eye-Point).Rotation());
        M.Badge->SetWorldScale3D(V3(FMath::Clamp(FVector::Dist(Eye,Point)/1190.,.84,3.8)));
    }
    for (int I=0;I<4;++I) M.Hand[I]->SetVisibility(Enemy && Body.Weapon==I);
    if (Enemy)
    {
        const auto Motion=FAvatarMotion::Sample(Body,M.Walk,Dt);
        M.Walk=Motion.Phase;
        FRotator Yaw(0,Body.Yaw,0);
        const double Swing=Motion.Swing;
        const V3 Mid=Motion.Center;
        M.Shell->SetWorldLocationAndRotation(Mid,Yaw);
        M.Head->SetWorldLocationAndRotation(Mid+AxisZ*65,Body.Aim());
        const V3 Grip=Mid+AxisZ*32+Yaw.RotateVector({33.-M.Kick*6,8,0});
        M.Hand[Body.Weapon]->SetWorldLocationAndRotation(Grip,Body.Aim());
        M.Field->SetWorldLocationAndRotation(Body.Pos,Yaw);
        UMaterialInterface* Suit=R.Plant->Current?static_cast<UMaterialInterface*>(R.Plant->Shell.Get()):R.Plant->Metal.Get();
        M.Shell->SetMaterial(0,M.Hit>.5 && !R.Steady?R.Plant->Beam.Get():Suit);
        for (int I=0;I<2;++I)
        {
            int S=I?1:-1;
            const V3 Elbow=Mid+Yaw.RotateVector({9,31.*S,4});
            const V3 HandPoint=Grip+Body.Aim().RotateVector(Skiff::Cuff(Body.Weapon,I)*1.24);
            const V3 Arm=HandPoint-Elbow;
            M.Forearm[I]->SetWorldTransform(FTransform(Arm.Rotation(),Elbow,V3(Arm.Size()/35.,1,1)));
            M.Leg[I]->SetWorldLocationAndRotation(Mid+Yaw.RotateVector({0,12.*S,-16}),FRotator(S*Swing*34,Body.Yaw,0));
        }
    }
}
