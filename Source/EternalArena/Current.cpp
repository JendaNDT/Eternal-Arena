#include "PrilivArena.h"
#include "CurrentMesh.h"
#include "FlowData.h"
#include "TideCycle.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Strait;

UProceduralMeshComponent* APrilivArena::Finish(FPrilivMesh& G)
{
    auto* Part=Mesh(G,false);
    Part->SetMaterial(0,Shell);
    return Part;
}

void APrilivArena::FloodView(double Cm,bool Warn)
{
    if(!Pool) return;
    // Keep a registered surface at all times. Park it below the solid slab
    // while dry, so the first flood does not need to recreate a render proxy.
    Pool->SetRelativeLocation(AxisZ*(Cm>0.?Cm:-65.));
    Beacons->SetVisibility(Warn||Cm>0.);
    Shell->SetScalarParameterValue(TEXT("FloodCm"),Warn?-1.f:float(Cm));
}

namespace
{
// Grated slot and parallel inlay. All dimensions in cm.
void Channel(FCasing& G,V3 A,V3 B,double Width,bool Stripe)
{
    V3 F=(B-A).GetSafeNormal(),Across=V3::CrossProduct(AxisZ,F).GetSafeNormal();
    V3 N=V3::CrossProduct(F,Across);
    V3 M=(A+B)*.5,Half=(B-A)*.5;
    G.Plate(M,Half,Across*(Width*.5),Seal);
    for(double I:{-.5,-.25,0.,.25,.5})
        G.Plate(M+Across*I*Width+N*.16,Half,Across*(abs(I)>.4?1.1:.58),Silver);
    const int Count=FMath::CeilToInt(Half.Size()*2/29.);
    for(int I=0;I<Count;I++)
        G.Plate(A+F*((I+.5)*Half.Size()*2/Count)+N*.3,F*1.1,Across*(Width*.5),Trim);
    if(Stripe) G.Plate(M+Across*(Width*.5+11.),Half,Across*4,Amber);
}

void Exit(FCasing& G,FCasing& L,FCasing& Alarm,V3 Foot,V3 Travel)
{
    const V3 U=V3::CrossProduct(AxisZ,Travel);
    const V3 F=(Travel*3+AxisZ).GetSafeNormal(),N=V3::CrossProduct(F,U);
    const double Run=FMath::Sqrt(1600000.);
    V3 Origin=Foot+AxisZ*.31;
    G.Plate(Origin+F*(Run*.5),F*(Run*.5),U*299,Ink(0x606b78,Deck));
    for(double S:{-1.,1.})
    {
        V3 A=Origin+U*(S*270)+AxisZ*.45;
        Channel(G,A,A+F*Run,19,false);
        G.Plate(A+F*(Run*.5)-U*(S*27),F*(Run*.5),U*6.6,Amber);
        const V3 Inward=-U*S,Right=V3::CrossProduct(AxisZ,Inward);
        for(int I=0;I<10;I++)
        {
            double X=(I+.5)*120.;
            V3 W=Foot+Travel*X+U*(S*299.8);
            G.Plate(W+AxisZ*200,Right*59.7,AxisZ*199.7,Pearl);
            G.Plate(W+AxisZ*200+Inward*.18,Right*59.2,AxisZ*198,White);
            V3 Shoe=W+Inward*.55+AxisZ*(X/3.+18.);
            if(I<9)
            {
                G.Plate(Shoe,F*(S*63.1),AxisZ*20,Navy);
                G.Panel(Shoe+Inward*.5,Right,AxisZ,48,13,4,1.3,Seal);
                L.Panel(Shoe+Inward*1.95,Right,AxisZ,38,5,1.8,.4,RGB(0xaf6b11));
                Alarm.Panel(Shoe+Inward*2.5,Right,AxisZ,43,9,3,.6,Lamp);
            }
            if(I%2==1 && I<8)
                for(int J=0;J<3;J++)
                {
                    V3 Slash=W+AxisZ*(X/3.+59.+J*14)+Inward*.65;
                    G.Panel(Slash,Right,AxisZ,32+J*6,5,2,.48,Navy);
                    L.Plate(Slash+Inward*.67,Right*14,AxisZ*.74,RGB(0x3999a8));
                }
            G.Plate(W+AxisZ*397+Inward*.5,Right*60,AxisZ*3,Trim);
        }
        // Each chevron is a flush two-colour inlay with a narrow non-slip gap.
        for(int I=0;I<6;I++)
        {
            V3 Tip=Origin+F*(147.+I*190.)+N*.67;
            V3 Edge=U*(S*117)-F*68;
            for(int J=0;J<2;J++)
            {
                V3 P=Tip-F*(J*36.)+N*(J*.08),Q=P-F*(J?17.:35.);
                const C Color=J?Amber:Ink(0xfafdfb);
                if(S>0)G.Face(P,P+Edge,Q+Edge,Q,Color);
                else G.Face(P,Q,Q+Edge,P+Edge,Color);
            }
        }
    }
    for(int I=0;I<60;I++)
    {
        V3 A=Origin+F*(I*Run/60.)+N*.18;
        G.Plate(A,F*.58,U*234,Ink(0x434d5b));
    }
}

// Continuous chamfered envelope following the collision box. All rings share a
// footprint and a different offset and tangent, so highlights roll across corners.
void Housing(FCasing& G,FCasing& L,V3 Base,V3 Size,int Model)
{
    const double H=Size.Z;
    const bool Control=Model==2;
    const bool Pump=Model==0;
    const double R=FMath::Min(Pump?23.:32.,Size.GetMin()*.12);
    auto Belt=[&](double A,double B,double In,double Out,C Col)
    {
        auto Slice=[&](V3 Edge,V3 Dir,double Z,double D)
        {
            return Base+Edge-Dir*D+AxisZ*Z;
        };
        V3 Prev=V3::ZeroVector,PrevN=V3::ZeroVector;
        constexpr int Seg=7;
        for(int I=0;I<=4*(Seg+1);I++)
        {
            int J=(I/(Seg+1))%4;
            V3 Dir=Radial(AxisX,AxisY,UE_HALF_PI*(J+double(I%(Seg+1))/Seg));
            V3 E=AxisX*((J==1||J==2?-1:1)*(Size.X*.5-R))+
                 AxisY*((J>=2?-1:1)*(Size.Y*.5-R))+Dir*R;
            if(I)
            {
                V3 NA=PrevN*(B-A)+AxisZ*(Out-In),NB=Dir*(B-A)+AxisZ*(Out-In);
                G.Quad(Slice(Prev,PrevN,A,In),Slice(E,Dir,A,In),Slice(E,Dir,B,Out),
                    Slice(Prev,PrevN,B,Out),NA,NB,NB,NA,Col);
            }
            Prev=E;PrevN=Dir;
        }
    };
    double S=Base.Z<1?328.:84.;
    double Waist=Control?H*.39:Pump?H*.65:H*.58;
    Belt(0,S-24,2,2,Navy);
    Belt(S-24,S-8,2,1,Trim);
    Belt(S-8,S+7,1,1,Amber);
    Belt(S+7,S+13,1,0,Pearl);
    Belt(S+13,Waist-42,0,0,White);
    Belt(Waist-42,Waist-15,0,7,Pearl);
    Belt(Waist-15,Waist,7,18,Silver);
    const double Band=Control?H*.75:Waist+(Pump?36.:103.);
    Belt(Waist,Band,18,18,Control?Pane:Seal);
    Belt(Band,Band+8,18,8,Trim);
    Belt(Band+8,Band+20,8,0,White);
    Belt(Band+20,H-101,0,0,Pump?Pearl:White);
    Belt(H-101,H-97,0,1,Trim);
    Belt(H-97,H-50,1,1,Pearl);
    Belt(H-50,H-28,1,6,White);
    Belt(H-28,H-12,6,17,White);
    Belt(H-12,H,17,30,Silver);
    G.Plate(Base+AxisZ*H,AxisX*(Size.X*.5-29),AxisY*(Size.Y*.5-29),Trim);
    for(auto N:{AxisX,-AxisX,AxisY,-AxisY})
    {
        const V3 U=V3::CrossProduct(AxisZ,N);
        const double W=abs(N.X)>.5?Size.Y:Size.X;
        const double A=W*.5-R;
        const V3 Q=Base+N*((abs(N.X)>.5?Size.X:Size.Y)*.5);
        auto Panel=[&](double X,double Z,double Width,double Height,double Bend,double D,C Col)
        { G.Panel(Q+U*X+AxisZ*Z+N*(D-.68),U,AxisZ,Width,Height,Bend,.72,Col); };
        if (Control)
        {
            const int M=FMath::CeilToInt(A/75.);
            for(int K=1;K<M;K++)
            {
                double X=A*(double(K)*2/M-1.);
                V3 P=Q+U*X+AxisZ*((Waist+Band)*.5)-N*13;
                G.Block(P,U*2.85,AxisZ*((Band-Waist)*.5),N*6,Trim);
            }
            for(int J=0;J<2;J++)
                L.Plate(Q+AxisZ*(Band-22.-9*J)-N*16,U*(A*.86),AxisZ*1.25,RGB(0x74afbc));
        }
        else
        {
            for(int K=0;K<(Pump?2:5);K++)
                G.Plate(Q+AxisZ*(Waist+10+15*K)-N*11,U*A,AxisZ*2.6,Trim);
        }
        // Service doors, turbine inlets and heat exchangers have distinct frontages.
        if (Model==1 && A>115)
        {
            V3 D=Q-U*(A*.29);
            G.Panel(D+AxisZ*147,U,AxisZ,162,291,27,1,Navy);
            G.Panel(D+AxisZ*148+N*1.1,U,AxisZ,139,269,23,1,Amber);
            G.Panel(D+AxisZ*147+N*2.2,U,AxisZ,130,263,18,1,Trim);
            G.Plate(D+AxisZ*144+N*3.4,U*1.4,AxisZ*124,Seal);
            L.Plate(D+AxisZ*247+N*3.6,U*33,AxisZ*2,Cyan);
        }
        else if(Pump)
        {
            for(double J:{-1.,1.})
            {
                double X=J*(A-13);
                Panel(X,(Waist+S)*.5,23,Waist-S-112,10,1,Navy);
                L.Panel(Q+U*X+AxisZ*(S+97)+N*1.5,U,AxisZ,7,118,3,1,Cyan);
            }
            for(int J=0;J<3;J++)
            {
                double Z=S+97+J*37;
                Panel(0,Z,A*1.45-14*J,26,12,1,Seal);
                Panel(0,Z-5,A*1.38-14*J,4,2,1.8,Trim);
            }
        }
        else
        {
            double Sign=N.Y<0?-1.:1.;
            for(int J=0;J<3;J++)
            {
                double W0=A*(.97-.11*J);
                double X=Sign*A*(.32-.04*J);
                Panel(X,S+78+J*38,W0,26,12,1,Seal);
                Panel(X,S+72+J*38,W0-12,5,2,2,Trim);
            }
            if(A>110)
            {
                Panel(-Sign*A*.70,S+125,39,173,19,1,Navy);
                L.Panel(Q-U*(Sign*A*.70)+AxisZ*(S+125)+N*1.2,U,AxisZ,9,130,4,1,Cyan);
            }
        }
        if(Base.Z<1)
            for(int I=-8;I<=8;I++)
                Panel(I*A/9.,S*.49,9,S*.69,4,-1,Trim);
        for(double K:{-1.,1.})
        {
            const double T=K*A*.65;
            Panel(T,H-132,A*.35,10,4,.87,Trim);
        }
        if(Model==3)
        {
            Panel(0,Band+99,A*1.5,89,22,.86,Navy);
            for(int I=0;I<5;I++) Panel(0,Band+65+I*17,A*1.38,4,1,1.34,Trim);
        }
    }
}

void Outer(FCasing& G,FCasing& L,V3 Foot,V3 N,double W,int I)
{
    V3 U=V3::CrossProduct(AxisZ,N);
    auto Panel=[&](double X,double Z,double Width,double Height,double R,double D,C Col)
    {G.Panel(Foot+U*X+AxisZ*Z+N*D,U,AxisZ,Width,Height,R,1,Col);};
    G.Plate(Foot+AxisZ*600,U*(W*.5),AxisZ*600,Pearl);
    Panel(0,59,W-1,116,6,.1,Navy);
    Panel(0,114,W,7,2,1.2,Amber);
    bool Glass=I%3!=1;
    Panel(0,632,W-8,1004,96,.15,White);
    if(Glass)
    {
        Panel(0,622,W-36,573,72,1.34,Navy);
        Panel(0,630,W-62,514,67,2.52,Pane);
        for(int J=-2;J<=2;J++)
            G.Plate(Foot+U*(J*124.)+AxisZ*630+N*4,U*2,AxisZ*259,Trim);
        L.Plate(Foot+AxisZ*858+N*4.4,U*305,AxisZ*1.5,RGB(0xb2c2bf));
    }
    else
    {
        Panel(0,755,397,641,145,1.3,Seal);
        for(int J=0;J<18;J++)Panel(0,511.+J*28.,J<3||J>14?265.:350.,13,6,2.5,Trim);
    }
    for(double J:{1.,-1.})
    {
        Panel(J*(W*.5-48),162,20,232,9,1.3,Seal);
        L.Plate(Foot+U*(J*(W*.5-48))+AxisZ*197+N*2.6,U*3,AxisZ*55,Cyan);
    }
    Panel(0,1177,W-20,32,14,.2,Silver);
}

void SideIntake(FCasing& G,FCasing& L,V3 P,V3 N)
{
    V3 U=V3::CrossProduct(AxisZ,N);
    G.Plate(P+AxisZ*800,U*600,AxisZ*800,Navy);
    for(int I=-24;I<=24;I++)
    {
        V3 A=P+U*(I*22.)+AxisZ*188+N*1.2;
        G.Plate(A,U*8,AxisZ*187,Seal);
        G.Plate(A+U*9.+N,U*1.45,AxisZ*187,Silver);
    }
    G.Plate(P+AxisZ*385+N,U*600,AxisZ*9,Amber);
    G.Panel(P+AxisZ*996+N,U,AxisZ,1199,1200,114,2,White);
    G.Panel(P+AxisZ*1070+N*3.15,U,AxisZ,999,770,127,1.5,Trim);
    G.Panel(P+AxisZ*1070+N*5,U,AxisZ,980,748,120,1.5,Seal);
    for(int I=-7;I<=7;I++)
    {
        const V3 A=P+AxisZ*1070+U*(I*59.)+N*7;
        const V3 S=U*74.+AxisZ*(abs(I)==7?284.:343.);
        G.Bar(A-S,A+S,22,10,Ink(0x20435d));
        G.Panel(A,U,AxisZ,16,abs(I)==7?554.:649.,7,2,Trim);
    }
    for(double S:{-1.,1.})
    {
        V3 A=P+U*(548*S)+N*4;
        G.Panel(A+AxisZ*875,U,AxisZ,78,830,36,2,Navy);
        L.Panel(A+AxisZ*677+N*2.3,U,AxisZ,11,308,5,1,Cyan);
    }
}

void Wall(FCasing& G,FCasing& L,FCasing& Alarm,V3 A,V3 N,int Count)
{
    V3 U=V3::CrossProduct(AxisZ,N);
    for(int I=0;I<Count;I++)
    {
        V3 P=A+U*(I*200.+100.)+N*.35;
        G.Plate(P+AxisZ*198,U*99.4,AxisZ*198,Ink(0x98aab6));
        G.Plate(P+AxisZ*31+N*.27,U*99,AxisZ*31,Navy);
        G.Plate(P+AxisZ*376+N*.8,U*100,AxisZ*24,Trim);
        G.Plate(P+AxisZ*394+N*1.1,U*100,AxisZ*5,Amber);
        if(I%2==0)
        {
            V3 LampBase=P+AxisZ*363+N*1.3;
            G.Panel(LampBase,U,AxisZ,65,21,5,1,Seal);
            L.Panel(LampBase+N*1.3,U,AxisZ,47,5,2,1,RGB(0xffdf96));
            Alarm.Panel(LampBase+N*2.5,U,AxisZ,60,12,4,.65,Lamp);
        }
        for(double K:{-87.,87.})
            for(double J:{78.,331.}) G.Ring(P+AxisZ*J+N*.56+U*K,U,AxisZ,1.8,1.8,Trim,8);
    }
}
}

UProceduralMeshComponent* CurrentSurface(APrilivArena& Plant,FPrilivMesh& G,const TCHAR* Asset)
{
    auto* Part=Plant.Mesh(G,true);
    auto* Material=LoadObject<UMaterialInterface>(nullptr,Asset);
    if (!Material) UE_LOG(LogTemp,Fatal,TEXT("WHITE missing %s"),Asset);
#if WITH_EDITOR
    // Do this on initial load only. A fallback for a compiling translucent
    // shader can be invisible in the first shots after a material rebuild.
    if(!Material->IsComplete()) Material->EnsureIsComplete();
#endif
    Part->SetMaterial(0,Material);
    Part->PrecachePSOs();
    return Part;
}

void APrilivArena::WhiteCurrent()
{
    using namespace Flow;
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_CurrentShell.M_CurrentShell"));
    if (!Surface) UE_LOG(LogTemp,Fatal,TEXT("WHITE missing Shell"));
    Shell=UMaterialInstanceDynamic::Create(Surface,this);
    if(auto* Sun=FindComponentByClass<UDirectionalLightComponent>())
    {
        Sun->SetRelativeRotation(V3(.69,.61,-.91).Rotation());
        Sun->SetIntensity(4.5f);
        Sun->SetLightColor(C(1.f,.942f,.835f));
        Sun->SetLightSourceAngle(1.34f);
    }
    FCasing G,L,Alarm;
    FPrilivMesh WaterPlane;
    Tide::FBasin Basin;
    Basin.Load();
    for(auto& Area:Basin.Area)
    {
        auto O=Area.GetCenter(), WH=Area.GetExtent();
        WaterPlane.Plate({O.X,O.Y,0},AxisX*WH.X,AxisY*WH.Y,White);
    }
    Pool=CurrentSurface(*this,WaterPlane,TEXT("/Game/Art/M_CurrentLagoon.M_CurrentLagoon"));
    Pool->SetTranslucentSortPriority(-1);
    Pool->SetBoundsScale(1.15f);
    // Keep the 37 solid bodies built by Assemble, including the full-height K13–K16.
    for(const auto& Value:Data->GetArrayField(TEXT("solids")))
    {
        Doc D=Value->AsObject();
        FString Id=D->GetStringField(TEXT("id")),Type=D->GetStringField(TEXT("surface"));
        if(Type==TEXT("glass")||Type==TEXT("invisible"))continue;
        V3 Mid=V(D,TEXT("center_cm")), Size=V(D,TEXT("size_cm"));
        V3 Base=Mid-AxisZ*Size.Z*.5;
        if(Type==TEXT("turbine"))
        {
            MakeWheel(Base-AxisY*600+AxisZ*963,-AxisY,500);
            MakeWheel(Base+AxisY*600+AxisZ*1186,AxisY,325);
            for(double J:{-1.,1.})SideIntake(G,L,Base+AxisX*(J*600),AxisX*J);
            G.Plate(Base+AxisZ*1600,AxisX*600,AxisY*600,White);
            continue;
        }
        if(Type==TEXT("cover"))
        {
            const bool Close=Id==TEXT("K12")||Id==TEXT("K8")||Id==TEXT("K2")||
                Base.Z<1||Base.Z>700||Id==TEXT("K9")||Id==TEXT("K11");
            const int Model=Id==TEXT("K12")||Id==TEXT("K2")||Id==TEXT("K10")?2:
                (Base.Z<1. || Base.Z>700.)?0:FCString::Atoi(*Id.Mid(1))%2?1:3;
            Housing(G,L,Base,Size,Model);
            if(Close)
            {
                for(double J:{-1.,1.})
                {
                    V3 AX=AxisX*(Size.X*.5+24),AY=AxisY*(Size.Y*.5+24),Q=Base+AxisZ*1.;
                    Channel(G,Q+J*(AX+AY),Q+J*(AY-AX),14,false);
                    Channel(G,Q+J*(AY-AX),Q-J*(AX+AY),14,false);
                }
            }
            continue;
        }
        if(Type==TEXT("wall") && Id!=TEXT("SouthBase"))
        {
            V3 N=Id==TEXT("North")?-AxisX:Id==TEXT("West")?AxisY:-AxisY;
            V3 U=V3::CrossProduct(AxisZ,N);
            int Count=Id==TEXT("North")?9:7;
            for(int I=0;I<Count;I++)
            {
                V3 Q=Base+N*20+U*((I+.5-Count*.5)*800)+AxisZ*440;
                Outer(G,L,Q,N,800,I);
            }
            continue;
        }
        const bool High=Type==TEXT("grate");
        const bool Pit=Type==TEXT("sump");
        TArray<V3> Vert;
        for(auto& A:D->GetArrayField(TEXT("vertices_local_cm")))Vert.Add(Mid+Vector(A->AsArray()));
        for(auto& F:D->GetArrayField(TEXT("triangles")))
        {
            auto& Tri=F->AsArray();
            V3 A=Vert[Tri[0]->AsNumber()],B=Vert[Tri[1]->AsNumber()],Q=Vert[Tri[2]->AsNumber()];
            V3 Normal=V3::CrossProduct(B-A,Q-A).GetSafeNormal();
            C Col=Normal.Z>.5?Ink(Pit?0x90989d:0x9ca5ae,Deck):(High?Pearl:Trim);
            G.Tri(A,B,Q,Col,Col,Col);
        }
        if(High)
        {
            const bool Flat=Id==TEXT("Deck");
            V3 U=Id==TEXT("R3")?-AxisX:AxisX;
            V3 Dn=U*(Size.X*.5)+AxisZ*(Flat?0.:200.);
            for(double J:{-1.,1.})
            {
                V3 M=Mid+AxisZ*21.+AxisY*(J*(Size.Y*.5-29.));
                Channel(G,M-Dn,M+Dn,16,false);
                G.Bar(M-Dn+AxisY*(J*19.),M+Dn+AxisY*(J*19.),9,.7,Amber);
                V3 E=M+AxisY*(J*29.4)-AxisZ*25;
                G.Bar(E-Dn,E+Dn,2,18,Navy);
                L.Bar(E-Dn,E+Dn,3,3,RGB(0x62bacb));
            }
            if(Flat)
            {
                for(int I=-4;I<=4;I++)
                {
                    V3 Soffit=Mid-AxisZ*21.+AxisY*(I*87.);
                    G.Box(Soffit,{1599,78,2},White);
                    G.Box(Soffit+AxisY*41.,{1599,6,3},Trim);
                    if(abs(I)==3)for(int J=-3;J<=3;J++)
                    {
                        V3 P=Soffit+AxisX*(J*220.)-AxisZ*2;
                        G.Box(P,{158,19,2},Navy);
                        L.Box(P-AxisZ*1.1,{138,5,1.3},Lamp);
                    }
                }
            }
        }
    }
    Exit(G,L,Alarm,P(18,19,0),-AxisY);
    Exit(G,L,Alarm,P(54,37,0),AxisY);
    Wall(G,L,Alarm,P(54,12,0),-AxisX,18);
    Wall(G,L,Alarm,P(18,44,0),AxisX,18);
    Wall(G,L,Alarm,P(18,12,0),AxisY,2);
    Wall(G,L,Alarm,P(18,22,0),AxisY,11);
    Wall(G,L,Alarm,P(54,34,0),-AxisY,11);
    Wall(G,L,Alarm,P(54,44,0),-AxisY,2);
    for(double J:{1.,-1.})
    {
        const double X=J>0?18.:54.;
        const double Y=J>0?19.:37.;
        for(double K:{-1.,1.})
        {
            V3 B=P(X,Y+K*3.19,4.01);
            Channel(G,B,B-AxisY*(J*1200),16,false);
            B-=AxisX*(K*18);
            G.Bar(B,B-AxisY*(J*1200),9,1,Amber);
        }
        V3 Sill=P(18,J>0?11.8:44.2,4.01);
        Channel(G,Sill,Sill+AxisY*2400,18,true);
        Channel(G,Sill+AxisY*3300,Sill+AxisY*3600,18,true);
        Channel(G,P(26,J>0?13:35,.009),P(26,J>0?21:43,.009),48,true);
        Channel(G,P(29.65,J>0?22:34,.009),P(29.65,28,.009),32,true);
        Channel(G,P(36,J>0?13:35,.009),P(36,J>0?21:43,.009),38,true);
        V3 Gauge=P(X,Y+J*3.56,0)+AxisY*(J*3);
        V3 R=AxisX*(-J);
        G.Panel(Gauge+AxisZ*181,R,AxisZ,31,350,8,1,Amber);
        for(int I=1;I<=32;I++)G.Plate(Gauge+AxisZ*(I*10.+10)+AxisY*(J*1.5),R*(I%5?5.:13.),AxisZ*.9,Seal);
    }
    Finish(G);
    Mesh(L,true);
    Beacons=Mesh(Alarm,true);
    FloodView(0,false);
    Coast();
    MarkRoutes();
    UE_LOG(LogTemp,Display,TEXT("WHITE rotors=%d primaryTriangles=%d"),Rotors.Num(),G.Indices.Num()/3);
    UE_LOG(LogTemp,Display,TEXT("TIDE water noCollision=%d"),!Pool->IsCollisionEnabled() && !Beacons->IsCollisionEnabled());
}
