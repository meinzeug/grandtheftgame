#include "BWPawn.h"
#include "BWGameMode.h"
#include "BWDirector.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

ABWPawn::ABWPawn()
{
    PrimaryActorTick.bCanEverTick=true;
    auto* Capsule=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));Capsule->InitCapsuleSize(40,95);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));RootComponent=Capsule;
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));Body->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Capsule.Capsule"));
    Body->SetStaticMesh(Mesh.Object);Body->SetRelativeScale3D(FVector(0.6,0.6,0.9));Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));Boom->SetupAttachment(RootComponent);
    Boom->TargetArmLength=550;Boom->SetRelativeLocation(FVector(0,0,85));Boom->bEnableCameraLag=true;Boom->CameraLagSpeed=8;
    Boom->SetUsingAbsoluteRotation(true);Boom->SetWorldRotation(FRotator(-15,-90,0));
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));Camera->SetupAttachment(Boom,USpringArmComponent::SocketName);Camera->FieldOfView=75;
    CreateDefaultSubobject<UWorldPartitionStreamingSourceComponent>(TEXT("StreamingSource"));
}
ABWDirector* ABWPawn::Director() const
{
    const auto* Mode=GetWorld()->GetAuthGameMode<ABWGameMode>();return Mode?Mode->Director.Get():nullptr;
}
void ABWPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    auto* Enhanced=CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
    Mapping=NewObject<UInputMappingContext>(this);
    auto Action=[this](FKey Key,EInputActionValueType Type)
    {
        UInputAction* A=NewObject<UInputAction>(this);A->ValueType=Type;Actions.Add(A);Mapping->MapKey(A,Key);return A;
    };
    Enhanced->BindAction(Action(EKeys::MouseX,EInputActionValueType::Axis1D),ETriggerEvent::Triggered,this,&ABWPawn::LookX);
    Enhanced->BindAction(Action(EKeys::MouseY,EInputActionValueType::Axis1D),ETriggerEvent::Triggered,this,&ABWPawn::LookY);
    Enhanced->BindAction(Action(EKeys::E,EInputActionValueType::Boolean),ETriggerEvent::Started,this,&ABWPawn::Interact);
    Enhanced->BindAction(Action(EKeys::LeftMouseButton,EInputActionValueType::Boolean),ETriggerEvent::Started,this,&ABWPawn::Fire);
    Enhanced->BindAction(Action(EKeys::Q,EInputActionValueType::Boolean),ETriggerEvent::Started,this,&ABWPawn::Melee);
    Enhanced->BindAction(Action(EKeys::R,EInputActionValueType::Boolean),ETriggerEvent::Started,this,&ABWPawn::Restart);
    Enhanced->BindAction(Action(EKeys::F5,EInputActionValueType::Boolean),ETriggerEvent::Started,this,&ABWPawn::Save);
    Enhanced->BindAction(Action(EKeys::F9,EInputActionValueType::Boolean),ETriggerEvent::Started,this,&ABWPawn::Load);
    if(auto* PC=Cast<APlayerController>(GetController())) if(auto* Local=PC->GetLocalPlayer())
        if(auto* Subsystem=Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()) Subsystem->AddMappingContext(Mapping,0);
}
void ABWPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    if(auto* PC=Cast<APlayerController>(GetController())) if(auto* Local=PC->GetLocalPlayer())
        if(auto* Subsystem=Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()) Subsystem->RemoveMappingContext(Mapping);
    Super::EndPlay(Reason);
}
void ABWPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);auto* WorldDirector=Director();auto* PC=Cast<APlayerController>(GetController());
    if(!WorldDirector||!PC) return;
    Pending.forward=static_cast<int>(PC->IsInputKeyDown(EKeys::W))-static_cast<int>(PC->IsInputKeyDown(EKeys::S));
    Pending.right=static_cast<int>(PC->IsInputKeyDown(EKeys::D))-static_cast<int>(PC->IsInputKeyDown(EKeys::A));
    Pending.sprint=PC->IsInputKeyDown(EKeys::LeftShift);Pending.brake=PC->IsInputKeyDown(EKeys::SpaceBar);
    Pending.yaw=FMath::DegreesToRadians(LookYaw);
    WorldDirector->Step(DeltaSeconds,Pending);Pending.interact=Pending.fire=Pending.melee=Pending.restart=false;
    const auto& Player=WorldDirector->Sim.player;
    SetActorLocationAndRotation(FVector(Player.position.x*100,-Player.position.y*100,95),FRotator(0,-FMath::RadiansToDegrees(Player.yaw),0),false);
    Body->SetVisibility(Player.vehicle<0);Boom->TargetArmLength=Player.vehicle>=0?850:550;
    Boom->SetWorldRotation(FRotator(LookPitch,Player.vehicle>=0?-FMath::RadiansToDegrees(Player.yaw):-LookYaw,0));
}
void ABWPawn::LookX(const FInputActionValue& Value) { LookYaw-=Value.Get<float>()*0.15f; }
void ABWPawn::LookY(const FInputActionValue& Value) { LookPitch=FMath::Clamp(LookPitch+Value.Get<float>()*0.15f,-65.f,-5.f); }
void ABWPawn::Interact() { Pending.interact=true; }
void ABWPawn::Fire() { Pending.fire=true; }
void ABWPawn::Melee() { Pending.melee=true; }
void ABWPawn::Restart() { Pending.restart=true;LookYaw=90; }
void ABWPawn::Save()
{
    if(auto* D=Director()) { D->Sim.notification=D->Sim.save(TCHAR_TO_UTF8(*(FPaths::ProjectSavedDir()/TEXT("checkpoint.sav"))))?"Checkpoint gespeichert.":"Speichern nur zu Fuss und ohne Fahndung.";D->Sim.notification_timer=5; }
}
void ABWPawn::Load()
{
    if(auto* D=Director()) { D->Sim.load(TCHAR_TO_UTF8(*(FPaths::ProjectSavedDir()/TEXT("checkpoint.sav"))));LookYaw=FMath::RadiansToDegrees(D->Sim.player.yaw); }
}
