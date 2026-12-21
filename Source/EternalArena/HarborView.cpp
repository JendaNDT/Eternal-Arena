#include "Harbor.h"
#include "HudStroke.h"
#include "Practice.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "Engine/Font.h"

void FHarbor::Paint(AFlowHUD& H,UCanvas& Canvas)
{
    Scale=FMath::Max(.01f,FMath::Min(Canvas.SizeX/1440.f,Canvas.SizeY/810.f));
    OffsetX=(Canvas.SizeX-1440*Scale)*.5;
    OffsetY=(Canvas.SizeY-810*Scale)*.5;
    const float ExtraX=OffsetX/Scale,ExtraY=OffsetY/Scale;
    Targets.Reset();
    using C=FLinearColor;
    const C Sea(.13f,.96f,.86f), Ice(.96f,.99f,1), Muted(.48f,.66f,.74f), Gold(1,.50f,.115f),
        Ink(.004f,.013f,.023f), Sheet(.009f,.032f,.049f,.97f), Tile(.017f,.052f,.076f),
        Deep(.003f,.012f,.024f,.94f), Hot(.035f,.138f,.165f), Rule(.055f,.14f,.174f);
    auto Box=[&](float X,float Y,float W,float D,C Tint)
    {
        H.DrawRect(Tint,OffsetX+X*Scale,OffsetY+Y*Scale,W*Scale,D*Scale);
    };
    auto Line=[&](float X,float Y,float U,float V,float D,C Tint)
    {
        PrilivHUD::Stroke(*Canvas.Canvas,OffsetX+X*Scale,OffsetY+Y*Scale,OffsetX+U*Scale,OffsetY+V*Scale,Scale*D,Tint);
    };
    auto Text=[&](FString Label,float X,float Y,float Size,C Tint,float Align=0.f)
    {
        const FSlateFontInfo Font(GEngine->GetLargeFont(),FMath::Max(9,FMath::RoundToInt(Size*Scale*.6f)));
        struct FLabel : public FCanvasTextItem {using FCanvasTextItem::FCanvasTextItem;using FCanvasTextItem::GetTextSize;};
        FLabel Item(FVector2D(OffsetX+X*Scale,OffsetY+Y*Scale),FText::FromString(Label),Font,Tint);
        Item.Position.X-=Align*Item.GetTextSize(1.f).X;
        Canvas.Canvas->DrawItem(Item);
    };
    auto Zone=[&](int Row,int Value,float X,float Y,float W,float D)
    {
        int Id=Targets.Add(FTarget{Row,Value,X,Y,W,D});
        return UsingMouse?Id==Hover:Focus==Row;
    };
    auto Button=[&](int Row,int V,float X,float Y,float W,float D,const FString& Label,bool Accent=false)
    {
        bool HotKey=Zone(Row,V,X,Y,W,D);
        Box(X,Y,W,D,Accent?(HotKey?C(1,.66f,.19f):Gold):HotKey?Hot:Tile);
        if (HotKey) Box(X,Y,4,D,Accent?Ice:Sea);
        Text(Label,X+W*.5f,Y+(D-24)*.5f-1,24,Accent?Ink:Ice,.5f);
    };
    auto Seg=[&](int Row,int V,float X,float Y,float W,const FString& Label,bool Active)
    {
        bool Over=Zone(Row,V,X,Y,W,54);
        Box(X,Y,W,54,Over?Hot:Active?C(.014f,.097f,.116f):Tile);
        if (Over && !UsingMouse) Box(X,Y,W,3,Ice);
        if (Active || Over) Box(X,Y+51,W,3,Active?Sea:Muted);
        Text(Label,X+W*.5f,Y+14,22,Active?Sea:Over?Ice:Muted,.5f);
    };
    auto Logo=[&](float X,float Y)
    {
        for (int I=0;I<3;++I)
        {
            float U=X+I*6,V=Y+I*13;
            Line(U,V,U+42-I*9,V,7,Sea);
            Line(U,V,U+10,V+14,7,Sea);
        }
        Text(TEXT("ETERNAL"),X+70,Y-13,45,Ice);
        Text(TEXT("ARENA"),X+238,Y-13,45,Sea);
    };
    auto Options=[&](float x,float y)
    {
        Box(x,y,544,Page==EPage::Home?140:124,Deep);
        Box(x,y,4,Page==EPage::Home?140:124,Sea);
        Text(TEXT("VÝSTRAHY"),x+22,y+21,19,Muted);
        for(int I=0;I<10;I++) Box(x+158+I*15,y+26,11,12,I<R.WarningLevel?Gold:Rule);
        Text(R.WarningLevel?FString::Printf(TEXT("%d %%"),R.WarningLevel*10):TEXT("Ticho"),x+390,y+17,22,Ice,1);
        for(int D:{-1,1})
        {
            float U=x+(D<0?409:468);
            bool Hovered=Zone(Volume,D,U,y+9,52,43);
            Box(U,y+9,52,43,Hovered?Hot:Tile);
            Box(U+16,y+29,20,3,Ice);
            if(D>0)Box(U+24,y+20,3,21,Ice);
        }
        bool Over=Zone(Gentle,0,x+18,y+61,502,45);
        Box(x+18,y+61,502,45,Over?Hot:Tile);
        Text(TEXT("Šetrný obraz"),x+28,y+70,22,Ice);
        Text(R.Steady?TEXT("Zapnuto"):TEXT("Vypnuto"),x+502,y+70,21,R.Steady?Sea:Muted,1);
        if(Page==EPage::Home)Text(TEXT("Stálá světla, méně záblesků a pohybu kamery"),x+22,y+112,17,Muted);
    };
    if (Page==EPage::Leave)
    {
        Box(-ExtraX,-ExtraY,1440+2*ExtraX,810+2*ExtraY,C(.001f,.005f,.011f,.77f));
        Box(399,148,642,620,Sheet); Box(399,148,642,4,Sea);
        Logo(459,206);
        Text(!R.Duel?TEXT("Trénink je pozastavený"):Host?TEXT("Zápas běží. Odchod hostitele ukončí hru všem."):
            TEXT("Zápas běží dál i při otevřené nabídce."),459,280,21,Ice);
        if (!Shared.IsEmpty()) Text(TEXT("LAN     ")+Shared,459,316,22,Gold);
        else if (R.Duel && !R.Duel->Status.IsEmpty()) Text(R.Duel->Status,459,316,19,Gold);
        Button(Back,0,459,371,522,66,TEXT("Pokračovat"),true);
        Button(Home,0,459,450,522,60,TEXT("Zpět do hlavní nabídky"));
        Button(Exit,0,459,523,522,60,TEXT("Ukončit hru"));
        Options(448,595);
        Text(TEXT("Esc    /    zpět do hry"),720,730,18,Muted,.5f);
        return;
    }
    Box(-ExtraX,-ExtraY,1440+ExtraX*2,810+ExtraY*2,C(.005f,.02f,.034f,.17f));
    Box(-ExtraX,-ExtraY,615+ExtraX,810+ExtraY*2,Deep);
    for (int I=0;I<36;++I) Box(615+I*4,-ExtraY,4.2f,810+ExtraY*2,C(.003f,.012f,.024f,.94f*(36-I)/36));
    Logo(60,58);
    Text(TEXT("0.7 J"),552,55,18,Muted,1);
    if(FParse::Param(FCommandLine::Get(),TEXT("NoSound")))
        Text(TEXT("BEZ ZVUKU"),552,86,16,Gold,1);
    Box(58,121,496,1,Rule);
    Text(Tab==2?TEXT("Připojení"):TEXT("Nový zápas"),58,141,37,Ice);
    Seg(Route,0,58,204,161,TEXT("Na tomto PC"),Tab==0);
    Seg(Route,1,224,204,162,TEXT("Založit LAN"),Tab==1);
    Seg(Route,2,391,204,163,TEXT("Připojit se"),Tab==2);
    Text(Tab==2?TEXT("UMÍSTĚNÍ SERVERU"):TEXT("HERNÍ REŽIM"),58,285,17,Muted);
    Seg(Mode,0,58,316,245,Tab==2?TEXT("Domácí LAN"):TEXT("Týmový souboj"),Tab==2?!LocalJoin:Teams);
    Seg(Mode,1,309,316,245,Tab==2?TEXT("Na tomto PC"):TEXT("Každý proti všem"),Tab==2?LocalJoin:!Teams);
    auto Counter=[&](int Row,float Y,const TCHAR* Caption,FString Value,int N,int Max)
    {
        if (!UsingMouse && Focus==Row) Box(42,Y+6,3,37,Sea);
        Text(Caption,58,Y+11,23,Ice);
        Text(Value,424,Y+10,23,Sea,1);
        for (int I=0;I<Max;++I) Box(264+I*13,Y+21,9,10,N>I?Sea:Rule);
        for (int D:{-1,1})
        {
            float X=D<0?438:499;
            bool Over=Zone(Row,D,X,Y,55,49);
            Box(X,Y,55,49,Over?Hot:Tile);
            bool Can=D<0?N>(Row==Level?1:0):N<Max;
            C Tint=Can?Ice:Rule;
            Box(X+18,Y+23,19,3,Tint);
            if (D>0) Box(X+26,Y+15,3,19,Tint);
        }
    };
    auto Entry=[&](int Row,float Y,const TCHAR* Caption,const FString& Value,const TCHAR* Hint)
    {
        bool Over=Zone(Row,0,58,Y,496,50);
        Text(Caption,58,Y+13,21,Muted);
        Box(252,Y,302,50,Over?Hot:Tile);
        if (Focus==Row)
        {
            Box(252,Y+47,302,3,Sea);
            if (Replace) Box(259,Y+5,4,36,Sea);
        }
        Text(Value.IsEmpty()?FString(Hint):Value,270,Y+11,23,Value.IsEmpty()?Muted:Ice);
    };
    if (Tab!=2)
    {
        Counter(Count,391,TEXT("Počet botů"),FString::FromInt(Bots),Bots,Tab?6:7);
        if (Bots) Counter(Level,451,TEXT("Obtížnost"),FString::Printf(TEXT("%d / 5"),Skill),Skill,5);
        else Text(TEXT("Bez botů   •   volné rozcvičení před zápasem"),58,465,20,Muted);
        if (Tab==1) Entry(LocalIp,511,TEXT("Moje IPv4"),Local,TEXT("např. 192.168.1.20"));
        else Text(FString::Printf(TEXT("%d / 8 míst    •    %d bodů    •    %d min"),Bots+1,Teams?Settings.TeamGoal:Settings.Frags,Settings.Time/3600),58,526,21,Muted);
    }
    else if (!LocalJoin)
    {
        Entry(LocalIp,391,TEXT("Moje IPv4"),Local,TEXT("např. 192.168.1.21"));
        Entry(Address,451,TEXT("IPv4 hostitele"),Remote,TEXT("adresa hostitele"));
        Entry(Pass,511,TEXT("Kód hry"),Room,TEXT("12 číslic"));
    }
    else
    {
        Text(TEXT("Připoj se k již spuštěné hře na tomto PC."),58,409,22,Ice);
        Text(TEXT("Režim i soupeře vybírá hostitel."),58,454,21,Muted);
    }
    if (!Note.IsEmpty()) Text(Note,58,578,20,Gold);
    else if (Tab==1 || (Tab==2 && !LocalJoin))
        Text(Tab==1?TEXT("Jen důvěryhodná síť. Kód najdeš ve hře pod Esc."):TEXT("Stejné první tři části adresy. Tečka nebo čárka."),58,578,19,Muted);
    Button(Start,0,58,613,496,67,Tab==2?TEXT("Připojit se"):Tab==1?TEXT("Založit hru v LAN"):TEXT("Spustit zápas"),true);
    Button(Training,0,58,694,245,51,TEXT("Trénink"));
    Button(Exit,0,309,694,245,51,TEXT("Ukončit hru"));
    Text(TEXT("↑ ↓    výběr       ← →    změna       Enter    potvrdit"),58,768,19,Muted);

    const float Y=Details?455:590;
    Options(836,Tab==2?Y-155:Y-300);
    if (Tab!=2)
    {
        const float Top=Y-145;
        Box(836,Top,544,134,Deep);
        Text(TEXT("VODA V JÍMCE"),858,Top+10,17,Muted);
        Text(Cycling?TEXT("R1  /  R2    ↑    ÚNIK"):TEXT("STÁLÉ PODMÍNKY"),1354,Top+10,17,Cycling?Gold:Muted,1);
        Seg(WaterMode,0,858,Top+38,246,TEXT("Sucho"),!Cycling);
        Seg(WaterMode,1,1110,Top+38,248,TEXT("Cyklus   /   2 min"),Cycling);
        Text(!Cycling?TEXT("Stálá suchá mapa bez proudu."):
            !Bots?TEXT("Cyklus začne se soupeřem. Pro sólo přidej bota."):
            TEXT("Po 55 s přijde výstraha. Na únik máš 5 s."),858,Top+101,18,Cycling?Gold:Muted);
    }
    bool HotMap=Zone(Map,0,836,Y,544,156);
    Box(836,Y,544,Details?290:156,Deep);
    Box(836,Y,5,Details?290:156,HotMap?Gold:Sea);
    Text(TEXT("01    /    BÍLÝ PROUD"),869,Y+19,17,Sea);
    Text(TEXT("PŘÍLIV"),867,Y+44,46,Ice);
    Text(Details?TEXT("Zavřít   −"):TEXT("O mapě   +"),1346,Y+23,19,HotMap?Gold:Muted,1);
    Text(TEXT("Pobřežní elektrárna    /    3 patra    /    72 × 56 m"),869,Y+112,20,Muted);
    if (Details)
    {
        const float X=869,W=474;
        const int Ticks[]={55,5,10,40,10};
        const C Tones[]={Sea,Gold,Ice,C(.15f,.52f,1),Ice};
        float At=X;
        for(int I=0;I<5;++I)
        {
            float Span=Ticks[I]*W/120.f;
            Box(At,Y+145,Span-2,6,Tones[I]); At+=Span;
        }
        Text(TEXT("0 s   odliv"),X,Y+159,18,Sea);
        Text(TEXT("55 s   výstraha"),X+218,Y+159,18,Gold,.5f);
        Text(TEXT("120 s"),X+W,Y+159,18,Ice,1);
        Text(TEXT("Při výstraze vyběhni po šipkách R1 nebo R2."),X,Y+192,19,Ice);
        Text(TEXT("Voda zpomaluje. Nad 1,2 m ztrácíš 10 HP/s."),X,Y+221,19,Ice);
        Text(TEXT("Most   /   Vřeteno       •       Jímka   /   Hřeben"),X,Y+252,18,Muted);
    }
    if (Tab!=2 && Teams)
    {
        Box(963,47,417,55,Deep);
        const C Blue(.14f,.73f,1),Amber(1,.37f,.09f);
        for(int J=0;J<20;J++)
        {
            const float A=J*UE_PI*.1f,B=(J+1)*UE_PI*.1f;
            Line(988+10*cos(A),74+10*sin(A),988+10*cos(B),74+10*sin(B),3,Blue);
        }
        Box(986,72,4,4,Blue);
        Line(1081,84,1092,64,3,Amber);Line(1092,64,1103,84,3,Amber);Line(1081,84,1103,84,3,Amber);
        Text(TEXT("VLNA"),1007,63,21,Blue);
        Text(TEXT("ŽÁR"),1111,63,21,Amber);
        Text(TEXT("Spojenci jsou chránění"),1361,65,17,Ice,1);
    }
}
