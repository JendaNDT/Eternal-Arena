#pragma once
#include "CurrentEquipment.h"

namespace Breaker
{
using namespace Skiff;
struct FLivery
{
    int Team;
    C Lacquer,Light,DarkBand;
    explicit FLivery(int T):Team(T),
        Lacquer(Coat(T==1?0x006ddd:T==2?0xff5805:0xec182b)),
        Light(Lit(T==1?0x53eaff:T==2?0xffbb29:0xff6663)),
        DarkBand(Coat(T==1?0x053671:T==2?0xa32a04:0x83081c)){}
};

// Profile rings: height, fore-aft radius, width and centre shift in cm.
// Separate bellows, ceramic shells, seals and machined guards meet at the seam.
struct FBand { double H,R,W,Shift; C Paint; };
inline void Form(FCasing& G,std::initializer_list<FBand> Rows,bool Vertical=true,int Count=16)
{
    auto Point=[&](const FBand& A,double T)
    {
        const double X=A.R*cos(T)+A.Shift,Y=A.W*sin(T);
        return Vertical?V3(X,Y,A.H):V3(A.H,Y,X);
    };
    auto Normal=[&](const FBand& A,const FBand& B,double T)
    {
        const double X=cos(T)*A.W,Y=sin(T)*A.R;
        const double Z=-((B.R-A.R)*cos(T)+B.Shift-A.Shift)*X-(B.W-A.W)*sin(T)*Y;
        return Vertical?V3(X*(B.H-A.H),Y*(B.H-A.H),Z):V3(Z,Y*(B.H-A.H),X*(B.H-A.H));
    };
    for(auto A=Rows.begin();A+1!=Rows.end();++A)
    {
        const auto& B=*(A+1);
        for(int I=0;I<Count;++I)
        {
            double T=Circle*I/Count,U=Circle*(I+1)/Count;
            if(!Vertical)Swap(T,U);
            auto N=Normal(*A,B,T),M=Normal(*A,B,U);
            G.Quad(Point(*A,T),Point(*A,U),Point(B,U),Point(B,T),N,M,M,N,B.Paint);
        }
    }
}

inline void Sign(FCasing& G,V3 P,V3 U,V3 V,double Radius,const FLivery& L)
{
    const C Tone=L.Light;
    const V3 N=U^V;
    if(L.Team==1)
    {
        G.Ring(P,U,V,Radius,Radius*.24,Tone,24);
        G.Ring(P,U,V,Radius*.32,Radius*.32,Ivory,16);
    }
    else if(L.Team==2)
    {
        const V3 A=P+V*Radius,B=P-U*Radius*.93-V*Radius*.71,D=B+U*Radius*1.86;
        G.Bar(A,B,Radius*.21,Radius*.21,Tone);
        G.Bar(A,D,Radius*.21,Radius*.21,Tone);
        G.Bar(B,D,Radius*.21,Radius*.21,Tone);
    }
    else for(int I=-1;I<=1;++I)
        G.Block(P+U*I*Radius*.59,N*.22,U*Radius*.147,V*Radius*(I?.54:.91),I?L.Light:Ivory);
}
inline void Helmet(FCasing& G,const FLivery& L)
{
    Form(G,{{-15,.4,.4,0,Black},{-13,10,10,1,Black},{-9,13,12,1,Rubber},
        {2,14,13,0,L.Lacquer},{8,12.7,12,-.4,L.Lacquer},{12,9.2,9,-.6,L.Lacquer},
        {14,5.6,6,-.6,Ivory},{14.4,.4,.4,0,Ivory}},true,24);
    auto Shield=[&](double A,double Z,double B,double End,C Finish,double Limit)
    {G.Lathe({1.,0,0},AxisX,AxisY,B,End,A,Z,Finish,24,-Limit,2*Limit);};
    Shield(11,-11.,16.8,-5.5,Black,1.52);
    Shield(16.8,-5.5,17.1,5.1,Black,1.52);
    Shield(17.1,5.1,14.4,7.8,Rib,1.56);
    Shield(14.4,7.8,11.,10.4,Ivory,1.49);
    Shield(16.87,-4.7,17.58,2.1,Strait::Ink(0x062b50,Strait::Visor),1.37);
    Shield(17.58,2.1,17.14,4.55,Strait::Ink(0x116c94,Strait::Visor),1.37);
    Shield(17.8,1.04,17.82,2.08,Lit(0x80faff),1.08);
    Shield(17.82,2.09,17.67,2.33,Ivory,.89);
    Shield(17.59,-3.6,17.7,-3.04,L.Light,.72);
    for(double S:{-1.,1.})
    {
        Sleeve(G,{-4,10*S,0},{-4,14.6*S,0},7.8,7.2,Black,16);
        Sleeve(G,{-4,14.6*S,0},{-4,16*S,0},6.6,6.,L.Lacquer);
        Sleeve(G,{-4,16*S,0},{-4,16.3*S,0},4.4,4.,Titanium);
        Sleeve(G,{-4,16.3*S,0},{-4,16.5*S,0},2.9,2.9,Rib);
        Sleeve(G,{-4,16.5*S,0},{-4,16.7*S,0},1.4,1.4,L.Light);
        G.Bar({-6,13*S,-4},{7,11*S,-11},3,4,Ivory);
        G.Bar({11,9*S,-9.6},{16,5.4*S,-9.8},4,4,L.Lacquer);
        Sleeve(G,{11,7*S,-8},{15,8.5*S,-9},3.3,3.,Rib);
        Sleeve(G,{15,8.5*S,-9},{16,8.7*S,-9},2.1,1.7,Titanium);
        for(int J=0;J<3;++J)
            G.Bar({-11.-J,8.*S,5.-J*2.},{-9-J*.9,10.8*S,5.-J*2.},1.,1.,Black);
    }
    Piece(G,{14.5,0,-9.5},{6,11.8,7.5},2.6,Black);
    for(int I=-1;I<=1;++I)Piece(G,{17.6,I*2.6,-9.5},{.7,1.36,4.5},.6,Titanium);
    Piece(G,{-13.,0,-1},{4.,13.,5},2.,Black);
    Piece(G,{-15.2,0,-1},{.8,10.,1.25},.5,L.Light);
}
inline void Harness(FCasing& G,const FLivery& L)
{
    Form(G,{{-12,9,13,0,Black},{-7,12.5,16,0,Black},{4,11.5,15,0,Rubber},
        {10,13,17,0,L.DarkBand},{18,14.3,19,.4,L.Lacquer},{30,15.1,22.4,.6,L.Lacquer},
        {37,13.,21.7,0,L.Lacquer},{42,11.,14.,-.5,Ivory},{44.,10.,10.4,0,Titanium},
        {47.,9.,9.2,0,Black},{51.,8.5,8.5,0,Rubber}});
    Sleeve(G,{0,0,44},{0,0,46},11.2,11.,L.Light,24);
    for(int I=0;I<3;++I)
        Piece(G,{11.4+I*.44,0,2.+I*4.5},{4.6,20.+I,4.},1.4,I?L.DarkBand:Rib);
    // Oxygen pack and quick disconnects. The back reads the same colour as the chest.
    Piece(G,{-15.1,0,22},{12.,30.,39.},6.,Black);
    Piece(G,{-20.,0,23},{6.5,23.,33.},5.,L.Lacquer);
    Piece(G,{-23.7,0,24},{2.,19.,21.},4.,Rubber);
    Sign(G,{-25.1,0,24},-AxisY,AxisZ,7.5,L);
    for(int I=0;I<3;++I)Piece(G,{-23.5,0,9.+I*1.8},{1.4,13.,.84},.4,Titanium);
    for(double S:{-1.,1.})
    {
        const double Y=S*14.;
        Sleeve(G,{-15.4,Y,6},{-16.,Y,35},5.1,5.1,Rib);
        for(int I=0;I<2;++I)
        {
            double Z=10.+I*20.;
            Sleeve(G,{-15.8,Y,Z},{-15.8,Y,Z+3.},5.6,5.5,Ivory);
        }
        Sleeve(G,{-16,Y,33},{-16,Y,38},5.4,3.,L.Lacquer);
        Sleeve(G,{-16,Y,38},{-16,Y,40},3.2,3.2,L.Light);
        G.Bar({-11,Y,40},{6,Y,40},4.4,6,Black);
        G.Bar({6,Y,40},{14,11*S,33},5.3,4.,Black);
        G.Bar({14,11*S,33},{13,11*S,15},4.5,4.,Rubber);
        Piece(G,{14.6,11*S,23},{4.2,6.,6.},1.,Titanium);
        Piece(G,{16.8,11*S,23},{.7,3.7,2.9},.45,Black);
        Piece(G,{12,11*S,35},{6,5.8,4.},1.3,Ivory);
        for(int I=0;I<3;++I)G.Bar({6,16*S,12.+I*2.8},{11,12*S,12.+I*2.8},1.8,1.4,Black);
    }
    Piece(G,{15.2,0,28},{5.,17.,18.},4.5,Black);
    Sign(G,{18.,0,28},AxisY,AxisZ,6.8,L);
    for(double S:{-1.,1.})
    {
        V3 A(15.,16*S,30.),B(17.,8*S,30.);
        if(L.Team==2){A.Z+=S*6.;B.Z+=S*2.;}
        G.Bar(A,B,3.,3.2,Ivory);
        G.Bar({-23.,14*S,30.},{-23.9,10.*S,30.-(L.Team==2?S*4.:0.)},2.8,3.,Ivory);
    }
}
inline void Belt(FCasing& G,const FLivery& L)
{
    Form(G,{{-12,4.,7.,0,Black},{-9.,11.,16.,-1.,Black},{4.,13.,18.5,0,Rubber},
        {6.,14.,19.,0,Titanium},{12.,13.7,18.8,0,Black},{13.,12.,16,0,Black}});
    Piece(G,{14.,0,9},{4.,11,6.},1.3,Titanium);
    Piece(G,{16.2,0,9},{.6,7,3},.5,Rib);
    for(double S:{-1.,1.})
    {
        Piece(G,{6.,15*S,5},{10.,8.,12.},2.5,L.DarkBand);
        Piece(G,{10.8,15*S,7},{2.5,8.4,6.},1.,Rib);
        Piece(G,{12.2,15*S,7},{.7,5.4,1.2},.35,L.Light);
    }
}

// Limb axes run down the bone along +X. Local +Z points toward the guard.
inline void Upper(FCasing& G,const FLivery& L,double S)
{
    Form(G,{{-9,.4,.4,0,Black},{-6,8,7.8,0,L.Lacquer},{-2,11.,10.4,0,L.Lacquer},
        {5,11.3,10.,0,L.Lacquer},{7.4,11.,9.9,0,Ivory},{10.,10.4,9.4,0,L.DarkBand},
        {11,8.,8.,0,Black},{17,8.3,7.7,.3,Rubber},{23.,6.5,6.6,0,Rubber},
        {26,6.,6.,0,Rib},{30.,6.,6.,0,Black},{33.,3.,3.,0,Rubber}},false,12);
    Sleeve(G,{1,S*9,0},{1,S*10.4,0},6.6,6.1,Rib,16);
    Sleeve(G,{1,S*10.4,0},{1,S*10.8,0},5.6,5.6,Black,16);
    Sign(G,{1,S*11.,0},AxisZ,AxisX*S,4.35,L);
    Piece(G,{16,0,7.8},{9.,10.,3.},1.4,L.Lacquer);
    for(double X:{22.,25.})Sleeve(G,{X,0,0},{X+1.6,0,0},7.,6.9,Rib,12);
}
inline void Bracer(FCasing& G,const FLivery& L,bool Local)
{
    Form(G,{{-5,.3,.3,0,Rubber},{-3.,6.,6.,0,Black},{3.,7.6,7.6,0,Rib},{7.,8.3,7.3,0,L.Lacquer},
        {15.,7.3,6.9,.7,L.Lacquer},{17.,7.1,6.8,.7,L.DarkBand},{18.,7.1,6.8,.7,Ivory},
        {23.,5.9,5.9,0,Ivory},{24.,5.8,5.9,0,Titanium},{27.,5.4,5.35,0,Black},
        {28.,5.35,5.35,0,L.Light},{30.,4.7,4.65,0,Black}},false,Local?20:12);
    Piece(G,{12,0,7.8},{14.,8.,2.8},1.2,Black);
    Piece(G,{11,0,9.3},{8.,5.4,.6},.28,Rib);
    for(int I=0;I<3;++I)Piece(G,{9.+2.4*I,0,9.67},{1.35,3.8,.4},.2,L.Light);
    if(Local)for(double S:{-1.,1.})
    {
        Piece(G,{11.,6.55*S,2.1},{12.,2.85,8.2},1.3,L.DarkBand);
        for(int I=0;I<4;I++)Piece(G,{7.+I*2.7,7.96*S,2.},{1.65,.43,4.8},.2,Rib);
        Sleeve(G,{20,5.6*S,2},{20,6.3*S,2},1.6,1.3,Titanium);
        Sleeve(G,{20,6.3*S,2},{20,6.6*S,2},.8,.75,Black,6);
    }
}
inline void Thigh(FCasing& G,const FLivery& L,double S)
{
    Form(G,{{-6,2.,2.,0,Black},{-2,9.,8.,0,Rubber},{9,11.,9.9,.25,Rubber},
        {16.,11.,9.6,.6,L.DarkBand},{24.,10.,8.9,.9,L.Lacquer},{27.,10.,8.9,.8,Black},
        {34.,8.4,7.5,0,Rubber},{42.,7.5,7.5,0,Rubber},{46.,4.,4.,0,Black}},false,12);
    Piece(G,{19.,S*8.6,1.5},{19.,5.2,13.4},2.,Black);
    Piece(G,{19.,S*11.2,1.5},{16.5,1.8,10.6},.8,L.Lacquer);
    Piece(G,{13.,S*12.2,1.5},{2.,.7,7.4},.34,Ivory);
    for(int I=0;I<3;I++)Piece(G,{19.+I*2.6,S*12.3,1.5},{1.,.64,6.4},.3,Black);
}
inline void Shin(FCasing& G,const FLivery& L,double S)
{
    Form(G,{{-5.,3.,3.,0,Black},{-2.,8.,7.4,0,Black},{5.,8.,7.,0,Rib},{9.,8.8,7.8,-1.,Rubber},
        {20.,8.8,7.1,-1.7,Rubber},{29.,6.9,6.3,-1.,Black},{31.,7.1,6.6,0,Titanium},
        {37.,6.,6.,0,Black},{42.,5.,5.,0,Black}},false,12);
    Piece(G,{1,0,6.3},{17.,15.,8.},3.8,Black);
    Piece(G,{.8,0,9.7},{13.,12.,3.7},1.8,Ivory);
    Piece(G,{1,0,11.6},{6.,7.,.5},.24,Rib);
    Sleeve(G,{1,S*6.,1},{1,S*8.7,1},4.4,4.,Titanium);
    Sleeve(G,{1,S*8.7,1},{1,S*9.,1},2.4,2.,Rib);
    G.Bar({8,0,7},{29.,0,6.},12.,4.,L.Lacquer);
    G.Bar({10,0,9.2},{25.,0,8.4},3.,1.,L.DarkBand);
    G.Bar({11,0,9.8},{17.,0,9.5},1.45,.65,L.Light);
    for(double X:{32.,36.})Sleeve(G,{X,0,0},{X+1.4,0,0},7.,7.,L.Lacquer,10);
}
inline void Shoe(FCasing& G,const FLivery& L)
{
    Piece(G,{5.,0,-8},{28.,16.,4.},1.9,Black);
    Piece(G,{4.,0,-4.75},{26.,15.4,4.5},2.,Rib);
    Piece(G,{0,0,0},{17.,14.,13.},4.,Rubber);
    Piece(G,{13.,0,-2.8},{12.,15.,7.},3.4,L.DarkBand);
    Piece(G,{17.,0,-3.3},{5.,15.55,5.},2.1,Black);
    Sleeve(G,{0,0,1},{0,0,6},8.1,8.1,L.Lacquer,12);
    for(double X:{6.,9.,12.})Piece(G,{X,0,1.9-.18*(X-6.)},{2.1,12.,2.5},1.,Titanium);
    for(double X:{-6.,0.,6.,12.,17.})Piece(G,{X,0,-8.4},{3.6,16.3,3.},.65,Rubber,1);
}
}
