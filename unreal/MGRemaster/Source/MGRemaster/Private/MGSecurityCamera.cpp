#include "MGSecurityCamera.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
AMGSecurityCamera::AMGSecurityCamera(){
    PrimaryActorTick.bCanEverTick=true;
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));RootComponent=Root;
    Mount=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mount"));Mount->SetupAttachment(Root);
    Head=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));Head->SetupAttachment(Root);
    Lens=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lens"));Lens->SetupAttachment(Head);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(Cube.Succeeded()){Mount->SetStaticMesh(Cube.Object);Head->SetStaticMesh(Cube.Object);}
    if(Cylinder.Succeeded())Lens->SetStaticMesh(Cylinder.Object);
    Mount->SetRelativeScale3D(FVector(.19,.16,.28));Mount->SetRelativeLocation(FVector(0,0,16));
    Head->SetRelativeScale3D(FVector(.38,.23,.22));Head->SetRelativeLocation(FVector(0,0,-9));
    Lens->SetRelativeLocation(FVector(55,0,0));Lens->SetRelativeScale3D(FVector(.62,.62,.20));
    Lens->SetRelativeRotation(FRotator(90,0,0));
    for(auto* M:{Mount,Head,Lens}){M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);M->SetCollisionResponseToAllChannels(ECR_Ignore);M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);}
    Lamp=CreateDefaultSubobject<UPointLightComponent>(TEXT("Status"));Lamp->SetupAttachment(Root);
    Lamp->SetRelativeLocation(FVector(0,0,-18));Lamp->SetIntensity(160);Lamp->SetAttenuationRadius(140);Lamp->SetCastShadows(false);
}
void AMGSecurityCamera::Configure(int32 I){
    PlacementIndex=FMath::Clamp(I,0,int32(UE_ARRAY_COUNT(Surveillance::Cameras))-1);
    auto Tint=[](UStaticMeshComponent* M,FLinearColor C){if(auto* Mat=M->CreateDynamicMaterialInstance(0))Mat->SetVectorParameterValue(TEXT("Color"),C);};
    Tint(Mount,FLinearColor(.08,.10,.11));Tint(Head,FLinearColor(.23,.27,.28));Tint(Lens,FLinearColor(.025,.06,.07));
}
FVector AMGSecurityCamera::Direction()const{return Head->GetForwardVector();}
bool AMGSecurityCamera::IsLocalTo(const AMGPlayerCharacter* Player)const{
    if(!IsValid(Player)||Player->GetHealth()<=0.f||!Player->GetCapsuleComponent())return false;
    const auto P=Player->GetActorLocation();
    const double Feet=P.Z-Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    return Surveillance::Local(P.X,P.Y,Feet);
}
bool AMGSecurityCamera::CanJamFrom(const AMGPlayerCharacter* Player)const{
    return Player&&Surveillance::JamEligible(IsLocalTo(Player),!IsDisabled(),
        FVector::Dist2D(GetActorLocation(),Player->GetActorLocation()));
}
bool AMGSecurityCamera::Jam(){const bool Changed=State.Jam(Surveillance::JamTime);if(Changed)bWatching=false;return Changed;}
float AMGSecurityCamera::TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer){
    if(Amount<=0||!Cast<AMGPlayerCharacter>(Causer))return 0;
    if(State.Jam(Surveillance::PulseTime))Cast<AMGPlayerCharacter>(Causer)->NotifyFeedback(TEXT("CAMERA DISRUPTED / TEMPORARY"),TEXT("camera_jam"));
    return Super::TakeDamage(Amount,Event,Instigator,Causer);
}
void AMGSecurityCamera::Tick(float Dt){
    Super::Tick(Dt);
    auto* Player=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));if(!Player)return;
    Elapsed+=Dt;
    const auto& P=Surveillance::Cameras[PlacementIndex];
    Head->SetRelativeRotation(FRotator(-17,Surveillance::Sweep(Elapsed,P.Phase),0));
    const FVector Origin=Head->GetComponentLocation(),At=Player->GetActorLocation();
    const FVector Delta=At-Origin;
    const float Dot=FVector::DotProduct(Direction().GetSafeNormal2D(),Delta.GetSafeNormal2D());
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MGCameraVisibility),false,this);
    FHitResult Hit;
    const FVector Target=At+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.4);
    const bool Clear=!GetWorld()->LineTraceSingleByChannel(Hit,Origin,Target,ECC_Visibility,Query)||Hit.GetActor()==Player;
    const unsigned Before=State.Threat();
    const bool Tracking=Player->GetEquipment()&&Player->GetEquipment()->HasTransmitter();
    bWatching=IsLocalTo(Player)&&!IsDisabled()&&Surveillance::InView(Dot,Delta.Size2D(),Clear)&&
        !Player->IsBoxCameraConcealed(Before==0,Tracking,Delta.Size2D());
    const float Scan=Surveillance::ScanFactor(Player->GetVisibilityFactor(),Player->IsBoxActive());
    const bool Raised=State.Step(Dt,bWatching,Tracking,Scan);
    if(Raised)Player->RecordMissionEvent(MissionRecord::Event::CameraAlarm);
    Lamp->SetLightColor(IsDisabled()?FLinearColor(.12,.38,1):Threat()>=2?FLinearColor(1,.045,.025):Threat()==1?FLinearColor(1,.55,.03):FLinearColor(.12,1,.35));
    if(Raised||(!Before&&Threat()==1)){
        const TCHAR* Cue=Raised?TEXT("/Game/Feedback/camera_alarm.camera_alarm"):TEXT("/Game/Feedback/camera_warn.camera_warn");
        if(auto* Sound=LoadObject<USoundBase>(nullptr,Cue))UGameplayStatics::PlaySoundAtLocation(this,Sound,Origin,.85f);
        Player->NotifyFeedback(Raised?TEXT("CCTV ALERT / BREAK CONTACT"):(Tracking?TEXT("CCTV / UNUSUAL SIGNAL — CHECK EQUIPMENT"):TEXT("CCTV / BEING SCANNED")),NAME_None);
    }
}
