#include "DrySurvey.h"
#if !UE_BUILD_SHIPPING
#include "Duel.h"
#include "Practice.h"
#include "PrilivArena.h"
#include "FlowData.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Controller.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"

using namespace Tide;

void FDrySurvey::Run(FDuel& D,const Flow::Doc& Job)
{
    auto& R=D.R;
    const auto Data=R.Plant->Data;
    const FVector Offset(0,0,R.T.Half+.4), Eyes(0,0,R.T.Eye);
    const FString Id=Job->GetStringField(TEXT("id"));
    const int Pad=Flow::N(Job,TEXT("pad"));
    const bool Boost=Id==TEXT("piston"), Drop=Flow::At(Data,TEXT("drops"))->HasField(Id);
    const auto& Tape=Job->GetArrayField(TEXT("tape"));
    TArray<FVector> Path;
    for (const auto& V:Job->GetArrayField(TEXT("cm"))) Path.Add(Flow::Vector(V->AsArray())+Offset);
    if (Path.IsEmpty() || Pad<0 || Pad>14 || (!Boost && !Drop && Path.Num()<2))
        UE_LOG(LogTemp,Fatal,TEXT("Invalid dry run"));
    FPlayer Body;
    Body.Active=1; Body.Life=1; Body.Pos=Path[0];
    Body.Yaw=Flow::N(Job,TEXT("yaw"));
    if (Drop)
    {
        Body.Ground=0;
        Body.Speed=Flow::V(Flow::At(Flow::At(Data,TEXT("drops")),*Id),TEXT("velocity_cm_s"));
    }
    if (Boost)
    {
        Body.Weapon=1; Body.Owned=3; Body.Ammo=8;
        Body.Pitch=Flow::N(Flow::At(Flow::At(Data,TEXT("drills")),TEXT("piston")),TEXT("pitch_deg"));
    }
    const auto Starts=Flow::At(Data,TEXT("spawns"));
    auto Start=[&](int I){return Flow::At(Starts,*FString::Printf(TEXT("S%d"),I));};
    int Near=0, Hidden=0, Cover=0, Gun=0, Supply=0;
    FVector Threat{};
    auto Blocked=[&](){return D.Wall(Threat,Body.Pos) && D.Wall(Threat,Body.Pos+Eyes);};
    if (Pad)
    {
        Body.Pos=Flow::V(Start(Pad),TEXT("center_cm"))+FVector(0,0,.4);
        Body.Yaw=Flow::N(Start(Pad),TEXT("yaw_deg"));
        double Shortest=1.e10;
        int Visible=0, Front=0;
        for (int I=1;I<=14;++I) if (I!=Pad)
        {
            const FVector Target=Flow::V(Start(I),TEXT("center_cm"))+FVector(0,0,.4);
            Threat=Target+Eyes;
            if (Blocked()) continue;
            const auto Gap=Target-Body.Pos;
            Visible|=1<<(I-1);
            if (FMath::Abs(FMath::FindDeltaAngleDegrees(double(Body.Yaw),Gap.Rotation().Yaw))<=52.5)
                Front|=1<<(I-1);
            if (Gap.Size()<Shortest) { Near=I; Shortest=Gap.Size(); }
        }
        if (Near) Threat=Flow::V(Start(Near),TEXT("center_cm"))+FVector(0,0,.4)+Eyes;
        UE_LOG(LogTemp,Display,TEXT("SURVEY sight %d %d %d %d"),Pad,Visible,Front,Near);
    }

    // Earliest sustained occlusion from the nearest initially visible start.
    // Evaluate ordinary forward input at 15-degree intervals, independently of the weapon run.
    if (Pad && Near)
    {
        int First=0, Heading=0;
        D.Silent=true;
        const FPlayer Origin=Body;
        for (int Yaw=-180;Yaw<180;Yaw+=15)
        {
            FIntent Input;
            Input.Yaw=Yaw; Input.Forward=1;
            int Streak=0;
            Body=Origin;
            for (int I=1;I<=135;++I)
            {
                D.Simulate(0,Body,Input);
                Streak=Blocked()?Streak+1:0;
                if (Streak==15)
                {
                    if (!First || I-14<First) { First=I-14; Heading=Yaw; }
                    break;
                }
            }
        }
        Body=Origin;
        UE_LOG(LogTemp,Display,TEXT("SURVEY cover %d %d %d"),Pad,First,Heading);
    }
    Body.Spawn=Body.Pos;
    D.State=FState{};
    D.History.Reset();
    D.Ever=true;
    D.Pending.Reset();
    D.Silent=true;
    TArray<FPlayer> Past;
    TArray<FIntent> Inputs;
    TArray<FVector> Centers;
    Centers.Add(Body.Pos);
    int Gate=1;
    auto Report=[&](const FIntent& C,int Pass,double Error)
    {
        const auto Feet=Body.Pos-Offset;
        UE_LOG(LogTemp,Display,TEXT("SURVEY step %s %u %d %d %d %d %d %d %d %d %s %d %.5f"),
            *Id,C.Seq,FMath::RoundToInt32(C.Yaw*100.),C.Forward,C.Keys,
            FMath::RoundToInt32(Feet.X*10),FMath::RoundToInt32(Feet.Y*10),FMath::RoundToInt32(Feet.Z*10),
            Body.Ground,Pass,D.Contact.IsEmpty()?TEXT("-"):*D.Contact,Body.HP,Error);
    };
    D.Contact.Reset();
    FIntent SeedInput;
    SeedInput.Yaw=Body.Yaw;
    Report(SeedInput,0,-1);
    UE_LOG(LogTemp,Display,TEXT("SURVEY initial %s %.2f %.2f %.2f %.2f %d"),*Id,Body.Pitch,
        Body.Speed.X,Body.Speed.Y,Body.Speed.Z,Body.Weapon);
    const int Length=Tape.Num()?Tape.Num():3000;
    for (int I=1;I<=Length;++I)
    {
        FIntent C;
        C.Seq=I; C.Life=Body.Life; C.Weapon=Body.Weapon; C.Pitch=Body.Pitch;
        if (Tape.Num())
        {
            const auto& In=Tape[I-1]->AsArray();
            if (In.Num()!=3) UE_LOG(LogTemp,Fatal,TEXT("Invalid dry input"));
            C.Yaw=In[0]->AsNumber()*.01;
            C.Forward=In[1]->AsNumber(); C.Keys=In[2]->AsNumber();
        }
        else if (Drop || Boost)
        {
            C.Yaw=Body.Yaw;
            if (Boost && I==1) C.Keys=Alternate;
        }
        else
        {
            const auto Delta=Path[Gate]-Body.Pos;
            C.Forward=1;
            C.Yaw=FMath::RoundToInt32((Delta-Body.Speed*.07).Rotation().Yaw*100.)*.01;
        }
        Past.Add(Body); Inputs.Add(C);
        D.Contact.Reset();
        D.Simulate(0,Body,C);
        Body.Ack=I;
        const FString Touch=D.Contact;
        Centers.Add(Body.Pos);
        int Passed=0;
        if (Path.IsValidIndex(Gate) && FVector::Dist2D(Body.Pos,Path[Gate])<=45 &&
            FMath::Abs(Body.Pos.Z-Path[Gate].Z)<32) Passed=Gate++;

        // Reconcile a deliberately biased prediction using the real snapshot reader,
        // starting four inputs back. Never feed the test offset into the next input.
        double Error=-1;
        if (I%30==0)
        {
            FState Snapshot=D.State;
            Snapshot.P[0]=Past[I-4];
            D.Pending.Reset();
            for (int J=I-4;J<I;++J) D.Pending.Add(Inputs[J]);
            D.Local=Body;
            D.Local.Pos.X+=25;
            D.Read(Snapshot);
            D.Silent=true;
            Error=FVector::Dist(Body.Pos,D.Local.Pos)*10;
            D.Contact=Touch;
        }
        Report(C,Passed,Error);
        if (Pad)
        {
            if (Near && !Cover)
            {
                Hidden=Blocked()?Hidden+1:0;
                if (Hidden==15) Cover=I-14;
            }
            FVector Before[Capacity]{};
            Before[0]=Past.Last().Pos;
            D.State.Frame=I; D.State.P[0]=Body;
            D.Supplies(Before);
            Body=D.State.P[0];
            if (!Gun && Body.Owned!=1) { Gun=I; Supply=Body.LastSite+1; }
        }
        const bool Done=Drop||Boost?(Body.Ground && I>1):Gate==Path.Num();
        if (Done && !Tape.Num()) break;
    }
    UE_LOG(LogTemp,Display,TEXT("SURVEY end %s %d %d %d %d %d"),*Id,Gate-1,Cover,Gun,Supply,Body.Ammo);
    if (Drop || Boost)
    {
        for (int I:{0,Centers.Num()/2,Centers.Num()-1})
            Views.Add({FString::Printf(TEXT("%s-%03d"),*Id,I),Centers[I],FRotator(-22,Body.Yaw,0)});
    }
}

void FDrySurvey::Measure(FDuel& D)
{
    auto& R=D.R;
    R.Plant->SetActorTickEnabled(false);
    FString Json;
    Flow::Doc Spec;
    if (!FFileHelper::LoadFileToString(Json,*(Folder/TEXT("job.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Spec))
        UE_LOG(LogTemp,Fatal,TEXT("Unreadable survey job"));
    FFileHelper::SaveStringToFile(R.Plant->Manifest,*(Folder/TEXT("manifest.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    const FVector Offset(0,0,R.T.Half+.4), Eyes(0,0,R.T.Eye);
    for (const auto& Row:Spec->GetArrayField(TEXT("views")))
    {
        const auto V=Row->AsObject();
        Views.Add({V->GetStringField(TEXT("id")),Flow::V(V,TEXT("feet"))+Offset,
            FRotator(Flow::N(V,TEXT("pitch")),Flow::N(V,TEXT("yaw")),0)});
    }
    for (const auto& Job:Spec->GetArrayField(TEXT("jobs"))) Run(D,Job->AsObject());
    // Replay movement from a recorded client opening. Do not copy any measured
    // positions back into the pawn and do not simulate opponents or fabricate hits.
    for (const auto& Clip:Spec->GetArrayField(TEXT("clips")))
    {
        const auto Entry=Clip->AsObject();
        const auto Start=Flow::At(Flow::At(R.Plant->Data,TEXT("spawns")),*Entry->GetStringField(TEXT("start")));
        FPlayer Body;
        Body.Life=1; Body.Active=1;
        Body.Pos=Body.Spawn=Flow::V(Start,TEXT("center_cm"))+FVector(0,0,.4);
        Body.Yaw=Flow::N(Start,TEXT("yaw_deg"));
        D.Silent=true;
        int Step=0;
        for (const auto& Line:Entry->GetArrayField(TEXT("inputs")))
        {
            const auto& A=Line->AsArray();
            if (A.Num()!=6) UE_LOG(LogTemp,Fatal,TEXT("Invalid movement clip"));
            FIntent C;
            C.Life=1; C.Seq=++Step;
            C.Yaw=A[0]->AsNumber(); C.Pitch=A[1]->AsNumber();
            C.Forward=A[2]->AsNumber(); C.Right=A[3]->AsNumber();
            C.Keys=A[4]->AsNumber(); C.Weapon=A[5]->AsNumber();
            D.Simulate(0,Body,C);
            const auto Feet=Body.Pos-Offset;
            UE_LOG(LogTemp,Display,TEXT("SURVEY clip %s %d %d %d %d %d"),*Entry->GetStringField(TEXT("id")),Step,
                FMath::RoundToInt32(Feet.X*10),FMath::RoundToInt32(Feet.Y*10),FMath::RoundToInt32(Feet.Z*10),Body.Ground);
        }
    }

    // Same shooter position for both exits. Test both a torso and a head target.
    for (int X=-3;X<=3;++X) for (int Y=-3;Y<=3;++Y) if (X*X+Y*Y<=9)
    {
        const FVector A=D.Site[2].Pos+Offset+Eyes+FVector(-50*Y,50*X,0);
        if (R.GetWorld()->OverlapBlockingTestByChannel(A-Eyes,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(R.T.Radius,R.T.Half),FCollisionQueryParams(NAME_None,false,&R))) continue;
        for (int Exit=0;Exit<4;++Exit) for (int Along=0;Along<=12;++Along)
        {
            int Mask=0;
            const double T=Along/12.;
            for (int Lane=-2;Lane<=2;++Lane)
            {
                const FVector Points[]={Flow::P(18-12*T,19+Lane,4*T),Flow::P(54+12*T,37+Lane,4*T),
                    Flow::P(46+Lane,12+8*T,4+4*T),Flow::P(46+Lane,44-8*T,4+4*T)};
                const FVector B=Points[Exit]+Offset;
                if (!D.Wall(A,B) || !D.Wall(A,B+Eyes)) Mask|=1<<(Lane+2);
            }
            UE_LOG(LogTemp,Display,TEXT("SURVEY exit %d %d %d %d %d"),X,Y,Exit+1,Along,Mask);
        }
    }
    for (const auto& V:Views)
    {
        for (const TCHAR C:V.Id) if (!(FChar::IsAlnum(C) || C=='-'))
            UE_LOG(LogTemp,Fatal,TEXT("Invalid dry view"));
        const auto A=V.Center+Eyes;
        UE_LOG(LogTemp,Display,TEXT("SURVEY view %s %.3f %.3f %.3f %.3f %.3f %.2f"),
            *V.Id,A.X,A.Y,A.Z,V.Rotation.Pitch,V.Rotation.Yaw,R.Eyes->FieldOfView);
    }
    if (!Spec->GetBoolField(TEXT("render"))) Views.Reset();
}

void FDrySurvey::Depth(FDuel& D,const FView& View)
{
    constexpr int W=480,H=270;
    const auto A=View.Center+FVector(0,0,D.R.T.Eye);
    const FRotationMatrix Axes(View.Rotation);
    const auto Forward=Axes.GetUnitAxis(EAxis::X);
    const auto Right=Axes.GetUnitAxis(EAxis::Y);
    const auto Up=Axes.GetUnitAxis(EAxis::Z);
    const double Factor=FMath::Tan(FMath::DegreesToRadians(D.R.Eyes->FieldOfView*.5))/W;
    TArray<uint16> Depths;
    Depths.Reserve(W*H);
    for (int Y=0;Y<H;++Y) for (int X=0;X<W;++X)
    {
        const auto Ray=Forward+Factor*((2*X+1-W)*Right+(H-2*Y-1)*Up);
        FHitResult Hit;
        const bool Block=D.Wall(A,A+Ray*11000,0,&Hit);
        Depths.Add(Block?FMath::Max(1,FMath::RoundToInt32(Hit.Distance)):0);
    }
    FFileHelper::SaveArrayToFile(MakeArrayView(reinterpret_cast<const uint8*>(Depths.GetData()),Depths.Num()*2),
        *(Folder/(View.Id+TEXT(".u16"))));
}

void FDrySurvey::Tick(FDuel& D)
{
    if (!Frame) Measure(D);
    const int Index=Frame/20;
    if (!Views.IsValidIndex(Index))
    {
        UE_LOG(LogTemp,Display,TEXT("SURVEY done"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& V=Views[Index];
    D.R.SetActorLocation(V.Center);
    D.R.GetController()->SetControlRotation(V.Rotation);
    D.R.Look=V.Rotation;
    if (Frame%20==0) Depth(D,V);
    if (Frame%20==16) FScreenshotRequest::RequestScreenshot(Folder/(V.Id+TEXT(".png")),false,false);
    ++Frame;
}
#endif
