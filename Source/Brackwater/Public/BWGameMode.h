#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BWGameMode.generated.h"
class ABWDirector;
UCLASS()
class BRACKWATER_API ABWGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABWGameMode();
    virtual void BeginPlay() override;
    UPROPERTY(Transient) TObjectPtr<ABWDirector> Director;
};
