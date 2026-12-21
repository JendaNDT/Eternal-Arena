#include "Duel.h"
#include "AvatarMotion.h"
#include "Practice.h"
#include "PrilivArena.h"
#include "CurrentEquipment.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
using namespace Tide;

void FPeerModel::Clear()
{
    for (auto* Cmp:{Shell,Head,Leg[0],Leg[1],Forearm[0],Forearm[1],Field,Badge,Hand[0],Hand[1],Hand[2],Hand[3]})
        if (IsValid(Cmp)) Cmp->DestroyComponent();
    *this=FPeerModel{};
}

// Remove only the runtime pieces created for this client, leaving the station intact.
void FDuel::ClearView()
{
    if (IsValid(R.Plant)) R.Plant->FloodView(0.,false);
    for (auto& M:Models) M.Clear();
    for (auto* V:WeaponBody) if (IsValid(V)) V->DestroyComponent();
    if (IsValid(FX)) FX->DestroyComponent();
    for (auto* V:{Water,Foam,Signs}) if (IsValid(V)) V->DestroyComponent();
    for (int I=0;I<Sites;++I)
        for (auto* V:{Bases[I],Goods[I],Beacon[I],Signal[I]}) if (IsValid(V)) V->DestroyComponent();
}

void FDuel::Present(const FCue& Event)
{
    Flashes.Add({Event,Last});
    bool Mine=Event.Owner==Me;
    if ((Event.Kind<=Boost || (Event.Kind>=Fan && Event.Kind<=Dart)) && !Mine)
    {
        Models[Event.Owner].Kick=1;
        R.WorldTone(Event.Kind>=Fan?16+Event.Kind-Fan:Event.Kind==Boost?2:7+Event.Kind,FVector(Event.A));
    }
    if (Event.Kind==Leap && !Mine) R.WorldTone(1,FVector(Event.A));
    if (Event.Kind==Anchor) R.WorldTone(24,FVector(Event.A));
    if (Event.Kind==Bounce) R.WorldTone(14,FVector(Event.A));
    if (Event.Kind==Burst) R.WorldTone(13,FVector(Event.A));
    if (Event.Kind==Collect && !Mine) R.WorldTone(20,FVector(Event.A)+FVector(0,0,65),.52f);
    if (Event.Kind==Hit)
    {
        if (Event.Victim==Me)
        {
            Hurt=1; Bearing=(FVector(Event.A)-Local.Pos).Rotation().Yaw;
            R.Tone(12);
        }
        else
        {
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
            Skiff::Carbine(Gun,I,true);
            WeaponBody[I]=R.Plant->Current?R.Plant->Finish(Gun):Part(Gun);
            WeaponBody[I]->SetCastShadow(false);
        }
        FPrilivMesh Empty;
        FX=Part(Empty,true);
    }
    for (int Slot=0;Slot<Seats;++Slot) if (Slot!=Me) DrawPlayer(Slot,Dt);
    const V3 Eye=R.GetActorLocation()+AxisZ*R.T.Eye;
    const double Bob=!R.Steady && Local.Ground?sin(Local.Stride*.0264)*FMath::Min(1.,Local.Speed.Size2D()/600.):0;
    for (int I=0;I<4;++I)
    {
        WeaponBody[I]->SetVisibility(Local.Alive() && I==Local.Weapon);
        FRotator Aim=R.Look; Aim.Yaw-=8; Aim.Pitch+=5+(R.Steady?1:5)*Kick;
        WeaponBody[I]->SetWorldLocationAndRotation(Eye+R.Look.RotateVector({39-Kick*(R.Steady?1:4),22+Bob,-23+.61*Bob}),Aim);
    }
    FPrilivMesh G;
    auto Spark=[&](V3 P,double Size,C Color)
    {
        if (R.Steady || FVector::DistSquared(P,Eye)<38*38) return;
        G.Box(P,V3(Size*.62),Color);
        for (V3 Axis:{AxisX,AxisY,AxisZ}) G.Bar(P-Axis*Size,P+Axis*Size,Size*.16,Size*.16,Color);
    };
    const C Mint=RGB(0x50ff8c), Lilac=RGB(0xce6eff);
    const C Palette[]={Ice,Gold,Mint,Lilac};
    if (Local.Alive() && Kick>.5)
        Spark(Eye+R.Look.RotateVector({70,17,-18}),8*Kick,Palette[Local.Weapon]);
    for (int J=0;J<Seats;++J)
    {
        const auto& Body=Remote[J]; const auto& M=Models[J];
        if (Me!=J && Body.Alive() && M.Kick>.5)
            Spark(M.Hand[Body.Weapon]->GetComponentLocation()+Body.Aim().Vector()*(Body.Weapon==3?51:43),11*M.Kick,Gold);
    }
    for (auto& B:State.Bolts) if (B.Id)
    {
        V3 P(B.Pos), D=V3(B.Velocity).GetSafeNormal();
        C Tint=B.Kind==Shard?Mint:B.Kind==Dart?Lilac:B.Kind==Disc?Ice:Amber;
        if (B.Kind==Shard || B.Kind==Dart)
        {
            G.Bar(P-D*(B.Kind==Dart?58:21),P,7,7,Tint);
            Spark(P,8,White);
        }
        G.Bar(P-D*82,P,3,3,Tint);
        if (B.Kind==Disc)
        {
            G.Ring(P,AxisX,AxisY,20,6,Tint,16);
            G.Ring(P,AxisY,AxisZ,14,4,White,16);
        }
        Spark(P,13,Tint);
    }
    for (int I=0;I<Capacity;++I)
    {
        const auto& Z=State.Traps[I];
        if (Z.Until<=State.Frame) continue;
        V3 P(Z.Pos);
        C Shade=(Z.Spent&(1u<<Me))?Hull:I==Me?Lilac:Red;
        double Pulse=R.Steady?.6:.6+.35*sin(Drift*14);
        Spark(P,15+4*Pulse,Shade);
        for (int J=0;J<36;++J)
        {
            double T=J*Circle/36;
            auto Spoke=[&](double A){return AxisX*cos(A)+AxisY*sin(A);};
            V3 A=P+Spoke(T)*250;
            G.Bar(A,P+Spoke(T+.11)*250,5,4,Shade);
            G.Bar(A,A+AxisZ*(15+25*Pulse)-Spoke(T)*4,3,3,Shade);
            for (auto X:{AxisX,AxisY})
                G.Bar(P+X*(250*cos(T))+AxisZ*(250*sin(T)),P+X*(250*cos(T+.095))+AxisZ*(250*sin(T+.095)),2,2,Shade);
        }
    }
    for (const auto& F:Flashes)
    {
        auto& E=F.Cue;
        V3 A(E.A), B(E.B);
        double Age=Last-F.Time;
        if (E.Kind==Beam && Age<.095)
        {
            if (E.Owner==Me) A=Eye+R.Look.RotateVector({70,17,-18});
            if (E.Owner!=Me && FVector::DistSquared(Eye,B)<120*120)
                B+=(A-B).GetClampedToMaxSize(110.);
            if (FVector::DistSquared(A,B)>25) G.Bar(A,B,1.7,1.7,E.Owner==Me?Ice:Amber);
            if (FVector::DistSquared(Eye,B)>175*175) Spark(B,6,Gold);
        }
        if (E.Kind==Needle && Age<.35)
        {
            if (E.Owner==Me) A=Eye+R.Look.RotateVector({77,17,-18});
            if (FVector::DistSquared(Eye,B)<150*150) B+=(A-B).GetClampedToMaxSize(130.);
            if (FVector::DistSquared(A,B)>25)
            {
                G.Bar(A,B,4-Age*9,4-Age*9,Lilac);
                G.Bar(A,B,1,1,White);
            }
        }
        if (E.Kind==Fan && Age<.105)
        {
            auto Aim=(B-A).Rotation();
            for (int J=0;J<8;++J)
            {
                double Angle=J*Circle/8;
                double Span=FMath::Min(600.,FVector::Dist(A,B)*.68);
                G.Bar(A,A+Aim.RotateVector(V3(1,.08749*cos(Angle),.08749*sin(Angle)))*Span,1.1,1.1,Mint);
            }
        }
        if (E.Kind==Pressure && Age<.22)
        {
            V3 U=(B-A).GetSafeNormal(), V=(U^AxisZ).GetSafeNormal();
            if (V.IsZero()) V=AxisY;
            G.Ring(A+(B-A)*(Age/.22),V,U^V,20+750*Age,5,Gold,32);
        }
        if ((E.Kind==Burst || E.Kind==Down || E.Kind==Fizzle || E.Kind==Bounce || E.Kind==Boost) && Age<.32)
        {
            double Size=(E.Kind==Burst?245:E.Kind==Down?121:75);
            V3 P=(E.Kind==Down || E.Kind==Boost)?B:A;
            C Tint=E.Kind==Burst?Amber:E.Kind==Down?Red:Ice;
            double T=Age/.32;
            G.Ring(P,AxisX,AxisY,Size*(.1+.9*T),9*(1-T),Tint,36);
            if (E.Kind==Burst) G.Ring(P,AxisY,AxisZ,Size*T,7*(1-T),Gold,32);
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

void FDuel::DrawSites(double Dt)
{
    Drift+=Dt;
    const C Tints[]={Ice,Gold,RGB(0x56fa92),RGB(0xd078ff),RGB(0x599fff),RGB(0x599fff),RGB(0xff5151),Ice};
    for (int K=0;K<Sites;++K)
    {
        auto& S=Site[K];
        const C Tint=Tints[S.Type];
        if (!Goods[K])
        {
            Strait::FCasing Body;
            FPrilivMesh Base,Light;
            Base.Ring({0,0,2},AxisX,AxisY,85,85,Dark);
            Base.Ring({0,0,2.4},AxisX,AxisY,78,6,Hull);
            Base.Box({0,0,3},{39,10,1},Hull);
            Base.Box({0,0,3},{9,39,1},Hull);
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
                for (int J:{-1,1})
                {
                    Body.Bar({0,0,-29},{0,24.*J,-5},10,12,Tint);
                    Body.Box({0,24.*J,9},{12,10,31},Chalk);
                    Body.Bar({0,24.*J,23},{0,0,29},10,11,Tint);
                }
                Body.Box({0,0,7},{10,44,32},Sea);
                Body.Box({0,0,-8},{10,26,17},Sea);
                Body.Box({0,0,7},{14,8,22},Tint*1.6f);
                if (S.Type==4) Body.Box({0,0,7},{14,28,8},Tint*1.6f);
                else for (auto& V:Body.Points) V*=.76;
            }
            else if (S.Type==6)
            {
                Body.Box({0,0,0},{25,51,39},Chalk);
                Body.Box({0,0,20},{14,29,6},Hull);
                Body.Box({0,0,0},{28,9,30},Tint*2);
                Body.Box({0,0,0},{28,31,9},Tint*2);
            }
            else
            {
                Body.Box({0,0,-9},{27,48,20},Hull);
                Body.Box({0,0,-11},{29,50,5},Tint);
                for (int J:{-1,0,1})
                {
                    Body.Box({0,15.*J,7},{17,11,21},Chalk);
                    Body.Box({0,15.*J,19},{15,10,8},Tint*1.7f);
                }
            }
            Goods[K]=R.Plant->Current && S.Type<=3 ? R.Plant->Finish(Body):R.Plant->Mesh(Body,false);
            Goods[K]->SetCastShadow(false);
        }
        auto Ready=State.Ready[K];
        const bool Covered=Submerged(K,Forecast());
        const bool Available=!Covered && Ready==0;
        bool Soon=!Covered && Ready && Ready<=State.Frame+60 && !Submerged(K,Forecast(int(Ready-State.Frame)));
        Bases[K]->SetVisibility(!Covered);
        bool Near=FVector::DistSquared(Local.Pos,S.Pos)<1400*1400;
        if (Soon && S.Warned!=Ready && Near)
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
            Signal[K]->SetWorldLocation(S.Pos+AxisZ*(4+22*(1.-T)));
        }
        if (Available)
        {
            FRotator Yaw=(Local.Pos-S.Pos).Rotation();
            Yaw.Pitch=0;
            Yaw.Yaw+=(S.Type<=3?-68:0)+19*sin(Drift*1.7+K);
            Goods[K]->SetWorldLocationAndRotation(S.Pos+AxisZ*(72+6*sin(Drift*2.7+K)),Yaw);
        }
    }
}

void FDuel::DrawPlayer(int Slot,double Dt)
{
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
        M.Badge->SetVisibility(Enemy && !Wall(Eye,Body.Pos));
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
