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
    Ocean.Plate(P(36,28,-2.9),AxisX*98000,AxisY*98000,White);
    CurrentSurface(*this,Ocean,TEXT("/Game/Art/M_CurrentOcean.M_CurrentOcean"));

    // Annular ridges. Smooth shared vertex normals keep the distant snow fields continuous.
    const V3 Origin=P(36,28,0);
    for(int Band=0;Band<2;Band++)
    {
        constexpr int Around=1136, Deep=36;
        const double Scale=Band?1.82:1.;
        TArray<V3> Surface;
        Surface.SetNum(Around*Deep);
        auto At=[&](int I,int J)->V3&
        { return Surface[((I+Around)%Around)*Deep+FMath::Clamp(J,0,Deep-1)]; };
        for(int I=0;I<Around;I++)for(int J=0;J<Deep;J++)
        {
            double Azimuth=Circle*I/Around;
            V3 Dir=Radial(AxisX,AxisY,Azimuth);
            double Distance=277.+J*6.+1.9*sin(I*5.45+J*2.35);
            Dir=Radial(AxisX,AxisY,Azimuth+sin(J*1.72+I*3.13)*.001);
            auto Noise=[&](double F)
            {
                return double(FMath::PerlinNoise2D({Dir.X*Distance*F+12.*Band,Dir.Y*Distance*F+3.46}));
            };
            const double M=Noise(.007),V=Noise(.021),W=Noise(.052);
            double Crest=32.+12.*Band+71.*abs(M)+52.*V-20.*abs(W)+8.*Noise(.11);
            double Cut=abs((Distance-386.)/94.+M*.62+V*.19);
            double Height=FMath::Max(0.,(1.-Cut)*Crest+12.*V+9.*W+4.*Noise(.19))+3.;
            At(I,J)=Origin+(Dir*(Distance+M*12.)+AxisZ*(Height-7.))*Scale*100.;
        }
        int Base=Cliff.Points.Num();
        for(int I=0;I<Around;I++)for(int J=0;J<Deep;J++)
        {
            V3 Tangent=At(I+1,J)-At(I-1,J),Across=At(I,J+1)-At(I,J-1);
            Cliff.Corner(At(I,J),Across^Tangent,Ink(0x456682,Highland));
            if(J+1==Deep)continue;
            int A=Base+I*Deep+J,B=Base+((I+1)%Around)*Deep+J;
            Cliff.Indices.Append({A,B+1,A+1,A,B,B+1});
        }
    }

    auto Stack=[&](V3 Center,double Diameter,double High,double Tilt,double XScale,int Index)
    {
        constexpr int Steps=51, Layers=24;
        // Intersect a fractured buttress with slanted break planes.
        // Each fracture shears the crest and leaves a new local shelf.
        const double Seed=Index*9.872;
        auto Point=[&](int I,int J)
        {
            double T=J/double(Layers),A=((I+Steps)%Steps)*Circle/Steps;
            V3 Axis=Radial(AxisX,AxisY,A);
            auto PNoise=[&](double F,double G){
                return double(FMath::PerlinNoise2D({Axis.X*F+Seed+T*G*.37,Axis.Y*F-T*G}));};
            double Ridge=PNoise(2.4,1.8),Shelf=PNoise(6.6,4.7),B=PNoise(13.,6.);
            double Crown=1.-pow(T,Index%2==0?4.:2.);
            double R=(.36+.32*pow(1.-T,4.2))*pow(Crown,.47)*(1.+Ridge*.58+Shelf*.24+B*.14)*Diameter;
            double Facet=1.;
            for(int K=0;K<6;K++)
            {
                double A0=K*Circle/6.+Seed;
                double Density=.86+.18*cos(A0*8.14)-.12*abs(T-.37);
                double Cut=Density/FMath::Max(.04,cos(A-A0));
                Facet=FMath::Min(Cut,Facet);
            }
            R*=Facet;
            double Flare=sin(T*7.+Seed)*.056*T;
            double Lip=FMath::Clamp(T*3.,0.,1.);
            double Height=High*T+FMath::Clamp(R*(.32*sin(A+Seed)+.12*B+.10*Shelf),
                -High*.28,High*.28)*Lip;
            double Lean=cos(Seed*3.18)*.14*FMath::Max(0.,T-.54);
            return Center+V3(R*cos(A)*XScale+T*Diameter*(Tilt+Flare),
                R*sin(A)+T*Diameter*(.17*cos(Seed)+Flare+Lean),Height);
        };
        int Start=Cliff.Points.Num();
        for(int I=0;I<Steps;I++)for(int J=0;J<=Layers;J++)
        {
            V3 Up=Point(I,FMath::Min(J+1,Layers))-Point(I,FMath::Max(J-1,0));
            V3 N=J==Layers?AxisZ:((Point(I+1,J)-Point(I-1,J))^Up);
            Cliff.Corner(Point(I,J),N,Ink(0x303d49,Rock));
            if(J==Layers) continue;
            int A=Start+I*(Layers+1)+J,B=Start+((I+1)%Steps)*(Layers+1)+J;
            Cliff.Indices.Append({A,B+1,B,A,A+1,B+1});
        }
    };
    // Offset stacks form a split horn at the south window, low skerries at the flanks.
    int Id=0;
    auto RockAt=[&](double X,double Y,double D,double H,double S,double Ratio)
    {Stack(P(X,Y,-6),D*100,H*100,S,Ratio,++Id);};
    RockAt(36,141,29,34,-.31,.91);RockAt(31,141,15,28,.26,.95);
    RockAt(43,137,19,17,-.41,.63);RockAt(35,137,12,22,-.33,1.33);
    RockAt(46,145,17,26,.17,.85);RockAt(38,132,11,11,-.16,.9);
    RockAt(47,136,9,15,.55,.91);RockAt(41,143,12,23,.16,.73);
    RockAt(47,146,11,30,.19,.88);RockAt(53,150,18,14,.32,.71);
    RockAt(25,139,17,11,-.19,.88);RockAt(17,151,23,9,.16,.51);
    RockAt(64,161,39,14,-.21,.77);RockAt(73,154,31,9,.12,.43);
    RockAt(-59,193,52,29,.07,.87);RockAt(-42,184,30,18,.4,.7);
    RockAt(133,180,48,38,-.2,1.3);RockAt(111,175,29,18,.42,.8);
    RockAt(-91,20,34,25,.1,.76);RockAt(-84,33,23,13,-.1,.7);
    RockAt(184,52,36,39,-.24,.94);RockAt(171,43,17,13,.4,.8);
    RockAt(14,-122,48,23,.39,1.2);RockAt(43,-140,40,30,.12,.72);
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
