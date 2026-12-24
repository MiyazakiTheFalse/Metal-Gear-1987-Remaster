#include "MGRescuePrisoner.h"
#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AMGRescuePrisoner::AMGRescuePrisoner(){
    Capsule=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    Capsule->InitCapsuleSize(35,89);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Capsule->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Capsule->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    RootComponent=Capsule;
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Capsule);
    Body->SetRelativeScale3D(FVector(.65,.65,1.78));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(Mesh.Succeeded())Body->SetStaticMesh(Mesh.Object);
}
void AMGRescuePrisoner::BeginPlay(){
    Super::BeginPlay();
    MGFoundry::DressRunner(Body);
    MGFoundry::Pose(Body,9.f,8.f);
}
float AMGRescuePrisoner::TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer){
    auto* Player=Cast<AMGPlayerCharacter>(Causer);
    if(!Player||!FMath::IsFinite(Amount)||Amount<=0)return 0;
    auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass()));
    // Prototype stun weapon compromises this rescue, not a fabricated lethal shot.
    if(Mission&&Mission->ResolvePrisoner(this,Player,true))return Amount;
    return 0;
}
