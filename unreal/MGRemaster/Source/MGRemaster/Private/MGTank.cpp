#include "MGTank.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
AMGTank::AMGTank(){
    PrimaryActorTick.bCanEverTick=false;
    Hull=CreateDefaultSubobject<UBoxComponent>(TEXT("VehicleProxy"));RootComponent=Hull;
    Hull->SetBoxExtent(FVector(175,120,70));
    Hull->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Hull->SetCollisionResponseToAllChannels(ECR_Ignore);
    Hull->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto Part=[&](const TCHAR* Name,FVector At,FVector Scale){
        auto* M=CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));M->SetupAttachment(Hull);
        M->SetRelativeLocation(At);M->SetRelativeScale3D(Scale);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);if(Cube.Succeeded())M->SetStaticMesh(Cube.Object);return M;
    };
    Part(TEXT("Chassis"),FVector(0,0,-12),FVector(3.5,1.65,.8));
    LeftTrack=Part(TEXT("LeftTrack"),FVector(0,-98,-35),FVector(3.6,.42,.7));
    RightTrack=Part(TEXT("RightTrack"),FVector(0,98,-35),FVector(3.6,.42,.7));
    UpperHull=Part(TEXT("UpperHull"),FVector(0,0,55),FVector(1.6,1.45,.8));
    Part(TEXT("Silhouette"),FVector(140,0,62),FVector(1.5,.22,.22));
}
void AMGTank::Present(const TankGame::Cycle& C,bool Disabled){
    // Course position is authoritative; primitive visuals never steer the game rules.
    const FVector Goal(Disabled?32500.f:C.X,Disabled?720.f:C.Y,-30.f);
    SetActorLocationAndRotation(Goal,FRotator(0,C.East?0.f:180.f,0),false,nullptr,ETeleportType::None);
    SetActorEnableCollision(!Disabled);
    if(Disabled)UpperHull->SetRelativeRotation(FRotator(0,35,0));
}
void AMGTank::Cue(const TCHAR* Name)const{
    const FString Ref=FString::Printf(TEXT("/Game/Feedback/%s.%s"),Name,Name);
    if(auto* S=LoadObject<USoundBase>(nullptr,*Ref))UGameplayStatics::PlaySoundAtLocation(this,S,GetActorLocation(),.85f);
}
