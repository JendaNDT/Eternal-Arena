#include "TideCycle.h"
#include "FlowData.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/Crc.h"

void Tide::FBasin::Load()
{
    // Stage Design as UFS next to Classic. The approved dry level stays byte-identical.
    FString Text,Classic,Returns;
    Flow::Doc Root;
    const auto Path=FPaths::ProjectDir()/TEXT("Design");
    if (!FFileHelper::LoadFileToString(Text,*(Path/TEXT("Priliv.json"))) ||
        !FFileHelper::LoadFileToString(Classic,*(Path/TEXT("Classic.json"))) ||
        !FFileHelper::LoadFileToString(Returns,*(Path/TEXT("Priliv.returns.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root)
        UE_LOG(LogTemp,Fatal,TEXT("Missing Priliv, Classic or return data"));
    // The low bit is reserved for the host's choice. CRC is a compatibility check.
    Version=FCrc::StrCrc32(*(Text+Classic+Returns).Replace(TEXT("\r"),TEXT("")))&~1u;
    const auto Cycle=Flow::At(Root,TEXT("tide_cycle"));
    const auto& Times=Cycle->GetArrayField(TEXT("phases_s"));
    if (Flow::N(Cycle,TEXT("schema"))!=1 || Times.Num()!=5)
        UE_LOG(LogTemp,Fatal,TEXT("Unknown cycle schema"));
    int Total=0;
    for (int I=0;I<5;++I)
    {
        const double Seconds=Times[I]->AsNumber();
        if (!(Seconds>=1 && Seconds<=120) || Seconds!=FMath::FloorToDouble(Seconds))
            UE_LOG(LogTemp,Fatal,TEXT("Invalid phase duration"));
        Total+=int(Seconds)*60;
        Boundary[I]=Total;
    }
    Top=FMath::RoundToInt32(1000*Flow::N(Cycle,TEXT("height_m")));
    Deep=FMath::RoundToInt32(1000*Flow::N(Cycle,TEXT("deep_m")));
    Run=100*Flow::N(Cycle,TEXT("slow_m_s"));
    Drain=FMath::RoundToInt32(Flow::N(Cycle,TEXT("damage_hp_s")));
    Lead=FMath::RoundToInt32(60*Flow::N(Cycle,TEXT("lookahead_s")));
    if (Total!=7200 || Top>3000 || Deep<1 || Deep>=Top || Run<=0 || Run>800 || Drain<=0 ||
        Drain>60 || Lead<1 || Lead>Boundary[1] || !Version)
        UE_LOG(LogTemp,Fatal,TEXT("Invalid tide rules"));
    auto Rect=[&](int I,double X1,double Y1,double X2,double Y2)
    {
        Area[I]=FBox2D(FVector2D(-100*Y2,100*X1),FVector2D(-100*Y1,100*X2));
    };
    const auto& Pit=Flow::At(Root,TEXT("arena"))->GetArrayField(TEXT("pit_xyxy"));
    if (Pit.Num()!=4) UE_LOG(LogTemp,Fatal,TEXT("Unknown basin"));
    Rect(0,Pit[0]->AsNumber(),Pit[1]->AsNumber(),Pit[2]->AsNumber(),Pit[3]->AsNumber());
    for (int I=1;I<=2;++I)
    {
        const auto Ramp=Flow::At(Flow::At(Root,TEXT("ramps")),I==1?TEXT("R1"):TEXT("R2"));
        const auto A=Flow::V(Ramp,TEXT("low")), B=Flow::V(Ramp,TEXT("high"));
        const double Half=Flow::N(Ramp,TEXT("width"))*.5;
        if (A.Z!=0 || B.Z!=4 || A.Y!=B.Y || Half<=0) UE_LOG(LogTemp,Fatal,TEXT("Unexpected ramp"));
        Rect(I,FMath::Min(A.X,B.X),A.Y-Half,FMath::Max(A.X,B.X),A.Y+Half);
    }
}
