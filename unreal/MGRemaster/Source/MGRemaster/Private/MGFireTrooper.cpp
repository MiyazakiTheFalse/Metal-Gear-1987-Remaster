#include "MGFireTrooper.h"
#include "MGPlayerCharacter.h"
#include "MGGrayFoxMission.h"
#include "MGEquipmentComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MGFoundry.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AMGFireTrooper::AMGFireTrooper(){
    PrimaryActorTick.bCanEverTick=false;
    Capsule=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    Capsule->InitCapsuleSize(43,89);Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Capsule->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Capsule->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);RootComponent=Capsule;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Part=[&](const TCHAR* Name,UStaticMesh* Mesh,FVector Pos,FVector Scale){
        auto* M=CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));M->SetupAttachment(Capsule);
        M->SetRelativeLocation(Pos);M->SetRelativeScale3D(Scale);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);if(Mesh)M->SetStaticMesh(Mesh);return M;
    };
    Body=Part(TEXT("InsulatedBody"),Cylinder.Object,FVector(0,0,-16),FVector(.78,.78,1.28));
    Helmet=Part(TEXT("Helmet"),Sphere.Object,FVector(0,0,57),FVector(.63,.63,.58));
    BackPanel=Part(TEXT("RearPanel"),Cube.Object,FVector(-39,0,8),FVector(.2,.6,.56));
}
void AMGFireTrooper::BeginPlay(){Super::BeginPlay();MGFoundry::DressRunner(Body);RefreshPresentation();}
bool AMGFireTrooper::BeginEncounter(bool Local){
    if(!Fight.Begin(Local))return false;
    bLocal=Local;RefreshPresentation();return true;
}
void AMGFireTrooper::ObserveThermal(bool Local,const FireSector::Cycle& Cycle){
    bLocal=Local&&Cycle.Enabled;
    HeatPhase=Cycle.At;bHeatNorth=Cycle.IsNorth;
    Fight.Observe(bLocal,HeatPhase);RefreshPresentation();
}
void AMGFireTrooper::RefreshPresentation(){
    const bool Active=Fight.Active;
    SetActorHiddenInGame(!Active);
    Capsule->SetCollisionEnabled(Active?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
    if(!Active)return;
    // Facing and raised rear panel are the readable proxy performance, not final animation.
    SetActorRotation(FRotator(0,bHeatNorth?90.f:-90.f,0));
    const bool Open=Fight.Exposed(bHeatNorth,HeatPhase);
    BackPanel->SetRelativeRotation(FRotator(Open?-35.f:0.f,0,0));
    MGFoundry::Pose(Body,HeatPhase==FireSector::Phase::Hot?15.f:Open?-8.f:0.f,Open?12.f:0.f);
}
bool AMGFireTrooper::Visible(const AMGPlayerCharacter* Player)const{
    if(!Player||!GetWorld())return false;
    FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(FireTrooperLOS),false,this);
    return !GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation()+FVector(0,0,40),
        Player->GetActorLocation()+FVector(0,0,40),ECC_Visibility,Q)||Hit.GetActor()==Player;
}
float AMGFireTrooper::TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer){
    auto* Player=Cast<AMGPlayerCharacter>(Causer);
    if(!Player||Player->GetHealth()<=0.f||!FMath::IsFinite(Amount)||Amount<=0.f||!Fight.Active)return 0.f;
    const auto P=Player->GetActorLocation();
    const bool Flank=FireTrooper::Flank(bHeatNorth,P.X,P.Y,P.Z);
    const auto* E=Player->GetEquipment();
    if(!E||(!E->IsHandgunEquipped()&&!E->IsSmgEquipped()))return 0.f;
    auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass()));
    bool AttemptedSave=false;
    if(!Fight.CreditDurably(bHeatNorth,HeatPhase,bLocal,Visible(Player),Flank,true,[&](unsigned Next){
        AttemptedSave=true;
        return Mission&&Mission->CommitFireTrooperCredit(this,Player,Next);
    })){
        if(AttemptedSave){Player->NotifyFeedback(TEXT("PANEL CREDIT NOT SAVED / RETRY OPEN WINDOW"),TEXT("denied"));return 0.f;}
        Player->NotifyFeedback(TEXT("PANEL PROTECTED / COOLING + OPPOSITE DRY EDGE"),TEXT("denied"));return 0.f;
    }
    RefreshPresentation();
    Player->NotifyFeedback(Fight.Done()?TEXT("FIRE TROOPER / PANEL CLEAR / RECORD SAVED"):
        TEXT("PANEL CREDIT / CHANGE SECTOR"),Fight.Done()?TEXT("rescue"):TEXT("impact"));
    return Super::TakeDamage(Amount,Event,Instigator,Causer);
}
FString AMGFireTrooper::PhaseText()const{
    if(Fight.Done())return TEXT("PANEL CLEAR / RECORDED");
    if(!Fight.Active)return TEXT("REHEARSAL INACTIVE");
    if(Fight.SideCredits(bHeatNorth)>=FireTrooper::PerSide)return TEXT("SIDE COMPLETE / WAIT OR REDIRECT");
    if(Fight.WindowUsed)return TEXT("CREDIT CONFIRMED / NEXT CYCLE");
    if(Fight.Exposed(bHeatNorth,HeatPhase))
        return bHeatNorth?TEXT("COOLING / SOUTH DRY EDGE"):TEXT("COOLING / NORTH DRY EDGE");
    return TEXT("PANEL CLOSED / WATCH SECTOR");
}
