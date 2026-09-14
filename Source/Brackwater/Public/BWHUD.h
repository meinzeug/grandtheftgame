#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BWHUD.generated.h"
UCLASS()
class BRACKWATER_API ABWHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
