#include "MGHindD.h"
#include "MGPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
AMGHindD::AMGHindD(){
    PrimaryActorTick.bCanEverTick=true;
    TargetBody=CreateDefaultSubobject<UBoxComponent>(TEXT("AircraftTarget"));
    RootComponent=TargetBody;TargetBody->SetBoxExtent(FVector(180,65,65));
    TargetBody->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TargetBody->SetCollisionResponseToAllChannels(ECR_Ignore);
    TargetBody->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Part=[&](const TCHAR* Name,const FVector& At,const FVector& Scale,UStaticMesh* Mesh){
        auto* M=CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));M->SetupAttachment(TargetBody);
        M->SetRelativeLocation(At);M->SetRelativeScale3D(Scale);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(Mesh)M->SetStaticMesh(Mesh);return M;
    };
    Part(TEXT("Fuselage"),FVector::ZeroVector,FVector(3.6,1.3,1.3),Sphere.Object);
    Part(TEXT("Canopy"),FVector(-125,0,35),FVector(1.25,1.0,.85),Sphere.Object);
    Part(TEXT("Tail"),FVector(230,0,10),FVector(2.4,.3,.38),Cube.Object);
    Part(TEXT("Fin"),FVector(335,0,48),FVector(.45,.24,1.15),Cube.Object);
    Part(TEXT("Wing"),FVector(10,0,-15),FVector(.85,3.3,.16),Cube.Object);
    Rotor=Part(TEXT("Rotor"),FVector(0,0,96),FVector(5.5,.18,.07),Cube.Object);
}
bool AMGHindD::Visible(const AMGPlayerCharacter* Player)const{
    if(!Player||!GetWorld())return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(MGHindSight),false,this);FHitResult Hit;
    const FVector Eye=Player->GetActorLocation()+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.45);
    return !GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Eye,ECC_Visibility,Q)||Hit.GetActor()==Player;
}
void AMGHindD::Cue(const TCHAR* Name)const{
    const FString Ref=FString::Printf(TEXT("/Game/Feedback/%s.%s"),Name,Name);
    if(auto* S=LoadObject<USoundBase>(nullptr,*Ref))UGameplayStatics::PlaySoundAtLocation(this,S,GetActorLocation(),.8f);
}
void AMGHindD::Tick(float Dt){
    Super::Tick(Dt);if(Fight.Done()||!GetWorld()||Dt<=0.f)return;
    Rotor->AddLocalRotation(FRotator(0,720.f*Dt,0));
    auto* Player=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
    if(!Player||Player->GetHealth()<=0){bEngaged=false;return;}
    const FVector At=Player->GetActorLocation();
    bEngaged=HindRules::InArena(At.X,At.Y,At.Z);
    BossRoster::Input In;
    In.Engaged=bEngaged;In.Observed=bEngaged&&Visible(Player);In.SafeRoute=true;In.ToolReady=true;
    // Do not let aircraft behaviour depend on hidden player inventory.
    const auto Before=Fight.Current;Fight.Step(Dt,In);
    using BossRoster::Phase;
    if(Fight.Current==Phase::Telegraph&&Before!=Phase::Telegraph){
        LockedGround=FVector(At.X,At.Y,-94);
        Cue(TEXT("hind_warning"));Player->NotifyFeedback(TEXT("HIND D / LEAVE MARKED AREA OR BREAK SIGHT"),NAME_None);
    }
    if(Fight.Current==Phase::Active&&Before!=Phase::Active){
        Cue(TEXT("hind_pass"));
        if(HindRules::Strike(bEngaged,Visible(Player),At.X-LockedGround.X,At.Y-LockedGround.Y))
            UGameplayStatics::ApplyDamage(Player,18.f,nullptr,this,UDamageType::StaticClass());
    }
    if(Fight.Current==Phase::Recover&&Before!=Phase::Recover){
        Cue(TEXT("hind_recover"));Player->NotifyFeedback(TEXT("HIND D / RECOVERY WINDOW"),NAME_None);
    }
    if(Fight.Current==Phase::Reposition){
        const FVector Here=GetActorLocation(),Goal(22000,Fight.Lane==0?-420:Fight.Lane==1?0:420,440);
        const FVector Delta=Goal-Here;
        SetActorLocation(Here+Delta.GetSafeNormal()*FMath::Min(Delta.Size(),double(500.f*Dt)),true);
    }
}
bool AMGHindD::CanCounter(const AMGPlayerCharacter* Player)const{
    if(!Player||Player->GetHealth()<=0)return false;
    const auto At=Player->GetActorLocation();
    return HindRules::Counter(HindRules::InArena(At.X,At.Y,At.Z),Visible(Player),Fight.Current==BossRoster::Phase::Recover,Fight.Credited);
}
bool AMGHindD::CommitCounter(AMGPlayerCharacter* Player,TFunctionRef<bool(bool)> Save){
    if(!CanCounter(Player))return false;
    BossRoster::Input In;In.Engaged=In.ExposureClear=In.ToolReady=true;
    if(!HindRules::DurableCredit(Fight,[&]{return Fight.Credit(In,true);},Save)){
        Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / COUNTER NOT SPENT"),TEXT("denied"));return false;
    }
    if(Fight.Done()){
        SetActorHiddenInGame(true);SetActorEnableCollision(false);SetActorTickEnabled(false);
        Player->NotifyFeedback(TEXT("HIND D DISENGAGED / ROOF SECURE"),TEXT("rescue"));
    }else Player->NotifyFeedback(TEXT("HIND D / COUNTER CONFIRMED"),TEXT("specialist_confirm"));
    return true;
}
FString AMGHindD::PhaseText()const{
    switch(Fight.Current){
    case BossRoster::Phase::Telegraph:return TEXT("WARNING / LEAVE MARKED AREA");
    case BossRoster::Phase::Active:return TEXT("PASS / STAY CLEAR");
    case BossRoster::Phase::Recover:return Fight.Credited?TEXT("COUNTER CONFIRMED"):TEXT("RECOVERY / AIM LAUNCHER");
    case BossRoster::Phase::Reposition:return TEXT("CHANGING APPROACH");
    case BossRoster::Phase::Complete:return TEXT("DISENGAGED");
    default:return TEXT("OBSERVE / RETREAT WEST");
    }
}
