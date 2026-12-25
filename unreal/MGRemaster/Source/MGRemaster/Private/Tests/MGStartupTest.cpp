#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "MGPlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMGStartupAssetsTest, "MGRemaster.Startup.RequiredAssets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMGStartupAssetsTest::RunTest(const FString& Parameters)
{
    UWorld* World = LoadObject<UWorld>(nullptr, TEXT("/Game/Maps/OuterHeavenTest.OuterHeavenTest"));
    TestNotNull(TEXT("Prepared Outer Heaven world"), World);
    UClass* Mode = LoadClass<AGameModeBase>(nullptr, TEXT("/Script/MGRemaster.MGRemasterGameMode"));
    TestNotNull(TEXT("Native game mode"), Mode);
    const AMGPlayerCharacter* PlayerDefaults = GetDefault<AMGPlayerCharacter>();
    TestNotNull(TEXT("Native player defaults"), PlayerDefaults);
    bool bGroundedDefault = false;
    if (PlayerDefaults && PlayerDefaults->GetMesh() && PlayerDefaults->GetCapsuleComponent())
    {
        const double MeshZ = PlayerDefaults->GetMesh()->GetRelativeLocation().Z;
        const double CapsuleHalf = PlayerDefaults->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
        bGroundedDefault = FMath::IsNearlyEqual(MeshZ, -CapsuleHalf, 0.01);
    }
    TestTrue(TEXT("Standing mesh default is anchored at capsule base"), bGroundedDefault);
    return World != nullptr && Mode != nullptr && bGroundedDefault;
}
#endif
