#include "Duel.h"
#include "Practice.h"
#include "PrilivMesh.h"

using namespace Tide;

// Track only the final, visible pose. Neither the authoritative integrator nor
// the client's input replay creates steps, water crossings or landings here.
void FDuel::Footfalls(double Dt)
{
    if(!FApp::CanEverRender() || Dt<=0)return;
    const auto N=Forecast();
    for(auto& W:Wakes) W.Age+=Dt;
    Wakes.RemoveAll([](const FWake& W){return W.Age>.82;});
    if(State.Frozen())
    {
        for(auto& A:Track) A.Active=false;
        Wakes.Reset();return;
    }
    for(int I=0;I<Seats;I++)
    {
        const auto& P=I==Me?Local:Remote[I];
        auto& A=Track[I];
        if(!P.Alive()){A.Active=false;continue;}
        const V3 Foot=P.Pos-AxisZ*(R.T.Half+.4);
        const int Wet=WaterDepth(P.Pos,N);
        const double Span=V3::Dist2D(Foot,A.Foot);
        if(!A.Active || P.Life!=A.Life || Span>208 || FMath::Abs(Foot.Z-A.Foot.Z)>208)
        {
            A=FContact{};A.Active=true;A.Life=P.Life;A.Foot=Foot;A.Ground=P.Ground!=0;A.Wet=Wet>0;
        }
        A.Cool-=Dt;
        bool Landing=P.Ground && !A.Ground && A.Down>200;
        bool Touch=!A.Wet && Wet>0 && A.Down>100;
        bool Running=P.Ground && P.Speed.SizeSquared2D()>80*80;
        // Bound displacement by physical travel; ignores packet snaps at rest.
        if(Running) A.Distance+=FMath::Min(Span,FMath::Max(26.,Dt*P.Speed.Size2D()+.6));
        if(!P.Ground || Landing || !Running)A.Distance=0;
        bool Step=A.Distance>=238.;
        if(Step)A.Distance=FMath::Fmod(A.Distance,238.);
        bool Squelch=Wet>0 && Wet<1201;
        if(A.Cool<=0 && (Touch || (Landing && Wet<1201) || (Step && Wet<1201)))
        {
            const bool Metal=Foot.Z>408 && Foot.Y>=4200 && Foot.Y<=5000;
            const bool Above=I!=Me && R.GetActorLocation().Z+250.<Foot.Z;
            int Type=Touch?31:Squelch?32:Metal?(Above?(Landing?38:37):(Landing?30:29)):
                Landing?(A.Down>950?4:3):0;
            if(I==Me)R.Tone(Type,true);
            else R.WorldTone(Type,Foot+AxisZ*9,Metal && Above?1.7f:1.04f);
            A.Cool=Touch?.23:.14;
            if((Touch || Squelch) && V3::DistSquared(Local.Pos,Foot)<FMath::Square(2650.) &&
                !FParse::Param(FCommandLine::Get(),TEXT("NoWake")))
            {
                if(Wakes.Num()>=24)Wakes.RemoveAt(0,1,EAllowShrinking::No);
                V3 Dir=P.Speed.GetSafeNormal2D();
                if(Dir.IsNearlyZero())Dir=AxisX;
                Wakes.Add({Foot,Dir,0,Touch?1.4:Landing?1.:.77,Touch||Landing});
                if(R.AudioTest) UE_LOG(LogTemp,Display,TEXT("SOUND wake seat=%d step=%u drop=%d"),I,N,Touch||Landing);
            }
        }
        A.Down=P.Ground?0:FMath::Max(A.Down,-P.Speed.Z);
        A.Foot=Foot;A.Ground=P.Ground!=0;A.Wet=Wet>0;
    }
}

void FDuel::DrawSpray(FPrilivMesh& G)
{
    if(!State.Cycle)return;
    const double Z=Basin.Level(Forecast())*.1;
    if(Z<=0)return;
    const V3 Eye=R.GetActorLocation()+AxisZ*R.T.Eye;
    const V3 U=R.Look.RotateVector(AxisY), V=R.Look.RotateVector(AxisZ),F=R.Look.Vector();
    for(const auto& W:Wakes)
    {
        if(V3::DistSquared(W.Point,Eye)>FMath::Square(2750.))continue;
        V3 O(W.Point.X,W.Point.Y,Z+1.);
        const V3 Front=W.Direction,Side=Front^AxisZ;
        const double t=W.Age/.82;
        O-=Front*23.*t;
        const C Tint=C(.6f,.93f,.98f)*float((1.-t)*(R.Steady?.57:.92));
        const int Segments=28;
        for(int I=0;I<Segments;I++)
        {
            const double a=Circle*I/Segments;
            auto Ray=[&](double A){return Front*(cos(A)*1.13)+Side*sin(A);};
            V3 D=Ray(a);
            double K=(14.+t*91.+1.2*sin(4*a+t*7.))*W.Scale;
            V3 P=O+D*K;
            if(!Basin.Contains(P))continue;
            if(I%9!=3)
            {
                V3 E=Ray(a+Circle/Segments);
                const double Size=K-(1.-t)*(W.Drop?6.:4.);
                // A scalloped crown before the wave flattens out on the lagoon.
                if(t<.5 && !R.Steady)
                {
                    double Splash=sin(UE_PI*t*2.)*FMath::Square(1.-t*1.55)*(W.Drop?43.:13.);
                    V3 Top=O+D*(K+6)+AxisZ*Splash*(.85+.45*sin(5.*a));
                    V3 Next=O+E*(K+6)+AxisZ*Splash*(.85+.45*sin(5.*(a+Circle/Segments)));
                    G.Tri(P,Top,Next,Tint*.61f,Tint,Chalk);
                    G.Tri(Next,Top,P,Chalk,Tint,Tint*.61f);
                }
                G.Face(O+D*Size,O+E*Size,O+E*K,P,Tint);
                G.Face(P,O+E*K,O+E*Size,O+D*Size,Tint);
                if(cos(a)<.1 && t>.08)
                    G.Face(O+D*(Size*.73),O+D*(K*.73),O+E*(K*.73),O+E*(Size*.73),Tint*.86f);
            }
            if(R.Steady || t>.52 || (I%2 && !W.Drop))continue;
            const double B=1.-t/.52;
            V3 Q=O+D*(12.+107*t)*W.Scale+Front*(t*41.);
            Q.Z+=B*4*t*(W.Drop?93.:35.)*(1.+.45*sin(I*7.27))*W.Scale;
            if((Q-Eye|F)>46. && Basin.Contains(Q))
            {
                const double Width=(W.Drop?3.:1.91)*(1.+.62*sin(I*1.6))*B;
                G.Tri(Q+V*Width*2.7,Q+U*Width,Q-U*Width,Chalk,Tint,Tint);
                G.Tri(Q-U*Width,Q+U*Width,Q+V*Width*2.7,Tint,Tint,Chalk);
            }
        }
    }
    if(!R.Steady && (Immersion>.02 || AirWash>0))
    {
        // Thin moving menisci, never over the central sight or the escape arrow.
        for(int I=0;I<26;++I)
        {
            double T=FMath::Frac(Drift*(.46+.04*(I%7))+I*.3972);
            double Size=(.32+.51*FMath::Abs(sin(I*4.77)))*sin(T*UE_PI)*FMath::Max(Immersion,AirWash);
            if(Size<.06)continue;
            V3 P=Eye+F*94+U*((I%2?-1:1)*(52+I%6*10.+sin(13*T+I*3.)*3))+V*(T*136-68);
            if(P.Z>Z-.9)continue;
            G.Ring(P,U,V,Size,Size*.22,RGB(0x75d4e4),12,.76);
            G.Ring(P,V,U,Size,Size*.33,Chalk,6,.29);
        }
    }
}
