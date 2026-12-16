#include "MGGrayFoxMission.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
void AMGGrayFoxMission::CreateDesertTwo(){
    constexpr int Z=B2Drain::SecondZ;
    auto Sign=[this](FVector At,const TCHAR* Text,float Yaw=180.f){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(24.f);T->SetText(FText::FromString(Text));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(52200,0,Z+180),TEXT("DESERT II / SURVEY / B2 WEST"));
    Sign(FVector(52400,-820,Z+135),TEXT("SURVEY EQUIPMENT"),90);
    Sign(FVector(52800,730,Z+135),TEXT("NORTH / RIDGE ROUTE"));
    Sign(FVector(52800,-730,Z+135),TEXT("SOUTH / SERVICE POSTS"));
    Sign(FVector(54500,840,Z+145),TEXT("NORTH / RIDGE / EAST"),-90);
    Sign(FVector(54500,-840,Z+145),TEXT("SOUTH / POSTS / EAST"),90);
    Sign(FVector(55650,0,Z+250),TEXT("OLD MAST / OUT OF SERVICE"));
    Sign(FVector(57600,0,Z+160),TEXT("BUILDING 3 / EAST"));
    Sign(FVector(58400,0,Z+160),TEXT("THRESHOLD / FURTHER ACCESS CLOSED"));
    Sign(FVector(57700,0,Z+130),TEXT("BUILDING 2 / WEST"),0);
    SpawnBlock(TEXT("B2Machine"),FVector(54500,0,Z+100),FVector(1.5,1.5,3.8),false);
    for(int X:{53400,54000,55200,56200})SpawnBlock(TEXT("Station"),FVector(X,-940,Z+30),FVector(.18,.18,2.4),false);
    for(int X:{53400,54700,55700})SpawnBlock(TEXT("Annex3Structure"),FVector(X,940,Z+80),FVector(1.3,.24,3.2),false);
    for(int X:{52400,53800,55200,56600,58200}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,Z+300));
        L->SetIntensity(5800.f);L->SetAttenuationRadius(1600.f);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(1.f,.89f,.72f));AddInstanceComponent(L);L->RegisterComponent();
    }
}
