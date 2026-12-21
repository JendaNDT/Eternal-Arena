#include "Practice.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"

namespace
{
constexpr int SampleRate=32000;
// Separate filtered-noise, resonator and swept-sine voices. No samples on disk.
void Synthesize(USoundWaveProcedural* Wave,int Kind,double Height,double Gain)
{
    const double Duration=Kind==6?2.:Kind==2?.59:Kind==0?.14:.29;
    TArray<int16> Samples;
    Samples.Reserve(int(Duration*SampleRate));
    FRandomStream Noise(158+Kind);
    double Low=0, Slow=0;
    for(int I=0;I<int(Duration*SampleRate);I++)
    {
        const double t=double(I)/SampleRate;
        const double White=Noise.FRandRange(-1,1);
        Low+=.16*(White-Low);
        Slow+=.008*(White-Slow);
        const double A=t*2*UE_PI;
        double V=0;
        switch(Kind)
        {
        case 0:
            V=(.46*sin(A*(119-180*t))+.88*Low)*exp(-32*t);
            if (Height>760) V+=.28*sin(A*1730)*exp(-29*t);
            else if (Height<25) V+=.8*Slow*sin(A*540);
            break;
        case 1: V=exp(-12*t)*(.32*sin(A*(200+790*t))+1.6*Low); break;
        case 2: V=.88*sin(A*(107-77*t))*exp(-5*t)+Low*2.7*exp(-7*t)+.18*sin(A*(386+220*t))*exp(-7*t); break;
        case 3: case 4:
            V=(.9*sin(A*(87-88*t))+Low*1.35)*exp(-19*t)*(Kind==3?.6:1.);
            if (Height>760) V+=.25*sin(A*726)*exp(-16*t);
            break;
        case 5: V=.45*sin(A*144)*exp(-20*t)+.34*sin(A*310)*exp(-80*t); break;
        default:
            V=(.13*sin(A*53)+.07*sin(A*109)+Slow*2.1+.08*Low)*(.85+.15*sin(A*.5));
        }
        const double Fade=FMath::Min(1.,FMath::Min(t,Duration-t)*(Kind==6?12.:500.));
        Samples.Add(int16(FMath::Clamp(V*Gain*Fade,-1.,1.)*31000));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2);
}

USoundWaveProcedural* Waveform(UObject* Owner)
{
    auto* W=NewObject<USoundWaveProcedural>(Owner);
    W->SetSampleRate(SampleRate);
    W->NumChannels=1;
    W->Duration=INDEFINITELY_LOOPING_DURATION;
    W->SoundGroup=SOUNDGROUP_Effects;
    return W;
}
}

void ARunner::Tone(int32 Type)
{
    if (Checking || ViewShot || !GetWorld()->AllowAudioPlayback()) return;
    auto* W=Waveform(this);
    Synthesize(W,Type,Feet().Z,Type==0?.35:.51);
    if(auto* Voice=UGameplayStatics::SpawnSound2D(this,W))
        Voice->StopDelayed(Type==2?.64f:.34f);
}

void ARunner::AudioFrame(float Dt)
{
    if (!GetWorld()->AllowAudioPlayback()) return;
    if (!Voices.Num())
    {
        auto* W=Waveform(this);
        Synthesize(W,6,0,1);
        auto* Voice=UGameplayStatics::SpawnSound2D(this,W,.08f);
        if(Voice) Voices.Add(Voice);
    }
    if (!Voices.IsEmpty() && IsValid(Voices[0]))
    {
        auto* W=Cast<USoundWaveProcedural>(Voices[0]->GetSound());
        if (W && W->GetAvailableAudioByteCount()<SampleRate) Synthesize(W,6,0,1);
        const double Sea=FMath::Clamp((-Pos.X-3300)/2300.,0.,1.);
        const double Pit=FMath::Clamp((420-Feet().Z)/420.,0.,1.);
        Voices[0]->SetVolumeMultiplier((.07+.10*Sea+.075*Pit)*(Clock<Locked?.32:1.));
    }
}

void AFlowHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* R=Cast<ARunner>(GetOwningPawn());
    if (!R || !R->Plant || !Canvas) return;
    const float K=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    if (K<.01f) return;
    const float W=Canvas->SizeX/K,H=Canvas->SizeY/K,CX=W/2,CY=H/2;
    using Color=FLinearColor;
    const Color Panel(.005f,.017f,.031f,.89f),Aqua(.22f,.97f,.91f),White(.94f,.99f,1),
          Orange(1,.51f,.12f),Muted(.60f,.78f,.85f),Shade(.002f,.005f,.009f,.84f);
    auto Box=[&](float x,float y,float w,float h,Color c){DrawRect(c,x*K,y*K,w*K,h*K);};
    auto Text=[&](const FString& S,float x,float y,float Size,Color c,float Anchor=0.f)
    {
        const int PointSize=FMath::Max(9,FMath::RoundToInt(Size*K*.59f));
        const FSlateFontInfo Style(GEngine->GetLargeFont(),PointSize);
        struct FLabel : public FCanvasTextItem
        {
            using FCanvasTextItem::FCanvasTextItem;
            using FCanvasTextItem::GetTextSize;
        };
        FLabel Item(FVector2D(x*K,y*K),FText::FromString(S),Style,c);
        Item.Position.X-=Anchor*Item.GetTextSize(1.f).X;
        Canvas->DrawItem(Item);
    };
    auto Line=[&](float x,float y,float u,float v,float Width,Color c)
        { DrawLine(x*K,y*K,u*K,v*K,c,Width*K); };

    static const TCHAR* Names[]={TEXT("Rozběh"),TEXT("Skok na rovině"),TEXT("R1  /  8 m/s"),
        TEXT("R1  /  11 m/s"),TEXT("Řetězení"),TEXT("Píst od W1"),TEXT("Odraz na ochoz"),
        TEXT("Okruh jímkou"),TEXT("Přes ochoz")};
    Box(32,28,292,54,Panel); Box(32,28,4,54,Aqua);
    Text(TEXT("PŘÍLIV"),52,41,26,White);
    Box(145,42,1,25,Muted);
    Text(FString::Printf(TEXT("%02d"),R->IndexNow+1),161,44,19,Aqua);
    Text(Names[R->IndexNow],192,44,19,White);
    Box(W-373,28,341,43,Panel);
    Text(TEXT("1–9   start      R   znovu      F1 / H   ovládání"),W-202,39,19,White,.5);
    Box(32,H-117,265,87,Panel);
    const double Velocity=R->Speed.Size2D()/100.;
    Text(FString::Printf(TEXT("%.1f"),Velocity).Replace(TEXT("."),TEXT(",")),48,H-110,48,White);
    Text(TEXT("m/s"),151,H-88,20,Muted);
    Text(R->Grounded?TEXT("ZEM"):TEXT("LET"),278,H-95,20,Aqua,1);
    Box(49,H-51,230,6,Color(.11f,.18f,.22f));
    Box(49,H-51,float(230*Velocity/12),6,Velocity>9.99?Orange:Aqua);
    for(int J=1;J<12;J++) Box(49+230*J/12.f,H-51,2,6,Panel);
    Box(W-282,H-117,250,87,Panel);
    Text(TEXT("PÍST"),W-263,H-108,29,White);
    Text(FString::Printf(TEXT("%02d"),R->Ammo),W-52,H-110,30,Orange,1);
    Text(FString::Printf(TEXT("Zdraví   %d"),R->HP),W-183,H-99,17,Muted);
    Text(R->Ready()?TEXT("Pravé tlačítko   /   odraz"):R->Ammo<2?TEXT("R   /   obnovit nálože"):!R->Grounded?TEXT("Ve vzduchu"):TEXT("Zamiř dolů alespoň 55°"),W-263,H-73,17,R->Ready()?Aqua:Muted);
    for(int I=0;I<4;I++) Box(W-263+54*I,H-47,49,4,I<R->Ammo/2?Orange:Muted*.2f);
    for(int J:{-1,1})
    {
        for(int I=0;I<2;I++)
        {
            Line(CX+J*5,CY,CX+J*12,CY,I?1.8:4,I?White:Shade);
            Line(CX,CY+J*5,CX,CY+J*12,I?1.8:4,I?White:Shade);
        }
        if(R->Ready()) for(int I=0;I<2;I++)
            Line(CX+J*8,CY+18+I*6,CX,CY+23+I*6,2.4f,Orange);
    }
    if(R->Waiting || R->Feedback>0)
    {
        Box(CX-148,CY+40,296,34,Panel);
        Text(R->Waiting?TEXT("Mezerník   /   skok za běhu"):R->Message,CX,CY+46,19,Orange,.5);
    }
    if(R->Detail)
    {
        const auto P=R->Feet();
        Box(32,94,310,127,Panel);
        Text(FString::Printf(TEXT("X  %.2f     Y  %.2f     Z  %.2f"),P.Y/100,-P.X/100,P.Z/100),48,104,19,White);
        Text(FString::Printf(TEXT("Skok   %.2f m     Výška   %.2f m"),R->LastSpan,R->LastHeight),48,131,19,Aqua);
        Text(FString::Printf(TEXT("Sklon   %.1f°    Čas   %.2f s"),R->Look.Pitch,R->Clock),48,158,19,White);
        Text(FString::Printf(TEXT("Odrazy   %d      Dopady   %d"),R->Hops,R->Landings),48,185,19,Muted);
    }
    if (R->Clock<4 && R->IndexNow==0 && !R->Help && !R->ViewShot)
    {
        Box(CX-281,H-77,562,40,Panel);
        Text(TEXT("WASD    běh       Mezerník    skok       7    zkouška odrazu Pístem"),CX,H-68,20,White,.5);
    }
    if (R->Help)
    {
        Box(CX-355,CY-230,710,460,Panel); Box(CX-355,CY-230,710,4,Aqua);
        Text(TEXT("ETERNAL ARENA    /    TRÉNINK"),CX-321,CY-201,29,White);
        const TCHAR* Keys[]={TEXT("W A S D   +   myš"),TEXT("Mezerník"),TEXT("Pravé tlačítko"),TEXT("R   /   Tab"),
            TEXT("1   2   3   4   5"),TEXT("6   7   8   9"),TEXT("L   /   +   −"),TEXT("F1 nebo H   /   Esc")};
        const TCHAR* Values[]={TEXT("Běh a rozhlížení. Ve vzduchu zatáčej."),TEXT("Skok. Drž pro odraz hned po dopadu."),
            TEXT("Píst. Na zemi zamiř alespoň 55° dolů."),TEXT("Vrátit na start   /   zobrazit měření"),
            TEXT("Běh, skok, R1 pomalu, rychle, řetězení"),TEXT("Píst od W1, odraz, jímka, ochoz"),
            TEXT("Trasy na zemi   /   citlivost myši"),TEXT("Nápověda   /   ukončit hraní")};
        for(int I=0;I<8;I++)
        {
            Text(Keys[I],CX-321,CY-141+I*36,22,Aqua);
            Text(Values[I],CX-105,CY-141+I*36,22,White);
        }
        Text(TEXT("Starty 1–9 fungují bez Shiftu i na numerickém bloku s Num Lock."),CX-321,CY+156,19,Muted);
        Text(TEXT("Zkus 7 a pravé tlačítko. Potom leť na ochoz z rozběhu od W1."),CX-321,CY+187,20,Orange);
    }
}
