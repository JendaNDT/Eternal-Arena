#pragma once
#include "CoreMinimal.h"
// All artwork is built in world centimetres from a small palette and the solid faces.
namespace
{
using V3=FVector;
using C=FLinearColor;
const V3 AxisX(1,0,0),AxisY(0,1,0),AxisZ(0,0,1);
C RGB(int Hex){ return C::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255)); }
const C Dark=RGB(0x132331), Hull=RGB(0x354854), Chalk=RGB(0xd0d5cf),
        Copper=RGB(0xef6728), Ice=RGB(0x47e9e4), Gold=RGB(0xffbb52), Sea=RGB(0x127c83);
constexpr double Circle=2.*UE_PI;
}
class FPrilivMesh
{
public:
    TArray<V3> Points,Normals;
    TArray<int32> Indices;
    TArray<C> Colors;
    void Tri(V3 A,V3 B,V3 D,C CA,C CB,C CD)
    {
        const int I=Points.Num();
        Points.Append({A,B,D});
        V3 N=V3::CrossProduct(B-A,D-A).GetSafeNormal();
        Normals.Append({N,N,N});
        Colors.Append({CA,CB,CD});
        Indices.Append({I,I+2,I+1});
    }
    void Face(V3 A,V3 B,V3 D,V3 E,C Col)
    {
        Tri(A,B,D,Col,Col,Col); Tri(A,D,E,Col,Col,Col);
    }
    void Plate(V3 P,V3 U,V3 V,C Col)
    {
        Face(P-U-V,P+U-V,P+U+V,P-U+V,Col);
    }
    // U,V,W are orthogonal half-axes in positive numerical orientation.
    void Block(V3 P,V3 U,V3 V,V3 W,C Col)
    {
        Plate(P+W,U,V,Col); Plate(P-W,V,U,Col);
        Plate(P+U,V,W,Col); Plate(P-U,W,V,Col);
        Plate(P+V,W,U,Col); Plate(P-V,U,W,Col);
    }
    void Box(V3 P,V3 Size,C Col){ Block(P,AxisX*Size.X*.5,AxisY*Size.Y*.5,AxisZ*Size.Z*.5,Col); }
    void Bar(V3 A,V3 B,double W,double Depth,C Col)
    {
        V3 U=(B-A)*.5, V=V3::CrossProduct(AxisZ,U).GetSafeNormal();
        if(V.IsZero()) V=AxisY;
        Block((B+A)*.5,U,V*(W*.5),V3::CrossProduct(U,V).GetSafeNormal()*(Depth*.5),Col);
    }
    void Ring(V3 P,V3 U,V3 V,double R,double Width,C Col,int Count=48,double Fraction=1.)
    {
        auto D=[&](int I){ const double A=Circle*I*Fraction/Count; return U*cos(A)+V*sin(A); };
        for(int I=0;I<Count;I++)
        {
            V3 A=D(I), B=D(I+1);
            if(R<=Width) Tri(P,P+A*R,P+B*R,Col,Col,Col);
            else Face(P+A*(R-Width),P+A*R,P+B*R,P+B*(R-Width),Col);
        }
    }
    // Coordinates in camera space. The same receiver is used on the rack and in the opponent's hands.
    void Arsenal(int W)
    {
        const C Base=RGB(0x132331), Ivory=RGB(0xe4eeed), Mint=RGB(0x57ff96), Violet=RGB(0xd074ff);
        const C Trim=W==1?Copper:W==2?Mint:W==3?Violet:Ice;
        Box({0,0,0},{26,12,11},Base);
        Bar({0,0,0},{-6,0,-13},6,7,Hull);
        Box({-2,0,5},{17,9,3},Hull);
        for (int S:{-1,1})
        {
            Box({0,S*6.,1},{22,1.5,4},Trim);
            Bar({-15,4.*S,2},{-6,5.*S,6},2,3,Ivory);
        }
        if (W==2)
        {
            // Three fluted barrels and a vertical rack of green capacitors.
            for (int J=-1;J<=1;++J)
            {
                V3 P(17,6.1*J,1);
                Box(P,{25,5.8,9},Hull);
                Box(P+V3(1,0,4.6),{21,4.4,1.6},Ivory);
                Box(P+V3(1,0,5.6),{17,1.6,.6},Mint);
                Box(P+V3(12,0,0),{4,5.8,10},Base);
                Box(P+V3(14.2,0,0),{.8,3,6},Mint);
                Box({-4.+J*5,-7.3,1},{3,2,12},Mint);
            }
            Box({8,0,0},{5,21,13},Base);
            for (int J=-1;J<=1;++J) Box({8,J*5.,6.8},{3,3,1},Mint);
            Box({-2,0,6},{7,7,3},Ivory);
            Box({-5.7,0,6},{.7,4,2},Mint);
        }
        else if (W==3)
        {
            // Open twin rail, suspended core and three accelerator collars.
            Bar({4,0,0},{38,0,0},3,3,Violet*2);
            for (int S:{-1,1})
            {
                Box({20,5.*S,0},{35,3,6},Ivory);
                Box({21,5.*S,3.3},{28,1.7,.8},Violet);
                Bar({31,6.*S,0},{41,4.*S,5},2,3,Base);
            }
            for (int J:{9,20,32})
            {
                Ring({double(J),0,0},AxisZ,AxisY,8,2,Base,12);
                Ring({J-.15,0,0},AxisZ,AxisY,7.3,.85,Violet,12);
                Ring({J+.15,0,0},AxisY,AxisZ,7.3,.85,Violet,12);
            }
            Bar({-7,0,7},{5,0,7},6,4,Ivory);
            Box({-7,0,7},{1.6,4,3},Violet);
        }
        else
        {
            Box({19,0,0},{24,13,12},W?Copper:Chalk);
            for (int J:{11,23,29}) Box({double(J),0,0},{2,15,14},W?Gold:Sea);
            Box({20,0,7},{18,4,2},Trim);
        }
    }
    void Digit(V3 P,V3 Right,V3 Up,int N,double Size,C Col)
    {
        static constexpr int Masks[]={63,6,91,79,102,109,125,7,127,111};
        for(int I=0;I<7;I++)
        {
            if (!(Masks[N]&(1<<I))) continue;
            const int H[]={0,1,1,0,-1,-1,0},V[]={2,1,-1,-2,-1,1,0};
            bool B=H[I]==0;
            Plate(P+(Right*(-H[I])+Up*V[I])*Size,Right*(B?1.12:.17)*Size,Up*(B?.17:1.)*Size,Col);
        }
    }
};
