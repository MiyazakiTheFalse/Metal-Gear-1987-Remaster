#include "MGGrayFoxMission.h"
#include "MGGuardActor.h"
#include "MGFoundry.h"
#include "MGAnnexRules.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"

void AMGGrayFoxMission::CreateUtilityPassage(){
    // Two 3m openings in the north wall, no crossing of the barracks gate.
    SpawnFixedBlock(TEXT("Annex3Floor"),FVector(13500,-1450,-150),FVector(14,9,1),true);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(13500,-1900,90),FVector(14,.4,3.8),true);
    for(int X:{12800,14200})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(X,-1450,90),FVector(.4,9,3.8),true);
    // Cover at the outer edge keeps a straight central return lane clear.
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(13200,-1740,0),FVector(2,1.6,2),true);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(13800,-1740,0),FVector(2,1.6,2),true);
    auto Sign=[this](const FVector& At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(17.f);T->SetText(FText::FromString(Label));
        T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();return T;
    };
    Sign(FVector(13050,-985,220),90,TEXT("PATROLLED SERVICE LOOP / OPTIONAL"));
    Sign(FVector(13950,-985,220),90,TEXT("SERVICE LOOP / RETURN"));
    Sign(FVector(13000,0,180),180,TEXT("LIVE FLOOR / SIDE LANES CLEAR"));
    UtilityStatus=Sign(FVector(13880,0,220),180,TEXT("BEAM LIVE / WAIT OR USE SIDE LANE"));
    // Reverse-facing duplicate fixed sign; live timing is visible from either side via the main display and goggles.
    Sign(FVector(13910,0,260),0,TEXT("BEAM / SIDE LANES CLEAR"));
    for(int Y:{-390,390})SpawnBlock(TEXT("Station"),FVector(13490,Y,-97),FVector(14,.18,.04),false);
    for(int X:{13050,13950}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetVolumetricScatteringIntensity(0.f);L->SetWorldLocation(FVector(X,-1450,230));
        L->SetIntensity(4500);L->SetAttenuationRadius(720);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(.72,.83,.92));AddInstanceComponent(L);L->RegisterComponent();
    }
}
void AMGGrayFoxMission::RefreshUtilityPassage(){
    if(!Annex3::LandingOpen(AnnexProgress)||IsValid(UtilityPatrol))return;
    UtilityPatrol=GetWorld()->SpawnActor<AMGGuardActor>(FVector(13500,-1450,-11),FRotator::ZeroRotator);
    if(IsValid(UtilityPatrol))UtilityPatrol->ConfigureUtilityPatrol();
}
