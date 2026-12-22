#include "Practice.h"
#include "PrilivArena.h"
#include "FlowData.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Components/AudioComponent.h"

#if !UE_BUILD_SHIPPING
void ARunner::RunChecks()
{
    if (Frames!=4) return;
    int32 Errors=0,Total=0;
    auto Verify=[&](bool OK, const FString& Label)
    {
        ++Total;
        if(!OK) { ++Errors; UE_LOG(LogTemp,Error,TEXT("EA_FAIL %s; feet %s speed %s grounded %d"),*Label,*Feet().ToString(),*Speed.ToString(),int(Grounded)); }
    };
    Verify(Plant->BodyCount==37 && Capsule->GetScaledCapsuleRadius()==42 &&
        Capsule->GetScaledCapsuleHalfHeight()==96 && Eyes->IsActive(),TEXT("setup"));
    for (int I=0;I<9;++I)
    {
        Select(I);
        FVector A=Pos,B=Pos,N;
        Verify(Support(B,N,2,4) && FMath::Abs(B.Z-A.Z)<1,TEXT("start ")+FString::FromInt(I+1));
        Advance(.05,FVector::ForwardVector,false);
        ResetRun();
        Verify(Pos.Equals(A) && Ammo==8 && Hops==0 && Queue<0,TEXT("reset"));
    }
    const auto South=FVector(-1,0,0),East=FVector(0,1,0),Idle=FVector::ZeroVector;
    const auto D=Flow::At(Plant->Data,TEXT("drills"));
    for (int Rate:{60,120,240})
    {
        const double Dt=1./Rate;
        auto Run=[&](double Seconds,FVector Wish,bool Hold=false)
        {
            while (Seconds>1.e-7) { Advance(FMath::Min(Dt,Seconds),Wish,Hold); Seconds-=Dt; }
        };
        Select(0); Run(.25,East);
        Verify(FMath::Abs(Speed.Y-800)<.01 && FMath::Abs(Feet().Y-400)<1,TEXT("sprint"));
        Run(.35,Idle);
        Verify(FMath::Abs(Feet().Y-514.286)<1 && Speed.IsNearlyZero(),TEXT("brake"));
        Select(1); JumpDown(); Run(.35,East);
        const double High=Feet().Z-400;
        Verify(FMath::Abs(High-122.5)<1,TEXT("apex"));
        Run(.38,East);
        const double Span=LastSpan;
        Verify(Grounded && Landings==1 && FMath::Abs(Span-5.6)<.15,TEXT("flat landing"));
        Select(1); Run(1.46,East,true);
        Verify(Hops==3 && FMath::Abs(Speed.Size2D()-800)<1,TEXT("held jump"));
        Select(2); JumpDown(); Run(.7,Idle);
        Verify(Feet().X > -2200 && !Grounded,TEXT("slow R1"));
        Select(3); JumpDown(); Run(.72,Idle);
        Verify(Grounded && Feet().X < -2250 && FMath::Abs(Feet().Z-400)<1,TEXT("fast R1"));
        Select(4);
        const auto Recipe=Flow::At(D,TEXT("chain"));
        Run(Flow::N(Recipe,TEXT("run_s")),South); JumpDown();
        for(const auto& Phase:Recipe->GetArrayField(TEXT("air_phases_s_yaw")))
        {
            const auto& A=Phase->AsArray();
            if(A[1]->IsNull()) { Run(A[0]->AsNumber()-.09,Idle); JumpDown(); Run(.09,Idle); }
            else Run(A[0]->AsNumber(),FRotator(0,A[1]->AsNumber(),0).Vector());
        }
        Verify(FMath::Abs(Speed.Size2D()-1100)<1 && Feet().Equals(Flow::P(8,15.5,4),2),TEXT("chain speed"));
        Run(.72,Idle);
        const auto Chain=Feet();
        Verify(Hops==2 && Landings==2 && Grounded && FMath::Abs(LastSpan-7.7)<.15 && Feet().X < -2250,TEXT("chain R1"));
        Select(5); Run(.6875,-East);
        Verify(Feet().Equals(Flow::P(56.5,28,4),1),TEXT("W1 stripe"));
        Look.Pitch=-60; FireDown(); Run(1.10,Idle);
        Verify(Grounded && FMath::Abs(LastSpan-9.985)<.15 && Ammo==6 && HP==92 &&
               FMath::Abs(Feet().Z-800)<1,TEXT("W1-W3"));
        const double Flight=LastSpan/9.25;
        UE_LOG(LogTemp,Display,TEXT("EA_RATE %d apex=%.2f cm jump=%.3f m R1=%s Piston=%.4f s W3=%s"),
            Rate,High,Span,*Chain.ToString(),Flight,*Feet().ToString());
        Select(6); FireDown(); Run(.05,East); FireDown(); Run(.07,East);
        Verify(Speed.Equals(FVector(0,-925,1210),.1) && Hops==1,TEXT("piston lock"));
        Select(1); Speed=East*T.Cap; JumpDown(); Run(.1,South);
        Verify(FMath::Abs(Speed.Size2D()-1200)<.1,TEXT("cap"));
        for(double Offset:{-.001,.0,.001})
        {
            Select(0); Pos.Z+=80; Grounded=false; Edge=-T.Grace-Offset;
            JumpDown(); Advance(Dt,Idle,false);
            Verify((Hops==1)==(Offset<=0),TEXT("grace"));
            Select(0); Queue=-T.Buffer-Offset; Advance(Dt,Idle,false);
            Verify((Hops==1)==(Offset<=0),TEXT("buffer"));
        }
        for(const auto& Pair:Flow::At(Plant->Data,TEXT("drops"))->Values)
        {
            const auto Desc=Pair.Value->AsObject();
            Select(0);
            Pos=Flow::V(Desc,TEXT("edge_cm"))+FVector(0,0,T.Half+.4);
            Speed=Flow::V(Desc,TEXT("velocity_cm_s"));
            Grounded=false;
            Run(1.05,Idle);
            Verify(Grounded && Landings==1 && FMath::Abs(Feet().Z)<1,FString(Pair.Key));
        }
        // Walk off the real lips without bypassing the grounded phase.
        for (const auto& Pair:Flow::At(Plant->Data,TEXT("drops"))->Values)
        {
            Select(0);
            const auto Desc=Pair.Value->AsObject();
            FVector Dir=Flow::V(Desc,TEXT("velocity_cm_s")).GetSafeNormal();
            Pos=Flow::V(Desc,TEXT("edge_cm"))+FVector(0,0,T.Half+.4)-Dir*110;
            Run(1.34,Dir);
            Verify(Landings==1 && Grounded && FMath::Abs(Feet().Z)<1,TEXT("walk off ")+FString(Pair.Key));
        }
        // Check a solid wall and transition to sliding along it.
        Select(0);
        Run(1.4,FVector::ForwardVector);
        Verify(FMath::Abs(Feet().X+T.Radius)<2,TEXT("north wall"));
        const double Before=Feet().Y;
        Run(.25,East+FVector::ForwardVector);
        Verify(Feet().Y-Before>50 && Feet().X<=-T.Radius+.5,TEXT("wall slide"));
        Select(0); Pos.Z=T.Kill-200; Grounded=false;
        Advance(Dt,Idle,false);
        Verify(Feet().Equals(Flow::P(3,9,4),.6),TEXT("kill plane"));
        for (const TCHAR* Name:{TEXT("west"),TEXT("east"),TEXT("bridge"),TEXT("inner"),TEXT("outer")})
        {
            const auto& Nodes=Flow::At(Plant->Data,TEXT("routes_cm"))->GetArrayField(Name);
            for (int Sign:{-1,1})
            {
                bool Clear=true;
                for(int I=1;I<Nodes.Num();++I)
                {
                    int K=Sign==1?I-1:Nodes.Num()-I;
                    FVector A=Flow::Vector(Nodes[K]->AsArray()), B=Flow::Vector(Nodes[K+Sign]->AsArray());
                    Select(0);
                    Pos=A+FVector(0,0,T.Half+.4);
                    const auto Dir=(B-A).GetSafeNormal2D();
                    Support(Pos,FloorN,12,12);
                    Speed=(B-A).GetSafeNormal()*T.Speed;
                    const double Duration=(B-A).Size()/T.Speed;
                    Run(Duration,Dir);
                    if (!Feet().Equals(B,24) || !Grounded)
                    {
                        Clear=false;
                        UE_LOG(LogTemp,Warning,TEXT("EA_SEG %s %d => %s expected=%s got=%s"),Name,K,*A.ToString(),*B.ToString(),*Feet().ToString());
                    }
                }
                Verify(Clear,FString(Name)+FString::FromInt(Sign));
            }
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("ArenaRepeat")))
    {
        for(int Hz:{60,120,240})
        {
            double WorstJump=0,WorstChain=0,WorstImpulse=0;
            for(int Pass=0;Pass<100;++Pass)
            {
                auto Run=[&](double Duration,FVector Dir)
                {
                    while(Duration>1.e-8){const double H=FMath::Min(1./Hz,Duration); Advance(H,Dir,false); Duration-=H;}
                };
                Select(1); JumpDown(); Run(.725,Idle);
                WorstJump=FMath::Max(WorstJump,FMath::Abs(LastSpan-5.6));
                Verify(Landings==1 && Grounded && FMath::Abs(LastHeight-1.225)<.03 && WorstJump<.15,TEXT("repeat jump"));
                Select(4); Run(.25,South); JumpDown();
                Run(.25,FRotator(0,131.810314896,0).Vector());
                Run(.25,FRotator(0,228.189685104,0).Vector());
                Run(.11,Idle); JumpDown(); Run(.81,Idle);
                WorstChain=FMath::Max(WorstChain,FMath::Abs(LastSpan-7.7));
                Verify(Hops==2 && Landings==2 && Grounded && WorstChain<.15 && Feet().X<-2250,TEXT("repeat R1"));
                Select(5); Run(.6875,-East); Look.Pitch=-60; FireDown(); Run(1.11,Idle);
                WorstImpulse=FMath::Max(WorstImpulse,FMath::Abs(LastSpan-9.984785));
                Verify(Grounded && Landings==1 && WorstImpulse<.15 && FMath::Abs(Feet().Z-800)<1,TEXT("repeat W3"));
            }
            UE_LOG(LogTemp,Display,TEXT("EA_REPEAT hz=%d repetitions=100 maxDeviationMetres=%.4f,%.4f,%.4f"),Hz,WorstJump,WorstChain,WorstImpulse);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("EA_COMPLETE %d checks %d errors"),Total,Errors);
    FPlatformMisc::RequestExitWithStatus(false,Errors?1:0);
}
// Send events only to this world's local controller, never to the OS or another viewport.
void ARunner::InputChecks()
{
    auto* PC=CastChecked<APlayerController>(Controller);
    auto Key=[&](FKey K,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool OK,const TCHAR* What)
    {
        if (!OK) ++InputErrors;
        UE_LOG(LogTemp,Display,TEXT("EA_KEY %s %s pos=%s yaw=%.2f pitch=%.2f"),What,
            OK?TEXT("OK"):TEXT("FAIL"),*Feet().ToString(),Look.Yaw,Look.Pitch);
    };
    if (Frames==6)
    {
        Key(EKeys::W,true);
        for (auto Axis:{EKeys::MouseX,EKeys::MouseY})
            PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Axis,36.f,.016f,1,FPlatformTime::Cycles64()));
    }
    if (Frames==10)
    {
        Check(Feet().Y>300.0001,TEXT("W"));
        Check(FMath::Abs(Look.Yaw-90)>1. && FMath::Abs(Look.Pitch)>1.,TEXT("MouseXY"));
        Key(EKeys::SpaceBar,true);
    }
    if (Frames==14)
    {
        Check(Hops>=1 && Feet().Z>400,TEXT("Space"));
        Key(EKeys::W,false); Key(EKeys::SpaceBar,false); Key(EKeys::R,true);
    }
    if (Frames==16)
    {
        Check(!Hops && Feet().Equals(Flow::P(3,9,4),.6),TEXT("R"));
        Key(EKeys::R,false);
    }
    if (Frames>=18 && Frames<45)
    {
        int32 Index=(Frames-18)/3;
        static const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
                                     EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        if (Frames%3==0) Key(Numbers[Index],true);
        if (Frames%3==2)
        {
            Check(IndexNow==Index,TEXT("Start"));
            Key(Numbers[Index],false);
        }
    }
    if (Frames==46) Key(EKeys::Seven,true);
    if (Frames==48) { Key(EKeys::Seven,false); Key(EKeys::RightMouseButton,true); }
    if (Frames==51)
    {
        Check(HP==92 && Ammo==6 && Feet().Z>400,TEXT("Piston"));
        Key(EKeys::RightMouseButton,false); Key(EKeys::Tab,true); Key(EKeys::F1,true);
    }
    if (Frames==54)
    {
        Check(Detail && Help,TEXT("HUD"));
        Key(EKeys::Tab,false); Key(EKeys::F1,false);
        Key(EKeys::One,true);
    }
    if (Frames>=56 && Frames<80)
    {
        static const FKey MoveKeys[]={EKeys::A,EKeys::S,EKeys::D};
        int I=(Frames-56)/8;
        if ((Frames-56)%8==0) { Key(EKeys::One,false); Select(0); Key(MoveKeys[I],true); }
        if ((Frames-56)%8==5)
        {
            Check((I==0 && Speed.X>0)||(I==1 && Speed.Y<0)||(I==2 && Speed.X<0),TEXT("ASD"));
            Key(MoveKeys[I],false);
        }
    }
    if (Frames>=81 && Frames<108)
    {
        static const FKey Numpad[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,
            EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        const int32 Slot=(Frames-81)/3;
        if (Frames%3==0) Key(Numpad[Slot],true);
        if (Frames%3==2)
        {
            Check(IndexNow==Slot,TEXT("NumPad"));
            Key(Numpad[Slot],false);
        }
    }
    if (Frames>=108 && Frames<141)
    {
        static const FKey Buttons[]={EKeys::H,EKeys::H,EKeys::Escape,EKeys::Tab,EKeys::L,EKeys::L,
            EKeys::Add,EKeys::Subtract,EKeys::Equals,EKeys::Hyphen,EKeys::R};
        const int32 Slot=(Frames-108)/3;
        if (Frames%3==0) Key(Buttons[Slot],true);
        if (Frames%3==2)
        {
            if (Slot<3) Check(Help==(Slot==1),TEXT("H/Escape"));
            else if (Slot==3) Check(!Detail,TEXT("Tab off"));
            else if (Slot<6) Check(TrailsOn==(Slot==5),TEXT("Trails"));
            else if (Slot<10) Check(FMath::IsNearlyEqual(Sensitivity,Slot%2==0?.052:.048,1.e-6),TEXT("Sensitivity"));
            else Check(HP==100 && Ammo==8 && IndexNow==8 && Clock<.3,TEXT("Replenish"));
            Key(Buttons[Slot],false);
        }
    }
    if (Frames==143)
    {
        UE_LOG(LogTemp,Display,TEXT("EA_INPUT_COMPLETE errors=%d activeSound=%d"),InputErrors,
            int32(!Voices.IsEmpty() && IsValid(Voices[0]) && Voices[0]->IsPlaying()));
        FPlatformMisc::RequestExitWithStatus(false,InputErrors?1:0);
    }
}

void ARunner::Photo(int32 View)
{
    using namespace Flow;
    Select(0);
    auto Set=[&](FVector Point,double Yaw,double Pitch)
    {
        Pos=Point+FVector(0,0,T.Half+.4);
        Look=FRotator(Pitch,Yaw+90,0);
    };
    switch(View)
    {
        case 1: Select(8); Set(P(46.5,20.6,8),122,-13); break;
        case 2: Select(5); Set(P(61,28,4),180,4); break;
        case 3: Select(7); Set(P(24.8,16,0),37,10); break;
        case 4: Select(2); break;
        case 5: Select(6); break;
        case 6: Select(8); Set(P(45,34,8),104,-12); break;
        case 7: Select(0); break;
        case 8: Select(5); Set(P(56.5,28,4),180,-60); FireDown(); Advance(.68,FVector::ZeroVector,false); Look.Pitch=-23; break;
        case 9: Select(8); Help=true; break;
    }
    SetActorLocation(Pos);
    Controller->SetControlRotation(Look);
}

void ARunner::CaptureFrame()
{
    const double Now=FPlatformTime::Seconds();
    if(ViewShot==7 || ViewShot==8)
    {
        CurrentStudy(Now);
        return;
    }
    if (Bench)
    {
        if (Frames==1) { Select(8); StartTime=Now; }
        if (Now-StartTime>2.)
        {
            Intervals.Add((Now-LastTime)*1000);
            const double Elapsed=Now-StartTime-2.;
            const FVector Dir=Clock<5.24?FVector(-1,0,0):FVector(1,0,0);
            if (Clock>=10.48) Select(8);
            Look.Yaw=Dir.X<0?180:0;
            Controller->SetControlRotation(Look);
            Advance(FMath::Min(.08,Now-LastTime),Dir,false);
            if (Elapsed>=12.)
            {
                double TotalMS=0;
                for(double MS:Intervals) TotalMS+=MS;
                const auto Resolution=GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
                UE_LOG(LogTemp,Display,TEXT("EA_VIEWPORT %dx%d"),Resolution.X,Resolution.Y);
                Intervals.Sort();
                int32 Count=Intervals.Num();
                UE_LOG(LogTemp,Display,TEXT("EA_BENCH target=%d n=%d measured=%.2f fps median=%.3f ms p95=%.3f ms p99=%.3f ms"),
                       Bench,Count,Count*1000./TotalMS,Intervals[Count/2],Intervals[int(Count*.95)],Intervals[int(Count*.99)]);
                FPlatformMisc::RequestExit(false);
            }
        }
        LastTime=Now;
        return;
    }
    const int32 View=1+FMath::Max(0,Frames-180)/55;
    if (Frames==1 || (Frames>=180 && (Frames-180)%55==0)) Photo(View);
    if (Frames>=180 && (Frames-180)%55==40 && View<=9)
    {
        auto File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/FString::Printf(TEXT("Priliv-%d.png"),View));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
        FScreenshotRequest::RequestScreenshot(File,false,false);
        UE_LOG(LogTemp,Display,TEXT("EA_CAPTURE %s"),*File);
    }
    if (View>9) FPlatformMisc::RequestExit(false);
}
#endif
