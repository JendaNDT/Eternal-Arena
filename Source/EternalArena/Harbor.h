#pragma once
#include "Duel.h"

class AFlowHUD;
class UCanvas;

// The game owns one front end for the local seat. Even a solo match uses a
// separate authoritative state and a normal UDP client with its own socket.
class FHarbor
{
public:
    explicit FHarbor(ARunner& In);
    bool Showing() const { return Page!=EPage::Game; }
    bool Tick(float Dt);
    void Paint(AFlowHUD& H,UCanvas& Canvas);
    void Digit(int D);
    void Close();
private:
    enum class EPage { Home, Game, Leave };
    enum EChoice { Route, Mode, Count, Level, WaterMode, LocalIp, Address, Pass, Start, Training, Exit, Map, Back, Home, Volume, Gentle };
    struct FTarget { int Row, Value; float X,Y,W,H; };
    ARunner& R;
    Tide::FRules Settings;
    FGuid Identity=FGuid::NewGuid();
    TSharedPtr<FDuel> Host;
    EPage Page=EPage::Home;
    int Tab=0, Focus=Start, Bots=3, Skill=3, Port=28742;
    bool Teams=true, Cycling=true, LocalJoin=false, Details=false, Replace=false, UsingMouse=false;
    FString Local, Remote, Room, Shared, Note;
    TArray<FTarget> Targets;
    FVector2D Pointer=FVector2D(-1,-1);
    float Scale=1, OffsetX=0, OffsetY=0;
    int Hover=-1;
    double Time=0;
    void ChoosePage(EPage To);
    void Handle(FKey K);
    void Click(float X,float Y);
    void Aim(float X,float Y);
    void Choose(int Row,int Value);
    void Begin();
    void ConfigureNetwork();
    FString* Field();
    TArray<int> Rows() const;
#if !UE_BUILD_SHIPPING
    FVector2D Simulated=FVector2D(-1,-1);
    bool Guest=false, Paired=false;
    int Test=0;
    double Due=0;
    FString Shots;
    void Trial();
#endif
};
