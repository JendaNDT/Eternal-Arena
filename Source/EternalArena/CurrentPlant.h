#pragma once
#include "CurrentMesh.h"

namespace Strait
{
// A ring follows the original collision footprint. Fillets stay inside the corner.
// The middle of a ring can be glass, with physical furniture behind it.
inline void Jacket(FCasing& G,V3 O,V3 Size,double H0,double H1,double D0,double D1,
                   double R0,double R1,C Paint,int Steps=10)
{
    V3 PrevA=V3::ZeroVector,PrevB=PrevA,PrevN=PrevA;
    for(int I=0;I<=4*(Steps+1);++I)
    {
        int J=I/(Steps+1)%4;
        double A=UE_HALF_PI*(J+double(I%(Steps+1))/Steps);
        const V3 Dir=Radial(AxisX,AxisY,A);
        auto At=[&](double Height,double D,double Radius)
        {
            double R=FMath::Min(Radius,FMath::Min(Size.X,Size.Y)*.49-D);
            return O+V3((J==1||J==2?-1:1)*(Size.X*.5-D-R),
                (J>=2?-1:1)*(Size.Y*.5-D-R),Height)+Dir*R;
        };
        V3 P=At(H0,D0,R0),Q=At(H1,D1,R1);
        V3 N=Dir*(H1-H0)-AxisZ*V3::DotProduct(Dir,Q-P);
        if(I) G.Quad(PrevA,P,Q,PrevB,PrevN,N,N,PrevN,Paint);
        PrevA=P;PrevB=Q;PrevN=N;
    }
}

inline void Porthole(FCasing& G,FCasing& L,V3 P,V3 N,double W,double H)
{
    const V3 U=AxisZ^N;
    G.Panel(P,U,AxisZ,W,H,H*.47,1.3,Trim);
    G.Panel(P+N*1.35,U,AxisZ,W-5,H-5,H*.44,1.,Seal);
    for(double X=-W*.43;X<W*.44;X+=11.)
    {
        V3 A=P+N*2.6+U*X;
        G.Bar(A-AxisZ*(H*.31)-U*4,A+AxisZ*(H*.31)+U*4,2.,3.,Navy);
    }
    L.Plate(P+N*3.1+AxisZ*(H*.32),U*(W*.38),AxisZ*.52,RGB(0x5ca8be));
}

inline void Dispatch(FCasing& G,FCasing& L,FCasing& Glass,V3 O,V3 Size,int Id)
{
    const double H=Size.Z, W=Size.X, D=Size.Y;
    const double Bottom=Id==12?308.:Id==2?364.:330., Top=Bottom+(Id==2?465.:368.);
    const double R=FMath::Min(W,D)*.265;
    auto Skin=[&](double A,double B,double P,double Q,double RA,double RB,C Paint)
    { Jacket(G,O,Size,A,B,P,Q,RA,RB,Paint); };
    Skin(0,49,1,1,46,46,Navy);
    Skin(49,58,1,0,46,46,Amber);
    Skin(58,Bottom-79,0,3,46,57,White);
    Skin(Bottom-79,Bottom-35,3,8,57,81,Pearl);
    Skin(Bottom-35,Bottom-14,8,0,81,R,Silver);
    Skin(Bottom-14,Bottom,0,0,R,R,White);
    Skin(Bottom,Bottom+9,0,2,R,R,Navy);
    Jacket(Glass,O,Size,Bottom+7,Top,3,0,R,R,Pane,18);
    Skin(Top-6,Top+6,0,0,R,R,Seal);
    Skin(Top+6,Top+15,0,-2,R,R+5,Silver);
    Skin(Top+15,Top+43,-2,-2,R+5,R+6,White);
    Skin(Top+43,Top+77,-2,10,R+6,R+15,Pearl);
    Skin(Top+77,Top+93,10,26,R+15,R+21,Trim);
    Skin(Top+93,H-85,26,10,R+21,R+4,Ink(0x133453,Window));
    Skin(H-85,H-71,10,4,R+4,R+7,Silver);
    Skin(H-71,H-29,4,4,R+7,R+7,White);
    Skin(H-29,H-7,4,16,R+7,R+4,Pearl);
    Skin(H-7,H,16,36,R+4,R,Trim);
    // Closed inner core, offset ceiling and front lip. An opaque core keeps sightlines blocked.
    G.Panel(O+AxisZ*(Bottom-14),AxisX,AxisY,W-6,D-6,R-3,14,Trim,10);
    G.Panel(O+AxisZ*(Top+22),AxisY,AxisX,W-7,D-7,R,22,Navy,10);
    G.Panel(O+AxisZ*(H-8),AxisX,AxisY,W-66,D-66,R,8,Trim,10);
    G.Box(O+AxisZ*((Top+Bottom)*.5),{W*.41,D*.41,Top-Bottom+7},Seal);
    G.Box(O+AxisZ*(H-35),{W*.41,D*.41,102},Navy);
    for(V3 N:{AxisX,-AxisX,AxisY,-AxisY})
    {
        const V3 U=AxisZ^N;
        double Span=abs(N.X)>.5?D:W, Out=abs(N.X)>.5?W:D, Half=Span*.5;
        V3 Q=O+N*(Out*.5);
        // Swept tension band, bending out to meet the sill.
        for(int I=0;I<16;I++)
        {
            auto Curve=[&](double T)
            {
                return Q+N*2.4+AxisZ*(T*(Bottom-30)+6)+U*(Half*(-.67+.38*sin(T*UE_PI*.95)));
            };
            auto Trace=[&](double Width,C Paint,double Depth)
            {
                V3 P=Curve(I/16.)+N*Depth,A=Curve((I+1)/16.)+N*Depth;
                G.Face(P-U*Width,P+U*Width,A+U*Width,A-U*Width,Paint);
            };
            Trace(36,Silver,0);Trace(30,Navy,.5);Trace(4,Amber,1.);
        }
        if((N.Y>.5) || (N.X<-.5 && Id!=12))
        {
            V3 Door=Q+U*(Half*.42)+N*2.;
            G.Panel(Door+AxisZ*132,U,AxisZ,134,258,37,2.,Seal);
            G.Panel(Door+AxisZ*131+N*2.2,U,AxisZ,118,245,32,1.,Amber);
            G.Panel(Door+AxisZ*128+N*3.25,U,AxisZ,105,234,30,1.,Trim);
            G.Plate(Door+AxisZ*122+N*4.4,U*1.3,AxisZ*106,Seal);
            L.Plate(Door+AxisZ*219+N*4.6,U*23,AxisZ*2,Cyan);
        }
        else
        {
            for(int I=0;I<3;I++) Porthole(G,L,Q+AxisZ*(94+I*39.)+U*39,N,140.+I*7,22);
            G.Panel(Q+U*(Half*.63)+AxisZ*120,U,AxisZ,21,102,9,1.3,Seal);
            L.Plate(Q+U*(Half*.63)+AxisZ*134+N*1.8,U*3,AxisZ*25,Cyan);
        }
        V3 Baffle=O+N*(Out*.275)+AxisZ*((Top+Bottom)*.5);
        G.Block(Baffle,U*(Half*.57),AxisZ*((Top-Bottom)*.5),N*6,Navy);
        for(int I=-3;I<=3;I++)
        {
            V3 P=Baffle+U*(I*Span*.074)+N*6.2;
            G.Plate(P,U*1.8,AxisZ*((Top-Bottom)*.48),Trim);
            L.Plate(P+N*.5+AxisZ*(I%2?87.:44.),U*1.6,AxisZ*18,RGB(0x2889af));
        }
        for(int J=-1;J<=1;++J)
        {
            V3 Post=Q+U*((Half-R-3)*J);
            G.Bar(Post-N*4+AxisZ*Bottom,Post+AxisZ*Top,6,6,Trim);
            G.Bar(Post-N*20+AxisZ*(Top+91),Post-N*7+AxisZ*(H-79),7,8,Navy);
        }
        V3 Desk=Q-N*57+AxisZ*(Bottom+104);
        G.Block(Desk-AxisZ*50,U*(Half*.52),AxisZ*50,N*16,Navy);
        G.Block(Desk,U*(Half*.57),AxisZ*4,N*25,Silver);
        const int Panels=Span>520?3:2;
        for(int J=0;J<Panels;++J)
        {
            V3 Console=Desk+U*((J-.5*(Panels-1))*96.)+AxisZ*46;
            G.Panel(Console,U,AxisZ,87,61,6,4,Trim,3);
            L.Plate(Console+N*4.2,U*40,AxisZ*27,RGB(0x073448));
            if(J%2==0)
            {
                L.Ring(Console-U*15+N*4.6,U,AxisZ,16,2,Cyan,22,.77);
                for(int K=0;K<5;K++) L.Plate(Console+N*4.7+U*18+AxisZ*(K*6.-11),U*(14.-K),AxisZ*.82,RGB(0x32d4fa));
            }
            else for(int K=0;K<10;K++)
            {
                double Height=5.+4.7*(1.+cos(.93*K));
                L.Plate(Console+N*4.65+U*(K*7.-32)+AxisZ*(Height-14),U*2,AxisZ*Height,K%4?Cyan:Lamp);
            }
            G.Box(Console-AxisZ*35,{8,8,25},Seal);
        }
        V3 Halo=Q-N*67+AxisZ*(Top-40);
        G.Ring(Halo+AxisZ*2,AxisY,AxisX,59,12,Trim);
        L.Ring(Halo,AxisY,AxisX,56,5,Lamp);
        G.Box(Halo+AxisZ*23,{5,5,45},Silver);
        L.Plate(Q-N*61+AxisZ*(Top-22),U*(Half*.67),AxisZ*2,Lamp);
        for(int J=-2;J<=2;J++)
        {
            V3 Fin=Q+AxisZ*(H-9)+U*(J*29.)-N*84;
            G.Bar(Fin,Fin-N*102+AxisZ*83,17,42,White);
        }
    }
}

// Continuous curved apron around each housing. No extra physics surfaces.
inline void Drain(FCasing& G,V3 O,V3 Size)
{
    const double R=42.;
    V3 Last=V3::ZeroVector,Normal=Last;
    double Length=0.;
    for(int I=0;I<=52;I++)
    {
        int J=(I/13)%4;
        V3 N=Radial(AxisX,AxisY,UE_HALF_PI*(J+(I%13)/12.));
        V3 P=O+AxisZ*.23+V3((J==1||J==2?-1.:1.)*(Size.X*.5-R),(J>=2?-1.:1.)*(Size.Y*.5-R),0)+N*R;
        auto Supported=[&](V3 B)
        {
            double X=B.Y*.01,Y=-B.X*.01;
            if(O.Z>700)return X>42 && X<50 && Y>20 && Y<36;
            if(O.Z<100)return X>18 && X<54 && Y>12 && Y<44;
            if(X<=0||Y<=0||X>=72||Y>=56) return false;
            if(X>18&&X<54&&Y>12&&Y<44)return false;
            return !(X>6&&X<=18&&Y>16&&Y<22) && !(X>=54&&X<66&&Y>34&&Y<40);
        };
        if(I && Supported(P+N*50) && Supported(Last+Normal*50) && Supported((P+Last+(N+Normal)*50)*.5))
        {
            auto Strip=[&](double A,double B,double Height,C Paint)
            {
                V3 V=AxisZ*Height;
                G.Face(Last+Normal*A+V,Last+Normal*B+V,P+N*B+V,P+N*A+V,Paint);
            };
            Strip(0,9,.03,Navy);Strip(8,32,.08,Ink(0x020817));
            Strip(9,11,1.38,Silver);Strip(29,31,1.38,Silver);
            for(double Edge:{9.,11.,29.,31.})
            {
                V3 A=Last+Normal*Edge,B=P+N*Edge;
                G.Face(A,B,B+AxisZ*1.38,A+AxisZ*1.38,Trim);
                G.Face(B,A,A+AxisZ*1.38,B+AxisZ*1.38,Trim);
            }
            Strip(32,34,.04,Trim);
            Strip(41,49,.09,Amber);
            const double Span=(P-Last).Size();
            for(double T=4.-Length;T<Span;T+=6.5)
            {
                if(T<0.)continue;
                double A=T/Span;
                V3 D=FMath::Lerp(Normal,N,A).GetSafeNormal();
                V3 Pt=FMath::Lerp(Last,P,A)+D*20.+AxisZ*.72;
                V3 Along=AxisZ^D;
                G.Block(Pt,D*9.15,Along*1.41,AxisZ*.66,Trim);
                G.Plate(Pt+AxisZ*.68,D*9.,Along*1.12,Silver);
                G.Plate(Pt+AxisZ*.69+Along*1.09,D*9.,Along*.16,White);
            }
            Length=FMath::Fmod(Length+Span,6.5);
        }
        Last=P; Normal=N;
    }
}
}
