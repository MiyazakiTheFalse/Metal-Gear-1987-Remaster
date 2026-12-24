#include "MGGuardDog.h"
#include "MGPlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
AMGGuardDog::AMGGuardDog(){
    PrimaryActorTick.bCanEverTick=true;
    Capsule=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    Capsule->InitCapsuleSize(32.f,42.f);Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Capsule->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    RootComponent=Capsule;
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DogBody"));
    Body->SetupAttachment(Capsule);Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Body->SetCollisionResponseToAllChannels(ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Shape.Succeeded())Body->SetStaticMesh(Shape.Object);
    Body->SetRelativeScale3D(FVector(1.2,.48,.65));
}
void AMGGuardDog::BeginPlay(){
    Super::BeginPlay();
    if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Greybox/kennel_dog_proxy.kennel_dog_proxy"))){
        Body->SetStaticMesh(Mesh);Body->SetRelativeScale3D(FVector::OneVector);
    }
}
void AMGGuardDog::Cue(const TCHAR* Name){
    const FString Ref=FString::Printf(TEXT("/Game/Feedback/%s.%s"),Name,Name);
    if(auto* Sound=LoadObject<USoundBase>(nullptr,*Ref))UGameplayStatics::PlaySoundAtLocation(this,Sound,GetActorLocation(),.7f);
}
void AMGGuardDog::MoveTo(const FVector& At,float Speed,float Dt){
    const FVector Goal(DogRules::ClampX(At.X),DogRules::ClampY(At.Y),GetActorLocation().Z);
    const FVector Delta=Goal-GetActorLocation();
    if(Delta.Size2D()<5.)return;
    SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(),Delta.Rotation(),Dt,280.f));
    SetActorLocation(GetActorLocation()+Delta.GetSafeNormal2D()*FMath::Min(double(Speed)*Dt,Delta.Size2D()),true);
}
void AMGGuardDog::Tick(float Dt){
    Super::Tick(Dt);if(bDown||!GetWorld())return;
    auto* Player=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
    if(!Player||Player->GetHealth()<=0)return;
    const FVector At=Player->GetActorLocation(),Here=GetActorLocation(),Delta=At-Here;
    const double Dist=Delta.Size2D();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MGDogEvidence),false,this);
    FHitResult Hit;
    const FVector Target=At-FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.35);
    const bool Clear=!GetWorld()->LineTraceSingleByChannel(Hit,Here+FVector(0,0,15),Target,ECC_Visibility,Query)||Hit.GetActor()==Player;
    const bool Evidence=DogRules::Evidence(DogRules::Inside(At.X,At.Y,At.Z),FMath::Abs(Delta.Z)<110.,Clear,Dist,Player->GetNoiseFactor(),Player->GetVelocity().Size2D()>15.);
    if(Evidence)EvidenceAt=FVector(FMath::GridSnap(At.X,100.),FMath::GridSnap(At.Y,100.),Here.Z);
    const auto Before=Response.Mode;
    const bool Strike=Response.Step(Dt,Evidence,DogRules::Contact(Evidence,Dist));
    if(Response.Mode==DogRules::Phase::Warn&&Before!=Response.Mode){
        Cue(TEXT("dog_warning"));Player->NotifyFeedback(TEXT("KENNEL / DOG ALERT — RETREAT TO LANDING"),NAME_None);
    }
    if(Strike){
        Cue(TEXT("dog_lunge"));UGameplayStatics::ApplyDamage(Player,10.f,nullptr,this,UDamageType::StaticClass());
        return;
    }
    if(Response.Mode!=DogRules::Phase::Patrol)Routine.Interrupt();
    if(Response.Mode==DogRules::Phase::Recover)return;
    if(Response.Mode==DogRules::Phase::Warn||Response.Mode==DogRules::Phase::Search){
        if(Dist>105.||!Evidence)MoveTo(EvidenceAt,Response.Mode==DogRules::Phase::Warn?145.f:110.f,Dt);
        return;
    }
    const FVector Goal(Routine.East?11150:10450,820,Here.Z);
    if(Routine.Step(Dt,FVector::Dist2D(Goal,Here)<25.))return;
    MoveTo(FVector(Routine.East?11150:10450,820,Here.Z),95.f,Dt);
}
float AMGGuardDog::TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer){
    if(bDown||Amount<=0.f||!Cast<AMGPlayerCharacter>(Causer))return 0.f;
    // Prototype incapacitation; no reward, score or permanent progression flag.
    bDown=true;SetActorTickEnabled(false);Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeRotation(FRotator(0,0,75));
    return Super::TakeDamage(Amount,Event,EventInstigator,Causer);
}
