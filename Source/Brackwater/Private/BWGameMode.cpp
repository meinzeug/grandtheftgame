#include "BWGameMode.h"
#include "BWDirector.h"
#include "BWPawn.h"
#include "BWHUD.h"
#include "Engine/World.h"
ABWGameMode::ABWGameMode() { DefaultPawnClass=ABWPawn::StaticClass(); HUDClass=ABWHUD::StaticClass(); }
void ABWGameMode::BeginPlay()
{
    Director=GetWorld()->SpawnActor<ABWDirector>();
    Super::BeginPlay();
}
