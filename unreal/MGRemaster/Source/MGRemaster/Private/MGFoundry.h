#pragma once
#include "CoreMinimal.h"

class UStaticMeshComponent;
namespace MGFoundry
{
    void DressBlock(UStaticMeshComponent* Mesh, FName Tag);
    bool DressSuit(UStaticMeshComponent* Mesh, bool bPatrol);
}
