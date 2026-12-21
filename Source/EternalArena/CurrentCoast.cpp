#include "PrilivArena.h"
#include "CurrentMesh.h"
#include "FlowData.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

extern UProceduralMeshComponent* CurrentSurface(APrilivArena& Plant,FPrilivMesh& G,const TCHAR* Asset);

void APrilivArena::Coast()
{
    using namespace Strait;
    using Flow::P;
    FCasing Sky,Ocean,Cliff,G,L;
    Sky.Box(P(36,28,0),V3(308000,308000,292000),White);
    // Inward faces for the sky cube.
    for(int I=0;I<Sky.Indices.Num();I+=3)
        if(V3::DotProduct(Sky.Normals[Sky.Indices[I]],Sky.Points[Sky.Indices[I]]-P(36,28,0))>0)
            Swap(Sky.Indices[I],Sky.Indices[I+1]);
    CurrentSurface(*this,Sky,TEXT("/Game/Art/M_CurrentSky.M_CurrentSky"));
    Ocean.Plate(P(36,605,-2.9),AxisX*58000,AxisY*140000,White);
    CurrentSurface(*this,Ocean,TEXT("/Game/Art/M_CurrentOcean.M_CurrentOcean"));

    // Terrain behind the southern sea glass. Self-lit distance colours include aerial perspective.
    for(int Band=0;Band<2;Band++)
    {
        const double Scale=Band?1.:.63;
        auto Mountain=[&](int I,int J)
        {
            double X=(I-240)*4.4,Y=J*4.5;
            auto Noise=[&](double F)
            {
                return double(FMath::PerlinNoise2D(FVector2D((X+127)*F,(Y+227.4*Band)*F)));
            };
            double T=FMath::Max(0.,1.-abs(Y-108.+Noise(.013)*56.)/112.);
            double H=14.+T*(102.+Noise(.006)*101.-39.*abs(Noise(.021)))+
                14.*Noise(.051)+6.*Noise(.134)+3.*Noise(.333);
            return P(36+X*Scale,(Band?593.:305.)+Y*Scale,H*Scale-21.);
        };
        auto Facet=[&](V3 A,V3 B,V3 D)
        {
            V3 N=V3::CrossProduct(B-A,D-A).GetSafeNormal();
            double T=FMath::Clamp(.55+N.X*.31-N.Y*.33+N.Z*.37,0.,1.);
            C Col=FMath::Lerp(RGB(0x446482),RGB(0x7d99b2),T);
            if ((A.Z+B.Z+D.Z)/300./Scale+23*N.Z>double(Band?76:99))
                Col=FMath::Lerp(RGB(0x7794b7),RGB(0xfafdfb),T*T);
            Col=FMath::Lerp(Col,RGB(0x9ec9e9),Band?.47:.19);
            Col*=Band?.285f:.173f;
            L.Tri(A,B,D,Col,Col,Col);
        };
        for(int I=0;I<480;I++) for(int J=0;J<32;J++)
        {
            V3 A=Mountain(I,J),B=Mountain(I+1,J),D=Mountain(I+1,J+1),E=Mountain(I,J+1);
            Facet(A,B,D); Facet(A,D,E);
        }
    }
    FRandomStream Stream(94053);
    auto Stack=[&](V3 Center,double Diameter,double High)
    {
        auto Point=[&](int I,int J)
        {
            double T=J/24.,A=(I%56)*Circle/56;
            double Seed=Center.Y*.021;
            V3 Axis=Radial(AxisX,AxisY,A);
            double Flute=FMath::PerlinNoise2D({Axis.X*3+Seed+T*.28,Axis.Y*3-T*.74});
            double Shelf=FMath::PerlinNoise2D({Axis.X*5.+Seed+T*3.1,Axis.Y*6.+T*4.5});
            double R=(.58-.5*pow(T,1.18))*(1.+Flute*.48+Shelf*.22)*Diameter;
            double X=T*Diameter*(.17*sin(Seed)+.049*sin(T*6.+Seed));
            double Y=T*Diameter*(.27*cos(Seed)+.073*cos(T*7.+Seed));
            return Center+V3(R*cos(A)+X,R*sin(A)+Y,High*(T+.053*Flute+.02*Shelf));
        };
        for(int I=0;I<56;I++)for(int J=0;J<24;J++)
        {
            C Col=Ink(J<5?0x20333e:0x414951,Rock);
            Cliff.Face(Point(I,J),Point(I+1,J),Point(I+1,J+1),Point(I,J+1),Col);
        }
        for(int I=0;I<130;I++)
        {
            V3 B=Center+Radial(AxisX,AxisY,Stream.FRandRange(0.,Circle))*Diameter*Stream.FRandRange(.44,.8);
            B.Z=-274+Stream.FRandRange(0.,62.);
            L.Plate(B,AxisX*Stream.FRandRange(24.,97.),AxisY*Stream.FRandRange(40.,176.),RGB(0xbde5f4));
        }
    };
    Stack(P(35,141,-6),2040,3550);
    Stack(P(50,148,-6),1110,2370);
    Stack(P(23,153,-6),1770,1230);
    Stack(P(-59,193,-6),4300,2840);
    Stack(P(-44,189,-6),3600,1960);
    Stack(P(127,200,-6),3530,2540);
    Stack(P(105,174,-6),2530,1190);
    Finish(Cliff)->SetCastShadow(false);
    // Preserve the south barrier as transparent glazing.
    for(int I=0;I<=12;I++)
    {
        const V3 Base=P(I*6,56.21,4);
        G.Box(Base+AxisZ*595,{21,13,1190},Trim);
        G.Box(Base+AxisZ*140,{28,23,280},White);
        L.Plate(Base+AxisX*15+AxisZ*123,AxisY*3,AxisZ*47,Cyan);
    }
    G.Box(P(36,56.15,15.92),{34,7200,16},White);
    G.Box(P(36,56.04,4.07),{14,7200,14},Navy);
    L.Bar(P(0,55.98,4.13),P(72,55.98,4.13),5,4,Gold);
    Finish(G);
    Mesh(L,true);
}
