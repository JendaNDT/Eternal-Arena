#include "PrilivArena.h"
#include "CurrentPlant.h"
#include "Pilotage.h"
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

void APrilivArena::FloodView(double Cm,bool Warn,bool Ebb,double AlarmTime,bool Steady)
{
    if(!Pool) return;
    // Keep a registered surface at all times. Park it below the solid slab
    // while dry, so the first flood does not need to recreate a render proxy.
    Pool->SetRelativeLocation(AxisZ*(Cm>0.?Cm:-65.));
    Beacons->SetVisibility(Warn||Cm>0.);
    Shell->SetScalarParameterValue(TEXT("FloodCm"),Warn?(Steady?-7.f:float(-1.-AlarmTime)):float(Cm+(Ebb?400.:0.)));
    if(Lagoon)Lagoon->SetScalarParameterValue(TEXT("FlowSign"),Ebb?-1.f:Cm>0. && Cm<300.?1.f:0.f);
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
    double Waist=Pump?H*.65:H*.58;
    Belt(0,S-24,2,2,Navy);
    Belt(S-24,S-8,2,1,Trim);
    Belt(S-8,S+7,1,1,Amber);
    Belt(S+7,S+13,1,0,Pearl);
    Belt(S+13,Waist-42,0,0,White);
    Belt(Waist-42,Waist-15,0,7,Pearl);
    Belt(Waist-15,Waist,7,18,Silver);
    const double Band=Waist+(Pump?36.:103.);
    Belt(Waist,Band,18,18,Seal);
    Belt(Band,Band+8,18,8,Trim);
    Belt(Band+8,Band+20,8,0,White);
    // Cooled exhaust jackets and a convex cap, different profile on each service stack.
    double Neck=Model==3?H-355.:Pump?H-186.:H-273.;
    Belt(Band+20,Neck,0,1,White);
    Belt(Neck,Neck+14,1,3,Silver);
    Belt(Neck+14,Neck+31,3,21,Trim);
    Belt(Neck+31,H-78,21,21,Navy);
    for(int K=0;K<4;K++)
    {
        double V=Neck+38+(H-130-Neck)*K/4.;
        Belt(V,V+6,10,10,Model==1?Silver:Pearl);
    }
    Belt(H-78,H-59,20,1,Pearl);
    Belt(H-59,H-39,1,0,White);
    Belt(H-39,H-19,0,8,White);
    Belt(H-19,H-5,8,22,White);
    Belt(H-5,H,22,36,Silver);
    G.Plate(Base+AxisZ*H,AxisX*(Size.X*.5-34),AxisY*(Size.Y*.5-34),Trim);
    for(auto N:{AxisX,-AxisX,AxisY,-AxisY})
    {
        const double Span=(abs(N.X)>.5?Size.Y:Size.X);
        const V3 U=AxisZ^N;
        V3 Q=Base+N*((abs(N.X)>.5?Size.X:Size.Y)*.5);
        // Longitudinal division between the removable and fixed shells.
        for(double K:{1.,-1.})
        {
            V3 P=Q+U*(K*(Span*.5-R-25.));
            double Z0=Band+36,Z1=Neck-18;
            if(Z1-Z0>78)
            {
                G.Panel(P+AxisZ*((Z1+Z0)*.5),U,AxisZ,22,Z1-Z0,10,1.3,Trim,4);
                L.Plate(P+AxisZ*(Z0*.3+Z1*.7)+N*1.6,U*2.7,AxisZ*((Z1-Z0)*.15),Cyan);
            }
        }
        if(Span>=270 && Neck-Band>150)
        {
            Porthole(G,L,Q+AxisZ*(Neck-63.),N,Span*.48,57);
            for(int J=0;J<3;J++) G.Plate(Q+AxisZ*(Band+44+J*10.)+N*.48,U*(Span*.26),AxisZ*1.6,Navy);
        }
    }
    for(auto N:{AxisX,-AxisX,AxisY,-AxisY})
    {
        const V3 U=V3::CrossProduct(AxisZ,N);
        const double W=abs(N.X)>.5?Size.Y:Size.X;
        const double A=W*.5-R;
        const V3 Q=Base+N*((abs(N.X)>.5?Size.X:Size.Y)*.5);
        auto Panel=[&](double X,double Z,double Width,double Height,double Bend,double D,C Col)
        { G.Panel(Q+U*X+AxisZ*Z+N*(D-.68),U,AxisZ,Width,Height,Bend,.72,Col); };
        for(int K=0;K<(Pump?2:5);K++)
            G.Plate(Q+AxisZ*(Waist+10+15*K)-N*11,U*A,AxisZ*2.6,Trim);
        // Service doors, turbine inlets and heat exchangers have distinct frontages.
        if (Model==1 && Waist>520.)
        {
            for(int J=0;J<3;J++)
                Porthole(G,L,Q+AxisZ*(Waist-118.-J*49.),N,A*(1.46-J*.14),35);
            if(A>185.)
            {
                Panel(A*.58,178,42,183,18,1.,Seal);
                L.Plate(Q+U*(A*.58)+AxisZ*212+N*1.4,U*4,AxisZ*37,Cyan);
            }
        }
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
            if(Waist>510.)
            {
                double Length=Waist-410.;
                V3 Port=Q+AxisZ*(329.+Length*.48);
                G.Panel(Port,U,AxisZ,A*1.52,Length,43,1.3,Silver);
                G.Panel(Port+N*1.45,U,AxisZ,A*1.44,Length-13,41,1.3,Navy);
                // Folded intake vanes taper towards the service end of the housing.
                for(int I=-4;I<=4;I++)
                {
                    double T=I/4.;
                    V3 Center=Port+U*(T*A*.551)+N*3.1;
                    double Z=(Length*.43-13.)*(1.-.2*abs(T));
                    G.Bar(Center-AxisZ*Z-U*9.,Center+AxisZ*Z+U*9.,A*.057,3.,Trim);
                }
                L.Plate(Port+N*3+AxisZ*(Length*.46),U*(A*.38),AxisZ*1.4,Cyan);
            }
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
    }
}

void Outer(FCasing& G,FCasing& L,FCasing& Windows,V3 Foot,V3 N,double W,int I)
{
    const V3 U=AxisZ^N;
    const bool North=N.X<-.5;
    // The west & east rescue ramps point to large sealed observation windows.
    const bool Window=North?(I==2 || I==3 || I==6 || I==7):
        (I==1 || I==2 || I==3 || I==5);
    auto Frame=[&](double X,double Z,double Width,double Height,double D,double Thick,C Col)
    {G.Block(Foot+U*X+AxisZ*Z+N*D,U*(Width*.5),AxisZ*(Height*.5),N*(Thick*.5),Col);};
    Frame(0,40,W,80,-13.,26,Seal);
    Frame(0,75,W,7,1.,2.,Amber);
    if(Window)
    {
        // Full-height ocean-side barrier. Mullions, feet and a continuous sill make it legible.
        Windows.Plate(Foot+AxisZ*636.-N*6,U*(W*.5),AxisZ*562,Pane);
        Frame(0,94,W,28,-6,19,White);
        Frame(0,111,W,8,-3,14,Silver);
        Frame(0,1177,W,46,-7,26,Trim);
        for(int J=-1;J<1;J++){
            Frame(W*.5*J,629,12,1058,-6,17,Trim);
            Frame(W*.5*J,209,24,202,-7,20,White);
            L.Plate(Foot+AxisZ*192.+U*(W*.5*J)+N*4,U*3,AxisZ*64,Cyan);
        }
        for(int K=-4;K<=4;K++) G.Plate(Foot+U*(K*86.)+AxisZ*156,U*21,AxisZ*1.1,Pearl);
        // Exterior structural arch and tapered counterbrace, beyond the playable plane.
        for(int J=0;J<18;J++)
        {
            auto Edge=[&](double T)
            {
                return Foot-N*(220+450*sin(T*UE_HALF_PI))-U*(W*.5-45*T*T)+AxisZ*(1240*T-60);
            };
            V3 A=Edge(J/18.),B=Edge((J+1.)/18.);
            G.Bar(A,B,52,80,Navy);G.Bar(A+N*28,B+N*28,39,68,White);
        }
        G.Block(Foot-N*360+AxisZ*1190,U*(W*.5),AxisZ*37,N*348,White);
        L.Plate(Foot-N*64+AxisZ*1159,U*(W*.42),AxisZ*4,Lamp);
        return;
    }
    const double Half=W*.5;
    V3 A=Foot-N*36;
    G.Plate(A+AxisZ*636,U*Half,AxisZ*566,Seal);
    for(double J:{-1.,1.})
    {
        V3 End=Foot+U*(J*(Half-54))-N*15;
        G.Panel(End+AxisZ*595,U,AxisZ,108,1167,44,16,White);
        G.Panel(End+AxisZ*625+N*16,U,AxisZ,36,913,18,1.,Navy);
        L.Plate(End+AxisZ*835+N*17.4,U*3.1,AxisZ*170,Cyan);
    }
    G.Panel(Foot+AxisZ*286-N*21,U,AxisZ,W-192,410,67,22,Pearl);
    G.Panel(Foot+AxisZ*805-N*21,U,AxisZ,W-207,603,130,21,White);
    if(I%2==0)
    {
        for(int K=0;K<3;K++) Porthole(G,L,Foot+AxisZ*(188.+58*K),N,320.+60.*K,42);
        G.Panel(Foot+AxisZ*806,U,AxisZ,509,418,94,1.3,Seal);
        for(int K=-5;K<=5;K++)
        {
            V3 P=Foot+AxisZ*806+U*(K*39.)+N*3;
            G.Bar(P-AxisZ*167-U*28,P+AxisZ*167+U*28,21,12,Trim);
        }
    }
    else
    {
        G.Panel(Foot+AxisZ*238+N*1.1,U,AxisZ,323,314,58,1.1,Seal);
        G.Panel(Foot+AxisZ*235+N*2.35,U,AxisZ,300,298,58,1.1,Amber);
        G.Panel(Foot+AxisZ*232+N*3.55,U,AxisZ,280,290,48,1.,Trim);
        for(int K=-3;K<=3;K++) G.Plate(Foot+N*4.85+AxisZ*(220+29*K),U*119,AxisZ*1.5,Navy);
        L.Plate(Foot+AxisZ*338+N*5,U*66,AxisZ*3,Lamp);
        G.Panel(Foot+AxisZ*788,U,AxisZ,502,403,99,1.,Pane);
        for(int K=-1;K<=1;++K)Frame(K*128.,789,6,412,3,7,Trim);
    }
    Frame(0,1153,W,103,-16,30,Navy);
    Frame(0,1192,W,22,1,6,Silver);
    for(int K=-3;K<=3;K++) G.Bar(Foot+U*(K*84.)+AxisZ*1196-N*33,
        Foot+U*(K*84.)+AxisZ*(1300.+(I%3)*49)-N*130,26,73,Pearl);
}

void Bridge(FCasing& G,FCasing& L,V3 Mid,V3 Size,V3 Dn,bool Flat)
{
    const V3 F=Dn.GetSafeNormal(),Across=AxisZ^F,Up=F^Across;
    V3 Low=Mid-AxisZ*20.8;
    const double Half=Dn.Size(), Span=Size.Y*.5;
    // Bridge hull follows each sloped underside. A separate narrow beam at either edge.
    for(double J:{-1.,1.})
    {
        V3 Edge=Low+Across*(J*(Span-15));
        G.Bar(Edge-Dn,Edge+Dn,30,8,Navy);
        G.Bar(Edge-Dn+Up*4.,Edge+Dn+Up*4.,31,6,Silver);
        V3 Line=Low+Across*(J*Span)+AxisZ*21.+Across*(J*1.05);
        G.Bar(Line-Dn,Line+Dn,2,18,Navy);
        G.Bar(Line-Dn+Up*9.5,Line+Dn+Up*9.5,2.4,2.5,Amber);
        for(int I=-3;I<=3;I++)
        {
            V3 P=Line+F*(I*Half*.27)+Across*(J*1.6);
            L.Bar(P-F*22.,P+F*22.,1.1,3.,Cyan);
        }
    }
    int Bays=Flat?8:4;
    for(int I=0;I<Bays;I++)
    {
        const double Step=Half/Bays;
        const V3 P=Low+F*((2*I+1-Bays)*Step);
        G.Block(P,F*(Step-.75),Across*(Span-31),Up*.95,Trim);
        for(int K=-1;K<=1;K++)
        {
            V3 A=P+Across*(K*Span*.54)-Up*1.4;
            G.Panel(A,Across,F,Span*.53,2*Step-4,9,2.3,Pearl,3);
            if(!K) for(double J:{-1.,1.})
            {
                V3 Rail=A+Across*(J*Span*.21)-Up*2.7;
                G.Panel(Rail,Across,F,17,Step*1.79,7,2.4,Navy,3);
                L.Plate(Rail-Up*2.65,Across*4,F*(Step*.81),Lamp);
            }
        }
        if(!Flat) continue;
        // Variable-depth gussets against the existing generator and only at that junction.
        if(abs((P-V3(-2800,4600,779)).X)<600)
        {
            for(int K=0;K<14;K++)
            {
                auto Arch=[&](double T){return P+AxisY*(-399.+99.*(1.-cos(T*UE_HALF_PI)))
                    -AxisZ*(90.*(1.-sin(T*UE_HALF_PI))+4.);};
                V3 A=Arch(K/14.),B=Arch((K+1)/14.);
                G.Bar(A,B,24,10,White);
                G.Bar(A+AxisX*12.,B+AxisX*12.,3.2,9.,Trim);
            }
        }
    }
    // Suspended service spine and recessed transverse treads.
    int Count=Flat?14:8;
    for(int I=0;I<Count;I++)
    {
        V3 A=Mid+F*(Half*((I+.5)*2/Count-1))+AxisZ*20.39;
        for(double K:{-1.,1.})
        {
            G.Plate(A+Across*(K*(Span-112)),F*1.95,Across*42,Trim);
            G.Plate(A+Across*(K*(Span-112))+Up*.12,F*.7,Across*42,White);
        }
        if(!Flat && I%2==1)for(double J:{1.,-1.})
        {
            V3 Front=A+F*12+Up*.04,Plume=Across*(J*61)-F*21;
            if(J>0)G.Face(Front,Front+Plume,Front+Plume+F*8,Front+F*8,Amber);
            else G.Face(Front+F*8,Front+Plume+F*8,Front+Plume,Front,Amber);
        }
    }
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
        if(Count==18 && (N.X<0?I>=2 && I<=5:I>=12 && I<=15))
        {
            for(int J=0;J<2;J++) Porthole(G,L,P+AxisZ*(216.+J*47.)+N*.32,N,164.,32.);
            G.Plate(P+AxisZ*131+N*1.3,U*98,AxisZ*6,Amber);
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
    FCasing G,L,Alarm,Windows;
    FPrilivMesh WaterPlane;
    Tide::FBasin Basin;
    Basin.Load();
    for(auto& Area:Basin.Area)
    {
        auto O=Area.GetCenter(), WH=Area.GetExtent();
        WaterPlane.Plate({O.X,O.Y,0},AxisX*WH.X,AxisY*WH.Y,White);
    }
    Pool=CurrentSurface(*this,WaterPlane,TEXT("/Game/Art/M_CurrentLagoon.M_CurrentLagoon"));
    Lagoon=UMaterialInstanceDynamic::Create(Pool->GetMaterial(0),this);
    Pool->SetMaterial(0,Lagoon);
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
            const int Index=FCString::Atoi(*Id.Mid(1));
            if(Index==2 || Index==10 || Index==12)
                Dispatch(G,L,Windows,Base,Size,Index);
            else Housing(G,L,Base,Size,Index>12?0:Index%2?1:3);
            if(Index>=13)Relief(G,L,Base,Size,Index);
            Drain(G,Base,Size);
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
                Outer(G,L,Windows,Q,N,800,I);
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
            }
            Bridge(G,L,Mid,Size,Dn,Flat);
        }
    }
    RampBeacon(G,L,Alarm,P(18,19,0),-AxisY,1);
    RampBeacon(G,L,Alarm,P(54,37,0),AxisY,2);
    BridgePaint(G,P(46,12,4),-AxisX);
    BridgePaint(G,P(46,44,4),AxisX);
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
            // The western lip meets K12 and the eastern one K6.
            // Close the grate before each plinth instead of crossing its curved drain.
            auto Route=[&](double Start,double End)
            {
                V3 A=B-AxisY*(J*Start),C0=B-AxisY*(J*End);
                Channel(G,A,C0,16,false);
                G.Bar(A-AxisX*(K*18),C0-AxisX*(K*18),9,1,Amber);
            };
            if(J*K>0)
            {
                Route(0,J>0?343.:143.);
                Route(856.,1200.);
            }
            else Route(0.,1200.);
        }
        V3 Sill=P(18,J>0?11.8:44.2,4.01);
        auto SillRun=[&](double X1,double X2)
        {Channel(G,Sill+AxisY*((X1-18)*100.),Sill+AxisY*((X2-18)*100.),18,true);};
        SillRun(18.,J>0?23.41:33.41);
        SillRun(J>0?30.59:40.59,41.91);
        SillRun(51.,54.);
        Channel(G,P(26,J>0?13:35,.009),P(26,J>0?21:43,.009),48,true);
        Channel(G,P(29.65,J>0?22:34,.009),P(29.65,28,.009),32,true);
        Channel(G,P(36,J>0?13:35,.009),P(36,J>0?21:43,.009),38,true);
        V3 Gauge=P(X,Y+J*3.56,0)+AxisY*(J*3);
        V3 R=AxisX*(-J);
        G.Panel(Gauge+AxisZ*181,R,AxisZ,31,350,8,1,Amber);
        for(int I=1;I<=32;I++)G.Plate(Gauge+AxisZ*(I*10.+10)+AxisY*(J*1.5),R*(I%5?5.:13.),AxisZ*.9,Seal);
    }
    Finish(G);
    CurrentSurface(*this,Windows,TEXT("/Game/Art/M_CurrentGlass.M_CurrentGlass"));
    Mesh(L,true);
    Beacons=Mesh(Alarm,true);
    FloodView(0,false);
    Coast();
    MarkRoutes();
    UE_LOG(LogTemp,Display,TEXT("WHITE rotors=%d primaryTriangles=%d"),Rotors.Num(),G.Indices.Num()/3);
    UE_LOG(LogTemp,Display,TEXT("TIDE water noCollision=%d"),!Pool->IsCollisionEnabled() && !Beacons->IsCollisionEnabled());
}
