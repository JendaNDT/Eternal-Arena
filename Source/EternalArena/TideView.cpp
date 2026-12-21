#include "Duel.h"
#include "Practice.h"
#include "PrilivArena.h"
#include "PrilivMesh.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

using namespace Tide;

void FDuel::WaterView(double Dt)
{
    // One audible edge per authoritative round and period, even when prediction
    // rolls back through the same warning or a duplicate snapshot arrives.
    const uint32 N=Forecast();
    const auto PhaseNow=Basin.Phase(N);
    const int CueId=Alarm.Advance(Basin,State.Session,State.Round,N,Fighting());
    if(CueId)
    {
        R.Tone(CueId);
        if(CueId!=26) {
            UE_LOG(LogTemp,Display,TEXT("TIDE alarm round=%u cycle=%d step=%u audio=%d type=%d volume=%d"),
                State.Round,N/Basin.Boundary[4],N,R.SoundStage.IsValid() && !R.Voices.IsEmpty(),CueId,R.WarningLevel);
        } else UE_LOG(LogTemp,Display,TEXT("TIDE pulse round=%u step=%u"),State.Round,N);
    }
    if(ShockLife!=Local.Life)
    {
        ShockLife=Local.Life;ShockSeen=0;SoundGap=0;AirWash=0;Under=false;Immersion=0;
    }
    const auto Eye=R.GetActorLocation()+AxisZ*R.T.Eye;
    const bool Now=Local.Alive() && Basin.Level(N)>0 && Basin.Contains(Eye) &&
        FSoundEdges::Eyes(Under,Basin.Level(N)*.1-Eye.Z);
    AirWash=FMath::Max(0.,AirWash-Dt);
    if(Now!=Under)
    {
        Under=Now;
        if(Local.Alive() && Fighting() && AirWash<=0){R.Tone(Under?33:34);AirWash=.48;}
        if(R.AudioTest) UE_LOG(LogTemp,Display,TEXT("SOUND under=%d step=%u eye=%.1f water=%.1f"),Under,N,Eye.Z,Basin.Level(N)*.1);
    }
    Immersion=FMath::FInterpConstantTo(Immersion,Under?1.:0.,Dt,5.);
    SoundGap-=Dt;
    if (Fighting() && Local.Alive() && Local.LastShock && Local.LastShock>ShockSeen && SoundGap<=0)
    {
        ShockSeen=Local.LastShock;
        if (N>=ShockSeen && N-ShockSeen<24) { R.Tone(27); SoundGap=.49; }
    }
    if (!FApp::CanEverRender()) return;
    if (R.Plant->Current)
    {
        R.Plant->FloodView(Basin.Level(N)*.1,PhaseNow==EWater::Alarm,PhaseNow==EWater::Fall,
            (Basin.Step(N)-Basin.Boundary[0])/60.,R.Steady);
        return;
    }
    if (!Water)
    {
        FPrilivMesh Sheet,Streak,Guide;
        FRandomStream Noise(7319);
        // Flat, two-sided water. The translucent sheet and foam never participate
        // in capsule sweeps or weapon traces. Ramp geometry occludes the dry ends.
        for (auto& Area:Basin.Area)
        {
            const auto Size=Area.GetSize();
            const int NX=FMath::CeilToInt(Size.X/110.), NY=FMath::CeilToInt(Size.Y/145.);
            const double DX=Size.X/NX, DY=Size.Y/NY;
            for (int I=0;I<NX;++I) for (int J=0;J<NY;++J)
            {
                const V3 P(Area.Min.X+DX*I,Area.Min.Y+DY*J,0);
                const V3 A=AxisX*DX,B=AxisY*DY;
                auto Tint=[](V3 U)
                {
                    const double M=.5+.24*sin(.025*U.X+.013*U.Y)+.22*cos(.007*U.X-.033*U.Y);
                    return C(.008f,float(.165+.19*M),float(.195+.17*M),float(.46+.13*M));
                };
                Sheet.Tri(P,P+A,P+B,Tint(P),Tint(P+A),Tint(P+B));
                Sheet.Tri(P+A,P+A+B,P+B,Tint(P+A),Tint(P+A+B),Tint(P+B));
                if (Noise.FRand()<.44)
                {
                    const auto Q=P+A*Noise.FRandRange(.2,.8)+B*.45+AxisZ*.8;
                    const V3 Side=AxisY*Noise.FRandRange(11.,52.)+AxisX*5.;
                    Streak.Plate(Q,AxisX*Noise.FRandRange(.7,2.1),Side,RGB(0x86e5cd));
                    Streak.Plate(Q+AxisX*8,AxisX*.6,Side*.45,RGB(0x37a598));
                }
            }
        }
        // Chevrons climb the real inclined planes, outside the two team palettes.
        for (double Sign:{-1.,1.})
        {
            const V3 Base=Sign<0?V3(-1900,1800,0):V3(-3700,5400,0);
            const auto Up=V3(0,Sign*3,1).GetSafeNormal();
            for (int I=0;I<9;++I)
            {
                const V3 Center=Base+Up*(115+133*I)+AxisZ*5;
                for (int Side:{-1,1})
                {
                    Guide.Bar(Center+AxisX*(Side*87)-Up*52,Center,13,3,I%2?Chalk:RGB(0xffdf53));
                    Guide.Bar(Center+AxisX*(Side*284),Center+AxisX*(Side*284)+Up*79,12,4,Chalk);
                    const V3 Riser=Base+AxisX*(Side*289)+Up*(I*130);
                    Guide.Bar(Riser,Riser+AxisZ*85,6,6,RGB(0xffdc4f));
                    Guide.Bar(Riser+AxisZ*90,Riser+AxisZ*111,6,6,Chalk);
                }
            }
        }
        Water=R.Plant->Mesh(Sheet,true);
        auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_Tide.M_Tide"));
        if (!Surface) UE_LOG(LogTemp,Fatal,TEXT("Missing M_Tide"));
        Water->SetMaterial(0,Surface);
        Foam=R.Plant->Mesh(Streak,true);
        Signs=R.Plant->Mesh(Guide,true);
        UE_LOG(LogTemp,Display,TEXT("TIDE water noCollision=%d"),
            !Water->IsCollisionEnabled() && !Foam->IsCollisionEnabled() && !Signs->IsCollisionEnabled());
    }
    const double Z=Basin.Level(N)*.1;
    Signs->SetVisibility(PhaseNow!=EWater::Low);
    Foam->SetVisibility(Z>0);
    Water->SetVisibility(Z>0);
    if (Z>0)
    {
        Water->SetWorldLocation(V3(0,0,Z));
        Foam->SetWorldLocation(V3(12*sin(.021*N),7*cos(.027*N),Z+.28*sin(.043*N)));
    }
}
