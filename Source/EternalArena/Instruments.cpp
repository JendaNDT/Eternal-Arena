#include "Practice.h"
#include "Duel.h"
#include "Harbor.h"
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
    const double Duration=Kind==25?.74:Kind==6?2.:Kind==2?.59:Kind==0?.14:.29;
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
        case 7: V=(.5*sin(A*(594-1250*t))+Low*2.7)*exp(-35*t); break;
        case 8: V=.5*sin(A*(358+1650*t))*exp(-9*t)+.21*sin(A*727)*exp(-15*t); break;
        case 9: V=(.8*sin(A*(164-282*t))+Low*1.7)*exp(-12*t); break;
        case 10: V=(Low*2.1+.6*sin(A*(331-488*t)))*exp(-14*t); break;
        case 11: V=(sin(A*1319)+sin(A*1976))*.32*exp(-19*t); break;
        case 12: V=(Low*2.8+.58*sin(A*91))*exp(-16*t); break;
        case 13: V=(.72*sin(A*(103-190*t))+Low*2.6)*exp(-8*t); break;
        case 14: V=.5*(sin(A*495)+sin(A*745))*exp(-10*t); break;
        case 15: V=.54*sin(A*(285-450*t))*exp(-6*t); break;
        case 16: V=(3.3*Low+.8*sin(A*(132-170*t)))*exp(-17*t)+1.4*White*exp(-88*t); break;
        case 17: V=(.5*sin(A*(364-415*t))+.42*sin(A*(438-550*t))+1.7*Low)*exp(-12*t); break;
        case 18: V=.5*sin(A*(1450-2000*t))*exp(-14*t)+.64*sin(A*202)*exp(-28*t); break;
        case 19: V=(.44*sin(A*(640+1780*t))+.7*Low)*exp(-10*t); break;
        case 20: V=.47*sin(A*(523+682*t))*exp(-10*t)+.22*sin(A*1046)*exp(-15*t); break;
        case 21: V=.32*(sin(A*659)+sin(A*988))*exp(-8*t); break;
        case 22: V=(Low+.47*sin(A*274)+.24*sin(A*802))*exp(-14*t); break;
        case 23: V=.23*(sin(A*1245)+sin(A*1661))*exp(-17*t); break;
        case 25:
        {
            const double LocalTime=t<.36?t:t-.36;
            V=LocalTime<.28?(.5*sin(A*(t<.36?660:880))+.13*sin(A*1320))*sin(UE_PI*LocalTime/.28):0;
            break;
        }
        case 26: V=.44*sin(A*1100)*exp(-9*t); break;
        case 27: V=(.48*sin(A*128)+Low*2.7)*exp(-15*t); break;
        case 28: V=Low*.34*sin(UE_PI*t/.29); break;
        case 24: V=.4*sin(A*(514-585*t))*exp(-7*t)+.35*sin(A*288)*exp(-11*t); break;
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
    if ((Duel && Duel->Silent) || Checking || ViewShot || !GetWorld()->AllowAudioPlayback()) return;
    auto* W=Waveform(this);
    Synthesize(W,Type,Feet().Z,Type==0?.35:.51);
    if(auto* Voice=UGameplayStatics::SpawnSound2D(this,W))
        Voice->StopDelayed(Type==25?.79f:Type==2?.64f:.34f);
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
        Voices[0]->SetVolumeMultiplier((.07+.10*Sea+.075*Pit)*((Clock<Locked || (Duel && Duel->DuckAmbience()))?.32:1.));
    }
}

void AFlowHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* R=Cast<ARunner>(GetOwningPawn());
    if (!R || !R->Plant || !Canvas) return;
#if !UE_BUILD_SHIPPING
    if (R->Duel && R->Duel->Survey) return;
    if (!R->Duel && (R->ViewShot==7 || R->ViewShot==8)) return;
#endif
    if (R->InMenu()) { R->Menu->Paint(*this,*Canvas); return; }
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

    if (R->Duel)
    {
        const FDuel& D=*R->Duel;
        const auto& P=D.Local;
        const auto& S=D.State;
        const int Time=(S.Remaining+59)/60;
        const bool End=S.Phase==Tide::Results;
        TArray<int> Rows;
        int Best=MIN_int32;
        for (int I=0;I<Tide::Seats;++I) if (S.P[I].Number && (End?(S.Finalists&(1u<<I))!=0:!S.P[I].Waiting))
        {
            Rows.Add(I);
            if (I!=D.Me && (End || S.P[I].Active)) Best=FMath::Max(Best,S.P[I].Score);
        }
        Rows.Sort([&](int A,int B)
        {
            const auto& Left=S.P[A]; const auto& Right=S.P[B];
            if (S.Teams && Left.Team!=Right.Team) return Left.Team<Right.Team;
            if (!End && Left.Active!=Right.Active) return Left.Active>Right.Active;
            if (Left.Score!=Right.Score) return Left.Score>Right.Score;
            if (Left.Deaths!=Right.Deaths) return Left.Deaths<Right.Deaths;
            return Left.Number<Right.Number;
        });
        const Color Red(1,.17f,.12f), Coral(1,.32f,.22f);
        auto Label=[](const Tide::FPlayer& V)
        {
            return V.Bot?FString::Printf(TEXT("Bot %02u   •   úr. %d"),V.Number,int(V.Bot)):
                FString::Printf(TEXT("Hráč %02u"),V.Number);
        };
        const Color TideBlue(.14f,.73f,1.f), FireOrange(1,.37f,.09f);
        const auto Own=P.Team==1?TideBlue:FireOrange;
        if (D.Server) return;
        auto Pill=[&](const FString& S,float Y,Color Ink,float Width=400)
        {
            Box(CX-Width/2,Y,Width,42,Panel);
            Text(S,CX,Y+9,21,Ink,.5);
        };
        if (!P.Active)
        {
            Box(0,0,W,H,Shade);
            Pill(D.Status,CY-25,Aqua,720);
            Pill(TEXT("PŘÍLIV    •    Esc    zpět"),CY+24,White,490);
            return;
        }
        const int Wet=D.WaterDepth(P.Pos,D.Forecast());
        if (S.Cycle && Wet>1600 && P.Alive())
        {
            Box(0,0,W,H,Color(.005f,.17f,.17f,.25f));
            for (int I=0;I<6;++I)
            {
                const float B=I*14;
                const Color Edge(0,.15f,.14f,.22f-.03f*I);
                Box(B,0,14,H,Edge); Box(W-B-14,0,14,H,Edge);
            }
        }
        Box(30,26,252,52,Panel); Box(30,26,5,52,S.Teams?Own:Aqua);
        Text(S.Teams?(P.Team==1?TEXT("VLNA"):TEXT("ŽÁR")):TEXT("PŘÍLIV"),50,38,26,S.Teams?Own:White);
        Text(FString::Printf(TEXT("HRÁČ   %02d"),P.Number),259,42,18,S.Teams?Own:Aqua,1);
        Box(CX-209,24,418,67,Panel);
        if (S.Teams)
        {
            for (int J=0;J<2;++J)
            {
                const auto Ink=J?FireOrange:TideBlue;
                float X=CX+(J?145:-145);
                Box(X-61,24,122,3,Ink);
                Text(FString::FromInt(S.Points[J]),X,27,34,Ink,.5);
                Text(J?(P.Team==2?TEXT("ŽÁR  •  TY"):TEXT("ŽÁR")):
                       (P.Team==1?TEXT("VLNA  •  TY"):TEXT("VLNA")),X,67,16,Ink,.5);
            }
        }
        else
        {
        Box(CX-209,24,4,67,Aqua); Box(CX+205,24,4,67,Coral);
        Text(FString::FromInt(P.Score),CX-145,27,34,Aqua,.5);
        Text(TEXT("TY"),CX-145,68,15,Muted,.5);
        Text(Best==MIN_int32?TEXT("–"):FString::FromInt(Best),CX+145,27,34,Coral,.5);
        Text(TEXT("SOUPEŘ"),CX+145,68,15,Muted,.5);
        }
        Text(S.Phase==Tide::Warmup?(S.Teams?TEXT("TDM"):TEXT("FFA")):FString::Printf(TEXT("%02d:%02d"),Time/60,Time%60),CX,26,34,White,.5);
        Text(FString::Printf(TEXT("%d / 8    •    CÍL %d"),D.Population(),S.Goal),CX,68,15,Muted,.5);
        Box(W-344,26,314,44,Panel);
        Text(D.Pad?TEXT("A skok   Y zbraň   Start pomoc"):TEXT("Tab  pořadí      H / F1  pomoc"),W-187,38,18,White,.5);
        if (End || (R->Detail && !R->Help))
        {
            const Color Board(.005f,.016f,.029f,.97f);
            float X=CX-405, Y=CY-(118+Rows.Num()*25)+12;
            Box(0,0,W,H,Color(0,0,0,.40f));
            Box(X,Y,810,236+Rows.Num()*50,Board); Box(X,Y,810,4,End?Orange:Aqua);
            FString Title=TEXT("POŘADÍ");
            if (End)
            {
                if (S.Cancelled) Title=TEXT("ZÁPAS PŘERUŠEN");
                else if (S.Teams)
                    Title=S.Points[0]==S.Points[1]?TEXT("REMÍZA"):S.Points[0]>S.Points[1]?TEXT("VÍTĚZÍ VLNA"):TEXT("VÍTĚZÍ ŽÁR");
                else if (S.Winners&(S.Winners-1)) Title=TEXT("SDÍLENÁ VÝHRA");
                else for (int I:Rows) if (S.Winners&(1u<<I)) Title=FString::Printf(TEXT("VÍTĚZ    /    %s"),*Label(S.P[I]));
            }
            Text(Title,X+36,Y+27,36,End?Orange:Aqua);
            if (S.Teams)
            {
                Text(FString::Printf(TEXT("VLNA   %d"),S.Points[0]),X+590,Y+33,26,TideBlue,1);
                Text(FString::Printf(TEXT("ŽÁR   %d"),S.Points[1]),X+772,Y+33,26,FireOrange,1);
            }
            else Text(TEXT("CLASSIC    /    PŘÍLIV"),X+775,Y+39,19,Muted,1);
            if (S.Teams) Text(TEXT("TÝM"),X+35,Y+103,16,Muted);
            Text(TEXT("HRÁČ"),X+100,Y+103,18,Muted);
            Text(TEXT("BODY"),X+445,Y+103,18,Muted,1);
            Text(TEXT("FRAGY"),X+548,Y+103,18,Muted,1);
            Text(TEXT("SMRTI"),X+647,Y+103,18,Muted,1);
            Text(TEXT("MS"),X+755,Y+103,18,Muted,1);
            float Top=Y+140;
            for (int N=0;N<Rows.Num();++N)
            {
                const int I=Rows[N]; const auto& Entry=S.P[I];
                const bool Won=End && (S.Winners&(1<<I));
                Color Ink=Won?Orange:I==D.Me?Aqua:Entry.Active?White:Muted;
                Box(X+24,Top,762,46,I==D.Me?Color(.016f,.14f,.17f,.99f):Color(.026f,.055f,.077f,.92f));
                if (Won || I==D.Me) Box(X+24,Top,5,46,Ink);
                if (S.Teams)
                {
                    Color Side=Entry.Team==1?TideBlue:FireOrange;
                    Box(X+24,Top,5,46,Side);
                    Text(Entry.Team==1?TEXT("VLNA"):TEXT("ŽÁR"),X+35,Top+12,16,Side);
                }
                else Text(FString::Printf(TEXT("%02d"),N+1),X+45,Top+10,20,Muted);
                Text(Label(Entry),X+100,Top+8,23,Ink);
                Text(Won && (!S.Teams || I!=D.Me)?TEXT("VÍTĚZ"):I==D.Me?TEXT("TY"):!Entry.Active && !End?TEXT("ODEŠEL"):TEXT(""),X+275,Top+12,16,Ink);
                Text(FString::FromInt(Entry.Score),X+445,Top+7,25,Ink,1);
                Text(FString::FromInt(Entry.Kills),X+548,Top+9,22,White,1);
                Text(FString::FromInt(Entry.Deaths),X+647,Top+9,22,White,1);
                Text(Entry.Active && !Entry.Bot?FString::FromInt(FMath::RoundToInt(S.Ping[I])):TEXT("–"),X+755,Top+11,19,Muted,1);
                Top+=50;
            }
            Text(End?FString::Printf(TEXT("Rozcvičení za %d s"),Time):TEXT("Tab    /    zavřít tabulku"),X+36,Top+31,21,Aqua);
            Text(FString::Printf(TEXT("60 Hz    /    korekce %.1f cm"),D.Correction),X+775,Top+31,19,Muted,1);
            return;
        }
        if (!D.Status.IsEmpty()) Pill(D.Status,102,Orange,720);
        else if (P.Waiting) { Pill(TEXT("Další kolo začne po výsledcích"),102,Orange,520); return; }
        else if (S.Phase==Tide::Warmup) Pill(TEXT("ROZCVIČENÍ    /    čekám na dalšího hráče"),102,Aqua,510);
        else if (S.Phase==Tide::Countdown) Pill(FString::Printf(TEXT("START ZA %d s    /    příprava"),Time),102,Aqua);
        else if (S.Phase==Tide::Locked || S.Phase==Tide::Resuming)
            Pill(FString::Printf(TEXT("%s    /    %d"),S.Phase==Tide::Locked?TEXT("NA START"):TEXT("POKRAČUJEME"),Time),CY-103,Orange);
        else if (S.Phase==Tide::Paused) Pill(FString::Printf(TEXT("PAUZA   /   čekám na návrat   •   %d s"),Time),102,Orange,520);
        else if (S.Phase==Tide::Extra) Pill(TEXT("SHODA   /   prodloužení"),102,Orange);
        else if (P.Safe()) Pill(TEXT("OCHRANA   /   0,9 s"),102,Aqua,322);
        else if (D.Kill>0) Pill(TEXT("SOUPEŘ VYŘAZEN"),102,Orange,246);
        if (!P.Alive())
        {
            Box(0,0,W,H,Color(.08f,.005f,.015f,.50f));
            Pill(TEXT("VYŘAZEN"),CY-47,Coral,360);
            Pill(FString::Printf(TEXT("Návrat za %.1f s"),P.Return),CY+2,White,360);
            return;
        }
        if (S.Cycle && (S.Phase==Tide::Play || S.Phase==Tide::Extra))
        {
            const uint32 N=D.Forecast();
            const auto Phase=D.Basin.Phase(N);
            const int Kt=D.Basin.Step(N), Level=D.Basin.Level(N);
            const bool Danger=Wet>D.Basin.Deep, Warn=Phase==Tide::EWater::Alarm;
            const Color Signal(1,.79f,.14f), Mint(.44f,1,.75f);
            const auto Ink=Danger||Warn?Signal:Mint;
            const int Seconds=(D.Basin.Boundary[int(Phase)]-Kt+59)/60;
            const TCHAR* Names[]={TEXT("ODLIV"),TEXT("POZOR   /   VZESTUP ZA"),TEXT("STOUPÁ"),TEXT("PŘÍLIV"),TEXT("KLESÁ")};
            Box(30,86,318,65,Panel); Box(30,86,5,65,Ink);
            Text(FString::Printf(TEXT("%s   %d s"),Names[int(Phase)],Seconds),48,94,21,Ink);
            Text(FString::Printf(TEXT("JÍMKA    %.2f m     /     3 m"),Level*.001).Replace(TEXT("."),TEXT(",")),48,123,17,White);
            Box(30,151,318,4,Shade); Box(30,151,318.f*Level/D.Basin.Top,4,Ink);

            const auto Foot=R->Feet();
            if (Phase!=Tide::EWater::Low && Foot.Z<394 && D.Basin.Contains(Foot))
            {
                const double X=Foot.Y*.01,Y=-Foot.X*.01;
                const bool West=X<30 || (X<=42 && Y<=28);
                const FVector Exit=West?FVector(-1900,600,400):FVector(-3700,6600,400);
                FVector Goal=Exit;
                // Turn around the turbine before pointing at the mouth.
                if (West && X>19 && Y>22) Goal=FVector(-1900,2600,0);
                if (West && X<24.5 && Y>30) Goal=FVector(-3100,2600,0);
                if (!West && X<53 && Y<34) Goal=FVector(-3700,4700,0);
                if (!West && X>49.5 && Y<21) Goal=FVector(-2000,4700,0);
                const double A=FMath::DegreesToRadians((Goal-Foot).Rotation().Yaw-R->Look.Yaw);
                const float U=sin(A),V=-cos(A),X0=CX-193,Y0=H-209;
                Box(CX-225,H-239,450,60,Panel);
                for (int J:{-1,1})
                    Line(X0+17*U,Y0+17*V,X0-10*U+J*13*V,Y0-10*V-J*13*U,5,Signal);
                Line(X0+13*U,Y0+13*V,X0-16*U,Y0-16*V,5,Signal);
                Text(West?TEXT("R1   /   ZÁPAD"):TEXT("R2   /   VÝCHOD"),CX-158,H-224,22,White);
                const FString Info=Warn?TEXT("OPUSŤ JÍMKU"):Wet?
                    FString::Printf(TEXT("%s   %.2f m"),Danger?TEXT("PROUD"):TEXT("VODA"),Wet*.001).Replace(TEXT("."),TEXT(",")):
                    FString(TEXT("K VÝJEZDU"));
                Text(Info,CX+205,H-224,22,Ink,1);
                for (int J=0;J<25;++J)
                    Line(CX-224+18*J,H-176,CX-216+18*J,H-182,3,Ink);
            }
            if (Danger)
            {
                Box(CX-146,H-116,292,34,Shade);
                Text(TEXT("PROUD     −10 HP/s"),CX,H-112,19,Signal,.5);
                Line(CX-119,H-112,CX-129,H-99,3,Signal);
                Line(CX-129,H-99,CX-115,H-99,3,Signal);
                Line(CX-115,H-99,CX-126,H-85,3,Signal);
                Box(0,H-15,W,6,Signal);
            }
        }
        const Color Blue(.3f,.65f,1),Green(.24f,1,.48f),Purple(.85f,.51f,1);
        const Color Tints[]={Aqua,Orange,Green,Purple};
        const Color Accent=Tints[P.Weapon];
        Box(30,H-117,277,88,Panel);
        Box(30,H-176,277,52,Panel);
        Text(FString::FromInt(P.Armor),49,H-172,32,Blue);
        Text(TEXT("BRNĚNÍ"),287,H-164,19,Muted,1);
        Box(49,H-133,238,4,Color(.11f,.18f,.22f));
        Box(49,H-133,238.f*P.Armor/75,4,Blue);
        Text(FString::FromInt(P.HP),49,H-113,48,P.HP>30?White:Coral);
        Text(P.Safe()?TEXT("OCHRANA"):TEXT("ZDRAVÍ"),287,H-93,19,P.Safe()?Aqua:Muted,1);
        Box(49,H-53,238,7,Color(.17f,.18f,.22f));
        Box(49,H-53,2.38f*P.HP,7,P.HP>30?Aqua:Red);
        for (int I=1;I<10;++I) Box(49+23.8f*I,H-53,2,7,Panel);
        Box(CX-81,H-77,162,48,Panel);
        Text(FString::Printf(TEXT("%.1f m/s"),P.Speed.Size2D()*.01).Replace(TEXT("."),TEXT(",")),CX,H-67,24,White,.5);
        Box(W-346,H-117,316,88,Panel);
        for (int Wpn=0;Wpn<4;++Wpn)
        {
            float Left=W-346+Wpn*80;
            bool Have=P.Has(Wpn), Chosen=P.Weapon==Wpn;
            Box(Left,H-158,76,34,Panel);
            if (Chosen) Box(Left,H-127,76,3,Tints[Wpn]);
            Text(FString::FromInt(Wpn+1),Left+11,H-153,19,Have?Tints[Wpn]:Muted);
            Text(!Have?TEXT("–"):Wpn?FString::FromInt(P.Count(Wpn)):TEXT("∞"),Left+62,H-153,19,Have?White:Muted,1);
        }
        Text(FString(Tide::NameOf(P.Weapon)).ToUpper(),W-327,H-109,27,White);
        Text(P.Weapon?FString::Printf(TEXT("%02d / %02d"),P.Count(P.Weapon),Tide::Limit[P.Weapon]):TEXT("BEZ LIMITU"),W-51,H-105,20,Accent,1);
        const TCHAR* Modes[]={TEXT("Automat    /    Kotouč"),R->Ready()?TEXT("Výbuch    /    Odraz připraven"):TEXT("Výbuch    /    Tlaková vlna"),
            TEXT("Vějíř    /    Trojstřel"),TEXT("Paprsek    /    Zóna")};
        Text(Modes[P.Weapon],W-327,H-76,19,Muted);
        Box(W-327,H-49,276,4,Color(.11f,.18f,.22f));
        Box(W-327,H-49,276*FMath::Clamp(1.-(P.Next-P.Clock)/1.35,0.,1.),4,Accent);
        if (D.ReceiptTime>0) Pill(D.Receipt,H-141,Aqua);
        else if (R->Feedback>0) Pill(R->Message,H-141,Aqua);
        for (int I:{-1,1})
        {
            for (float L:{4.f,2.f})
            {
                auto Ink=L>2?Shade:White;
                Line(CX+I*6,CY,CX+I*14,CY,L,Ink);
                Line(CX,CY+I*6,CX,CY+I*14,L,Ink);
            }
            if (D.Mark>0) for (int J:{-1,1}) Line(CX+I*10,CY+J*10,CX+I*20,CY+J*20,3,Orange);
        }
        Box(CX-1,CY-1,2,2,White);
        if (D.Mark>0)
        {
            Box(CX+29,CY-50,44,32,Shade);
            Text(FString::FromInt(D.Points),CX+51,CY-48,24,Orange,.5);
        }
        if (D.Hurt>0)
        {
            double Angle=FMath::DegreesToRadians(D.Bearing-R->Look.Yaw);
            Color Warning(1,.035f,.018f,D.Hurt);
            for (int J=-10;J<10;J++)
            {
                double A=Angle+J*.044;
                Line(CX+92*sin(A),CY-92*cos(A),CX+92*sin(A+.044),CY-92*cos(A+.044),8,Warning);
            }
            Box(0,H-8,W,8,Warning);
        }
        if (R->Help)
        {
            Box(0,0,W,H,Color(0,0,0,.4f));
            float X=CX-353,Y=CY-293;
            Box(X,Y,706,586,Color(.006f,.02f,.034f,.97f)); Box(X,Y,706,4,Aqua);
            Text(S.Teams?TEXT("PŘÍLIV    /    TÝMY"):TEXT("PŘÍLIV    /    CLASSIC FFA"),X+36,Y+27,30,Aqua);
            Text(TEXT("H   /   F1   zavřít"),X+667,Y+34,19,Muted,1);
            auto Row=[&](int J,const TCHAR* Key,const TCHAR* Hint)
            {
                Text(Key,X+36,Y+87+J*39,20,Orange);
                Text(Hint,X+270,Y+87+J*39,20,White);
            };
            Row(0,TEXT("WASD   /   myš"),TEXT("Pohyb a pohled    •    + / − citlivost"));
            Row(1,TEXT("Mezerník"),TEXT("Skok, držením navazuješ další"));
            Row(2,TEXT("1–4   •   Q   •   kolečko"),TEXT("Volba sebrané zbraně    •    levé / pravé"));
            Row(3,TEXT("1   Spona"),TEXT("Automat / odrazný kotouč"));
            Row(4,TEXT("2   Píst      W1 / W2"),TEXT("Výbuch / vlna nebo odraz při míření dolů"));
            Row(5,TEXT("3   Hřeben      W4 / W5"),TEXT("Devět paprsků / tři střely"));
            Row(6,TEXT("4   Vřeteno      W3"),TEXT("Přesný paprsek / šipka se zónou"));
            Row(7,TEXT("Tab   /   L   /   Esc"),R->Menu?TEXT("Tabulka / trasy / nabídka"):TEXT("Tabulka / trasy / konec"));
            Row(8,TEXT("Ovladač   •   A / Y"),TEXT("Skok / zbraň    •    RT / LT střelba"));
            if (S.Cycle) Text(TEXT("Příliv po 2 min   •   únik R1 / R2   •   nad 1,2 m ztrácíš 10 HP/s"),CX,Y+438,18,White,.5);
            Text(TEXT("Předměty seber průchodem. Pro odraz na zemi zamiř alespoň 55° dolů."),CX,Y+473,19,Aqua,.5);
            Text(S.Teams?FString::Printf(TEXT("%d bodů   •   modré kruhy a oranžové trojúhelníky   •   bez palby do vlastních"),S.Goal):FString(TEXT("25 bodů nebo 10 min    •    vlastní smrt −1    •    návrat za 2 s")),CX,Y+514,19,Muted,.5);
        }
        return;
    }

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
            TEXT("Trasy na zemi   /   citlivost myši"),R->Menu?TEXT("Nápověda   /   herní nabídka"):TEXT("Nápověda   /   ukončit hraní")};
        for(int I=0;I<8;I++)
        {
            Text(Keys[I],CX-321,CY-141+I*36,22,Aqua);
            Text(Values[I],CX-105,CY-141+I*36,22,White);
        }
        Text(TEXT("Starty 1–9 fungují bez Shiftu i na numerickém bloku s Num Lock."),CX-321,CY+156,19,Muted);
        Text(TEXT("Zkus 7 a pravé tlačítko. Potom leť na ochoz z rozběhu od W1."),CX-321,CY+187,20,Orange);
    }
}
