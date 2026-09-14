#include "BWDirector.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

ABWDirector::ABWDirector()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Citizens=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Citizens"));
    Vehicles=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Vehicles"));
    Officers=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Officers"));
    Markers=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Markers"));
    Ambience=CreateDefaultSubobject<UAudioComponent>(TEXT("Ambience"));
    Ambience->SetupAttachment(RootComponent); Ambience->bAutoActivate=false;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    for(UInstancedStaticMeshComponent* Component:{Citizens.Get(),Vehicles.Get(),Officers.Get(),Markers.Get()})
    {
        Component->SetupAttachment(RootComponent);Component->SetStaticMesh(Cube.Object);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetMobility(EComponentMobility::Movable);
    }
}
void ABWDirector::BeginPlay()
{
    Super::BeginPlay();
    const TCHAR* Paths[]{TEXT("/Game/Generated/Materials/M_Teal.M_Teal"),TEXT("/Game/Generated/Materials/M_Ochre.M_Ochre"),TEXT("/Game/Generated/Materials/M_Police.M_Police"),TEXT("/Game/Generated/Materials/M_Signal.M_Signal")};
    UInstancedStaticMeshComponent* Components[]{Citizens, Vehicles, Officers, Markers};
    for(int32 Index=0;Index<4;++Index) if(auto* Material=LoadObject<UMaterialInterface>(nullptr,Paths[Index])) Components[Index]->SetMaterial(0,Material);
    // Replace prototype vehicle boxes with the original procedural Blender export.
    if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Generated/Meshes/SM_Kestrel.SM_Kestrel"))) Vehicles->SetStaticMesh(Mesh);
    AmbienceSound=LoadObject<USoundWave>(nullptr,TEXT("/Game/Generated/Audio/A_Harbor.A_Harbor"));
    if(AmbienceSound) { Ambience->SetSound(AmbienceSound);Ambience->SetVolumeMultiplier(0.4f);Ambience->Play(); }
    RefreshVisuals();
}
void ABWDirector::Step(float DeltaSeconds,const bw::Input& Input)
{
    Sim.advance(DeltaSeconds,Input);RefreshVisuals();
    for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
    {
        It->SetActorRotation(FRotator(-FMath::Sin((Sim.hour-6)*bw::pi/12)*65, -35, 0));
        if(auto* Light=Cast<UDirectionalLightComponent>(It->GetLightComponent())) Light->SetIntensity(FMath::Max(0.5, FMath::Sin((Sim.hour-6)*bw::pi/12)*8));
        break;
    }
}
void ABWDirector::RefreshVisuals()
{
    // Stable slots avoid rebuilding instance buffers when an actor moves or changes LOD.
    TMap<UInstancedStaticMeshComponent*, int32> Counts;
    auto Add=[&Counts](UInstancedStaticMeshComponent* Component,bw::Vec2 P,double Z,FVector Scale,double Yaw)
    {
        const FTransform Transform(FRotator(0,-FMath::RadiansToDegrees(Yaw),0),FVector(P.x*100,-P.y*100,Z*100),Scale);
        int32& Index=Counts.FindOrAdd(Component);
        if(Index<Component->GetInstanceCount()) Component->UpdateInstanceTransform(Index,Transform,true,false,true);
        else Component->AddInstance(Transform,true);
        ++Index;
    };
    for(const auto& C:Sim.citizens)
    {
        const bool Down=C.activity==bw::Activity::Down;
        const bool Visible=bw::length(C.position-Sim.player.position)<120;
        Add(Citizens,C.position,Down?0.25:1,Visible?FVector(Down?1.8:0.45,0.55,Down?0.4:1.8):FVector::ZeroVector,C.yaw);
        Add(Markers,C.position,2.3,C.activity==bw::Activity::Calling?FVector(0.2):FVector::ZeroVector,0);
    }
    for(const auto& V:Sim.vehicles)
    {
        const bool HasMesh=Vehicles->GetStaticMesh()->GetName()==TEXT("SM_Kestrel");
        Add(Vehicles,V.position,HasMesh?0:0.8,HasMesh?FVector(1):FVector(4.7,1.9,1.6),V.yaw);
    }
    for(const auto& O:Sim.police) Add(Officers,O.position,1,FVector(0.5,0.6,1.8),O.yaw);
    Add(Markers,Sim.objective(),3+FMath::Sin(Sim.time*2)*0.3,Sim.mission!=bw::Mission::Complete?FVector(0.5):FVector::ZeroVector,Sim.time);
    for(UInstancedStaticMeshComponent* Component:{Citizens.Get(),Vehicles.Get(),Officers.Get(),Markers.Get()}) Component->MarkRenderStateDirty();
}
