#include "MGShotmaker.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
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
    bEngaged=Combat::Engaged(bEngaged,At.X,At.Y);
    const FVector Eye=GetActorLocation()+FVector(0,0,55);
    const FVector Target=At+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.40);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ShotmakerLOS),false,this);
    FHitResult Hit;
    const bool Visible=!GetWorld()->LineTraceSingleByChannel(Hit,Eye,Target,ECC_Visibility,Query)||Hit.GetActor()==Player;
    if(!bEngaged){Evidence.Reset();bSearching=false;}
    else if(Visible){LastObserved=Target;Evidence.Observe();bSearching=false;}
    else Evidence.Lose(Dt);
    const auto PlayCue=[this,Eye](const TCHAR* Ref){
        if(auto* Sound=LoadObject<USoundBase>(nullptr,Ref))UGameplayStatics::PlaySoundAtLocation(this,Sound,Eye,.85f);
    };
    // Reuse the existing recovery state rather than rebuild the encounter.
    // Shift only in the non-attacking cooldown; swept movement cannot cross cover.
    if(bEngaged && ((Fight.State==Annex3::Phase::Cooling && Fight.Hits>0)||bSearching)){
        const FVector Here=GetActorLocation();
        const FVector Next(Annex3::Boss.X,PlannedY,Here.Z);
        const FVector Offset=Next-Here;
        if(Offset.Size2D()>5.){
            const FVector Move=Offset.GetSafeNormal2D()*FMath::Min(Offset.Size2D(),double(Annex3::RepositionSpeed*FMath::Max(0.f,Dt)));
            SetActorLocation(Here+Move,true);
            SetActorRotation(Move.Rotation());
        }
    }
    if(bEngaged&&Fight.State==Annex3::Phase::Ready&&Evidence.BeginSearch()){
        PlannedY=GetActorLocation().Y<=0?180.f:-180.f;
        bSearching=true;
    }
    if(bSearching&&(!Evidence.Known||FMath::Abs(GetActorLocation().Y-PlannedY)<5.f))bSearching=false;
    const auto Before=Fight.State;
    if(Before==Annex3::Phase::Ready)AttackPlan=AttackPolicy.Select(Annex3::TelegraphFor(Fight.Hits));
    const auto Event=Fight.Step(Dt,bEngaged,Visible&&!bSearching,AttackPlan.Warning-Annex3::TelegraphFor(Fight.Hits));
    if(Before!=Annex3::Phase::Cooling&&Fight.State==Annex3::Phase::Cooling&&Fight.Hits>0){
        // Choose among already-authored safe firing positions using only observed evidence.
        PlannedY=float(Annex3::RepositionY(Fight.Hits));
        if(Evidence.Known){
            auto Score=[&](float Y){
                FHitResult CoverHit;
                const FVector Origin(Annex3::Boss.X,Y,Eye.Z);
                const bool Clear=!GetWorld()->LineTraceSingleByChannel(CoverHit,Origin,LastObserved,ECC_Visibility,Query)
                    || CoverHit.GetActor()==Player;
                return BossTactics::NodeScore(Clear,float(FMath::Abs(Y-GetActorLocation().Y)),FMath::Abs(Y-GetActorLocation().Y)>30.f);
            };
            if(Score(-PlannedY)>Score(PlannedY))PlannedY=-PlannedY;
        }
    }
    if(Event==Annex3::Event::Aim){
        PlayCue(TEXT("/Game/Feedback/boss_aim.boss_aim"));
        LockedPoint=At;
        LockedGround=At-FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-2.f);
        SetActorRotation((At-GetActorLocation()).GetSafeNormal2D().Rotation());
        Player->NotifyFeedback(AttackPlan.Style==BossTactics::Attack::Area?TEXT("SHOOT GUNNER / WIDE SWEEP — CLEAR THE MARKED ZONE"):TEXT("SHOOT GUNNER / AIM LOCKED — MOVE OR TAKE COVER"),NAME_None);
    }else if(Event==Annex3::Event::Strike){
        PlayCue(TEXT("/Game/Feedback/boss_strike.boss_strike"));
        // Fixed target region; no tracking through walls or after a dodge.
        const bool Connected=BossTactics::CanStrike(Visible,FVector::Dist2D(At,LockedPoint),AttackPlan.Radius);
        AttackPolicy.Record(AttackPlan.Style,Connected);
        if(Connected){
            UGameplayStatics::ApplyDamage(Player,AttackPlan.Damage,nullptr,this,UDamageType::StaticClass());
            if(Player->GetHealth()<=0)return;
        }
        PlayCue(TEXT("/Game/Feedback/boss_recover.boss_recover"));
        Player->NotifyFeedback(TEXT("SHOOT GUNNER / RECOVERING — COUNTERATTACK"),NAME_None);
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
float AMGShotmaker::PhaseFraction()const{
    using Annex3::Phase;
    if(Fight.State==Phase::Telegraphing)return FMath::Clamp(Fight.Left/AttackPlan.Warning,0.f,1.f);
    if(Fight.State==Phase::Recovering){
        // A confirmed hit increments Hits; this recovery began on the previous cycle.
        const unsigned Cycle=Fight.HitThisWindow&&Fight.Hits?Fight.Hits-1:Fight.Hits;
        return FMath::Clamp(Fight.Left/Annex3::RecoveryFor(Cycle),0.f,1.f);
    }
    return 0.f;
}
FString AMGShotmaker::PhaseText()const{
    using Annex3::Phase;
    switch(Fight.State){
    case Phase::Telegraphing:return AttackPlan.Style==BossTactics::Attack::Area?TEXT("! WIDE SWEEP — EVADE"):TEXT("! AIM LOCKED — EVADE");
    case Phase::Recovering:return Fight.HitThisWindow?TEXT("HIT CONFIRMED — TAKE COVER"):TEXT("RECOVERY — FIRE");
    case Phase::Cooling:return Fight.Hits>0?TEXT("GUNNER REPOSITIONING — OBSERVE"):TEXT("REPOSITION");
    case Phase::Defeated:return TEXT("DEFEATED");
    default:return bSearching?TEXT("GUNNER CHECKING LAST KNOWN POSITION"):TEXT("OBSERVE THE PATTERN");
    }
}
