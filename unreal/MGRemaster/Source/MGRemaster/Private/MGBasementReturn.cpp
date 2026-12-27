#include "MGGrayFoxMission.h"
#include "MGBasementRules.h"
#include "MGFoundry.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"

void AMGGrayFoxMission::CreateBasementReturn(){
    using namespace BasementReturn;
    // Floor overlaps adjoining wall plane; no unsupported threshold or vertical drop.
    SpawnFixedBlock(TEXT("Annex3Floor"),FVector(9250,-1240,-150),FVector(15,4.8,1),true);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(9250,OuterY,90),FVector(15,.4,3.8),true);
    for(int X:{MinX,MaxX})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(X,-1240,90),FVector(.4,4.8,3.8),true);
    auto Hatch=[this](int X){
        auto* A=SpawnBlock(TEXT("ServiceShutter"),FVector(X,Boundary,90),FVector(2,.48,3.8),true);
        if(A)A->Tags.Add(TEXT("MG_Breachable")); // removable, never a wall-cover anchor
        return A;
    };
    BasementWestGate=Hatch(West);BasementEastGate=Hatch(East);
    // Two bends shield the centre from the existing CCTV sightlines. Each
    // baffle leaves more than 2.4m clear at its narrowest horizontal opening.
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(9070,-1365,90),FVector(.4,2.3,3.8),true);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(9450,-1100,90),FVector(.4,2,3.8),true);
    BasementDirectory=SpawnBlock(TEXT("Station"),FVector(9260,-1420,-38),FVector(.6,.55,1.24),true);
    if(BasementDirectory)MGFoundry::DressConsole(BasementDirectory->GetStaticMeshComponent(),2,false);
    auto Sign=[this](const FVector& At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(17.f);T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(West,-970,220),90,TEXT("SERVICE RETURN / EAST"));
    Sign(FVector(East,-970,220),90,TEXT("SERVICE RETURN / WEST"));
    Sign(FVector(9260,-1380,100),90,TEXT("RETURN DIAGRAM"));
    for(int X:{8780,9250,9750}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetVolumetricScatteringIntensity(0.f);
        L->SetWorldLocation(FVector(X,-1240,240));L->SetIntensity(3400);
        L->SetAttenuationRadius(580);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(.8f,.76f,.57f));AddInstanceComponent(L);L->RegisterComponent();
    }
}
void AMGGrayFoxMission::RefreshBasementReturn(){
    if(!BasementReturn::Open(AnnexProgress))return;
    auto Remove=[](AStaticMeshActor*& A){if(IsValid(A))A->Destroy();A=nullptr;};
    Remove(BasementWestGate);Remove(BasementEastGate);
}
