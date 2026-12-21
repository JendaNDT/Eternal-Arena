#include "Duel.h"
#include "Practice.h"
#include "PrilivArena.h"
#include "PrilivMesh.h"
#include "ProceduralMeshComponent.h"
using namespace Tide;

void FDuel::Present(const FCue& Event)
{
    Flashes.Add({Event,Last});
    bool Mine=Event.Owner==Me;
    if (Event.Kind<=Boost && !Mine)
    {
        EnemyKick=1;
        R.Tone(Event.Kind==Boost?2:7+Event.Kind);
    }
    if (Event.Kind==Leap && !Mine) R.Tone(1);
    if (Event.Kind==Bounce) R.Tone(14);
    if (Event.Kind==Burst) R.Tone(13);
    if (Event.Kind==Hit)
    {
        if (Event.Victim==Me)
        {
            Hurt=1; Bearing=(FVector(Event.A)-Local.Pos).Rotation().Yaw;
            R.Tone(12);
        }
        else
        {
            EnemyHit=1; Mark=1; Points=Event.Amount;
            R.Tone(11);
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
    Fade(Kick,7); Fade(EnemyKick,7); Fade(EnemyHit,5); Fade(Mark,3.8); Fade(Hurt,2); Fade(Kill,.75);
    Flashes.RemoveAll([&](const FFlash& F){return Last-F.Time>.42;});
    if (IsRunningCommandlet() || !FApp::CanEverRender()) return;
    const C Red=RGB(0xff3926), Amber=RGB(0xff9538), White=RGB(0xf9fcff);
    if (!Shell)
    {
        auto Part=[&](FPrilivMesh& G,bool Light=false){ return R.Plant->Mesh(G,Light); };
        // Salvage suit with a split life vest, pressure tank and forward visor.
        FPrilivMesh Chest,Helm,Arm,Shield;
        Chest.Box({0,0,-1},{27,34,32},Dark);
        Chest.Box({0,0,23},{36,49,38},Red);
        Chest.Box({-22,0,19},{15,34,52},Hull);
        Chest.Box({-30,0,20},{3,21,24},Amber);
        Chest.Box({0,0,-8},{31,45,11},Hull);
        Chest.Box({16,0,-8},{5,15,7},Gold);
        Chest.Box({19,0,25},{5,10,26},Dark);
        Chest.Box({22,0,30},{3,6,9},Ice);
        Helm.Box({0,0,-17},{23,25,11},Dark);
        Helm.Box({0,0,1},{31,33,32},Red);
        Helm.Box({-1,0,17},{26,29,5},Chalk);
        Helm.Box({13,0,2},{13,36,17},Dark);
        Helm.Box({20,0,4},{3,30,7},Ice*2);
        Helm.Box({16,0,-10},{10,19,10},Hull);
        Helm.Box({-16,0,0},{4,22,6},Gold);
        for (int I=0;I<2;++I)
        {
            double S=I?1:-1;
            Chest.Box({1,30*S,33},{29,17,25},Red);
            Chest.Box({0,30*S,44},{25,18,6},Chalk);
            Chest.Bar({20,20*S,36},{20,5*S,23},6,4,Chalk);
            Chest.Bar({0,31*S,27},{7,32*S,5},13,15,Dark);
            Chest.Bar({7,32*S,5},{34,14*S,26},15,15,Red);
            Helm.Box({-3,17*S,1},{14,5,21},Hull);
            Helm.Box({-3,20*S,1},{8,2,9},Gold);
            FPrilivMesh Limb;
            Limb.Bar({0,0,0},{6,4*S,-34},19,22,Hull);
            Limb.Bar({4,0,-5},{10,4*S,-23},20,18,Red);
            Limb.Box({7,4*S,-35},{24,19,14},Dark);
            Limb.Bar({5,4*S,-38},{-4,6*S,-69},16,18,Red);
            Limb.Box({-2,6*S,-61},{21,20,7},Chalk);
            Limb.Box({2,6*S,-73},{32,21,14},Dark);
            Leg[I]=Part(Limb);
            Shield.Ring({0,0,0},AxisY,AxisZ,107,2,Ice,32);
            Shield.Ring({0,0,0},AxisX,AxisZ,107,2,Ice,32);
            Shield.Ring({0,0,81*S},AxisX,AxisY,50,5,Ice,32);
        }
        Arm.Box({33,0,0},{40,17,16},Dark);
        Arm.Box({59,0,0},{23,12,10},Hull);
        Arm.Box({68,0,0},{5,14,12},Amber);
        Arm.Box({35,0,9},{27,10,3},Chalk);
        Shell=Part(Chest); Head=Part(Helm); Hand=Part(Arm); Field=Part(Shield,true);
        for (int I=0;I<2;++I)
        {
            FPrilivMesh Gun;
            Gun.Bar({-12,7,-16},{4,3,-7},11,12,Hull);
            Gun.Box({4,3,-7},{12,10,11},Dark);
            Gun.Bar({-21,-11,-16},{16,-4,-7},10,12,Sea);
            Gun.Box({15,-4,-7},{10,10,9},Dark);
            Gun.Box({0,0,0},{29,13,13},Dark);
            Gun.Box({-11,0,1},{8,14,12},Hull);
            Gun.Box({-15.2,0,1},{1,10,6},Dark);
            for (int J=-1;J<=1;++J) Gun.Box({-15.8,J*2.7,1},{.45,1.3,3},I?Gold:Ice);
            for (int S:{-1,1})
            {
                Gun.Bar({-13,S*6.,4},{-4,S*6.,7},2.4,2.4,I?Copper:Chalk);
                Gun.Box({4,S*6.,6},{17,2.4,3},I?Copper:Chalk);
                Gun.Box({1,S*4.,6.6},{14,1,.6},I?Gold:Ice);
            }
            if (!I)
            {
                Gun.Box({22,0,0},{24,8,7},Hull);
                Gun.Box({26,0,4},{24,3,2},Ice);
                for (int S:{-1,1})
                {
                    Gun.Box({24,S*5.,2},{25,4,8},Chalk);
                    Gun.Box({34,S*5.,2},{4,4.4,9},Sea);
                    Gun.Box({24,S*5.,6.2},{13,1.7,.45},Dark);
                }
                Gun.Box({7,0,7},{7,6,2},Sea);
                Gun.Box({4,0,8},{1,3,1},Ice);
            }
            else
            {
                Gun.Box({21,0,0},{24,12,12},Dark);
                for (int J=0;J<10;J++)
                {
                    double A=J*Circle/10;
                    V3 Rad(0,cos(A),sin(A)), Tang(0,-sin(A),cos(A));
                    Gun.Block(V3(19,0,0)+Rad*7,AxisX*10,Rad*1.4,Tang*2.1,Copper);
                    for (int K:{12,25,31}) Gun.Block(V3(K,0,0)+Rad*7.5,AxisX*1.2,Rad*1.7,Tang*2.8,K==25?Gold:Hull);
                }
                Gun.Box({-3,0,7},{11,7,2},Copper);
            }
            WeaponBody[I]=Part(Gun);
            WeaponBody[I]->SetCastShadow(false);
        }
        FPrilivMesh Empty;
        FX=Part(Empty,true);
    }
    const bool Enemy=Other.Alive();
    for (auto* Section:{Shell,Hand,Head,Leg[0],Leg[1]}) Section->SetVisibility(Enemy);
    Field->SetVisibility(Other.Safe());
    if (Enemy)
    {
        Walk+=Other.Speed.Size2D()*Dt*.023;
        FRotator Yaw(0,Other.Yaw,0);
        const double Swing=Other.Ground?sin(Walk)*FMath::Min(1.,Other.Speed.Size2D()/300.):.68;
        const V3 Mid=Other.Pos+AxisZ*(4*FMath::Abs(Swing));
        Shell->SetWorldLocationAndRotation(Mid,Yaw);
        Head->SetWorldLocationAndRotation(Mid+AxisZ*65,Other.Aim());
        Hand->SetWorldLocationAndRotation(Mid+AxisZ*32+Yaw.RotateVector({-EnemyKick*6,10,0}),Other.Aim());
        Field->SetWorldLocationAndRotation(Other.Pos,Yaw);
        Shell->SetMaterial(0,EnemyHit>.5?R.Plant->Beam.Get():R.Plant->Metal.Get());
        for (int I=0;I<2;++I)
        {
            int S=I?1:-1;
            Leg[I]->SetWorldLocationAndRotation(Mid+Yaw.RotateVector({0,12.*S,-16}),FRotator(S*Swing*34,Other.Yaw,0));
        }
    }
    const V3 Eye=R.GetActorLocation()+AxisZ*R.T.Eye;
    const double Bob=Local.Ground?sin(Local.Stride*.0264)*FMath::Min(1.,Local.Speed.Size2D()/600.):0;
    for (int I=0;I<2;++I)
    {
        WeaponBody[I]->SetVisibility(Local.Alive() && I==Local.Weapon);
        FRotator Aim=R.Look; Aim.Yaw-=8; Aim.Pitch+=5+5*Kick;
        WeaponBody[I]->SetWorldLocationAndRotation(Eye+R.Look.RotateVector({39-Kick*4,22+Bob,-23+.61*Bob}),Aim);
    }
    FPrilivMesh G;
    auto Spark=[&](V3 P,double Size,C Color)
    {
        if (FVector::DistSquared(P,Eye)<38*38) return;
        G.Box(P,V3(Size*.62),Color);
        for (V3 Axis:{AxisX,AxisY,AxisZ}) G.Bar(P-Axis*Size,P+Axis*Size,Size*.16,Size*.16,Color);
    };
    if (Local.Alive() && Kick>.5)
        Spark(Eye+R.Look.RotateVector({70,17,-18}),8*Kick,Local.Weapon?Gold:Ice);
    if (Enemy && EnemyKick>.5) Spark(Hand->GetComponentLocation()+Other.Aim().Vector()*72,11*EnemyKick,Gold);
    for (auto& B:State.Bolts) if (B.Id)
    {
        V3 P(B.Pos), D=V3(B.Velocity).GetSafeNormal();
        C Tint=B.Kind==Disc?Ice:Amber;
        G.Bar(P-D*82,P,3,3,Tint);
        if (B.Kind==Disc)
        {
            G.Ring(P,AxisX,AxisY,20,6,Tint,16);
            G.Ring(P,AxisY,AxisZ,14,4,White,16);
        }
        Spark(P,13,Tint);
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
            for (int J=0;J<16;J++)
            {
                V3 U=FRotator(J*53%117-42,J*137,0).Vector();
                G.Bar(P+U*Size*T,P+U*Size*(T+.18),5*(1-T),5*(1-T),J%3?Tint:White);
            }
        }
    }
    FX->ClearAllMeshSections();
    if (G.Points.Num()) FX->CreateMeshSection_LinearColor(0,G.Points,G.Indices,G.Normals,{},G.Colors,{},false,false);
}
