#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MGEquipmentCatalogRow.generated.h"

USTRUCT(BlueprintType)
struct MGREMASTER_API FMGEquipmentCatalogRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Label;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Role;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Placement;
};
