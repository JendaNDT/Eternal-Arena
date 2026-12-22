#pragma once
#include "CurrentMesh.h"

// Wayfinding uses the two existing draw batches and never enters the collision scene.
// Local coordinates follow the reader, U right and V up.
namespace Strait
{
struct FInlay
{
    FCasing& Mesh;
    V3 Base,U,V;
    C Paint;

    void Stroke(double X,double Y,double A,double B,double Width) const
    {
        const double Scale=Width*.5/sqrt((A-X)*(A-X)+(B-Y)*(B-Y));
        const V3 Along=U*(A-X)+V*(B-Y);
        Mesh.Plate(Base+U*X+V*Y+Along*.5,(V*(A-X)-U*(B-Y))*Scale,Along*.5,Paint);
    }
    void Type(int Digit) const
    {
        auto Pen=[&](double X,double Y,double A,double B){ Stroke(X,Y,A,B,.17); };
        if(Digit==1)
        {
            Pen(-.21,.22,.076,.429);Pen(.11,.49,.11,-.5);
            Pen(-.21,-.415,.35,-.415);
        }
        else if(Digit==2 || Digit==3)
        {
            Pen(-.31,.415,.216,.415); Pen(.16,.44,.333,.274);
            Pen(.31,.33,.31,.095);
            if(Digit==2)
            {
                Pen(.35,.168,-.33,-.28); Pen(-.29,-.21,-.29,-.5);
                Pen(-.29,-.415,.38,-.415);
            }
            else
            {
                Pen(.335,.16,.17,0); Pen(.17,0,.335,-.16);
                Pen(.31,-.095,.31,-.33); Pen(.333,-.274,.16,-.44);
                Pen(-.31,-.415,.216,-.415); Pen(-.127,0,.24,0);
            }
        }
        else if(Digit==4)
        {
            Pen(.06,.461,-.33,-.16); Pen(-.373,-.13,.37,-.13); Pen(.2,.48,.2,-.5);
        }
        else if(Digit==0)
        {
            for(double S:{-1.,1.})
            {
                Pen(S*.30,.31,S*.30,-.31); Pen(-.19,S*.415,.19,S*.415);
                for(double J:{-1.,1.})Pen(S*.126,J*.44,S*.33,J*.248);
            }
        }
        else
        {
            Pen(-.29,.50,-.29,-.50); Pen(-.29,.415,.188,.415);
            Pen(.13,.44,.316,.257);Pen(.29,.32,.29,.066);
            Pen(.315,.12,.13,-.056); Pen(-.29,-.035,.188,-.035);
            Pen(.016,-.05,.332,-.46);
        }
    }
    void Number(int Id,bool Ramp=true) const
    {
        FInlay{Mesh,Base-U*.45,U,V,Paint}.Type(Ramp?-1:0);
        FInlay{Mesh,Base+U*.45,U,V,Paint}.Type(Id);
    }
    void WakeMark() const
    {
        for(int I=0;I<3;++I)
        {
            const double X=I*.1-.54,Y=.23-I*.235;
            Stroke(X,Y-.08,X+.32,Y+.029,.127);
            Stroke(X+.28,Y+.026,X+.54,Y-.058,.127);
            Stroke(X+.5,Y-.063,X+.85,Y+.052,.127);
        }
    }
};

inline void Relief(FCasing& G,FCasing& L,V3 Base,V3 Size,int Id)
{
    const bool High=Id<15;
    for(V3 N:{AxisX,-AxisX,AxisY,-AxisY})
    {
        const V3 U=N^AxisZ;
        const double Width=abs(N.X)>.5?Size.Y:Size.X;
        const V3 Q=Base+N*((abs(N.X)>.5?Size.X:Size.Y)*.5);
        const double H=Size.Z*.65;
        const double Z=High?(.5*(H+520.)):H-134.;
        const V3 P=Q+AxisZ*Z+N*.72;
        const double Scale=FMath::Min(Width*.31,High?149.:77.);
        if(High)
        {
            FInlay{G,P,U*Scale,AxisZ*Scale,Ink(0x235274)}.Number(Id-12,false);
            const V3 Crest=P+AxisZ*(Scale*.83);
            FInlay{G,Crest,U*(Scale*.48),AxisZ*(Scale*.48),Navy}.WakeMark();
            for(double J:{-1.,1.})
            {
                V3 Rail=Q+U*(J*(Width*.5-36.))+AxisZ*(H*.5+157.)+N*.76;
                G.Plate(Rail,AxisZ*((H-426.)*.45),U*1.25,Trim);
                for(double T:{-1.,1.})
                    G.Plate(Rail+N*.22+AxisZ*(T*(H-426.)*.365),AxisZ*19,U*1.8,Silver);
            }
            const double X=Width*.5-70.;
            G.Plate(P-AxisZ*(Scale*.73),AxisZ*1.25,U*X,Trim);
            G.Plate(P-AxisZ*(Scale*.73)+N*.26,AxisZ*2,U*26,Amber);
        }
        else FInlay{G,P,U*Scale,AxisZ*Scale,Ink(0x234761)}.WakeMark();
        for(int I=-3;I<=3;++I)
        {
            V3 Point=Q+N*.77+AxisZ*(H-56.)+U*(I*10.);
            G.Plate(Point,AxisZ*4.3,U*2.7,I<0?Trim:Navy);
            if(I>0)L.Plate(Point+N*.4,AxisZ*3.4,U*1.9,RGB(0x4ab6ca));
        }
    }
}

inline void RampBeacon(FCasing& G,FCasing& L,FCasing& Lights,V3 Foot,V3 Travel,int Id)
{
    const V3 N=-Travel,U=N^AxisZ;
    for(double J:{-1.,1.})
    {
        // Along either side of the opening. The upper stripe remains above 3 m.
        V3 P=Foot+U*(J*487.)+AxisZ*220+N*2.3;
        G.Panel(P,-U,AxisZ,212,177,20,1.1,Silver);
        G.Panel(P+N*1.35,-U,AxisZ,205,170,17,1.2,Navy);
        FInlay{G,P+N*3.2+U*(J*24.),U*79,AxisZ*79,White}.Number(Id);
        for(int K=0;K<2;++K)
        {
            FInlay Sign{L,P+N*3.65-U*(J*(49.+K*27)),U*54,AxisZ*54,Lamp};
            Sign.Stroke(0,.66,-J*.37,-.042,.206);
            Sign.Stroke(-J*.37,.042,0,-.66,.206);
        }
        G.Plate(P+N*3.2-AxisZ*65,AxisZ*3,U*83,Amber);
        FInlay{G,Foot+U*(J*421.)+AxisZ*332.+N*2.,U*39,AxisZ*39,Navy}.Number(Id);
        for(int I=-1;I<=1;++I)
        {
            V3 Tip=Foot+U*(J*520.+I*34.)+AxisZ*332.+N*2.;
            FInlay{G,Tip,U,AxisZ,Seal}.Stroke(J*6,-12,-J*6,12,23);
            FInlay{Lights,Tip+N*.44,U,AxisZ,Lamp}.Stroke(J*6,-12,-J*6,12,14);
        }
        const V3 Inner=-U*J, Right=Inner^AxisZ;
        V3 Side=Foot+U*(J*298.7)+Travel*318.+AxisZ*261.;
        FInlay{G,Side,Right*83,AxisZ*83,Navy}.Number(Id);
        for(int I=0;I<3;++I)
        {
            V3 X=Foot+U*(J*298.55)+Travel*(462.+53*I)+AxisZ*(272.+18*I);
            FInlay Arrow{G,X,Right,AxisZ,Navy};
            double D=Travel|Right;
            Arrow.Stroke(-D*16,-28,D*14,7,15);
            Arrow.Stroke(D*14,1,-D*16,24,15);
        }
    }
}

inline void BridgePaint(FCasing& G,V3 P,V3 Up)
{
    V3 Right=AxisZ^Up;
    V3 Along=(Up*2+AxisZ).GetSafeNormal();
    V3 N=Along^Right;
    for(double S:{-1.,1.})
    {
        const V3 Mid=P+Right*(S*214.)+Along*188.+N*1.2;
        FInlay{G,Mid,Right*53,Along*83,Navy}.Number(Up.X<0?3:4);
        for(int J=0;J<10;J++)
        {
            const V3 Q=P+Right*(S*240.)+Along*(310.+J*52.)+N*1.2;
            G.Plate(Q,Along*16,Right*3.3,White);
            G.Plate(Q+Right*(S*10),Along*16,Right*3.3,Amber);
        }
    }
}
}
