// Panel shares the menu's safe region and its mouse, keyboard and pad targets.
if(Page==EPage::Report)
{
    Box(-ExtraX,-ExtraY,1440+2*ExtraX,810+2*ExtraY,C(.001f,.004f,.011f,.77f));
    Box(135,39,1170,732,Sheet);
    Box(135,39,1170,4,Sea);
    Box(180,75,44,3,Sea);
    Text(TEXT("P Ř Í L I V    /    DEMO    0.7 O"),239,64,18,Sea);
    Text(TEXT("Zpětná vazba"),178,93,43,Ice);
    Button(Return,0,1086,70,174,55,TEXT("Esc   Zpět"));
    if(R.Duel)Text(TEXT("Zápas běží dál"),1058,85,21,Gold,1);
    Text(TEXT("TÉMA"),180,159,18,Muted);
    for(int I=0;I<6;++I)Seg(Topic,I,180+I*181,184,175,ReportLabel(I),ReportTopic==I);
    const bool Idea=ReportTopic==5;
    if(!Idea)
    {
        Text(TEXT("JAK ČASTO SE TO DĚJE?"),180,259,18,Muted);
        for(int I=0;I<3;++I)Seg(Frequency,I,180+I*181,284,175,FrequencyLabel(I),ReportFrequency==I);
    }
    else
    {
        Text(TEXT("Co bys ve hře změnil a proč?"),180,290,24,Ice);
        Text(TEXT("Svůj námět doplň po zkopírování."),180,319,19,Muted);
    }
    Text(TEXT("PŘIPOJIT TECHNICKÉ ÚDAJE"),740,259,18,Muted);
    const bool On=Zone(IncludeStats,0,740,284,520,54);
    Box(740,284,520,54,On?Hot:Tile);
    if(On)Box(740,284,4,54,Sea);
    Box(763,301,38,20,WithStats?Sea:Rule);
    Box(WithStats?783:766,304,15,14,WithStats?Ink:Ice);
    Text(WithStats?TEXT("Ano    /    obraz, zvuk a plynulost"):TEXT("Ne    /    jen průběh hry"),822,298,22,Ice);
    Box(180,363,1080,161,Deep);
    Box(180,363,4,161,Sea);
    Box(674,387,1,112,Rule);
    Text(TEXT("ÚDAJE PŘI OTEVŘENÍ"),208,380,18,Sea);
    Text(Scene,208,411,22,Ice);
    Text(Situation,208,445,21,Muted);
    Text(GamePlace,208,479,19,Muted);
    Text(WithStats?TEXT("TECHNICKÉ ÚDAJE"):TEXT("BEZ TECHNICKÝCH ÚDAJŮ"),706,380,18,Sea);
    Text(WithStats?VideoSummary:TEXT("Vynecháme nastavení i časy snímků."),706,418,21,Ice);
    Text(WithStats?Timing:FString(),706,458,21,Muted);
    Text(TEXT("Zkopíruj podklad a doplň popis. Odeslání na GitHubu je veřejné a vyžaduje účet."),180,545,22,Ice);
    Text(TEXT("Hra nic neodesílá. Nepřikládej adresy, kód LAN ani osobní údaje."),180,579,20,Muted);
    Button(CopyReport,0,180,630,341,60,TEXT("Kopírovat podklad"),true);
    Button(SaveReport,0,531,630,329,60,TEXT("Uložit TXT"));
    Button(OnlineReport,0,870,630,390,60,TEXT("Otevřít GitHub"));
    Text(Note.IsEmpty()?TEXT("Šipky    Výběr       Enter    Potvrdit       F8    Zavřít"):Note,180,714,19,Note.IsEmpty()?Muted:Sea);
    if(!SavedReport.IsEmpty())Text(TEXT("%LOCALAPPDATA%\\EternalArena\\Saved\\Hlaseni"),1260,714,18,Muted,1);
    return;
}
