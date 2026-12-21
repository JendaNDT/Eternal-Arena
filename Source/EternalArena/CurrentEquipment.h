#pragma once
#include "CurrentMesh.h"

// Shared silhouettes for the hand, other players and racks. Axis +X is the bore.
// Vertex tags select the mobile finishes in the same shader as the station.
// No weapon here owns a trigger, a trace or a collision shape.
namespace Skiff
{
using Strait::FCasing;
inline C Coat(int Hex){return Strait::Ink(Hex,Strait::Gear);}
inline C Lit(int Hex){return Strait::Ink(Hex,Strait::Signal);}
const C Black=Strait::Ink(0x0d1523,Strait::Grip), Rib=Strait::Ink(0x304966,Strait::Alloy),
    Titanium=Strait::Ink(0x94a9bb,Strait::Alloy),Ivory=Coat(0xe4f0f3),
    Rubber=Strait::Ink(0x172334,Strait::Grip), Port=Coat(0x07121b);
const C Tints[]={Lit(0x24f2fc),Lit(0xff9a22),Lit(0x67ffa2),Lit(0xdd7aff)};
const C Paints[]={Coat(0x006f91),Coat(0xec5713),Coat(0x067456),Coat(0x493594)};

inline void Sleeve(FCasing& G,V3 A,V3 B,double R,double R2,C Finish,int Count=14)
{
    V3 F=(B-A).GetSafeNormal(),U=(AxisZ^F).GetSafeNormal();
    if(U.IsZero())U=AxisX;
    V3 V=F^U;
    double L=(B-A).Size();
    G.Lathe(A,U,V,R,0,0,0,Finish,Count);
    G.Lathe(A,U,V,R2,L,R,0,Finish,Count);
    G.Lathe(A,U,V,0,L,R2,L,Finish,Count);
}
inline void Piece(FCasing& G,V3 P,V3 Size,double Radius,C Color,int Detail=3)
{
    // Round-corner billet with closed back and milled rim.
    G.Panel(P-AxisX*(Size.X*.5),AxisY,AxisZ,Size.Y,Size.Z,Radius,Size.X,Color,Detail);
    G.Panel(P-AxisX*(Size.X*.5),-AxisY,AxisZ,Size.Y,Size.Z,Radius,.14,Color,Detail);
}
inline void Stud(FCasing& G,V3 P,double R)
{
    Sleeve(G,P,P-AxisX*.21,R,R*.82,Titanium,8);
    Sleeve(G,P-AxisX*.22,P-AxisX*.25,R*.48,R*.48,Black,6);
}
struct FSockets
{
    V3 Trigger, Support, Primary, Secondary, Carrier;
};
inline const FSockets& Sockets(int W)
{
    static const FSockets Layout[]={
        {{-5,3.4,-9},{9,-8.4,-10.4},{37,0,1.4},{35.5,0,1.4},{16,0,1.4}},
        {{-5,3.4,-9},{9,-8.4,-12.8},{36.6,0,.7},{36.6,0,.7},{22,0,.7}},
        {{-5,3.4,-9},{9,-8.4,-10.4},{33.4,0,1},{33.4,0,1},{14,0,8.2}},
        {{-5,3.4,-9},{9,-8.4,-10.4},{40,0,.7},{42,0,.7},{14,0,.7}}};
    return Layout[W];
}
inline V3 Cuff(int W,int Arm) { return Arm?Sockets(W).Trigger:Sockets(W).Support; }
inline V3 Tip(int W,bool Alt,int Lane=0)
{
    const auto& S=Sockets(W);
    return (Alt?S.Secondary:S.Primary)+AxisY*(W==2?Lane*6.64:0.);
}

// Each carrier moves in bore space independently of the grip. The four moving
// pieces are rigid meshes; only their transforms need updating during a shot.
inline void Carrier(FCasing& G,int W)
{
    const C Tint=Tints[W];
    if(W==2)
    {
        for(int I=-1;I<=1;++I)
        {
            V3 P(I==0?1.8:0,I*6.64,.15);
            Piece(G,P,{7,5.2,1.3},.54,Rib);
            Piece(G,P+AxisZ*.72,{5.8,4.4,.62},.3,Paints[W]);
            for(int J:{-1,1}) G.Bar(P+V3(-2,J*1.6,1.13),P+V3(.2,0,1.13),.64,.29,Tint);
            Piece(G,P+V3(2.,0,1.),{.94,4.6,.38},.16,Ivory);
        }
        return;
    }
    const double R=W==1?10.3:W==0?9.25:8.95;
    const double D=W==1?2.45:1.55;
    G.Lathe({},AxisY,AxisZ,R,D,R,-D,Titanium,40);
    for(double X:{D,-D})
    {
        V3 P=AxisX*X,V=X>0?AxisY:-AxisY;
        G.Ring(P,V,AxisZ,R,2.1,Black,40);
        G.Ring(P*1.012,V,AxisZ,R-.5,.46,Tint,40);
    }
    for(int I=0;I<12;++I)
    {
        auto Rad=Strait::Radial(AxisY,AxisZ,I*Circle/12.);
        V3 Tangent=Rad^AxisX;
        G.Block(Rad*R,AxisX*(D-.15),Tangent*2.15,Rad*.54,I%3?Rib:Paints[W]);
        G.Block(Rad*(R+.59),AxisX*.49,Tangent*1.74,Rad*.14,I%3?Black:Tint);
        if(I%3==0)G.Block(Rad*(R+.58)-AxisX*.91,AxisX*.21,Tangent*1.85,Rad*.11,Ivory);
    }
}
inline void Carbine(FCasing& G,int W,bool First,bool Held=false,bool CuffsOnly=false)
{
    const C Stripe=Tints[W],Paint=Paints[W];
    auto Tube=[&](V3 P,double Run,double Radius,C Metal,int Steps=16)
    { Sleeve(G,P,P+AxisX*Run,Radius,Radius,Metal,Steps); };
    auto Shroud=[&](double X,double R,double Run,C Tint)
    { Tube({X,0,.7},Run,R,Tint,First?32:16); };
    // Offset split breech, sight block and insulated pistol grip.
    Piece(G,{-1,0,0},{25,11,11},2.4,Black);
    Piece(G,{-5,0,1.3},{16,12,10},2.4,Rib);
    G.Bar({-2.,0,0},{-6.,0,-12},5.7,7,Rubber);
    Piece(G,{-13.,0,1.35},{2.5,10.8,9.3},2.45,Titanium);
    Piece(G,{-14.45,0,1.35},{.68,10.15,8.7},2.25,Black);
    Piece(G,{-15.,0,1.1},{.41,7.9,5.6},1.42,Port);
    for(int K=-1;K<=1;++K)
    {
        G.Bar({-15.31,K*1.95-.52,-.37},{-15.31,K*1.95+.42,2.77},.43,1.12,Stripe);
    }
    for(double S:{-1.,1.})
    {
        Piece(G,{-4,S*5.7,1.8},{17,1.6,7.3},.56,Paint);
        G.Bar({-11,S*5.84,5.15},{3,S*5.84,5.2},1.25,1.4,Ivory);
        G.Bar({-12,S*5.91,2.7},{-4,S*5.91,5.48},1.22,1.35,Ivory);
        if(First)
        {
            for(int K=-1;K<=1;K+=2) Stud(G,{-14.9,4.14*S,1.38+2.52*K},.42);
            for(int K=0;K<6;K++)
            {
                double A=-4.5+K*1.3;
                G.Bar({A,S*6.66,-.42},{A+1.,S*6.66,3.8},.66,.47,Black);
            }
        }
    }
    if(First)
    {
        // Replaceable slide jacket with two brushed runners and exposed locking screws.
        for(int K=-1;K<=1;K+=2)
        {
            double Y=K*4.29;
            G.Bar({-11,Y,6.53},{1,Y,6.53},1.6,.6,Titanium);
            G.Bar({-10,Y,6.87},{-1,Y,6.87},.41,.2,Black);
            for(double X:{-9.,-3.})
            {
                Sleeve(G,{X,Y,6.77},{X,Y,7.23},.78,.65,Black,8);
                Sleeve(G,{X,Y,7.23},{X,Y,7.34},.49,.49,Titanium,6);
            }
            G.Bar({-10,K*6.66,5.25},{-2,K*6.66,5.25},.66,.47,Titanium);
        }
        for(int I=0;I<5;I++) G.Box({-10.+1.83*I,0.,6.57},{.91,5.6,.43},Rubber);
    }
    if(W==0)
    {
        // Spona: paired ceramic jaws around a luminous linear feed.
        Piece(G,{18.,0,1.3},{34.,7.9,8.6},1.8,Rib);
        Tube({7,0,5.5},27,.79,Stripe);
        for(double S:{-1.,1.})
        {
            Piece(G,{18,S*4.86,1.5},{34,4.8,9.8},1.7,Ivory);
            Piece(G,{32,S*4.86,1.5},{3.6,5.,10.1},1.3,Paint);
            Piece(G,{34.65,S*4.86,1.5},{1.6,4.2,9.5},1.7,Black);
            G.Bar({6,S*4.85,6.52},{30,S*4.85,6.52},1.85,.35,Black);
            G.Bar({13,S*4.85,6.79},{29,S*4.85,6.79},.69,.2,Stripe);
            for(int J=0;J<6;J++)G.Box({9.+J*2.35,S*7.26,1.3},{1.25,.25,4.4},Rib);
            for(double X:{10.,23.,31.})
            {
                G.Bar({X,S*3.,6.46},{X,S*6.7,6.46},.36,.33,Titanium);
                G.Bar({X,S*7.31,4.2},{X,S*7.31,1.3},.52,.47,Titanium);
            }
            Piece(G,{3,S*2.5,7.1},{6,2.,2.8},.5,Black);
            G.Box({.11,S*2.5,8.6},{.7,1.26,.34},Stripe);
        }
        Tube({30,0,1.4},6.6,3.3,Black);
        Tube({36.7,0,1.4},.3,1.76,Stripe);
    }
    else if(W==1)
    {
        // Píst: compression vessel, retaining clamps and a single-needle pressure gauge.
        Shroud(2,8.5,31,Black);
        for(int I=0;I<12;I++)
        {
            V3 A=Strait::Radial(AxisY,AxisZ,Circle*I/12.);
            Sleeve(G,A*8.15+V3(6,0,.7),A*8.15+V3(30,0,.7),1.76,1.35,I%3?Paint:Titanium,8);
        }
        for(int I:{4,15,28})
        {
            Shroud(I,10.06,2.6,Rib); Shroud(I+.68,10.21,.68,I==15?Stripe:Ivory);
        }
        Shroud(32,8.8,4,Paint); Shroud(36,7.7,.45,Port);
        G.Ring({36.54,0,.7},AxisY,AxisZ,6.4,1.1,Stripe,20);
        for(int J:{-1,1})
        {
            Tube({-10,6.9*J,2.},12,2.78,Paint);
            Tube({-10.6,6.9*J,2.},2,2.88,Black);
        }
        Tube({-9.,0,6.8},6,3.7,Black);
        G.Ring({-9.2,0,6.8},AxisZ,AxisY,3.3,.57,Stripe,24,.82);
        G.Bar({-9.5,0,6.8},{-9.5,1.71,7.82},.29,.43,Ivory);
    }
    else if(W==2)
    {
        // Hřeben: three vented barrels and three independent charge indicators.
        for(int J=-1;J<=1;++J)
        {
            double Y=J*6.64;
            Piece(G,{13,Y,1.},{25,6.25,10},1.4,Paint);
            Tube({20,Y,1},12,3.13,Black);
            Tube({27,Y,1},2,3.28,Titanium); Tube({31,Y,1},2,3.35,Rib);
            Tube({33,Y,1},.4,2.2,Stripe);
            Piece(G,{14,Y,6.1},{27,5.9,3.3},1.,Ivory);
            Piece(G,{5,Y,7.8},{6,4.3,1.1},.4,Black);
            G.Box({5,Y,8.55},{4.8,1.72,.44},Stripe);
            if(First)for(int K=0;K<6;K++)G.Box({11.+K*2.45,Y,7.85},{.83,4.1,.3},Rubber);
        }
        Piece(G,{-.4,0,1.36},{3.6,21.7,13.4},2.28,Black);
        for(int J=-1;J<=1;J++) G.Box({-2.59,J*6.2,7.1},{.63,3.3,.91},Stripe);
    }
    else
    {
        // Vřeteno: an exposed pulse core between offset induction rails.
        Shroud(5,2.46,35,Stripe);
        for(double S:{-1.,1.})
        {
            Piece(G,{21,S*5.3,1.2},{39,3.8,7.9},1.38,Ivory);
            G.Bar({4,S*5.3,5.32},{39,S*5.3,5.32},2.,.67,Paint);
            G.Bar({34,S*5.3,5.28},{42,S*3.1,7.7},2.6,1.9,Black);
        }
        for(int K:{10,21,32})
        {
            V3 P(K,0,.7);
            G.Lathe(P,AxisY,AxisZ,8.6,2.4,8.6,0,Rib,24);
            G.Lathe(P,AxisY,AxisZ,8.6,0,6.3,0,Black,24);
            G.Lathe(P,AxisY,AxisZ,6.3,0,6.3,2.4,Titanium,24);
            G.Lathe(P,AxisY,AxisZ,6.3,2.4,8.6,2.4,Paint,24);
            G.Ring(P-AxisX*.18,AxisZ,AxisY,8.,.55,Stripe,24);
            G.Lathe(P,AxisY,AxisZ,8.72,1.76,8.72,1.32,Stripe,24);
        }
        Piece(G,{-2.,0,7.26},{13,5.9,3.24},1.,Paint);
        G.Ring({-8.8,0,7.21},AxisZ,AxisY,1.35,1.35,Stripe,12);
    }
    // Construction details on the side seen from the shoulder and from racks.
    for(double S:{-1.,1.})
    {
        const double Y=S*(W==2?10.:W==1?8.:7.4);
        if(W==1)
        {
            Sleeve(G,{10,Y,1.4},{10,1.55*Y,1.4},3.1,2.8,Titanium);
            Sleeve(G,{10,1.55*Y,1.4},{10,1.65*Y,1.4},2.4,2.5,Black,8);
            G.Bar({8.4,1.69*Y,1.4},{11.6,1.69*Y,1.4},.64,.62,Stripe);
        }
        if(!First)continue;
        if(W==0 || W==2)
        {
            Piece(G,{18.,Y,1.4},{17.,.62,3.6},.26,Black);
            for(int J=0;J<6;++J)G.Bar({11.+J*2.3,Y+S*.35,.05},{12.+J*2.3,Y+S*.35,2.7},.76,.46,J==0?Stripe:Titanium);
        }
        if(W==3)for(int J=0;J<4;++J)
        {
            Piece(G,{25.+1.72*J,S*5.25,5.6},{.7,3.5,.38},.16,Black);
            if(!J) Sleeve(G,{5,Y,0},{37,Y,0},.49,.49,Titanium,8);
        }
        G.Bar({-10,6.65*S,-1.2},{-6,6.65*S,-1.2},.64,.59,Stripe);
        Piece(G,{-9,S*5.7,-2.5},{7.,2.8,2.1},.9,Titanium);
    }
    if(!First)
    {
        FCasing Locked;
        Carrier(Locked,W);
        const int Base=G.Points.Num();
        for(auto& Q:Locked.Points) Q+=Sockets(W).Carrier;
        G.Points.Append(Locked.Points); G.Normals.Append(Locked.Normals); G.Colors.Append(Locked.Colors);
        for(int I:Locked.Indices) G.Indices.Add(Base+I);
    }
    if(First || Held)
    {
        const V3 Support=Cuff(W,0),Trigger=Cuff(W,1);
        if(First && !CuffsOnly)
        {
            Sleeve(G,{-24,10,-16},Trigger,6.4,4.1,Rubber);
            Sleeve(G,Support-V3(31,13,3),Support,6.4,4.3,Rubber);
            Sleeve(G,Support-V3(25,10,2.5),Support-V3(14,5,1.4),6.42,5.88,Paint);
            for(int K=0;K<3;++K)
            {
                V3 Q=Support-V3(18+K*2,6.9+K*.84,1.8+.2*K);
                Sleeve(G,Q,Q+V3(.85,.34,.08),6.37,6.39,K==2?Stripe:Rib);
            }
            Sleeve(G,Support-V3(14,5,1.4),Support-V3(5,2,.5),5.56,5.5,Ivory);
            Sleeve(G,Support-V3(5,2,.5),Support,5.5,4.9,Black);
            Sleeve(G,Support-AxisX*2,Support-AxisX*1.25,5.34,5.32,Stripe);
        }
        Piece(G,Trigger,{9,6,9},2.,Rubber);
        Piece(G,Support+V3(5,2,0),{13,8,7.4},3.,Black);
        const double Offset=W==2?-3.:W==1?-2.5:0.;
        for(int K=0;K<4;K++)
        {
            V3 Knuckle=Support+V3(2.+K*2.38,Offset,1.);
            Sleeve(G,Knuckle-AxisZ*2.,Knuckle+V3(.3,0,3.8),1.24,1.12,Rubber,8);
            Sleeve(G,Knuckle+AxisZ*2.2,Knuckle+AxisZ*3.1,1.36,1.34,Titanium,8);
            Sleeve(G,Knuckle+V3(.3,0,3.8),Knuckle+V3(.3,1.45,5.),1.13,.97,Black,8);
            Piece(G,Trigger+V3(2,0,K*1.84-2.7),{7,6.4,1.67},.7,Black,2);
        }
    }
}

// Rotated by the existing aim pose, from the elbow to the socket on the grip.
inline void Gauntlet(FCasing& G,int Side)
{
    auto Team=Coat(Side==1?0x008aff:Side==2?0xff5808:0xfa2824);
    Sleeve(G,{0,0,0},{35,0,0},8.7,5.9,Rubber,12);
    Sleeve(G,{1,0,0},{20,0,0},9.2,8.,Team,12);
    Sleeve(G,{20,0,0},{22,0,0},8.1,8.2,Titanium,12);
    Sleeve(G,{22,0,0},{27,0,0},8.2,7.6,Ivory,12);
    Sleeve(G,{27,0,0},{29,0,0},7.6,7.4,Rib,12);
}

// Pelagic salvage rig. Origin at the simulated body centre. The shoulder
// saddle and breathing pack belong to the torso, the visor follows aim.
inline void Diver(FCasing& G,FCasing& H,int Side)
{
    C Team=Coat(Side==1?0x008aff:Side==2?0xff5808:0xfa2824);
    C Line=Lit(Side==1?0x43f9ff:Side==2?0xffcb37:0xff6040);
    auto Shell=[&](FCasing& M,double Z,double Z2,double W,double D,double W2,double D2,C Finish)
    {
        for(int I=0;I<16;I++)
        {
            V3 U=Strait::Radial(AxisX,AxisY,Circle*I/16.),
               V=Strait::Radial(AxisX,AxisY,Circle*(I+1)/16.);
            auto At=[](V3 T,double A,double B,double Level){return V3(T.X*A,T.Y*B,Level);};
            V3 U1=At(U,W,D,Z),U2=At(U,W2,D2,Z2),V1=At(V,W,D,Z),V2=At(V,W2,D2,Z2);
            V3 N=U*(Z2-Z)-AxisZ*((U2-U1)|U),K=V*(Z2-Z)-AxisZ*((V2-V1)|V);
            M.Quad(U1,V1,V2,U2,N,K,K,N,Finish);
        }
    };
    Shell(G,-24,-10,10,14,16,22,Black);
    Shell(G,-10,14,16,22,14,20,Rubber);
    Shell(G,14,37,14,20,20,26,Team);
    Shell(G,37,45,20,26,15,20,Team);
    Shell(G,45,49,15,20,12,13,Ivory);
    Shell(G,49,58,12,13,11,11,Black);
    Shell(G,-12,-4,17,23,17,23,Rib);
    Piece(G,{15,0,-8},{5,14,8},1.6,Titanium);
    Piece(G,{18,0,26},{6,11,25},4,Black);
    Piece(G,{21,0,30},{1,6,9},2,Line);
    Piece(G,{-20,0,21},{14,32,49},7,Rib);
    Piece(G,{-27,0,25},{6,26,35},6,Team);
    Piece(G,{-30.,0,27},{1,18,4},1.5,Line);
    for(double S:{-1.,1.})
    {
        Sleeve(G,{-19,S*15.,4},{-20,S*15.,39},5,6,Titanium);
        Sleeve(G,{-19,S*15.,9},{-20,S*15.,33},5.9,6.1,Team);
        G.Bar({15,18*S,41},{19,6*S,22},4,4,Ivory);
        G.Bar({-29,9*S,23},{-29,4*S,16},3,4,Black);
        V3 Shoulder(0,27*S,35),Elbow(9,31*S,4);
        Sleeve(G,Shoulder,Elbow,10.5,8,Black,10);
        Piece(G,Shoulder,{25,20,23},8,Team);
        Piece(G,Shoulder+AxisZ*9,{21,17,7},3,Ivory);
        Sleeve(G,Shoulder+AxisY*S*9,Shoulder+AxisY*S*10.4,6,5,Rib,12);
        Sleeve(G,Shoulder+AxisY*S*10.4,Shoulder+AxisY*S*11.,3.8,3.8,Line,12);
        Sleeve(G,Elbow-AxisY*4,Elbow+AxisY*4,8.7,8.7,Rib,12);
    }
    Shell(H,-20,-11,11,11,16,15,Black);
    Shell(H,-11,7,16,15,17,16,Team);
    Shell(H,7,15,17,16,12,12,Team);
    Shell(H,15,18,12,12,0,0,Ivory);
    // Curved cobalt face shield, bevel, split reflected slit and two respirator ports.
    auto Arc=[&](double R1,double Z1,double R2,double Z2,C Finish)
    {H.Lathe(V3::ZeroVector,AxisX,AxisY,R2,Z2,R1,Z1,Finish,20,-1.62,3.24);};
    Arc(14.,-10,18.3,-4.9,Black);
    Arc(18.3,-4.9,19.1,7.7,Black);
    Arc(19.1,7.7,16.,10.4,Rib);
    Arc(18.8,-3.3,19.55,5.8,Strait::Ink(0x075674,Strait::Visor));
    Arc(19.55,5.8,19.1,6.65,Titanium);
    Arc(19.47,2.4,19.58,3.8,Lit(0x57edff));
    Piece(H,{15.3,0,-9.6},{8,14,9},3,Rib);
    for(double S:{-1.,1.})
    {
        Sleeve(H,{14,S*7,-10},{18,S*8,-10},4.1,3.3,Titanium,10);
        Sleeve(H,{18,S*8,-10},{18.5,S*8,-10},2.4,2.4,Black,10);
        G.Bar({8,S*18,44},{-3,S*22,46},4,4,Titanium);
        for(int I=0;I<3;I++) G.Bar({13.,S*(12.+I*3.),33},{18.,S*(10.+I*3.),40},2.2,2.,Rib);
        Sleeve(G,{11,29*S,36},{13,29*S,36},5.7,4.4,Rib,10);
        Sleeve(G,{13,29*S,36},{13.6,29*S,36},3,3,Line,10);
    }
    for(int I=-1;I<=1;I++) Piece(H,{19.4,I*2.3,-9.3},{.4,1.1,5},.4,Black);
    Piece(H,{-16,0,1},{4,17,5},2,Line);
    for(double S:{-1.,1.})
    {
        Sleeve(H,{-3,14*S,2},{-3,18*S,2},9,8,Black,12);
        Sleeve(H,{-3,18*S,2},{-3,19*S,2},6,5,Ivory,12);
        Sleeve(H,{-3,19*S,2},{-3,20*S,2},3,3,Line,12);
    }
}
inline void Boot(FCasing& G,int Side,double S)
{
    C Team=Coat(Side==1?0x008aff:Side==2?0xff5808:0xfa2824);
    V3 K(6,S*4,-35),Ankle(-3,S*6,-68);
    Sleeve(G,{0,0,0},K,11,9,Rubber,10);
    Sleeve(G,{2,0,-7},{7,S*4,-26},11,10,Team,10);
    Piece(G,K,{20,19,17},6,Black);
    Piece(G,K+AxisX*8,{6,16,15},5,Titanium);
    Sleeve(G,K,Ankle,9,8,Team,12);
    Sleeve(G,FMath::Lerp(K,Ankle,.64),FMath::Lerp(K,Ankle,.83),9,9,Ivory,10);
    Piece(G,Ankle+V3(5,0,-4),{30,19,14},5,Black);
    Piece(G,Ankle+V3(14,0,-4),{13,19,10},4,Rib);
    Piece(G,Ankle+V3(5,0,-10),{31,20,4},1.5,Rubber);
}
}
