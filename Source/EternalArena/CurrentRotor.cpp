#include "PrilivArena.h"
#include "CurrentMesh.h"
#include "ProceduralMeshComponent.h"

void APrilivArena::MakeWheel(FVector O,FVector N,double Radius)
{
    using namespace Strait;
    const V3 U=V3::CrossProduct(AxisZ,N),V=AxisZ;
    const double S=Radius/500.;
    FCasing Frame, Moving, Light;
    auto Lip=[&](double A,double B,double Z,double W,C Color)
    {
        Frame.Lathe(O,U,V,A*S,Z*S,B*S,W*S,Color,144);
    };
    // The intake is recessed into T. No front plate passing through the impeller.
    const double Bottom=O.Z-Radius-54, Top=1600.;
    const double Mid=(Top+Bottom)*.5;
    for(int I=0;I<144;I++)
    {
        auto Edge=[&](double Angle)
        {
            double T=sin(Angle);
            return O+Radial(U,V,Angle)*FMath::Min(600./FMath::Max(.0001,abs(cos(Angle))),
                (T>0?Top-O.Z:O.Z-Bottom)/FMath::Max(.0001,abs(T)));
        };
        double A=Circle*I/144,B=Circle*(I+1)/144;
        Frame.Face(O+Radial(U,V,A)*Radius,Edge(A),Edge(B),O+Radial(U,V,B)*Radius,White);
    }
    for(double J:{-1.,1.})
    {
        for(double Z:{Bottom+33.,Top-33.})
            Frame.Plate(O+U*(J*566)+V*(Z-O.Z)-N*1.4,U*34,V*33,Pearl);
        const auto Spine=O+U*(J*563)+V*(Mid-O.Z);
        Frame.Panel(Spine+N*.4,U,V,66,Top-Bottom-44,32,1.8,Navy);
        for(int I:{-1,1})
        {
            V3 Socket=Spine+V*(I*(Top-Bottom)*.28)+N*2.5;
            Frame.Panel(Socket,U,V,36,202,17,2,Seal);
            Light.Panel(Socket+N*2.3,U,V,8,157,4,1,Cyan);
        }
        V3 Lower=O+U*(J*544)-V*O.Z;
        Frame.Panel(Lower+V*(Bottom*.5),U,V,108,Bottom,5,2.4,Trim);
        Frame.Panel(Lower+V*(Bottom*.50)+N*3,U,V,34,Bottom*.84,4,1,Amber);
        for(int I=1;I<=15;I++)
            Frame.Plate(Lower+V*(I*20.+24)+N*4.5,U*(I%5?7.:15.),V*1.35,Seal);
    }
    const auto Foot=O-V*O.Z;
    if(N.Y>.5)
    {
        for(int K=-2;K<=2;K++)
        {
            V3 Support=Foot+U*(K*200.);
            Frame.Panel(Support+V*478+N*2.5,U,V,54,437,21,2.1,Pearl);
            Frame.Panel(Support+V*488+N*4.75,U,V,33,359,15,1.4,Navy);
            Light.Plate(Support+V*504.+N*6.5,U*3,V*73,Cyan);
            for(int J=0;J<4;J++)
                Frame.Plate(Support+V*(366.-J*11.)+N*6.5,U*12,V*2,Silver);
        }
        Frame.Plate(Foot+V*263+N*2.2,U*491,V*18,Trim);
        Light.Plate(Foot+V*269+N*2.5,U*484,V*2,Lamp);
    }
    Frame.Plate(Foot+V*(Bottom*.5)-N*22,U*600,V*(Bottom*.5),Seal);
    for(int I=-24;I<=24;I++)
    {
        V3 P=Foot+U*(I*20.)+V*((Bottom-35)*.5+14)-N*9;
        Frame.Block(P,U*3.4,V*((Bottom-38)*.5),N*11,Trim);
        Frame.Plate(P+N*11.3,U*1.5,V*((Bottom-46)*.5),Silver);
    }
    for(double Z:{13.,Bottom-18.})
        Frame.Block(Foot+V*Z,U*598,V*13,N*3.1,Trim);
    Frame.Plate(Foot+V*(Bottom-8)+N*4,U*598,V*8,Amber);
    // Deep stator, concentric seals and a polished split bearing.
    Lip(0,456,-171,-171,Seal);
    Lip(451,451,-171,-44,Navy);
    Lip(451,457,-44,-32,Silver);
    Lip(457,461,-32,-32,Seal);
    Lip(461,461,-32,-18,Trim);
    Lip(461,468,-18,-8,Silver);
    Lip(468,475,-8,-8,Trim);
    Lip(475,480,-8,-6,Seal);
    Lip(480,493,-6,1,Silver);
    Lip(493,499,1,2,Trim);
    Lip(499,513,2,2,Seal);
    Lip(513,516,2,0,Pearl);
    Light.Lathe(O,U,V,456*S,-30*S,458*S,-30*S,Cyan,144);
    for(int I=0;I<72;I++)
    {
        const double A=Circle*I/72.;
        const V3 R=Radial(U,V,A);
        Frame.Lathe(O+R*(487*S),U,V,0,1.6,3.8*S,1.6,Seal,8);
        Frame.Lathe(O+R*(487*S),U,V,0,2.2,2.6*S,2.2,Silver,6);
    }
    for(int I=0;I<6;++I)
    {
        const double A=UE_HALF_PI+I*Circle/6.;
        V3 R=Radial(U,V,A),T=V3::CrossProduct(N,R);
        Frame.Lathe(O,U,V,511*S,2,535*S,3,White,28,A+.077,Circle/6.-.154);
        Frame.Lathe(O,U,V,535*S,3,544*S,0,Pearl,28,A+.077,Circle/6.-.154);
        const auto Clasp=O+R*(496*S)+N;
        Frame.Panel(Clasp,R,T,115*S,73*S,18*S,4,Navy);
        Frame.Panel(Clasp+N*4,R,T,110*S,60*S,15*S,6,White);
        Frame.Panel(Clasp+N*10,R,T,69*S,24*S,9*S,1,Trim);
        Light.Panel(Clasp+N*11,R,T,61*S,13*S,4*S,1,Cyan);
    }
    // A pitched foil sweeps backwards. Chord shrinks at the round tips.
    constexpr int Blades=18, Span=24, Chord=9;
    for(int I=0;I<Blades;++I)
    {
        auto Skin=[&](double T,double Y)
        {
            const double R=120.+T*326.;
            const double Arc=.416-.071*T-.024*pow(T,6.);
            const double A=Circle*I/Blades+.095*T+.61*T*T-.17*T*T*T+Arc*Y;
            const double Z=-121.+(1.-Y)*(74.-19.*T)+22.*sin(UE_PI*Y)+5.*T*T;
            return (Radial(U,V,A)*R+N*Z)*S;
        };
        auto Normal=[&](double T,double Y)
        {
            return V3::CrossProduct(Skin(T+.001,Y)-Skin(T-.001,Y),
                Skin(T,Y+.001)-Skin(T,Y-.001)).GetSafeNormal();
        };
        for(int J=0;J<Span;J++)
        {
            double A=double(J)/Span,B=double(J+1)/Span;
            for(int K=0;K<Chord;K++)
            {
                double E=pow(double(K)/Chord,1.6),F=pow(double(K+1)/Chord,1.6);
                C Color=K==0?Ink(0x609acb,Foil):Ink(0x0b437b,Foil);
                Moving.Quad(Skin(A,E),Skin(B,E),Skin(B,F),Skin(A,F),
                    Normal(A,E),Normal(B,E),Normal(B,F),Normal(A,F),Color);
            }
            Moving.Face(Skin(A,0)-N*8,Skin(B,0)-N*8,Skin(B,0),Skin(A,0),Ink(0x417cb6,Foil));
            Moving.Face(Skin(A,0)-N*26,Skin(B,0)-N*26,Skin(B,0)-N*8,Skin(A,0)-N*8,Navy);
        }
    }
    auto Hub=[&](double A,double B,double Z,double W,C Color)
    { Moving.Lathe(V3::ZeroVector,U,V,A*S,Z*S,B*S,W*S,Color,120); };
    Hub(0,12,10,9,Silver);
    Hub(12,101,9,-18,Silver);
    Hub(101,107,-18,-22,Trim);
    Hub(107,117,-22,-22,Seal);
    Light.Lathe(O,U,V,108*S,-21*S,116*S,-21*S,Cyan,120);
    Hub(117,124,-22,-23,Silver);
    Hub(124,130,-23,-29,Silver);
    Hub(130,131,-29,-40,Trim);
    Hub(131,146,-40,-40,Silver);
    Hub(146,153,-40,-46,Trim);
    Hub(153,154,-46,-145,Navy);
    for(int I=0;I<24;I++)
    {
        V3 R=Radial(U,V,I*Circle/24.);
        Moving.Lathe(R*138*S,U,V,0,-39*S,3.4*S,-39*S,Seal,12);
        Moving.Lathe(R*138*S,U,V,0,-38*S,2.*S,-38*S,Silver,6);
    }
    auto* Wheel=Finish(Moving);
    Wheel->SetRelativeLocation(O);
    Rotors.Add(Wheel); Axes.Add(N);
    Finish(Frame); Mesh(Light,true);
}
