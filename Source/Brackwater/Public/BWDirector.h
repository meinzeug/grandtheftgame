#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "brackwater/Simulation.h"
#include "BWDirector.generated.h"
class UInstancedStaticMeshComponent;
class USoundWave;
class UAudioComponent;
UCLASS()
class BRACKWATER_API ABWDirector : public AActor
{
    GENERATED_BODY()
public:
    ABWDirector();
    virtual void BeginPlay() override;
    void Step(float DeltaSeconds,const bw::Input& Input);
    bw::Simulation Sim;
private:
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Citizens;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Vehicles;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Officers;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Markers;
    UPROPERTY() TObjectPtr<UAudioComponent> Ambience;
    UPROPERTY() TObjectPtr<USoundWave> AmbienceSound;
    void RefreshVisuals();
};
