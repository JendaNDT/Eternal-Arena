#include "PrilivArena.h"
#include "FlowData.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"

APrilivArena::APrilivArena()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    auto* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("BreakwaterSun"));
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-54,-33,0));
    Sun->SetIntensity(4.3f);
    Sun->SetLightColor(FLinearColor(1.f,.88f,.72f));
    Sun->DynamicShadowDistanceMovableLight = 13500;
}

void APrilivArena::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
    if (!IsRunningCommandlet() && !Manifest.IsEmpty() && !Data && GetWorld()
        && !IsTemplate() && GetWorld()->WorldType!=EWorldType::Inactive)
        Assemble();
}

void APrilivArena::Assemble()
{
    using namespace Flow;
    if (Data) return;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Manifest),Data)
        || Data->GetStringField(TEXT("id"))!=TEXT("Priliv") || Data->GetArrayField(TEXT("solids")).Num()!=37)
        UE_LOG(LogTemp,Fatal,TEXT("PRILIV: invalid or missing baked data"));
    for (auto& Record:Data->GetArrayField(TEXT("solids")))
    {
        auto D = Record->AsObject();
        UPrimitiveComponent* Body;
        if (D->GetStringField(TEXT("shape"))==TEXT("box"))
        {
            auto* Box = NewObject<UBoxComponent>(this,NAME_None,RF_Transient);
            Box->InitBoxExtent(V(D,TEXT("size_cm"))*.5);
            Body=Box;
        }
        else
        {
            auto* Ramp = NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
            Ramp->bUseComplexAsSimpleCollision=false;
            TArray<FVector> Hull;
            for (auto& Vertex:D->GetArrayField(TEXT("vertices_local_cm")))
                Hull.Add(Vector(Vertex->AsArray()));
            Ramp->AddCollisionConvexMesh(Hull);
            Body=Ramp;
        }
        Body->SetupAttachment(RootComponent);
        Body->SetRelativeLocation(V(D,TEXT("center_cm")));
        Body->SetCollisionProfileName(TEXT("BlockAll"));
        Body->SetCollisionObjectType(ECC_WorldStatic);
        Body->SetCanEverAffectNavigation(false);
        Body->SetVisibility(false);
        Body->ComponentTags.Add(FName(*D->GetStringField(TEXT("id"))));
        Body->RegisterComponent();
        ++BodyCount;
    }
    if (!IsRunningDedicatedServer()) Dress();
    UE_LOG(LogTemp,Display,TEXT("PRILIV ready: %d bodies, %d drills"),BodyCount,At(Data,TEXT("drills"))->Values.Num());
}
