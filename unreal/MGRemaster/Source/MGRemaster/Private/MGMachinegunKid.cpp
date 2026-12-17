#include "MGMachinegunKid.h"
#include "MGUpperWingRules.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AMGMachinegunKid::AMGMachinegunKid(){
    PrimaryActorTick.bCanEverTick=true;
    Capsule=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    Capsule->InitCapsuleSize(39,89);Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Capsule->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Capsule->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    RootComponent=Capsule;
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Capsule);Body->SetRelativeScale3D(FVector(.72,.72,1.78));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(Mesh.Succeeded())Body->SetStaticMesh(Mesh.Object);
}
void AMGMachinegunKid::BeginPlay(){
    Super::BeginPlay();MGFoundry::DressBoss(Body,true);
}
bool AMGMachinegunKid::Visible(const AMGPlayerCharacter* Player)const{
    if(!Player||!GetWorld())return false;
    FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(KidLOS),false,this);
    return !GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation()+FVector(0,0,55),
        Player->GetActorLocation()+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.45),
        ECC_Visibility,Q)||Hit.GetActor()==Player;
}
void AMGMachinegunKid::Cue(const TCHAR* Name)const{
    const FString Ref=FString::Printf(TEXT("/Game/Feedback/%s.%s"),Name,Name);
    if(auto* Sound=LoadObject<USoundBase>(nullptr,*Ref))
        UGameplayStatics::PlaySoundAtLocation(this,Sound,GetActorLocation()+FVector(0,0,55),.85f);
}
void AMGMachinegunKid::Tick(float Dt){
    Super::Tick(Dt);
    if(Fight.Done()||!GetWorld()||Dt<=0)return;
    auto* Player=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
    if(!Player||Player->GetHealth()<=0){Recognition.Finish();return;}
    const auto At=Player->GetActorLocation();
    bEngaged=FMath::Abs(At.Z-GetActorLocation().Z)<110.&&UpperWing::Engaged(bEngaged,At.X,At.Y);
    BossRoster::Input In;In.Engaged=bEngaged;In.Observed=Visible(Player);
    Recognition.Step(Dt,bEngaged,In.Observed,true);
    // Fixed authored room, reversible west threshold, multiple cover lanes.
    In.SafeRoute=true;In.ExposureClear=In.Observed;
    using BossRoster::Phase;
    const auto Before=Fight.Current;
    Fight.Step(Dt,In);
    if(Fight.Current==Phase::Telegraph&&Before!=Phase::Telegraph){
        CommittedProgress=Fight.Progress;
        LockedDirection=(At-GetActorLocation()).GetSafeNormal2D();
        SetActorRotation(LockedDirection.Rotation());
        Cue(CommittedProgress==0?TEXT("kid_aim"):TEXT("kid_pressure"));
        Player->NotifyFeedback(CommittedProgress==0?TEXT("MACHINEGUN KID / SUPPRESSION — COVER"):CommittedProgress<3?TEXT("MACHINEGUN KID / WIDE BURST — BREAK SIGHT"):TEXT("MACHINEGUN KID / FINAL BURST — COVER"),NAME_None);
    }
    if(Fight.Current==Phase::Active){
        if(Before!=Phase::Active)Burst.Reset();
        const auto Pattern=KidRules::For(CommittedProgress);
        if(Burst.Step(Dt,Pattern)){
            Cue(TEXT("kid_burst"));
            const FVector D=(At-GetActorLocation()).GetSafeNormal2D();
            // Locked, visible game-space attack; no retargeting within a burst.
            if(KidRules::CanHit(bEngaged,Visible(Player),FMath::Abs(At.Z-GetActorLocation().Z)<110.,
                FVector::Dist2D(At,GetActorLocation()),FVector::DotProduct(D,LockedDirection),CommittedProgress))
                UGameplayStatics::ApplyDamage(Player,Pattern.Damage,nullptr,this,UDamageType::StaticClass());
            if(Player->GetHealth()<=0)return;
        }
    }
    if(Fight.Current==Phase::Recover&&Before!=Phase::Recover){
        Cue(TEXT("kid_reload"));
        Player->NotifyFeedback(TEXT("MACHINEGUN KID / RELOADING — COUNTERATTACK"),NAME_None);
    }
    if(Fight.Current==Phase::Reposition){
        const auto Here=GetActorLocation();
        const FVector Goal(UpperWing::Kid.X,UpperWing::LaneY(Fight.Lane),Here.Z);
        const auto Delta=Goal-Here;
        if(Delta.Size2D()>5){
            const auto Move=Delta.GetSafeNormal2D()*FMath::Min(Delta.Size2D(),double(340.f*Dt));
            SetActorLocation(Here+Move,true);SetActorRotation(Move.Rotation());
        }
    }
    MGFoundry::Pose(Body,Fight.Current==Phase::Telegraph?12.f:Fight.Current==Phase::Active?17.f:
        Fight.Current==Phase::Recover?-5.f:Fight.Current==Phase::Reposition?8.f:2.f,
        Fight.Current==Phase::Recover?9.f:0.f);
}
float AMGMachinegunKid::TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer){
    auto* Player=Cast<AMGPlayerCharacter>(Causer);
    if(!Player||Amount<=0||Fight.Done())return 0;
    const auto P=Player->GetActorLocation();
    BossRoster::Input In;In.Engaged=FMath::Abs(P.Z-GetActorLocation().Z)<110.&&UpperWing::Engaged(bEngaged,P.X,P.Y);In.ExposureClear=Visible(Player);
    if(!Fight.Credit(In,true)){
        Player->NotifyFeedback(TEXT("WAIT FOR HIS RELOAD"),TEXT("denied"));return 0;
    }
    if(Fight.Done()){
        Recognition.Finish();
        Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetRelativeRotation(FRotator(65,0,-30));Cue(TEXT("kid_defeat"));
        Player->NotifyFeedback(TEXT("MACHINEGUN KID DOWN / SECURING EXIT"),NAME_None);
    }else Player->NotifyFeedback(TEXT("CLEAN HIT / BACK TO COVER"),TEXT("impact"));
    return Super::TakeDamage(Amount,Event,Instigator,Causer);
}
FString AMGMachinegunKid::PhaseText()const{
    using BossRoster::Phase;
    switch(Fight.Current){
    case Phase::Telegraph:return CommittedProgress==0?TEXT("SUPPRESSION / COVER"):CommittedProgress<3?TEXT("WIDE BURST / BREAK SIGHT"):TEXT("FINAL BURST / COVER");
    case Phase::Active:return TEXT("BURST / STAY BEHIND COVER");
    case Phase::Recover:return Fight.Credited?TEXT("HIT CONFIRMED"):TEXT("RELOAD / COUNTER");
    case Phase::Reposition:return TEXT("CHANGING FIRING LANE");
    case Phase::Complete:return TEXT("DEFEATED");
    default:return TEXT("OBSERVE");
    }
}
