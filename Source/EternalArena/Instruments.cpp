#include "Practice.h"
#include "Sight.inl"
#include "Duel.h"
#include "MatchSignals.h"
#include "Harbor.h"
#include "HudStroke.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

void AFlowHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* R=Cast<ARunner>(GetOwningPawn());
    if (!R || !R->Plant || !Canvas) return;
#if !UE_BUILD_SHIPPING
    if (R->Duel && R->Duel->Survey) return;
#endif
    if (!R->Duel && !R->ProbePC.Active && (R->ViewShot==7 || R->ViewShot==8)) return;
    if (R->InMenu()) { R->Menu->Paint(*this,*Canvas); R->Menu->PaintDemo(*this,*Canvas); return; }
    if (R->Menu) R->Menu->PaintDemo(*this,*Canvas);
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
    {
        if(c.A>=.999f){PrilivHUD::Stroke(*Canvas->Canvas,x*K,y*K,u*K,v*K,Width*K,c);return;}
        // UE canvas line primitives ignore alpha. Translucent strips keep the
        // water light and reduced damage indicators away from full white.
        const FVector2D Delta(u-x,v-y);
        FCanvasTileItem Stroke(FVector2D(x*K,(y-Width*.5f)*K),
            FVector2D(Delta.Size()*K,Width*K),c);
        Stroke.BlendMode=SE_BLEND_Translucent;
        Stroke.PivotPoint=FVector2D(0,.5);
        Stroke.Rotation=FRotator(0,FMath::RadiansToDegrees(atan2(Delta.Y,Delta.X)),0);
        Canvas->DrawItem(Stroke);
    };

    if(R->ProbePC.Active)
    {
        const auto& Test=R->ProbePC;
        if(!Test.Done)
        {
            Box(CX-390,H-113,780,76,Panel);
            Box(CX-390,H-41,780*Test.Progress,4,Aqua);
            Text(TEXT("PŘÍLIV    /    KONTROLA PC"),CX-365,H-90,23,Aqua);
            Text(FString::Printf(TEXT("%.0f %%     •     Esc   Ukončit"),Test.Progress*100),CX+365,H-90,23,White,1);
            return;
        }
        const float X=CX-440,Y=CY-260;
        Box(X-40,Y-30,960,582,Color(.003f,.014f,.028f,.96f));
        Box(X-40,Y-30,960,5,Aqua);
        Text(TEXT("P Ř Í L I V     /     KONTROLA PC"),X,Y+8,23,Aqua);
        Text(FString::Printf(TEXT("%s    /    %d × %d"),*Test.RHI,Test.Size.X,Test.Size.Y),X+880,Y+8,23,Muted,1);
        Text(TEXT("Prohlídka bez boje"),X,Y+56,47,White);
        Text(TEXT("Profil Plný    •    scéna 100 %    •    limit 240 FPS    •    bez zvuku"),X,Y+121,23,Muted);
        Box(X,Y+175,880,1,Muted);
        const TCHAR* Captions[]={TEXT("PRŮMĚR"),TEXT("95 % SNÍMKŮ DO"),TEXT("NAD 25 ms")};
        const FString Metrics[]={FString::Printf(TEXT("%.1f FPS"),Test.FPS),FString::Printf(TEXT("%.2f ms"),Test.P95),
            FString::Printf(TEXT("%d snímků"),Test.Spikes)};
        for(int I=0;I<3;++I)
        {
            Text(Captions[I],X+I*310,Y+201,20,Muted);
            Text(Metrics[I],X+I*310,Y+235,39,White);
        }
        Box(X,Y+312,880,94,Color(.018f,.082f,.102f,1));
        Text(Test.Valid()?TEXT("Pro první zápas zkus profil"):TEXT("Měření se nezdařilo"),X+24,Y+337,28,White);
        Text(Test.Valid()?FPlayerPrefs::QualityLabel(Test.Preset):TEXT("Opakuj bez změny okna"),X+855,Y+337,29,Test.Valid()?Aqua:Orange,1);
        Text(TEXT("Nastavení   /   Obraz   /   Profil obrazu      •      Žádné volby jsme nezměnili."),X,Y+431,22,Muted);
        Text(Test.Saved?TEXT("Výsledek v souboru Saved / Kontrola-PC.txt"):TEXT("Soubor s výsledkem nelze uložit."),X,Y+492,20,Muted);
        Text(TEXT("Esc    Ukončit"),X+880,Y+489,23,White,1);
        return;
    }
    const auto& PKeys=R->Prefs;
    auto NameOf=[&](int Id){return FPlayerPrefs::KeyName(PKeys.Keys[Id]);};
    if(PKeys.Frames && R->SmoothFrame>0)
    {
        Box(W-162,H-34,142,27,Panel);
        Text(FString::Printf(TEXT("%.0f FPS   %.1f ms"),1.f/R->SmoothFrame,1000.f*R->SmoothFrame),W-91,H-31,17,Aqua,.5);
    }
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
        if (S.Cycle && D.Immersion>.001 && P.Alive())
        {
            const float V=D.Immersion;
            Box(0,0,W,H,Color(.003f,.139f,.18f,.24f*V));
            for (int I=0;I<7;++I)
            {
                const float B=I*14;
                const Color Edge(0,.15f,.14f,(.20f-.026f*I)*V);
                Box(B,0,14,H,Edge); Box(W-B-14,0,14,H,Edge);
            }
            if(!R->Steady)
            {
                const double T=R->GetWorld()->GetTimeSeconds();
                for(int I=0;I<22;++I)
                {
                    const double Q=FMath::Frac(T*(.19+.016*(I%7))+I*.547);
                    float X=25+I*89.f+33*sin(Q*4.8+I*1.7);
                    float Fade=V*(.025f+.027f*sin(Q*UE_PI));
                    Line(X,0,X-176,H*.48,9+12*(I%3),Color(.52f,1,.95f,Fade));
                }
            }
        }
        if(!R->Steady && D.AirWash>0 && !D.Under)
        {
            for(int I=0;I<13;++I)
            {
                float X=(I+.3f)*W/13,Y=(.48f-float(D.AirWash))*(70+I*8);
                Line(X,Y,X+6,Y+18+I%4*11,3,Color(.54f,.86f,1,D.AirWash*.4));
            }
        }
        Box(30,26,252,52,Panel); Box(30,26,5,52,S.Teams?Own:Aqua);
        if (S.Teams && P.Team==1)
        {
            for(int J=0;J<20;J++)
            {
                const float A=J*UE_PI*.1f,B=(J+1)*UE_PI*.1f;
                Line(58+11*cos(A),52+11*sin(A),58+11*cos(B),52+11*sin(B),3,Own);
            }
            Box(56,50,4,4,Own);
        }
        else if (S.Teams)
        {
            Line(46,62,58,40,3,Own);Line(58,40,70,62,3,Own);Line(70,62,46,62,3,Own);
        }
        Text(S.Teams?(P.Team==1?TEXT("VLNA"):TEXT("ŽÁR")):TEXT("PŘÍLIV"),S.Teams?80:50,38,25,S.Teams?Own:White);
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
            int Rank=1;
            for(int I:Rows)if(S.P[I].Active && S.P[I].Score>P.Score)++Rank;
            Text(FString::FromInt(P.Score),CX-145,27,34,Aqua,.5);
            Text(FString::Printf(TEXT("TY   •   %d."),Rank),CX-145,68,15,Muted,.5);
            Text(Best==MIN_int32?TEXT("–"):FString::FromInt(Best),CX+145,27,34,Coral,.5);
            Text(TEXT("SOUPEŘ"),CX+145,68,15,Muted,.5);
        }
        Text(S.Phase==Tide::Warmup?(S.Teams?TEXT("TDM"):TEXT("FFA")):FString::Printf(TEXT("%02d:%02d"),Time/60,Time%60),CX,26,34,White,.5);
        Text(FString::Printf(TEXT("%d / 8    •    CÍL %d"),D.Population(),S.Goal),CX,68,15,Muted,.5);
        Box(W-344,26,314,44,Panel);
        Text(R->Listen?(R->ShowCrew?TEXT("POSÁDKA    /    Esc  ukončit"):R->ShowArsenal?TEXT("ARZENÁL    /    Esc  ukončit"):TEXT("POSLECH    /    Esc  ukončit")):D.Pad?TEXT("A skok   Y zbraň   Start pomoc"):TEXT("Tab  pořadí      H / F1  pomoc"),W-187,38,18,White,.5);
        if(R->Listen && !D.Listening.IsEmpty())
        {
            Box(W-444,82,414,48,Panel);
            Text(D.Listening,W-237,93,22,White,.5f);
        }
        if(!End && (S.Phase==Tide::Play || S.Phase==Tide::Extra))
        {
            // Both bars grow out from the clock. Best is the highest other active score.
            for(int J=0;J<2;++J)
            {
                int Score=S.Teams?S.Points[J]:J?Best:P.Score;
                float Width=122*FMath::Clamp(float(Score)/FMath::Max(1,S.Goal),0.f,1.f);
                const Color Tint=S.Teams?(J?FireOrange:TideBlue):(J?Coral:Aqua);
                Box(CX+(J?84:-206),88,122,4,Color(.06f,.13f,.19f));
                if(Width>0)Box(CX+(J?84:-84-Width),88,Width,4,Tint);
            }
        }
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
            else Text(TEXT("#"),X+45,Y+103,18,Muted);
            Text(TEXT("HRÁČ"),X+100,Y+103,18,Muted);
            Text(TEXT("BODY"),X+445,Y+103,18,Muted,1);
            Text(TEXT("FRAGY"),X+548,Y+103,18,Muted,1);
            Text(TEXT("SMRTI"),X+647,Y+103,18,Muted,1);
            Text(TEXT("MS"),X+755,Y+103,18,Muted,1);
            float Top=Y+140;
            int Place=0;
            for (int N=0;N<Rows.Num();++N)
            {
                const int I=Rows[N]; const auto& Entry=S.P[I];
                const bool Won=End && !(S.Teams && S.Points[0]==S.Points[1]) && (S.Winners&(1<<I));
                Color Ink=Won?Orange:I==D.Me?Aqua:Entry.Active?White:Muted;
                Box(X+24,Top,762,46,I==D.Me?Color(.016f,.14f,.17f,.99f):Color(.026f,.055f,.077f,.92f));
                if (Won || I==D.Me) Box(X+24,Top,5,46,Ink);
                if (S.Teams)
                {
                    Color Side=Entry.Team==1?TideBlue:FireOrange;
                    Box(X+24,Top,5,46,Side);
                    Text(Entry.Team==1?TEXT("VLNA"):TEXT("ŽÁR"),X+35,Top+12,16,Side);
                }
                else if(End || Entry.Active)
                {
                    if(!N || Entry.Score!=S.P[Rows[N-1]].Score)Place=N+1;
                    Text(FString::Printf(TEXT("%d."),Place),X+45,Top+10,20,Muted);
                }
                Text(Label(Entry),X+100,Top+8,23,Ink);
                const TCHAR* Badge=I==D.Me?TEXT("TY"):Won?TEXT("VÍTĚZ"):!Entry.Active && !End?TEXT("ODEŠEL"):TEXT("");
                Text(Badge,X+282,Top+12,16,Ink);
                Text(FString::FromInt(Entry.Score),X+445,Top+7,25,Ink,1);
                Text(FString::FromInt(Entry.Kills),X+548,Top+9,22,White,1);
                Text(FString::FromInt(Entry.Deaths),X+647,Top+9,22,White,1);
                Text(Entry.Active && !Entry.Bot?FString::FromInt(FMath::RoundToInt(S.Ping[I])):TEXT("–"),X+755,Top+11,19,Muted,1);
                Top+=50;
            }
            Text(End?FString::Printf(TEXT("Rozcvičení za %d s"),Time):TEXT("Tab    /    zavřít tabulku"),X+36,Top+31,21,Aqua);
            if(End && !P.Waiting && (S.Finalists&(1u<<D.Me)))
            {
                const int Result=PrilivSignal::Outcome(S);
                const auto Outcome=Result==PrilivSignal::Stop?TEXT("NEDOHRÁNO"):
                    Result==PrilivSignal::Win?TEXT("VÝHRA"):Result==PrilivSignal::Loss?TEXT("PROHRA"):
                    S.Teams?TEXT("REMÍZA"):TEXT("SDÍLÍŠ VÝHRU");
                const Color Tint=Result==PrilivSignal::Win?Orange:White;
                Text(FString::Printf(TEXT("%s    /    FRAGY   %d    •    SMRTI   %d"),Outcome,S.P[D.Me].Kills,S.P[D.Me].Deaths),
                    X+775,Top+31,19,Tint,1);
            }
            else if(!End)Text(FString::Printf(TEXT("60 Hz    /    korekce %.1f cm"),D.Correction),X+775,Top+31,19,Muted,1);
            return;
        }
        const bool StartLight=S.Phase==Tide::Locked || S.Phase==Tide::Resuming;
        const bool Opening=S.Phase==Tide::Play && S.ActiveSteps<60 && !R->Listen;
        auto Meter=[&](float MidX,float MidY,float Radius,float Fill,Color Ink)
        {
            constexpr int N=36;
            for(int J=0;J<N;++J)
            {
                const float A=(J-9)*2*UE_PI/N,B=A+5.52f/N;
                Line(MidX+Radius*cos(A),MidY+Radius*sin(A),MidX+Radius*cos(B),MidY+Radius*sin(B),
                    J%3==0?5:3,J<N*Fill?Ink:Color(.052f,.13f,.16f));
            }
        };
        // Same start gate in both modes. Keep the centre clear for pre-aim.
        if (StartLight && !P.Waiting && D.Status.IsEmpty())
        {
            const bool Return=S.Phase==Tide::Resuming;
            const Color Signal=S.Teams?Own:Aqua;
            const float X=CX-218,Y=CY-214;
            Box(X,Y,436,114,Shade);
            Box(X,Y,4,114,Signal);
            const float Fill=R->Steady?float(Time)/3.f:float(S.Remaining)/180.f;
            Meter(X+62,Y+56,39,Fill,Signal);
            Text(FString::FromInt(Time),X+62,Y+28,44,White,.5);
            Text(Return?TEXT("POKRAČUJEME"):S.Teams?(P.Team==1?TEXT("TÝM VLNA"):TEXT("TÝM ŽÁR")):TEXT("SÁM ZA SEBE"),X+126,Y+14,27,Signal);
            Text(Return?TEXT("Hra se znovu rozběhne"):FString::Printf(TEXT("Cíl zápasu   •   %d bodů"),S.Goal),X+126,Y+50,21,White);
            for(int J=0;J<3;J++)Box(X+126+J*95,Y+89,87,6,J<4-Time?Signal:Color(.07f,.15f,.18f));
        }
        else if (!D.Status.IsEmpty()) Pill(D.Status,102,Orange,720);
        else if (P.Waiting) { Pill(TEXT("Další kolo začne po výsledcích"),102,Orange,520); return; }
        else if (S.Phase==Tide::Warmup) Pill(TEXT("ROZCVIČENÍ    /    čekám na dalšího hráče"),102,Aqua,510);
        else if (S.Phase==Tide::Countdown) Pill(FString::Printf(TEXT("START ZA %d s    /    příprava"),Time),102,Aqua);
        else if (S.Phase==Tide::Paused) Pill(FString::Printf(TEXT("PAUZA   /   čekám na návrat   •   %d s"),Time),102,Orange,520);
        else if (Opening && !P.Safe() && P.Alive() && D.Kill<=0) Pill(TEXT("START"),102,S.Teams?Own:Aqua,186);
        else if (P.Safe())
        {
            // The two limits run concurrently. Distance is radial, not total travel.
            const int Time10=FMath::CeilToInt(P.ShieldLeft()*10.-1.e-6);
            const int Range10=FMath::CeilToInt(P.RadiusLeft(D.Rules.ProtectionRadius)*.1);
            const FString Protection=FString::Printf(TEXT("OCHRANA    %d,%d s    •    %d,%d m"),
                Time10/10,Time10%10,Range10/10,Range10%10);
            Pill(Opening?TEXT("START    /    ")+Protection:Protection,102,Aqua,Opening?422:342);
            const double Fraction=FMath::Min(P.ShieldLeft()/P.Shield,P.RadiusLeft(D.Rules.ProtectionRadius)/D.Rules.ProtectionRadius);
            Box(CX-(Opening?211:171),141,(Opening?422.f:342.f)*float(Fraction),3,Aqua);
        }
        else if (D.Kill>0 && P.Alive()) Pill(TEXT("SOUPEŘ VYŘAZEN"),102,Orange,246);
        else if (S.Phase==Tide::Extra) Pill(TEXT("PRODLOUŽENÍ"),102,Orange,255);
        if (!P.Alive())
        {
            Box(0,0,W,H,Color(.08f,.005f,.015f,.50f));
            const int Tenths=FMath::Max(0,FMath::CeilToInt(P.Return*10.-1.e-6));
            const float X=CX-232,Y=CY-49;
            Box(X,Y,464,101,Shade);
            Box(X,Y,4,101,Coral);
            const bool Held=S.Frozen();
            Meter(X+56,Y+50,33,Held?0:R->Steady?.05f*Tenths:float(P.Return*.5),Coral);
            Text(Held?TEXT("II"):FString::Printf(TEXT("%d,%d"),Tenths/10,Tenths%10),X+56,Y+32,26,White,.5);
            Text(TEXT("VYŘAZENÍ"),X+115,Y+15,26,Coral);
            Text(Held?TEXT("Návrat po obnovení hry"):TEXT("Automatický návrat do hry"),X+115,Y+51,21,White);
            Pill(FString::Printf(TEXT("Ochrana 0,9 s    •    končí střelbou, sběrem či za hranicí %d m"),
                int(D.Rules.ProtectionRadius/100.)),CY+62,Aqua,650);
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
            Text(FString::Printf(TEXT("HLADINA    %.2f m"),Level*.001).Replace(TEXT("."),TEXT(",")),48,123,17,White);
            // Five segments map the actual 55 / 5 / 10 / 40 / 10 s cycle.
            for(int J=0;J<5;++J)
            {
                const int A=J?D.Basin.Boundary[J-1]:0;
                const int B=D.Basin.Boundary[J];
                const float Start=208+128.f*A/D.Basin.Boundary[4];
                const float Len=128.f*(B-A)/D.Basin.Boundary[4]-2;
                Box(Start,130,Len,6,J==int(Phase)?Ink:J==1?Orange:Color(.13f,.25f,.31f));
            }
            Box(207+128.f*Kt/D.Basin.Boundary[4],126,2,14,White);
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
                    Line(CX-224+18*J,H-176,CX-216+18*J,H-182,4,J%2?White:Signal);
            }
            if(Warn)
            {
                const float X=CX-174,Y=155;
                Box(X,Y,348,52,Shade);
                for(int I=0;I<17;++I) Line(X+20*I+4,Y+3,X+20*I+14,Y-4,5,I%2?White:Signal);
                Line(X+37,Y+9,X+23,Y+27,4,Signal);
                Line(X+23,Y+27,X+38,Y+27,4,Signal);
                Line(X+38,Y+27,X+27,Y+43,4,Signal);
                Text(FString::Printf(TEXT("VZESTUP VODY   /   %d s"),Seconds),CX+15,Y+12,24,White,.5);
                Box(X,Y+50,348.f*(D.Basin.Boundary[1]-Kt)/(D.Basin.Boundary[1]-D.Basin.Boundary[0]),4,Signal);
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
            Box(Left,H-184,76,60,Panel);
            const Color Icon=Have?(Chosen?Tints[Wpn]:White):Color(.22f,.33f,.39f);
            const float X=Left+10,Y=H-170;
            Box(X,Y-4,17,9,Icon);
            Line(X+11,Y+3,X+7,Y+11,5,Icon);
            if(Wpn==0)
            {
                Box(X+17,Y-6,32,4,Icon); Box(X+17,Y+1,32,4,Icon);
                Box(X+28,Y-9,11,3,Icon);
            }
            if(Wpn==1)
            {
                Box(X+17,Y-7,29,14,Icon);Box(X+47,Y-4,5,8,Icon);
                Box(X+21,Y-10,6,20,Icon); Box(X+36,Y-10,6,20,Icon);
            }
            if(Wpn==2)
            {
                for(int J=-1;J<=1;++J)Line(X+17,Y+J*3,X+47-FMath::Abs(J)*5,Y+J*8,4,Icon);
            }
            if(Wpn==3)
            {
                Box(X+16,Y-1,41,3,Icon);
                for(int J=0;J<3;++J)Box(X+19+10*J,Y-7,5,15,Icon);
            }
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
        DrawSight(PKeys,CX,CY,Line,Box);
        for (int I:{-1,1})
        {
            if (D.Mark>0) for (int J:{-1,1}) Line(CX+I*10,CY+J*10,CX+I*20,CY+J*20,3,Orange);
        }
        if(D.LastMode==Tide::Boost && D.Mechanism>0)
            for(int J=0;J<2;++J)
                for(int Side:{-1,1})Line(CX,CY+25+9*J,CX+Side*10,CY+31+9*J,3,Orange);
        if (D.Mark>0)
        {
            Box(CX+29,CY-50,44,32,Shade);
            Text(FString::FromInt(D.Points),CX+51,CY-48,24,Orange,.5);
        }
        if (D.Hurt>0)
        {
            double Angle=FMath::DegreesToRadians(D.Bearing-R->Look.Yaw);
            Color Warning(1,.035f,.018f,D.Hurt*(R->Steady?.52:1.));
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
            Row(0,*(PKeys.MoveKeys()+TEXT("   /   myš")),TEXT("Pohyb a pohled    •    + / − citlivost"));
            Row(1,*NameOf(4),TEXT("Skok, držením navazuješ další"));
            Row(2,*(TEXT("1–4   /   ")+NameOf(7)+TEXT("   /   kolo")),*(TEXT("Zbraně     •     ")+NameOf(5)+TEXT(" / ")+NameOf(6)));
            Row(3,TEXT("1   Spona"),TEXT("Automat / odrazný kotouč"));
            Row(4,TEXT("2   Píst      W1 / W2"),TEXT("Výbuch / vlna nebo odraz při míření dolů"));
            Row(5,TEXT("3   Hřeben      W4 / W5"),TEXT("Devět paprsků / tři střely"));
            Row(6,TEXT("4   Vřeteno      W3"),TEXT("Přesný paprsek / šipka se zónou"));
            Row(7,TEXT("Tab   /   L   /   Esc"),R->Menu?TEXT("Tabulka / trasy / nabídka"):TEXT("Tabulka / trasy / konec"));
            Row(8,TEXT("Ovladač   •   A / Y"),TEXT("Skok / zbraň    •    RT / LT střelba"));
            if (S.Cycle) Text(TEXT("Výstraha po 55 s   •   únik R1 / R2   •   nad 1,2 m ztrácíš 10 HP/s"),CX,Y+438,18,White,.5);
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
    DrawSight(PKeys,CX,CY,Line,Box);
    for(int J:{-1,1})
    {
        if(R->Ready()) for(int I=0;I<2;I++)
            Line(CX+J*8,CY+18+I*6,CX,CY+23+I*6,2.4f,Orange);
    }
    if(R->Waiting || R->Feedback>0)
    {
        Box(CX-148,CY+40,296,34,Panel);
        Text(R->Waiting?NameOf(4)+TEXT("   /   skok za běhu"):R->Message,CX,CY+46,19,Orange,.5);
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
        Text(PKeys.MoveKeys()+TEXT("    běh       ")+NameOf(4)+TEXT("    skok       7    odraz Pístem"),CX,H-68,20,White,.5);
    }
    if (R->Help)
    {
        Box(CX-355,CY-230,710,460,Panel); Box(CX-355,CY-230,710,4,Aqua);
        Text(TEXT("ETERNAL ARENA    /    TRÉNINK"),CX-321,CY-201,29,White);
        const FString Keys[]={PKeys.MoveKeys()+TEXT("   +   myš"),NameOf(4),NameOf(6),TEXT("R   /   Tab"),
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
        Text(TEXT("Zkus 7 a ")+NameOf(6)+TEXT(". Potom leť na ochoz z rozběhu od W1."),CX-321,CY+187,20,Orange);
    }
}
