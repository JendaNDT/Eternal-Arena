#include "Practice.h"
#include "Duel.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
using namespace Tide;

// Self-contained 60 Hz exhibit. This path is only reached from a local game
// without host/join flags. No console command can grant a network inventory.
void FDuel::ArsenalWalk(double Dt)
{
    auto* PC=Cast<APlayerController>(R.GetController());
    Last=FPlatformTime::Seconds();
    if(!WalkBegin) WalkBegin=Last+.75;
    const double t=FMath::Max(0.,Last-WalkBegin);
    const bool Audit=R.AudioTest && FParse::Param(FCommandLine::Get(),TEXT("ArsenalAudit"));
    if(t>=(Audit?47.:35.) || (PC && PC->WasInputKeyJustPressed(EKeys::Escape)))
    {
        FPlatformMisc::RequestExit(false); return;
    }
    const FVector Offset(0,0,R.T.Half+.4);
    auto At=[&](double X,double Y,double Z=0.){return FVector(-100*Y,100*X,100*Z)+Offset;};
    auto& A=State.P[0];
    auto& B=State.P[1];
    static constexpr int Stands[]={0,3,2,6,8,12,5};
    while(ExhibitStep<int(t*60))
    {
        const int N=++ExhibitStep;
        const int Scene=N/240,Q=N%240;
        const uint32 First=State.LastCue;
        State.Frame=State.Tick=N+1; State.Goal=Rules.TeamGoal;
        State.ActiveSteps=N<1080?N:N<1260?4260+N-1080:N>=1935?4440:1550+N-1260;
        State.Remaining=Rules.Time-State.ActiveSteps;
        if((!Q && N<1080) || N==1080 || N==1260)
        {
            for(auto& Bolt:State.Bolts)Bolt=FBolt{};
            for(auto& Z:State.Traps) Z=FTrap{};
            Flashes.Reset();
            for(int I=0;I<2;++I)
            {
                auto& P=State.P[I];
                P=FPlayer{}; P.Active=I==0 || N<960 || (N>=1080 && N<1260);
                P.Life=N*2+I+1;P.Number=P.Active?I+1:0;P.Team=I+1;P.Shield=0;
                P.Owned=15; P.Ammo=8;P.Comb=10;P.Spindle=5;
                P.Weapon=N<960?Scene:N<1080?1:0;
                P.Yaw=I?-90:90;P.Pitch=I?-3:-4;
                P.Pos=P.Spawn=At(I?34.:27.,19.);
            }
            if(N>=1260)A.Owned=1;
        }
        if(N>=2100)
        {
            // Fixed poses on the actual map for checking shoulder clearance.
            int W=(N-2100)/180,PhaseAt=(N-2100)%180;
            A.Owned=B.Owned=15; A.Weapon=B.Weapon=W; A.Yaw=90;
            A.Pitch=PhaseAt<30?75:PhaseAt<65?-10:PhaseAt<90?-70:4;
            A.Speed=PhaseAt<35?FVector(0,800,0):FVector::ZeroVector;
            A.Stride=N*13.;
            A.Pos=PhaseAt<90?At(29.54,28):At(24,19);
            if(PhaseAt>=135) {A.Pos=At(17,19,1./3.); A.Yaw=-90; A.Pitch=17;}
            State.ActiveSteps=PhaseAt>=90 && PhaseAt<135?4300:2160;
            B.Active=PhaseAt>=90; B.Number=B.Active?2:0; B.Life=4000+W;B.Team=2;B.Shield=0;
            B.Pos=PhaseAt<135?At(27.,18.5):At(14.1,19.5,1.3);
            B.Pitch=-10; B.Yaw=PhaseAt<135?-128:48;
            Listening=FString(NameOf(W))+TEXT("   /   kontrola úchopu");
        }
        else if(N<960)
        {
            static const TCHAR* Captions[][2]={
                {TEXT("Spona   A   /   automat"),TEXT("Spona   B   /   odraz kotouče")},
                {TEXT("Píst   A   /   exploze"),TEXT("Píst   B   /   tlaková vlna")},
                {TEXT("Hřeben   A   /   devět paprsků"),TEXT("Hřeben   B   /   tři hroty")},
                {TEXT("Vřeteno   A   /   přesný paprsek"),TEXT("Vřeteno   B   /   pole")}};
            Listening=Captions[Scene][Q>=118];
            if(Q==118)
            {
                if(Scene==0) {A.Pos=At(26,26); A.Pitch=-2; A.Yaw=105; B.Pos=At(26,30);}
                if(Scene==1) B.Pos=At(31.3,19);
                if(Scene==2) { B.Pos=At(33,20.8); A.Pitch=-10; }
                if(Scene==3) { B.Pos=At(34,21); A.Pitch=-12; }
            }
        }
        else if(N<1080)
        {
            Listening=TEXT("Píst   B   /   odraz od podlahy");
            A.Pitch=N<1022?-61:-19;
        }
        else if(N<1260)
        {
            A.Yaw=-90;B.Yaw=90;A.Pitch=-3;
            A.Pos=At(24.,19.);B.Pos=At(19.,19.);
            Listening=TEXT("Ponor   /   palba v jímce");
        }
        else
        {
            const int K=Stands[FMath::Min((N-1260)/75,6)];
            const auto& S=Site[K];
            const TCHAR* Labels[]={TEXT("Píst"),TEXT("Hřeben"),TEXT("Vřeteno"),TEXT("Štít +25"),
                TEXT("Zdraví"),TEXT("Články"),TEXT("Štít +50")};
            Listening=S.Id+TEXT("   /   ")+Labels[FMath::Min((N-1260)/75,6)];
            if(N>=1710)Listening=N<1760?TEXT("B1   /   brnění +50"):N<1820?TEXT("B1   /   odebráno"):
                N<1880?TEXT("B1   /   do obnovy 1 s"):N<1935?TEXT("B1   /   znovu dostupné"):TEXT("B1   /   pod vodou");
            A.Pos=S.Pos+Offset+FVector(K==5?300:228,0,0);
            A.Yaw=180; A.Pitch=-20;
            if(N==1760)A.Pos=S.Pos+Offset;
            // Cut to the last second of B1's actual 30 s cooldown.
            if(N>=1820 && N<1880) State.Ready[5]=1881;
        }
        R.Look=A.Aim();R.SetActorLocation(A.Pos);
        Server=Silent=true;
        if(N<1260)
        {
            FIntent Input;
            Input.Life=A.Life;Input.Seq=++A.Ack;Input.Yaw=A.Yaw;Input.Pitch=A.Pitch;Input.Weapon=A.Weapon;
            if(N<960)
            {
                if(Q==45 || (!Scene && Q>45 && Q<=66))Input.Keys=Trigger;
                if(Q==141)Input.Keys=Alternate;
                if(Q==97)
                {
                    B.Ack=N+1;
                    Shoot(1,Scene==0?Beam:Scene==1?Pressure:Scene==2?Fan:Needle);
                }
            }
            else if(N==998) Input.Keys=Alternate;
            else if(N>=1110 && N<=1140) Input.Keys=Trigger;
            if(N==1180) Input.Keys=Alternate;
            Simulate(0,A,Input,State.ActiveSteps);
            ResolveHits();Projectiles();Traps();
            if(N>=1080)FloodDamage();
        }
        if(N==1760 || N==1880)
        {
            FVector Before[Capacity]={};
            Before[0]=A.Pos;
            Supplies(Before);
            if(N==1760){Receipt=TEXT("B1    /    Brnění    50 / 75");ReceiptTime=1.1;}
        }
        Server=Silent=false;
        for(uint32 J=First;J<State.LastCue;++J)
        {
            auto& E=Events[J%UE_ARRAY_COUNT(Events)];
            Present(E);
            if(E.Kind==Collect)R.Tone(22);
        }
    }
    Local=A;Remote[1]=B;
    Apply(Local);R.SetActorLocation(Local.Pos);R.Look=Local.Aim();
    if(PC) PC->SetControlRotation(R.Look);
    ReceiptTime=FMath::Max(0.,ReceiptTime-Dt);
    WaterView(Dt);Footfalls(Dt);R.AudioFrame(Dt);Visuals(Dt);
#if !UE_BUILD_SHIPPING
    constexpr double Times[]={.77,1.66,2.43,2.525,4.875,5.04,6.47,8.794,9.66,10.55,12.92,14.48,
        14.94,15.78,16.765,17.29,18.55,19.74,21.61,22.94,24.12,25.32,26.61,27.8,28.96,29.86,30.77,31.72,33.53,
        35.4,35.86,36.29,36.85,37.76,38.4,38.86,39.29,39.85,40.76,41.4,41.86,42.29,42.85,43.76,44.4,44.86,45.29,45.85,46.76};
    if(R.AudioTest && WalkMarker+1<int(UE_ARRAY_COUNT(Times)) && t>=Times[WalkMarker+1])
    {
        ++WalkMarker;
        UE_LOG(LogTemp,Display,TEXT("GEAR frame=%d t=%.3f tool=%d wet=%d shield=%d ready=%u live=%d"),
            WalkMarker+1,t,A.Weapon,Site[5].Covered,A.Armor,State.Ready[5],State.Traps[0].Until>State.Frame);
        FString Folder;
        if(FParse::Value(FCommandLine::Get(),TEXT("WalkShots="),Folder))
        {
            IFileManager::Get().MakeDirectory(*Folder,true);
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("Zbrane-%02d.png"),WalkMarker+1),false,false);
        }
    }
#endif
}
