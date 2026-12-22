// Render in the same 1440 x 810 coordinate space as the setup and pause screens.
if(Page==EPage::Home)
{
    Box(-ExtraX,-ExtraY,486+ExtraX,810+ExtraY*2,Deep);
    for(int I=0;I<128;I++)
    {
        float T=I/128.f;
        Box(486+I*3,-ExtraY,3,810+2*ExtraY,C(.003f,.012f,.024f,.94f*(1-T*T*(3-2*T))));
    }
    // Deliberately bevel, rather than overlap, the joints in the two lines of type.
    auto Word=[&](const TCHAR* S,float X,float Y,float W,float D,C Paint)
    {
        auto* Batch=Canvas.Canvas->GetBatchedElements(FCanvas::ET_Triangle,nullptr,GWhiteTexture,SE_BLEND_Translucent);
        const auto Hit=Canvas.Canvas->GetHitProxyId();
        auto Point=[&](float U,float V)
        {
            float Px=OffsetX+(X+U*W+(1-V)*D*.15f)*Scale;
            float Py=OffsetY+(Y+V*D)*Scale;
            return Batch->AddVertexf(FVector4f(Px,Py,0,1),FVector2f::ZeroVector,Paint,Hit);
        };
        auto Quad=[&](float A,float B,float U,float V,float E,float F,float G,float J)
        {
            int32 P=Point(A,B),Q=Point(U,V),M=Point(E,F),N=Point(G,J);
            Batch->AddTriangle(P,Q,M,GWhiteTexture,SE_BLEND_Translucent);
            Batch->AddTriangle(P,M,N,GWhiteTexture,SE_BLEND_Translucent);
        };
        auto Strip=[&](float A,float B,float U,float V){Quad(A,B,U,B,U,V,A,V);};
        for(;*S;++S,X+=W*1.29f)
        {
            if(*S=='E' || *S=='R' || *S=='N' || *S=='L')Strip(0,0,.19,1);
            if(*S=='E' || *S=='R' || *S=='T')Strip(0,0,*S=='R'?.82:1,.16);
            if(*S=='E' || *S=='R')Strip(.12,.42,*S=='R'?.82:.81,.58);
            if(*S=='E'||*S=='L')Strip(0,.84,1,1);
            if(*S=='T')Strip(.405,.11,.595,1);
            if(*S=='R')
            {
                Quad(.82,0,1,.155,.81,.235,.73,.14);
                Strip(.81,.155,1,.425);
                Quad(.81,.335,1,.425,.82,.58,.73,.445);
                Quad(.43,.57,.67,.57,1,1,.76,1);
            }
            if(*S=='N'){Quad(0,0,.19,0,1,1,.81,1);Strip(.81,0,1,1);}
            if(*S=='A')
            {
                Quad(.389,0,.586,0,.178,1,-.034,1);
                Quad(.414,0,.611,0,1.034,1,.822,1);
                Strip(.23,.625,.77,.78);
            }
        }
    };
    Box(73,51,43,3,Sea);
    Text(TEXT("P Ř Í L I V     /     D E M O     0.7 O"),133,40,18,Sea);
    Word(TEXT("ETERNAL"),70,87,51,64,Ice);
    Word(TEXT("ARENA"),70,166,72.5,83,Sea);
    const int Ids[]={Quick,Custom,Connect,Training,OptionsRow,Exit};
    const TCHAR* Captions[]={TEXT("Rychlá hra"),TEXT("Vlastní zápas"),TEXT("Připojit se"),TEXT("Trénink"),TEXT("Nastavení"),TEXT("Ukončit hru")};
    const TCHAR* Help[]={TEXT("Týmy  2 na 2    /    3 boti    /    obtížnost 2 z 5"),TEXT("Režim, boti, voda a založení hry v LAN."),TEXT("Připoj se v místní síti nebo na tomto PC."),TEXT("Devět startů na suchu. Jen ty a aréna."),TEXT("Obraz, zvuk, zaměřovač a ovládání."),TEXT("Ukončení ještě potvrdíš.")};
    int Active=0;
    for(int I=0;I<6;++I)
    {
        const float Y=300+I*62+(I?17:0)+(I==5?13:0),Height=I?56:72;
        const bool Over=Zone(Ids[I],0,70,Y,456,Height);
        if(Over)Active=I;
        if(!I || Over)Box(70,Y,456,Height,!I?(Over?C(1,.63f,.12f):Gold):Hot);
        if(Over && I)Box(70,Y,4,Height,Sea);
        const C Icon=I?(Over?Sea:Muted):Ink;
        const float Mid=Y+Height*.5f;
        auto Glyph=[&](float X,float V,float A,float B){Line(104+X,Mid+V,104+A,Mid+B,2.7f,Icon);};
        if(!I){Glyph(-7,-12,9,0);Glyph(9,0,-7,12);Glyph(-7,12,-7,-12);}
        if(I==1)for(int J:{-8,0,8}){Glyph(-12,J,12,J);Box(J?96:108,Mid+J-4,5,8,Icon);}
        if(I==2){Glyph(-11,0,5,0);Glyph(-2,-7,5,0);Glyph(-2,7,5,0);Glyph(3,-11,11,-11);Glyph(11,-12,11,12);Glyph(3,11,11,11);}
        if(I==3)for(int A:{-1,1}){Glyph(A*6,0,A*14,0);Glyph(0,A*6,0,A*14);Box(102,Mid-2,4,4,Icon);}
        if(I==4 || I==5)for(int J=0;J<24;++J)
        {
            if(I==5 && J>=15 && J<21)continue;
            const float A=J*PI/12,B=A+PI/12;
            Glyph(10*cos(A),10*sin(A),10*cos(B),10*sin(B));
            if(I==4 && !(J%4))Glyph(9*cos(A),9*sin(A),14*cos(A),14*sin(A));
        }
        if(I==4)Box(102,Mid-2,4,4,Icon);
        if(I==5)Glyph(0,-14,0,1);
        Text(Captions[I],139,Mid-(I?14:18),I?26:32,!I?Ink:Over?Sea:I==5?Muted:Ice);
        if(Over || !I){Line(490,Mid-8,498,Mid,3,Icon);Line(498,Mid,490,Mid+8,3,Icon);}
    }
    Box(70,701,456,1,Rule);
    Text(Note.IsEmpty()?FString(Help[Active]):Note,70,718,Note.IsEmpty()?21:18,Note.IsEmpty()?Ice:Gold);
    Text(TEXT("↑ ↓   Výběr       Enter   Potvrdit       Esc   Zpět"),70,760,18,Muted);
    if(FParse::Param(FCommandLine::Get(),TEXT("NoSound"))){Box(1034,52,150,51,Deep);Text(TEXT("BEZ ZVUKU"),1109,67,18,Gold,.5);}
    bool Ask=Zone(FeedbackRow,0,782,52,244,51);
    Box(782,52,244,51,Ask?Hot:Deep);
    Text(TEXT("F8"),801,65,22,Sea);
    Text(TEXT("Zpětná vazba"),848,65,22,Ask?Sea:Ice);
    bool GuideHot=Zone(Guide,0,1192,52,188,51);
    Box(1192,52,188,51,GuideHot?Hot:Deep);
    Text(TEXT("F1"),1212,65,22,Sea);
    Text(TEXT("Jak hrát"),1256,65,22,Ice);
}
if(Page==EPage::Confirm || Page==EPage::Video)
{
    const bool Video=Page==EPage::Video;
    Box(-ExtraX,-ExtraY,1440+2*ExtraX,810+2*ExtraY,C(.001f,.006f,.012f,.78f));
    Box(310,239,820,332,Sheet);Box(310,239,820,4,Sea);
    Text(TEXT("ETERNAL ARENA    /    PŘÍLIV"),365,277,19,Sea);
    Text(Video?TEXT("Ponechat změny obrazu?"):Pending==Exit?TEXT("Ukončit hru?"):TEXT("Opustit zápas?"),365,324,41,Ice);
    Text(Video?FString::Printf(TEXT("Návrat k předchozímu nastavení za %d s."),int(FMath::Max(0,FMath::CeilToInt(Deadline-FPlatformTime::Seconds())))):
        Host?TEXT("Jako hostitel ukončíš zápas i ostatním hráčům."):TEXT("Zavřeš Eternal Arenu a vrátíš se na plochu."),365,390,23,Muted);
    Button(Return,0,365,466,346,64,Video?TEXT("Vrátit změny"):TEXT("Zpět"));
    Button(Approve,0,729,466,346,64,Video?TEXT("Ponechat"):Pending==Exit?TEXT("Ukončit"):TEXT("Opustit zápas"),true);
    return;
}
if(Page==EPage::Options)
{
    #include "HarborSettings.inl"
    return;
}
if(Page==EPage::HelpPage)
{
    Box(-ExtraX,-ExtraY,1440+2*ExtraX,810+2*ExtraY,C(.001f,.005f,.011f,.77f));
    Box(112,61,1216,690,Sheet);Box(112,61,1216,4,Sea);
    Text(TEXT("PRVNÍ ZÁPAS"),168,106,43,Ice);
    Text(TEXT("01    /    PŘÍLIV"),1269,117,22,Sea,1);
    Box(168,175,1102,1,Rule);
    auto KeyName=[&](int Id){return FPlayerPrefs::KeyName(R.Prefs.Keys[Id]);};
    auto Action=[&](int I,FString Label,FString Key)
    {
        const float Y=211+I*57;
        Text(Label,168,Y+7,23,Muted);
        Text(Key,681,Y+7,Key.Len()>23?17:22,Ice,1);
        Box(168,Y+46,513,1,Rule);
    };
    Action(0,TEXT("Pohyb"),KeyName(0)+TEXT("  ")+KeyName(1)+TEXT("  ")+KeyName(2)+TEXT("  ")+KeyName(3));
    Action(1,TEXT("Navazované skoky"),TEXT("Drž ")+KeyName(4));
    Action(2,TEXT("Střelba / druhý režim"),KeyName(5)+TEXT("   /   ")+KeyName(6));
    Action(3,TEXT("Výměna zbraně"),TEXT("1–4   /   ")+KeyName(7)+TEXT("   /   kolečko"));
    Action(4,TEXT("Výsledky"),TEXT("Tab"));
    Action(5,TEXT("Nápověda ve hře"),TEXT("F1   /   H"));
    Action(6,TEXT("Nastavení a odchod"),TEXT("Esc"));
    Text(TEXT("F8    /    Zpětná vazba a hlášení chyb"),752,570,21,Sea);
    Text(TEXT("TÝMY    /    2 NA 2"),752,216,22,Sea);
    Text(TEXT("V rychlé hře máš jednoho spojence."),752,257,24,Ice);
    Text(TEXT("Vyhrává tým s 35 body nebo ten,"),752,290,24,Ice);
    Text(TEXT("který po deseti minutách vede."),752,323,24,Ice);
    Text(TEXT("PŘÍLIV    /    120 s"),752,406,22,Gold);
    Text(TEXT("Po 55 s se rozsvítí výstraha. Máš 5 s"),752,447,24,Ice);
    Text(TEXT("na únik z jímky po rampě R1 nebo R2."),752,480,24,Ice);
    Text(TEXT("Hluboká voda tě zraňuje i přes brnění."),752,513,24,Ice);
    Button(Return,0,168,642,278,64,TEXT("Zpět"));
    Button(Training,0,666,642,286,64,TEXT("Trénink"));
    Button(Quick,0,968,642,302,64,TEXT("Rychlá hra"),true);
    return;
}
