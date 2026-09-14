#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "brackwater/Simulation.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "UObject/UObjectGlobals.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBWCoreSmoke,"Brackwater.Core.FixedStep",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FBWCoreSmoke::RunTest(const FString& Parameters)
{
    bw::Simulation Sim;
    Sim.advance(1.0/30,{});
    TestEqual(TEXT("Two fixed updates"),static_cast<int64>(Sim.ticks),static_cast<int64>(2));
    TestEqual(TEXT("Persistent population"),static_cast<int32>(Sim.citizens.size()),144);
    TestFalse(TEXT("Start is walkable"),Sim.blocked(Sim.player.position));
    TestTrue(TEXT("Building blocks sight"),!Sim.line_of_sight({-152,-134},{-118,-134}));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBWContentSmoke,"Brackwater.Content.GeneratedMap",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FBWContentSmoke::RunTest(const FString& Parameters)
{
    UWorld* World=LoadObject<UWorld>(nullptr,TEXT("/Game/Generated/Maps/MorrowQuay.MorrowQuay"));
    TestNotNull(TEXT("Generated map exists; run bootstrap first"),World);
    if(World) TestNotNull(TEXT("Map has World Partition"),World->GetWorldPartition());
    TestNotNull(TEXT("Original Blender vehicle imported"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Generated/Meshes/SM_Kestrel.SM_Kestrel")));
    return true;
}
#endif
