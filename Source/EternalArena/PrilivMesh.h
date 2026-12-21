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
