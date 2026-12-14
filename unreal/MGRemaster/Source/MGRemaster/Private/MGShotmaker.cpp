#include "MGShotmaker.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AMGShotmaker::AMGShotmaker(){
    PrimaryActorTick.bCanEverTick=true;
    Capsule=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    Capsule->InitCapsuleSize(42,89);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Capsule->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Capsule->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    RootComponent=Capsule;
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Capsule);
    Body->SetRelativeScale3D(FVector(.86,.86,1.78));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(Cylinder.Succeeded())Body->SetStaticMesh(Cylinder.Object);
}
void AMGShotmaker::BeginPlay(){
    Super::BeginPlay();
    MGFoundry::DressRunner(Body);
}
void AMGShotmaker::Tick(float Dt){
    Super::Tick(Dt);
    if(Fight.Won())return;
    auto* Player=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
    if(!Player)return;
    const FVector At=Player->GetActorLocation();
    bEngaged=At.X>6870 && At.X<8480 && FMath::Abs(At.Y)<960;
    const FVector Eye=GetActorLocation()+FVector(0,0,55);
    const FVector Target=At+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.40);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ShotmakerLOS),false,this);
    FHitResult Hit;
    const bool Visible=!GetWorld()->LineTraceSingleByChannel(Hit,Eye,Target,ECC_Visibility,Query)||Hit.GetActor()==Player;
    const auto PlayCue=[this,Eye](const TCHAR* Ref){
        if(auto* Sound=LoadObject<USoundBase>(nullptr,Ref))UGameplayStatics::PlaySoundAtLocation(this,Sound,Eye,.85f);
    };
    const auto Event=Fight.Step(Dt,bEngaged,Visible);
    if(Event==Annex3::Event::Aim){
        PlayCue(TEXT("/Game/Feedback/boss_aim.boss_aim"));
        LockedPoint=At;
        SetActorRotation((At-GetActorLocation()).GetSafeNormal2D().Rotation());
        Player->NotifyFeedback(TEXT("SHOOT GUNNER / AIMING — MOVE OR TAKE COVER"),TEXT("denied"));
    }else if(Event==Annex3::Event::Strike){
        PlayCue(TEXT("/Game/Feedback/boss_strike.boss_strike"));
        // Fixed target region; no tracking through walls or after a dodge.
        if(Annex3::CanStrike(Visible,FVector::Dist2D(At,LockedPoint))){
            UGameplayStatics::ApplyDamage(Player,22.f,nullptr,this,UDamageType::StaticClass());
            if(Player->GetHealth()<=0)return;
        }
        Player->NotifyFeedback(TEXT("SHOOT GUNNER / RECOVERING — COUNTERATTACK"),TEXT("boss_recover"));
    }
    MGFoundry::Pose(Body,Fight.State==Annex3::Phase::Telegraphing?14.f:
        Fight.State==Annex3::Phase::Recovering?-9.f:0.f,0.f);
}
float AMGShotmaker::TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer){
    auto* Player=Cast<AMGPlayerCharacter>(Causer);
    if(!Player||!bEngaged||Amount<=0||Fight.Won())return 0;
    if(!Fight.Hit()){
        Player->NotifyFeedback(TEXT("WAIT FOR THE RECOVERY WINDOW"),TEXT("denied"));return 0;
    }
    if(Fight.Won()){
        Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetRelativeRotation(FRotator(0,0,80));
        Player->NotifyFeedback(TEXT("SHOOT GUNNER DEFEATED"),TEXT("rescue"));
    }else Player->NotifyFeedback(TEXT("CLEAN HIT — PREPARE FOR THE NEXT ATTACK"),TEXT("impact"));
    return Super::TakeDamage(Amount,Event,Instigator,Causer);
}
FString AMGShotmaker::PhaseText()const{
    using Annex3::Phase;
    switch(Fight.State){
    case Phase::Telegraphing:return TEXT("! AIM LOCKED — EVADE");
    case Phase::Recovering:return Fight.HitThisWindow?TEXT("HIT CONFIRMED — TAKE COVER"):TEXT("RECOVERY — FIRE");
    case Phase::Cooling:return TEXT("REPOSITION");
    case Phase::Defeated:return TEXT("DEFEATED");
    default:return TEXT("OBSERVE THE PATTERN");
    }
}
