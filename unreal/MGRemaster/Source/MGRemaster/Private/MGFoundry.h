#pragma once
#include "CoreMinimal.h"

class UStaticMeshComponent;
class UStaticMesh;
namespace FieldGait { struct Pose; }
namespace Freight { struct Gait; }
namespace MGFoundry
{
    bool ValidHousing(UStaticMesh* Asset,FVector Extent);
    void DressConsole(UStaticMeshComponent* Mesh,int Bars,bool Used);
    void SetUnitPanel(UStaticMeshComponent* Mesh,bool bOpen);
    void DressBlock(UStaticMeshComponent* Mesh, FName Tag);
    bool DressSuit(UStaticMeshComponent* Mesh, bool bPatrol,bool bSeized=false);
    bool DressPlayer(UStaticMeshComponent* Mesh,bool bPatrol,bool bMaintenance,bool bSeized);
    void PosePlayer(UStaticMeshComponent* Mesh,const FieldGait::Pose& Pose);
    bool DressRunner(UStaticMeshComponent* Mesh,bool Relief=false);
    bool DressBoss(UStaticMeshComponent* Mesh,bool Mobile);
    bool DressHanger(UStaticMeshComponent* Mesh);
    void Stride(UStaticMeshComponent* Mesh,const Freight::Gait& Gait);
    void Pose(UStaticMeshComponent* Mesh,float Lean,float Bow,float HeadYaw=0.f);
}
