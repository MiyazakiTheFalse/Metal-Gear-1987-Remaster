#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MGProductionCharacterPack.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;
class UAnimSequence;

UENUM(BlueprintType)
enum class EMGProductionRole : uint8 { Player, Guard };

// Original or permission-cleared, cooked single-skeleton presentation assets.
// Separate visual variants prevent a new mesh from erasing equipment state.
UCLASS(BlueprintType)
class MGREMASTER_API UMGProductionCharacterPack : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Source")
    EMGProductionRole Role=EMGProductionRole::Player;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Source")
    FString SourceVersion;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Source")
    FString RightsRecord;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Source")
    FString ReviewedBy;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Source")
    bool bApprovedForRuntime=false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Character")
    TMap<FName,TObjectPtr<USkeletalMesh>> Meshes;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Character")
    TMap<FName,TObjectPtr<UAnimSequence>> Clips;
    // Measured source cadence (cm/s), not a movement setting.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Character")
    TMap<FName,float> ReferenceSpeeds;

    UFUNCTION(BlueprintPure, Category="Character")
    FString GetValidationIssue() const;

    USkeletalMesh* MeshFor(FName Variant) const;
    static UMGProductionCharacterPack* LoadFor(EMGProductionRole ExpectedRole);
    void Play(USkeletalMeshComponent* Component, const char* State, float ActualSpeed=0.f) const;
};
