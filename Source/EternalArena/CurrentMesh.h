#pragma once
#include "PrilivMesh.h"

// Painted parts have a tagged vertex alpha. Signal geometry uses the original unlit material.
namespace Strait
{
enum EFinish { Enamel, Deck, Titanium, Window, Rock, Foil, Highland, Gear, Signal, Visor, Grip, Alloy };
inline C Ink(int Hex,EFinish Finish=Enamel)
{
    C Result=RGB(Hex);
    Result.A=static_cast<float>(Finish)/255.f;
    return Result;
}
const C White=Ink(0xe6eef0), Pearl=Ink(0xc8d7e2), Seal=Ink(0x0b1825), Navy=Ink(0x11324a),
    Trim=Ink(0x455b70,Titanium), Silver=Ink(0xb9c7d3,Titanium), Amber=Ink(0xffbf02),
    Asphalt=Ink(0x727d89,Deck), Pane=Ink(0x11344c,Window), Cyan=RGB(0x24eeff), Lamp=RGB(0xffad31);
inline V3 Radial(V3 U,V3 V,double A) {return U*cos(A)+V*sin(A);}

struct FCasing : FPrilivMesh
{
    void Corner(V3 P,V3 N,C Albedo)
    {
        Points.Add(P);Normals.Add(N.GetSafeNormal());Colors.Add(Albedo);
    }
    void Quad(V3 A,V3 B,V3 D,V3 E,V3 NA,V3 NB,V3 ND,V3 NE,C Albedo)
    {
        int32 I=Points.Num();
        Corner(A,NA,Albedo); Corner(B,NB,Albedo); Corner(D,ND,Albedo); Corner(E,NE,Albedo);
        Indices.Append({I,I+2,I+1,I,I+3,I+2});
    }
    // Turn the section (radius, axial depth) about the positive U x V axis.
    void Lathe(V3 O,V3 U,V3 V,double R0,double Z0,double R1,double Z1,C Albedo,
               int Count=104,double Start=0.,double Arc=Circle)
    {
        V3 N=V3::CrossProduct(U,V);
        for(int I=0;I<Count;++I)
        {
            V3 A=Radial(U,V,Start+Arc*I/Count), B=Radial(U,V,Start+Arc*(I+1)/Count);
            V3 NA=N*(R1-R0)-A*(Z1-Z0),NB=N*(R1-R0)-B*(Z1-Z0);
            Quad(O+A*R0+N*Z0,O+A*R1+N*Z1,O+B*R1+N*Z1,O+B*R0+N*Z0,NA,NA,NB,NB,Albedo);
        }
    }
    // Panel with radiused corners in its local face plane, and a bevelled front lip.
    void Panel(V3 P,V3 U,V3 V,double W,double H,double R,double D,C Col,int Steps=5)
    {
        V3 N=V3::CrossProduct(U,V);
        R=FMath::Min3(R,W*.497,H*.497);
        double L=FMath::Min(R*.65,D*.44);
        V3 Last=V3::ZeroVector,LastDir=V3::ZeroVector;
        for(int I=0;I<=4*(Steps+1);++I)
        {
            int J=I/(Steps+1)%4;
            V3 Dir=Radial(U,V,UE_HALF_PI*(J+double(I%(Steps+1))/Steps));
            V3 Now=P+U*((J==1||J==2?-1:1)*(W*.5-R))+V*((J>=2?-1:1)*(H*.5-R))+Dir*R;
            if(I)
            {
                V3 A=Last+N*(D-L),B=Now+N*(D-L),F=Last+N*D-LastDir*L,G=Now+N*D-Dir*L;
                Quad(Last,Now,B,A,LastDir,Dir,Dir,LastDir,Col);
                Quad(A,B,G,F,LastDir,Dir,N,N,Col);
                Tri(P+N*D,F,G,Col,Col,Col);
            }
            Last=Now; LastDir=Dir;
        }
    }
};
}
