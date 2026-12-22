// Local stereo bus. The audio callback owns synthesis and delay lines. The game
// thread only supplies visibility probes, listener axes and accepted events.
#include "Practice.h"
#include "Duel.h"
#include "MatchSignals.h"
#include "Misc/Crc.h"
#include "AudioDevice.h"
#include "ISubmixBufferListener.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"

namespace Inlet
{
constexpr int Rate=48000, Beds=6, Channels=26, Kinds=PrilivSignal::Count;
enum { Steel=29, DeckLand, Splash, Wade, Dive, Breathe, Late, Spare, HighStep, HighLand, Swell };
bool Alert(int N){return N==25 || N==26 || N==27 || N==Late || N==Spare;}
bool Impact(int N){return N==11 || N==12 || N==15;}
bool Foot(int N){return N==0 || N==3 || N==4 || N==Steel || N==DeckLand || N==HighStep || N==HighLand || N==Wade || N==Splash;}
int Rank(int N,bool World)
{
    if(Impact(N)) return 6;
    if(Alert(N)) return 5;
    if(N>=PrilivSignal::Select && N<PrilivSignal::Pulse)return 2;
    if(!World && !Foot(N)) return 4;
    if(N==23 && World) return 1;
    return Foot(N)?2:3;
}
float GainFor(int N)
{
    if(Impact(N)) return .74f;
    if(Alert(N)) return N==27?.53f:.86f;
    if(Foot(N)) return N==0?.31f:N==Steel?.37f:.5f;
    if(N==13 || N==2) return .52f;
    return .57f;
}
// Short struck resonators share a D/A tuning. UI detents, race lights and
// results have different envelopes, registers and note order. No file I/O.
void MakeSignal(TArray<float>& Out,int Id)
{
    using namespace PrilivSignal;
    struct FNotes { double Length,Spacing,Gain,Tail,Hz[4]; };
    static constexpr FNotes Pattern[]={
        {.14,.033,.24,.029,{587,880}},         // confirm
        {.06,0,.17,.011,{740}},                // slider
        {.16,.044,.23,.034,{554,370}},         // return
        {.18,0,.36,.065,{440,880}},            // countdown
        {.53,.052,.34,.147,{294,440,587}},    // begin
        {.40,.070,.29,.098,{440,587}},         // resume
        {.68,.12,.32,.151,{294,311,466}},      // overtime
        {1.19,.139,.31,.248,{294,440,554,880}},
        {1.02,.16,.29,.210,{440,392,440}},
        {1.10,.17,.29,.225,{440,349,294}},
        {.47,.09,.28,.122,{330,247}}
    };
    static_assert(UE_ARRAY_COUNT(Pattern)==PrilivSignal::Count-PrilivSignal::Select);
    const auto& Tune=Pattern[Id-PrilivSignal::Select];
    Out.SetNumZeroed(int(Tune.Length*Rate));
    for(int I=0;I<Out.Num();++I)
    {
        const double T=double(I)/Rate;
        double V=0;
        for(int J=0;J<4;++J)
        {
            const double U=T-J*Tune.Spacing;
            if(U<0 || !Tune.Hz[J])break;
            const double A=2*UE_PI*U*Tune.Hz[J];
            const double Ring=exp(-U/Tune.Tail);
            V+=Ring*(1.-exp(-U*750.))*(sin(A)+.21*Ring*sin(A*2.008)+.114*Ring*Ring*sin(A*3.13));
        }
        Out[I]=float(Tune.Gain*V*FMath::Min(1.,(Tune.Length-T)*38.));
    }
}

void MakeVoice(TArray<float>& Out,int Kind)
{
    if(Kind>=PrilivSignal::Select){MakeSignal(Out,Kind);return;}
    const double Duration=Kind==25?.72:Kind==2?.59:Kind==0?.21:
        (Kind==Dive || Kind==Breathe || Kind==Splash)?.65:Foot(Kind)?.43:.32;
    FRandomStream Noise(158+Kind);
    double Low=0, Slow=0, Air=0;
    Out.Reserve(int(Duration*Rate));
    for(int I=0;I<int(Duration*Rate);++I)
    {
        const double t=double(I)/Rate;
        const double White=Noise.FRandRange(-1,1);
        Low+=.135*(White-Low);
        Slow+=.008*(White-Slow);
        Air+=.49*(White-Air);
        const double A=t*2*UE_PI;
        double V=0;
        switch(Kind)
        {
        case 0: case Steel: case DeckLand: case HighStep: case HighLand: case 3: case 4:
        {
            bool Land=Kind==DeckLand || Kind==HighLand || Kind==3 || Kind==4;
            bool Iron=Kind==Steel || Kind==HighStep || Kind==DeckLand || Kind==HighLand;
            double Sole=fabs(t-.061);
            double Roll=FMath::Min(1.,t/.005);
            V=(.46*sin(A*(108.-139.*t))+.99*Low+.24*Air)*exp(-38*t)
             +(.55*Low+.32*Air)*exp(-47*Sole)+.22*(White-Low)*exp(-113*t);
            V*=Roll;
            if(Land) V+=.46*sin(A*(71.-24.*t))*exp(-16*t)+1.2*Slow*exp(-9*t);
            if(Iron)
            {
                V+=.23*sin(A*362)*exp(-12*t)+.18*sin(A*886)*exp(-16*t)
                  +.23*sin(A*1694)*exp(-26*t)+.12*sin(A*2592)*exp(-54*t);
                if(Kind==HighStep || Kind==HighLand)
                    V+=.27*sin(A*187)*exp(-9*t)+.15*sin(A*573)*exp(-14*t);
            }
            break;
        }
        case 1: V=exp(-12*t)*(.32*sin(A*(200+790*t))+1.6*Low); break;
        case 2: V=.88*sin(A*(107-77*t))*exp(-5*t)+Low*2.7*exp(-7*t)+.18*sin(A*(386+220*t))*exp(-7*t); break;
        case 5: V=.45*sin(A*144)*exp(-20*t)+.34*sin(A*310)*exp(-80*t); break;
        case 7: V=(.66*sin(A*(674-2250*t))+Low*2.6+.58*White)*exp(-39*t)
           +.44*sin(A*(130-192*t))*exp(-19*t)+.18*Air*exp(-88*fabs(t-.083));break;
        case 8: // magnetic brake releases, then two rising bearing harmonics
            V=(.5*sin(A*(358+1650*t))+.21*sin(A*(727+2930*t)))*exp(-9*t)*(.82+.18*cos(A*34))
                +1.8*Air*exp(-115*t); break;
        case 9: V=(.8*sin(A*(164-282*t))+Low*1.7)*exp(-12*t)+Air*exp(-37*fabs(t-.052)); break;
        case 10: V=(Low*2.6+.6*sin(A*(331-488*t)))*exp(-14*t)
                +.65*(Air-Low)*exp(-16*fabs(t-.095)); break;
        case 11: V=(sin(A*1319)+sin(A*1976))*.32*exp(-19*t); break;
        case 12: V=(Low*2.8+.58*sin(A*91))*exp(-16*t); break;
        case 13: V=(.9*sin(A*(93-119*t))+Low*2.6)*exp(-8*t)+2.6*Slow*exp(-9*fabs(t-.096))
                +Air*exp(-72*t); break;
        case 14: V=.5*(sin(A*495)+sin(A*745))*exp(-10*t); break;
        case 15: V=.54*sin(A*(285-450*t))*exp(-6*t); break;
        case 16: // comb strike: nine tines in one envelope, one voice
            V=(3.3*Low+.8*sin(A*(132-170*t)))*exp(-17*t)+1.4*White*exp(-88*t);
            for(int J=0;J<9;++J)V+=.086*sin(A*(431.+J*163.2))*exp(-(16.+J)*t);
            break;
        case 17:
            for(int J=0;J<3;++J)
            {
                double d=t-J*.025;
                if(d>=0) V+=(.53*sin(2*UE_PI*d*(364+J*118-415*d))+Low*1.55)*exp(-22*d);
            }
            break;
        case 18: V=.5*sin(A*(1450-2000*t))*exp(-14*t)+.64*sin(A*202)*exp(-28*t)
                +.21*sin(A*2320)*exp(-16*t); break;
        case 19: V=(.44*sin(A*(640+1780*t))+.7*Low)*exp(-10*t)+.72*Air*exp(-39*t); break;
        case 40: V=(.63*sin(A*2785)+.28*sin(A*3711)+1.3*(White-Air))*exp(-27*t)+.27*sin(A*(1220-1107*t))*exp(-11*t);break;
        case 41: V=(.57*sin(A*(833-1612*t))+1.3*Air)*exp(-34*t)+.31*sin(A*421)*exp(-12*t);break;
        case 42: V=.48*sin(A*(1745-1613*t))*exp(-16*t)+1.7*Low*exp(-38*t);break;
        case 43: V=.33*sin(A*302)*exp(-15*t)+1.6*Air*exp(-19*t);break;
        case 20: V=.47*sin(A*(523+682*t))*exp(-10*t)+.22*sin(A*1046)*exp(-15*t); break;
        case 21: V=.32*(sin(A*659)+sin(A*988))*exp(-8*t); break;
        case 22: V=(Low+.47*sin(A*274)+.24*sin(A*802))*exp(-14*t); break;
        case 23: V=.23*(sin(A*1245)+sin(A*1661))*exp(-17*t); break;

        case 24: V=.4*sin(A*(514-585*t))*exp(-7*t)+.35*sin(A*288)*exp(-11*t); break;
        case 25:
        {
            double q=t<.345?t:t-.345, k=t<.345?660.:880.;
            if(q<.265) V=(.46*sin(A*k)+.098*sin(A*k*2)+.052*sin(A*(k+4)))*sin(UE_PI*q/.265);
            break;
        }
        case 26: case Late:
            V=(.45*sin(A*(Kind==26?1100:880))+.09*sin(A*1760))*exp(-7*t); break;
        case Spare: V=.41*sin(A*960)*exp(-8*t);break;
        case 27:
            V=(.23*sin(A*156)+.2*sin(A*466)+.87*(White-Low))*exp(-15*t)*
                (.57+.43*FMath::Square(cos(A*24))); break;
        case Wade: case Splash: case Dive: case Breathe:
        {
            const bool Big=Kind==Dive || Kind==Splash;
            const double Swish=Kind==Wade?.066:Kind==Breathe?.16:.044;
            const double Body=(1.-exp(-t/Swish*1.6))*exp(-t*(Big?6.7:8.1))*1.78;
            V=(Low*.63+Slow*3.4+Air*.24)*Body*(.81+.19*sin(t*53));
            if(Big) V+=.32*sin(A*(91-66*t))*exp(-13*t);
            // Droplets arrive in clusters, with a deeper resonant tail under water.
            for(int J=0;J<17;J++)
            {
                double d=t-.015-.022*J-.017*sin(J*27.);
                if(d>0. && d<.103)
                {
                    double Base=(Kind==Dive?192:Kind==Wade?432:294)+((J*431)%1130);
                    V+=.24*sin(2*UE_PI*d*(Base+d*5170))*sin(FMath::Min(1.,d*308.)*1.57)*
                        exp(-d*66.)*FMath::Min(1.,Body+.16)*FMath::Min(1.,(Duration-t)*24.);
                }
            }
            break;
        }
        default: break;
        }
        double Fade=FMath::Min(1.,FMath::Min(t,Duration-t)*800.);
        Out.Add(float(V*Fade/(1.+.38*FMath::Abs(V))));
    }
}

struct FEvent
{
    FVector At=FVector::ZeroVector;
    int Type=0;
    float Gain=1;
    bool World=false, Blocked=false;
};
struct FListener
{
    FVector Eye=FVector::ZeroVector,Right=FVector::RightVector,Front=FVector::ForwardVector;
    float Master=1,Effects=1,Level=1,Depth=0,Send=0,Atmos=1;
    float Pan[Beds]={},Volume[Beds]={},LP[Beds]={};
    bool Paused=false;
    float Drain=0;
    uint32 Generation=0;
};
struct FVoice
{
    FEvent Data;
    int Priority=0;
    float Cursor=0,Pitch=1,Low=0,L=0,R=0;
};
struct FStem { float Low=0,Slow=0,Soft=0,L=0,R=0,Wash=0; };
struct FEngineSound
{
    FEngineSound()
    {
        for(int I=0;I<Kinds;I++) if(I!=6 && I!=28 && I!=Swell) MakeVoice(Bank[I],I);
        for(int I=0;I<4096;++I) Sin[I]=FMath::Sin(2.f*UE_PI*I/4096.f);
    }
    // A short critical section only to transfer plain data. No UWorld access,
    // component calls or physics queries in the render callback.
    FCriticalSection Gate;
    FListener Next;
    FEvent Requests[64];
    int Pending=0;
    TAtomic<int32> Peak{0}, Buffers{0}, Rejected{0}, Stolen{0};
    FVoice Pool[Channels];
    FStem Sources[Beds];
    TArray<float> Bank[Kinds];
    float Sin[4096], EchoL[8192]={},EchoR[8192]={};
    uint32 Seed=94637, Gen=0, PitchSerial=0;
    int Delay=0, Duck=0;
    double Clock=0;
    float FocusGain=1, Drown=0, Cover=0, Stress=0, AlertGain=0;
    TArray<int16> Block;
    static float Smooth(float& x,float y,float a){return x+=a*(y-x);}
    float Wave(double Time,double Hz){return Sin[int64(Time*Hz*4096.)&4095];}
    float Noise(){Seed=Seed*1664525u+1013904223u;return (Seed>>8)*(1.f/8388608.f)-1.f;}
    void Queue(FEvent E)
    {
        FScopeLock Guard(&Gate);
        if(Pending<64) {Requests[Pending++]=E; return;}
        int Weak=0;
        for(int J=1;J<64;++J) if(Rank(Requests[J].Type,Requests[J].World)<Rank(Requests[Weak].Type,Requests[Weak].World)) Weak=J;
        if(Rank(E.Type,E.World)>Rank(Requests[Weak].Type,Requests[Weak].World)) Requests[Weak]=E;
        ++Rejected;
    }
    void Start(const FEvent& E,const FListener& Mix)
    {
        if(Alert(E.Type)? Mix.Level<=0 : Mix.Effects<=0) return;
        int P=Rank(E.Type,E.World),Choice=-1;
        // Last four seats are reserved for damage, confirmation and danger.
        const int Limit=P>=5?Channels:Channels-4;
        for(int J=0;J<Limit;J++)
        {
            if(!Pool[J].Priority){Choice=J;break;}
            if(Pool[J].Priority>P) continue;
            if(Choice==-1 || Pool[J].Priority<Pool[Choice].Priority ||
             (Pool[J].Priority==Pool[Choice].Priority && Pool[J].Cursor>Pool[Choice].Cursor)) Choice=J;
        }
        if(Choice<0){++Rejected;return;}
        FVoice& V=Pool[Choice];
        if(V.Priority)++Stolen;
        V=FVoice{};V.Data=E;V.Priority=P;
        if(E.Type==41)V.Pitch=.87f+.13f*((++PitchSerial)%3);
        if(Foot(E.Type)) V.Pitch=.938f+.021f*((++PitchSerial*3)%7);
        if(E.Type==25 || E.Type==Late || E.Type==Spare) Duck=int(.80*Rate);
        if(Impact(E.Type)) Stress=1;
    }
    void Render(USoundWaveProcedural* Output,int Samples)
    {
        FListener Mix;
        FEvent Events[64];int Size;
        {
            FScopeLock Guard(&Gate);
            Mix=Next;Size=Pending;
            for(int J=0;J<Size;++J) Events[J]=Requests[J];
            Pending=0;
        }
        if(Gen!=Mix.Generation)
        {
            Gen=Mix.Generation; Duck=0;Stress=0; FocusGain=1;
            for(auto& V:Pool) V.Priority=0;
            FMemory::Memzero(EchoL);FMemory::Memzero(EchoR);
        }
        for(int J=0;J<Size;J++) Start(Events[J],Mix);
        int Used=Beds,Live[Channels];
        float ToL[Channels],ToR[Channels],Coeff[Channels];
        for(int J=0;J<Channels;++J)
        {
            auto& V=Pool[J];
            if(!V.Priority)continue;
            const FEvent& D=V.Data;
            if(Alert(D.Type) && (Mix.Level==0 || Mix.Paused)){V.Priority=0;continue;}
            float Pan=0, Gain=D.Gain*GainFor(D.Type)*(Alert(D.Type)?1.f:Mix.Effects);
            float Lp=1.f;
            if(D.World)
            {
                FVector Dir=D.At-Mix.Eye;
                const double Dist=Dir.Size();
                Dir/=FMath::Max(1.,Dist);
                Pan=.94f*float(Dir|Mix.Right);
                Gain/=1.f+FMath::Square(float(Dist)/(Foot(D.Type)?1320.f:1810.f));
                if(D.Blocked){Lp=.16f; Gain*=.52f;}
                if((Dir|Mix.Front)<-.2){Lp*=.7f;Gain*=.87f;}
                if(Dir.Z>.55){Lp*=.84f;Gain*=1.08f;}
            }
            if(!Alert(D.Type) && !Impact(D.Type)) Lp*=1.f-Mix.Depth*(D.World?.81f:.28f);
            Coeff[J]=Lp;
            ToL[J]=Gain*FMath::Sqrt(1.f-Pan);
            ToR[J]=Gain*FMath::Sqrt(1.f+Pan);
            Live[Used++-Beds]=J;
        }
        if(Used>Peak.Load()) Peak.Store(Used);
        Block.SetNumUninitialized(Samples);
        float LTarget[Beds],RTarget[Beds];
        for(int J=0;J<Beds;J++)
        {
            LTarget[J]=Mix.Volume[J]*FMath::Sqrt(1.f-Mix.Pan[J]);
            RTarget[J]=Mix.Volume[J]*FMath::Sqrt(1.f+Mix.Pan[J]);
        }
        for(int I=0;I<Samples/2;++I)
        {
            float L=0,R=0,SendL=0,SendR=0;
            Smooth(Drown,Mix.Depth,.00045f);
            Smooth(Cover,Mix.Send,.00065f);
            Smooth(AlertGain,Mix.Level,.006f);
            float Pump=Duck>0?.501187f:1.f;
            if(Duck>0)--Duck;
            // Leave room for the siren, then recover without a gain step.
            const float Focus=Smooth(FocusGain,Duck>0?.68f:1.f,Duck>0?.0023f:.00017f);
            Stress*=.99978f;
            for(int J=0;J<Beds;J++)
            {
                FStem& S=Sources[J];
                const float NL=Smooth(S.L,LTarget[J],.00052f),NR=Smooth(S.R,RTarget[J],.00052f);
                if(NL+NR<.00005f) continue;
                float W=Noise();
                const float H=Smooth(S.Low,W,.159f),B=Smooth(S.Slow,W,.014f);
                double t=Clock+J*11.9;
                float M=0;
                if(J<2)
                {
                    const double h=J==0?49.7:62.1;
                    float Sweep=.79f+.21f*Wave(t,2.38+J*.36);
                    M=(Wave(t,h)*.17f+Wave(t,h*2.017)*.093f+Wave(t,h*3.98)*.032f+B*2.24f)*Sweep;
                    M+=.092f*H+.072f*Wave(t,h*1.023);
                }
                else if(J==2)
                {
                    float T=.54f+.29f*Wave(t,.182)+.18f*Wave(t,.062);
                    M=(1.68f*B+.41f*H+.082f*W)*T;
                }
                else if(J==3) M=(2.2f*B+.081f*H)*(.81f+.2f*Wave(t,.113)+.14f*Wave(t,.267));
                else
                {
                    float Surge=.69f+.18f*Wave(t,.56)+.11f*Wave(t,1.31);
                    M=Surge*(B*1.84f+H*.55f+.065f*W+.064f*Wave(t,172.5+J*8.6));
                    const float Drain=(B*2.7f+.18f*H+.104f*Wave(t,96.+J*1.7))*
                        (.69f+.26f*Wave(t,2.4)+.14f*Wave(t,5.03));
                    M=FMath::Lerp(M,Drain,Mix.Drain);
                }
                M=Smooth(S.Soft,M,Mix.LP[J]*(1.f-.86f*Drown));
                float Deck=Smooth(S.Wash,J==2||J==3?1.f:Pump,.005f);
                M*=Deck*Mix.Atmos*(1.f-.48f*Drown)*(1.f-.36f*Stress);
                L+=M*NL; R+=M*NR;
            }
            for(int J=0;J<Used-Beds;++J)
            {
                int Index=Live[J];auto& V=Pool[Index];
                if(!V.Priority)continue;
                int N=V.Data.Type;
                const auto& A=Bank[N];
                int At=int(V.Cursor);
                if(At+1>=A.Num()){V.Priority=0;continue;}
                float Sample=Smooth(V.Low,FMath::Lerp(A[At],A[At+1],V.Cursor-At),Coeff[Index]);
                V.Cursor+=V.Pitch;
                if(Alert(N)) Sample*=AlertGain*(1.f-.24f*Stress);
                else if(!Impact(N))
                {
                    if(N>=PrilivSignal::Select || N==23 || N==20) Sample*=Focus*(1.f-.50f*Stress);
                    else if(V.Data.World && !Foot(N)) Sample*=(.55f+.45f*Focus)*(1.f-.18f*Stress);
                }
                float SL=Sample*Smooth(V.L,ToL[Index],.038f),SR=Sample*Smooth(V.R,ToR[Index],.038f);
                L+=SL;R+=SR;
                if(V.Data.World || Foot(N) || N==2 || (N>=7 && N<=10))
                {SendL+=SL; SendR+=SR;}
            }
            float EL=EchoL[(Delay-1291)&8191]+.53f*EchoR[(Delay-3137)&8191];
            float ER=EchoR[(Delay-1567)&8191]+.53f*EchoL[(Delay-3457)&8191];
            EchoL[Delay]=SendL+.24f*ER;EchoR[Delay]=SendR+.24f*EL;
            Delay=(Delay+1)&8191;
            float Rev=Cover*.23f*(1.f-.62f*Drown);
            L+=Rev*EL;R+=Rev*ER;
            float Amp=FMath::Max(FMath::Abs(L),FMath::Abs(R))*1.37f;
            float Trim=1.37f;
            if(Amp>.64f) Trim*= (.64f+.255f*(Amp-.64f)/(Amp-.385f))/Amp;
            Trim*=Mix.Master;
            Block[2*I]=int16(L*Trim*32760.f); Block[2*I+1]=int16(R*Trim*32760.f);
            Clock+=1./Rate;
        }
        if(Samples&1) Block.Last()=0;
        if(Output)Output->QueueAudio(reinterpret_cast<const uint8*>(Block.GetData()),Samples*sizeof(int16));
        ++Buffers;
    }
};

// Captures only the game world's UE main submix. No OS loopback, microphone
// or other application. Pre-allocate the bounded take before registration.
class FTake final:public ISubmixBufferListener
{
public:
    FCriticalSection Mutex;
    TArray<int16> PCM;
    int Hz=0, Layout=0,Clipped=0;
    float MaxPeak=0;
    bool Recording;
    int64 Counted=0;
    explicit FTake(bool Capture): Recording(Capture){if(Capture) PCM.Reserve(2*48000*50);}
    virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Data,int32 Count,int32 Ch,int32 Fs,double) override
    {
        if(Ch<1 || Fs<=0) return;
        FScopeLock Guard(&Mutex);
        if(!Hz){Hz=Fs;Layout=Ch;}
        if(Fs!=Hz || Layout!=Ch || (Recording && PCM.Num()+Count*2/Ch>PCM.Max()))return;
        Counted+=Count/Ch;
        for(int I=0;I+Ch<=Count;I+=Ch)
            for(int J=0;J<2;++J)
            {
                float S=Data[I+FMath::Min(Ch-1,J)];
                MaxPeak=FMath::Max(MaxPeak,FMath::Abs(S));
                Clipped+=FMath::Abs(S)>=1.f;
                if(Recording)PCM.Add(int16(FMath::Clamp(S,-1.f,1.f)*32767.f));
            }
    }
    void Save()
    {
        FScopeLock Guard(&Mutex);
        UE_LOG(LogTemp,Display,TEXT("SOUND bus frames=%lld rate=%d channels=%d peak=%.6f clipped=%d"),Counted,Hz,Layout,MaxPeak,Clipped);
        if(!Recording)return;
        if(!PCM.Num()){UE_LOG(LogTemp,Warning,TEXT("SOUND no submix samples"));return;}
        TArray<uint8> W;
        int32 Size=PCM.Num()*2;
        uint32 Head[]={0x46464952u,uint32(36+Size),0x45564157u,0x20746d66u,16,0x00020001u,
                      uint32(Hz),uint32(4*Hz),0x00100004u,0x61746164u,uint32(Size)};
        W.Append((uint8*)Head,sizeof(Head));W.Append((uint8*)PCM.GetData(),Size);
        auto Dir=FPaths::ProjectSavedDir()/TEXT("Poslech");
        IFileManager::Get().MakeDirectory(*Dir,true);
        const auto File=Dir/(TEXT("Mix-")+FGuid::NewGuid().ToString()+TEXT(".wav"));
        bool Ok=FFileHelper::SaveArrayToFile(W,*File);
        UE_LOG(LogTemp,Display,TEXT("SOUND wav=%d channels=%d rate=%d seconds=%.3f peak=%.6f clipped=%d"),Ok,Layout,Hz,PCM.Num()/(2.*Hz),MaxPeak,Clipped);
    }
};
}

using namespace Inlet;

class FPlantAudio
{
public:
    TSharedPtr<FEngineSound,ESPMode::ThreadSafe> Stream=MakeShared<FEngineSound,ESPMode::ThreadSafe>();
    TSharedPtr<FTake,ESPMode::ThreadSafe> Take;
    double Poll=0,NextStats=0,Retry=0;
    int Trace=0;
    uint32 Generation=0;
    bool Stats=false,Started=false,Fallback=false,Quiet=false;
    Inlet::FListener Scene;
    bool Wall(ARunner& R,FVector To)
    {
        auto Eye=R.GetActorLocation()+FVector(0,0,R.T.Eye);
        return R.GetWorld()->LineTraceTestByChannel(Eye,To,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(PrilivSound),false,&R));
    }

    void Update(ARunner& R,double Dt)
    {
        auto* D=R.Duel.Get();
        auto& M=Scene;
        if(!Started)
        {
            Started=true;
            const auto* Args=FCommandLine::Get();
            Stats=R.AudioTest || FParse::Param(Args,TEXT("SoundStats"));
            Quiet=FParse::Param(Args,TEXT("NoPlantBed"));
            Fallback=R.AudioTest && FParse::Param(Args,TEXT("TestFallback"));
            bool Capture=R.Listen && FParse::Param(Args,TEXT("RecordWalk"));
            if(Capture || Stats)
            {
                if(auto Dev=R.GetWorld()->GetAudioDevice())
                {
                    Take=MakeShared<FTake,ESPMode::ThreadSafe>(Capture);
                    Dev->RegisterSubmixBufferListener(Take.ToSharedRef(),Dev->GetMainSubmixObject());
                }
            }
        }
        Retry-=Dt;
        if(Retry<=0 && (R.Voices.IsEmpty() || !IsValid(R.Voices[0]) || !R.Voices[0]->IsPlaying()))
        {
            Retry=1.; R.Voices.Reset();
            auto* Wave=NewObject<USoundWaveProcedural>(&R);
            Wave->SetSampleRate(Rate);
            Wave->NumChannels=2;
            Wave->Duration=INDEFINITELY_LOOPING_DURATION;
            Wave->SoundGroup=SOUNDGROUP_Effects;
            Wave->OnSoundWaveProceduralUnderflow.BindLambda([Bus=Stream](USoundWaveProcedural* W,int32 Samples)
            {Bus->Render(W,Samples);});
            if(auto* Voice=UGameplayStatics::SpawnSound2D(&R,Wave))R.Voices.Add(Voice);
            UE_LOG(LogTemp,Display,TEXT("SOUND stereo start voices=%d"),R.Voices.Num());
        }
        M.Eye=R.GetActorLocation()+FVector(0,0,R.T.Eye);
        M.Right=R.Look.RotateVector(FVector::RightVector);
        M.Front=R.Look.Vector();
        M.Level=R.WarningLevel*.1f;
        M.Master=R.Prefs.Master*.1f; M.Effects=R.Prefs.Effects*.1f;
        M.Depth=D?float(D->Immersion):0;
        M.Paused=D && D->State.Frozen();
        M.Atmos=Quiet?0.f:R.InMenu()?.39f:M.Paused?.43f:1.f;
        M.Atmos*=R.Prefs.Surround*.1f;
        uint32 G=D?HashCombineFast(D->State.Session,D->State.Round):0;
        if(G!=Generation){Poll=0;Generation=G;}
        M.Generation=G;
        Poll-=Dt;
        if(Poll<=0)
        {
            Poll=.04;
            // Physical bridge slab and the two 50% grades. A vertical trace
            // excludes open sky and avoids a reverb boundary on the upper deck.
            M.Send=(M.Eye.Y>4200 && M.Eye.Y<5000 && M.Eye.Z<765 &&
                Wall(R,M.Eye+FVector(0,0,810)))?1.f:0.f;
            const FVector Points[Beds]={{-2800,2986,955},{-2800,4214,1180},
               {-5525,3430,610},{-200,5550,1310},{-1900,1802,117},{-3700,5398,117}};
            float Flow=0;M.Drain=0;
            if(D && D->State.Cycle)
            {
                int Step=D->Basin.Step(D->Forecast());
                float x=(Step-D->Basin.Boundary[1])/60.f;
                float y=(Step-D->Basin.Boundary[3])/60.f;
                if(x>=-1.f && x<10.f) Flow=FMath::Min(1.f,(x+1)*.44f)*FMath::Min(1.f,10.f-x);
                M.Drain=FMath::Clamp(y*2,0.f,1.f);
                if(y>=0.f) Flow=.95f*FMath::Min(1.f,y*2)*FMath::Min(1.f,10.f-y);
            }
            const float Radius[]={1540,1520,3150,4200,1220,1220};
            const float Gain[]={.126f,.098f,.14f,.082f,.063f+.285f*Flow,.063f+.285f*Flow};
            for(int I=0;I<Beds;++I)
            {
                FVector V=Points[I]-M.Eye;
                const double Dist=V.Size();
                M.Volume[I]=0;
                if(Dist>=Radius[I]*3.6) continue;
                bool Blocked=Wall(R,Points[I]);++Trace;
                M.Volume[I]=Gain[I]*FMath::Clamp(3.6f-float(Dist)/Radius[I],0.f,1.f)*
                    (Blocked?.51f:1.f)/(1.f+FMath::Square(float(Dist)/Radius[I]));
                M.LP[I]=Blocked?.065f:.89f;
                M.Pan[I]=float(V.GetSafeNormal()|M.Right)*.76f;
            }
        }
        {FScopeLock Guard(&Stream->Gate); Stream->Next=M;}
        if(Stats && (NextStats-=Dt)<=0.)
        {
            NextStats=5.;
            UE_LOG(LogTemp,Display,TEXT("SOUND blocks=%d peakVoices=%d rejected=%d replaced=%d probes=%d depth=%.2f room=%.1f alert=%.1f"),
                Stream->Buffers.Load(),Stream->Peak.Load(),Stream->Rejected.Load(),Stream->Stolen.Load(),Trace,M.Depth,M.Send,M.Level);
            Trace=0;
        }
    }

    void Emit(ARunner& R,int Type,FVector From,bool World,float Gain)
    {
        if(!R.Prefs.Master || Type<0 || Type>=Kinds || (Alert(Type) && !R.WarningLevel))return;
        if((Type==25 || Type==26 || Type==Late) && (Fallback || Stream->Bank[Type].IsEmpty()))
            Type=Spare;
        if(Alert(Type) && R.Voices.IsEmpty())
        {
            // Independent, short mono emergency source for a failed stereo voice.
            auto* W=NewObject<USoundWaveProcedural>(&R);
            W->SetSampleRate(Rate);W->NumChannels=1;W->Duration=INDEFINITELY_LOOPING_DURATION;
            TArray<int16> Tone;
            for(float S:Stream->Bank[Spare])Tone.Add(int16(25000*S));
            W->QueueAudio((uint8*)Tone.GetData(),Tone.Num()*2);
            if(auto* A=UGameplayStatics::SpawnSound2D(&R,W,R.WarningLevel*R.Prefs.Master*.01f))A->StopDelayed(.37f);
            return;
        }
        if(World && FVector::DistSquared(R.GetActorLocation(),From)>FMath::Square(Foot(Type)?3600.:6600.))return;
        const bool Blocked=World && Wall(R,From);
        Stream->Queue({From,Type,Gain,World,Blocked});
        if(R.AudioTest)
        {
            auto V=From-Scene.Eye;
            UE_LOG(LogTemp,Display,TEXT("SOUND event=%d world=%d shadow=%d pan=%.3f dist=%.1f"),Type,World,Blocked,
                World?(V.GetSafeNormal()|Scene.Right):0.,World?V.Size():0.);
        }
    }
};

void ARunner::AudioFrame(float Dt)
{
    if(Checking || ViewShot || (Duel && Duel->Silent) || !GetWorld()->AllowAudioPlayback())return;
    if(!SoundStage)
    {
        if(!FApp::CanEverRender() || !GEngine || !GEngine->UseSound() || !GetWorld()->GetAudioDevice()) return;
        SoundStage=MakeShared<FPlantAudio>();
    }
    SoundStage->Update(*this,Dt);
}
void ARunner::WorldTone(int Type,FVector Point,float Gain)
{
    if(Checking || ViewShot || (Duel && Duel->Silent) || !GetWorld()->AllowAudioPlayback())return;
    if(!SoundStage)AudioFrame(0);
    if(SoundStage)SoundStage->Emit(*this,Type,Point,true,Gain);
}
void ARunner::Tone(int32 Type,bool Presented)
{
    if(Checking || ViewShot || (Duel && Duel->Silent) || !GetWorld()->AllowAudioPlayback())return;
    if(Type==0 || Type==3 || Type==4)
    {
        // Networked gait and landings come from the single presented trajectory.
        if(Duel && !Presented)return;
        if(!Duel && Feet().Z>410)Type=Type==0?Steel:DeckLand;
    }
    if(!SoundStage)AudioFrame(0);
    if(SoundStage)SoundStage->Emit(*this,Type,FVector::ZeroVector,false,1.f);
}
void ARunner::AudioEnd()
{
    if(SoundStage)
    {
        auto& Bus=*SoundStage->Stream;
        UE_LOG(LogTemp,Display,TEXT("SOUND end blocks=%d peakVoices=%d rejected=%d replaced=%d"),
            Bus.Buffers.Load(),Bus.Peak.Load(),Bus.Rejected.Load(),Bus.Stolen.Load());
        if(auto Take=SoundStage->Take)
        {
            if(auto Dev=GetWorld()->GetAudioDevice())
                Dev->UnregisterSubmixBufferListener(Take.ToSharedRef(),Dev->GetMainSubmixObject());
            Take->Save();
        }
    }
    for(auto& Voice:Voices) if(IsValid(Voice)) Voice->Stop();
    Voices.Reset();SoundStage.Reset();
}

void ARunner::AudioCheck()
{
    auto Mixer=MakeUnique<Inlet::FEngineSound>();
    Inlet::FListener Mix;
    Tide::FBasin Basin;Basin.Load();
    FSoundEdges E;
    int Pass=0,Errors=0;
    auto Test=[&](bool Ok,const TCHAR* Caption)
    {
        if(Ok){++Pass;return;}
        ++Errors;
        UE_LOG(LogTemp,Error,TEXT("SOUND check failed %s"),Caption);
    };
    auto Latch=[&](int Tick,bool On=true){return E.Advance(Basin,1,1,Tick,On);};
    Test(!Latch(3299) && Latch(3300)==25 && !Latch(3299) && !Latch(3301),TEXT("rewind"));
    Test(!Latch(3570,false) && !Latch(3569) && Latch(3570)==26 && !Latch(3510) && !Latch(3571),TEXT("pause"));
    Test(!Latch(3600) && !Latch(3301) && !Latch(10499) && Latch(10500)==25,TEXT("cycle"));
    Test(E.Advance(Basin,1,2,3400,true)==35 && E.Advance(Basin,1,2,3570,true)==0,TEXT("late"));
    Test(E.Advance(Basin,2,1,3300,true)==25,TEXT("session"));
    Test(!E.Eyes(false,3.) && E.Eyes(false,3.01) && E.Eyes(true,-3.) && !E.Eyes(true,-3.01),TEXT("eyes"));
    auto Play=[&](int K){Mixer->Start({FVector::ZeroVector,K,1,true,false},Mix);};
    Mix.Level=0; Play(25);Play(36);
    Test(!Mixer->Pool[0].Priority && !Mixer->Duck,TEXT("mute including backup"));
    Mix.Level=1;
    for(int I=0;I<70;++I)Play(7);
    Test(Mixer->Pool[21].Priority==3 && !Mixer->Pool[22].Priority,TEXT("four seats"));
    Play(25);Play(11);Play(12);Play(27);
    for(int I=0;I<60;++I)Play(23);
    Test(Mixer->Duck==38400 && Mixer->Pool[22].Data.Type==25 && Mixer->Pool[23].Data.Type==11 &&
        Mixer->Pool[24].Data.Type==12 && Mixer->Pool[25].Data.Type==27,TEXT("priorities"));
    Test(Mixer->Rejected.Load()==60 && Mixer->Stolen.Load()==48,TEXT("bounded pool"));
    UE_LOG(LogTemp,Display,TEXT("SOUND checks=%d errors=%d"),Pass,Errors);
#if !UE_BUILD_SHIPPING
    if(!FParse::Param(FCommandLine::Get(),TEXT("NoSound")))return;
    Pass=Errors=0;
    namespace Sig=PrilivSignal;
    Tide::FState Prev,Now;
    Prev.Session=Now.Session=4;Prev.Tick=155;Now.Tick=156;
    Prev.Phase=Tide::Countdown;Now.Phase=Tide::Locked;Now.Remaining=180;
    auto Changed=[&](){return Sig::Change(Prev,Now,true);};
    Test(Changed()==Sig::Pulse && Sig::Change(Prev,Now,false)==Sig::None,TEXT("arm versus join"));
    Prev=Now;++Now.Tick;--Now.Remaining;
    Test(Changed()==Sig::None,TEXT("one pulse"));
    Now.Remaining=120;
    Test(Changed()==Sig::Pulse,TEXT("second"));
    Prev=Now;Now.Remaining=60;
    Test(Changed()==Sig::None,TEXT("old tick"));
    ++Now.Tick;
    Test(Changed()==Sig::Pulse,TEXT("final"));
    Now.Phase=Tide::Play;
    Test(Changed()==Sig::Gate,TEXT("play"));
    Prev.Phase=Tide::Resuming;
    Test(Changed()==Sig::Continue,TEXT("resume"));
    Prev.Phase=Tide::Play; Now.Phase=Tide::Extra;
    Test(Changed()==Sig::Overtime,TEXT("extra"));
    Now.Phase=Tide::Results;Now.Finalists=3;
    Now.Winners=1; Test(Changed()==Sig::Win,TEXT("first"));
    Now.Winners=2; Test(Changed()==Sig::Loss,TEXT("second place"));
    Now.Winners=3; Test(Changed()==Sig::Draw,TEXT("shared"));
    Now.Finalists=255;Now.Winners=126;Now.Slot=7;
    Test(Changed()==Sig::Loss,TEXT("six tied leaders, eighth loses"));
    Now.Slot=2;
    Test(Changed()==Sig::Draw,TEXT("six tied leaders, second shares"));
    Now.Slot=0;Now.Winners=3;
    Now.Teams=true;Now.Points[0]=10;
    Test(Changed()==Sig::Win,TEXT("two on one side"));
    Now.Points[1]=10;
    Test(Changed()==Sig::Draw,TEXT("teams equal"));
    Now.Cancelled=true;
    Test(Changed()==Sig::Stop,TEXT("cancelled"));
    Prev.Phase=Tide::Results;
    Test(Changed()==Sig::None,TEXT("no repeat"));

    // Exercise the real bus offline. Render never opens an audio device.
    auto& Bus=*Mixer;
    auto& M=Bus.Next;
    auto Clean=[&]()
    {
        const uint32 Generation=M.Generation+1;
        M=Inlet::FListener{}; M.Generation=Generation;
        Bus.Render(nullptr,128);
    };
    struct FLevel { double L=0,R=0,Mono=0; int Max=0; };
    auto Measure=[&](int Blocks)
    {
        FLevel A;
        for(int I=0;I<Blocks;++I)
        {
            Bus.Render(nullptr,1920);
            for(int J=0;J<Bus.Block.Num();J+=2)
            {
                const double L=Bus.Block[J],Rt=Bus.Block[J+1];
                A.L+=L*L; A.R+=Rt*Rt; A.Mono+=.25*(L+Rt)*(L+Rt);
                A.Max=FMath::Max(A.Max,int(FMath::Max(fabs(L),fabs(Rt))));
            }
        }
        return A;
    };
    TSet<uint32> Variants;
    for(int N=Sig::Select;N<Sig::Count;++N)
    {
        Clean();Bus.Queue({FVector::ZeroVector,N});
        const auto Sample=Measure(60);
        Test(Sample.Max>800 && Sample.Max<25000 && Sample.Mono==Sample.L,TEXT("mono cue"));
        Variants.Add(FCrc::MemCrc32(Bus.Bank[N].GetData(),Bus.Bank[N].Num()*sizeof(float)));
    }
    Test(Variants.Num()==Sig::Count-Sig::Select,TEXT("unique"));
    auto ListenAt=[&](int Side,bool Behind)
    {
        Clean();M.Right=FVector(0,Side,0);
        Bus.Queue({FVector(110,510,0),7,1,true,Behind});
        return Measure(16);
    };
    const auto Right=ListenAt(1,false),Left=ListenAt(-1,false),Behind=ListenAt(1,true);
    Test(Right.R>Right.L*5 && Right.R==Left.L && Right.L==Left.R,TEXT("rotation"));
    Test(Behind.Mono>0 && Behind.Mono<.30*Right.Mono,TEXT("occlusion"));
    Clean();M.Effects=0;Bus.Queue({FVector::ZeroVector,Sig::Gate});
    Test(!Measure(10).Max,TEXT("effects mute"));
    Bus.Queue({FVector::ZeroVector,25});
    Test(Measure(30).Max>1000,TEXT("independent alarm"));
    Clean();M.Master=0;Bus.Queue({FVector::ZeroVector,Sig::Gate});Bus.Queue({FVector::ZeroVector,25});
    Test(!Measure(25).Max,TEXT("master mute"));
    Clean();M.Level=0; Bus.Queue({FVector::ZeroVector,25});
    Test(!Measure(10).Max,TEXT("alert mute"));
    Clean();for(int J=0;J<22;++J)Bus.Queue({FVector(100,50,0),7,1,true});
    for(int N:{25,27,11,12})Bus.Queue({FVector::ZeroVector,N});
    const auto Stress=Measure(40);
    Test(Stress.Max>21000 && Stress.Max<29400 && Bus.Peak.Load()==32,TEXT("headroom"));
    UE_LOG(LogTemp,Display,TEXT("POLISH checks=%d errors=%d cues=%d peak=%d voices=%d ratio=%.3f occluded=%.3f"),
        Pass,Errors,Variants.Num(),Stress.Max,Bus.Peak.Load(),sqrt(Right.R/Right.L),sqrt(Behind.Mono/Right.Mono));
#endif
}
