#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"
#include "brackwater/Simulation.h"
#include "BWPawn.generated.h"
class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UInputMappingContext;
class UInputAction;
class ABWDirector;
UCLASS()
class BRACKWATER_API ABWPawn : public APawn
{
    GENERATED_BODY()
public:
    ABWPawn();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UInputMappingContext> Mapping;
    UPROPERTY() TArray<TObjectPtr<UInputAction>> Actions;
    bw::Input Pending;
    float LookYaw=90,LookPitch=-15;
    void LookX(const FInputActionValue& Value);
    void LookY(const FInputActionValue& Value);
    void Interact();void Fire();void Melee();void Restart();void Save();void Load();
    ABWDirector* Director() const;
};
