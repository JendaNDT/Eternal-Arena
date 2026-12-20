#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Commandlets/Commandlet.h"
#include "PrilivArena.generated.h"

UCLASS()
class APrilivArena final : public AActor
{
    GENERATED_BODY()
public:
    APrilivArena();
    UPROPERTY() FString Manifest;
    UPROPERTY() TObjectPtr<UMaterialInterface> Metal;
    UPROPERTY() TObjectPtr<UMaterialInterface> Beam;

    TSharedPtr<FJsonObject> Data;
    int32 BodyCount = 0;
    virtual void PostRegisterAllComponents() override;
    void Assemble();
    void Dress();
    class UProceduralMeshComponent* Mesh(class FPrilivMesh& Geometry, bool Glow);
    virtual void Tick(float Dt) override;
    void ShowTrails(bool Show);
private:
    UPROPERTY(Transient) TArray<TObjectPtr<class UProceduralMeshComponent>> Rotors;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> Trails;
    TArray<FVector> Axes;
    double Angle = 0;
};

UCLASS()
class UMakePrilivCommandlet final : public UCommandlet
{
    GENERATED_BODY()
public:
    virtual int32 Main(const FString& Params) override;
};
