#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMGStartupAssetsTest, "MGRemaster.Startup.RequiredAssets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMGStartupAssetsTest::RunTest(const FString& Parameters)
{
    UWorld* World = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/OuterHeavenTest.OuterHeavenTest"));
    TestNotNull(TEXT("Prepared Outer Heaven world"), World);
    UClass* Mode = LoadClass<AGameModeBase>(nullptr, TEXT("/Script/MGRemaster.MGRemasterGameMode"));
    TestNotNull(TEXT("Native game mode"), Mode);
    return World != nullptr && Mode != nullptr;
}
#endif
