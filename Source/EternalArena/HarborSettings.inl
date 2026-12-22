const TCHAR* Titles[]={TEXT("Obraz"),TEXT("Zvuk"),TEXT("Myš a HUD"),TEXT("Klávesy")};
const TCHAR* Labels[]={
    TEXT("Režim obrazovky"),TEXT("Rozlišení okna"),TEXT("Limit snímků"),TEXT("Vertikální synchronizace"),
    TEXT("Rozlišení scény"),TEXT("Vyhlazování hran"),TEXT("Stíny"),
    TEXT("Celková hlasitost"),TEXT("Souboj a pohyb"),TEXT("Prostředí"),TEXT("Výstrahy"),TEXT("Šetrný obraz"),
    TEXT("Citlivost myši"),TEXT("Obrátit svislou osu"),TEXT("Zorné pole"),TEXT("Zaměřovač"),
    TEXT("Barva zaměřovače"),TEXT("Velikost zaměřovače"),TEXT("Měřič FPS"),
    TEXT("Vpřed"),TEXT("Vlevo"),TEXT("Vzad"),TEXT("Vpravo"),TEXT("Skok"),TEXT("Hlavní výstřel"),
    TEXT("Druhý výstřel / odraz"),TEXT("Další zbraň")};
Box(-ExtraX,-ExtraY,1440+2*ExtraX,810+2*ExtraY,C(.002f,.009f,.018f,.84f));
Box(68,49,1304,717,Sheet);
Box(68,49,1304,4,Sea);
Text(TEXT("NASTAVENÍ"),110,82,45,Ice);
Text(R.Duel?TEXT("ZÁPAS BĚŽÍ DÁL"):TEXT("ETERNAL ARENA    /    PŘÍLIV"),1326,99,19,R.Duel?Gold:Sea,1);
Box(111,157,1216,1,Rule);
for(int I=0;I<4;++I)
{
    float Y=189+I*66;
    bool HotTab=Zone(Section,I,110,Y,292,60);
    bool Active=I==Category;
    Box(110,Y,292,60,Active?Hot:HotTab && UsingMouse?Tile:Deep);
    if(Active)Box(110,Y,4,60,Sea);
    Text(FString::Printf(TEXT("0%d"),I+1),132,Y+20,17,Active?Sea:Muted);
    Text(Titles[I],183,Y+15,26,Active?Sea:Ice);
    if(HotTab && (Active || UsingMouse))Text(TEXT("›"),371,Y+8,37,Ice);
}
if(Category==2)
{
    Box(110,478,292,110,Tile);
    DrawSight(Draft,256,532,Line,Box);
}
else
{
    Text(Category==0?TEXT("Velikost okna se přizpůsobí"):Category==1?TEXT("Šetrný obraz tlumí záblesky"):TEXT("F1 / H    Nápověda"),110,482,20,Muted);
    Text(Category==0?TEXT("ploše. Na potvrzení"):Category==1?TEXT("a pohyb kamery. Výstrahy"):TEXT("1–4         Výběr zbraně"),110,513,20,Muted);
    Text(Category==0?TEXT("budeš mít 15 sekund."):Category==1?TEXT("zůstanou viditelné."):TEXT("Esc         Nabídka"),110,544,20,Muted);
}
for(int J=0;J<Length();++J)
{
    const int Id=First()+J, Row=Setting+Id;
    float Y=189+J*54;
    bool IsKey=Id>=19;
    bool Range=(Id>=7 && Id<=10) || Id==4 || Id==12 || Id==14 || Id==17;
    bool Over=Zone(Row,1,456,Y,872,49);
    bool LeftOver=false,RightOver=false;
    if(!IsKey)
    {
        LeftOver=Zone(Row,-1,1076,Y,52,49);
        RightOver=Zone(Row,1,1276,Y,52,49);
        Over|=LeftOver||RightOver;
    }
    if(Range)Over|=Zone(Row,100,835,Y,228,49);
    Box(456,Y,872,49,Over?Hot:J%2?Tile:Deep);
    if(Over)Box(456,Y,4,49,Sea);
    Text(Labels[Id],480,Y+11,23,Ice);
    if(Range)
    {
        float F=Id==4?(Draft.Render-60)/40.f:Id==12?(Draft.Mouse-2)/38.f:Id==14?(Draft.Angle-90)/25.f:
            Id==17?(Draft.ReticleScale-75)/75.f:Id==7?Draft.Master*.1f:Id==8?Draft.Effects*.1f:
            Id==9?Draft.Surround*.1f:Draft.Warnings*.1f;
        Box(846,Y+22,206,5,Rule);
        if(F>0)Box(846,Y+22,F*206,5,Sea);
        Box(842+F*206,Y+15,8,19,Ice);
    }
    if(!IsKey)
    {
        for(int Sign:{-1,1})
        {
            float U=1202+Sign*100;
            const auto Shade=UsingMouse && (Sign>0?RightOver:LeftOver)?Gold:Over?Ice:Muted;
            Line(U-Sign*4,Y+17,U+Sign*3,Y+24,2.5,Shade);
            Line(U+Sign*3,Y+24,U-Sign*4,Y+31,2.5,Shade);
        }
    }
    bool Waiting=IsKey && Capture==Id-19;
    Text(Waiting?TEXT("Stiskni klávesu"):Draft.Value(Id),1202,Y+12,21,Waiting?Gold:Sea,.5);
}
if(Category==0)
{
    const int ActivePreset=Draft.Quality();
    Box(456,567,872,49,Deep);
    Text(ActivePreset<0?TEXT("Vlastní profil"):TEXT("Profil obrazu"),480,579,22,Ice);
    for(int I=0;I<3;++I)
    {
        const float X=700+I*210;
        bool Active=ActivePreset==I;
        bool Lit=Zone(PicturePreset,I,X,567,207,49) && (UsingMouse || Active || (ActivePreset<0 && I==1));
        Box(X,567,207,49,Active?Sea:Lit?Hot:Tile);
        if(Lit)Box(X,613,207,3,Gold);
        Text(FPlayerPrefs::QualityLabel(I),X+104,579,22,Active?Deep:Lit?Gold:Ice,.5);
    }
    if(R.TemporaryVideo)Text(TEXT("Nouzový obraz"),110,581,21,Gold);
}
if(Category==1)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("NoSound")))
        Text(TEXT("Hra běží bez zvuku. Změny uslyšíš při běžném spuštění."),480,515,22,Gold);
    else if(!Draft.Master || !Draft.Warnings)
        Text(TEXT("Siréna bude tichá. Sleduj odpočet a šipky na rampách."),480,515,22,Gold);
}
Text(!Note.IsEmpty()?Note:Capture>=0?TEXT("Nová klávesa nebo tlačítko myši    /    Esc zruší přiřazení"):
    Category==3?TEXT("Vyber akci a stiskni Enter. Písmena H, L a R mají pevnou funkci."):
    TEXT("↑ ↓    Výběr      ← →    Změna      Esc    Zpět bez uložení"),110,636,20,!Note.IsEmpty()?Gold:Muted);
Button(Discard,0,110,685,292,58,TEXT("Zpět"));
Button(Default,0,759,685,269,58,TEXT("Výchozí hodnoty"));
Button(Apply,0,1044,685,284,58,TEXT("Použít"),true);
