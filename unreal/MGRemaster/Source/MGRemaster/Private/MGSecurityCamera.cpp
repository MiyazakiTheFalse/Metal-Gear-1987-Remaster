#include "MGSecurityCamera.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AMGSecurityCamera::AMGSecurityCamera(){
    PrimaryActorTick.bCanEverTick=true;
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));RootComponent=Root;
    // Keep the original three visibility targets, including the scale inherited
    // by Lens. The unit-scale pivot lets the visual shells move without shear.
    Pan=CreateDefaultSubobject<USceneComponent>(TEXT("Pan"));Pan->SetupAttachment(Root);
    Pan->SetRelativeLocation(FVector(0,0,-9));
    Mount=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mount"));Mount->SetupAttachment(Root);
    Head=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));Head->SetupAttachment(Pan);
    Lens=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lens"));Lens->SetupAttachment(Head);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if(Cube.Succeeded()){Mount->SetStaticMesh(Cube.Object);Head->SetStaticMesh(Cube.Object);}
    if(Cylinder.Succeeded())Lens->SetStaticMesh(Cylinder.Object);
    Mount->SetRelativeScale3D(FVector(.19,.16,.28));Mount->SetRelativeLocation(FVector(0,0,16));
    Head->SetRelativeScale3D(FVector(.38,.23,.22));
    Lens->SetRelativeLocation(FVector(55,0,0));Lens->SetRelativeScale3D(FVector(.62,.62,.20));
    Lens->SetRelativeRotation(FRotator(90,0,0));
    for(auto* M:{Mount,Head,Lens}){
        M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        M->SetCollisionResponseToAllChannels(ECR_Ignore);
        M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    }
    Lamp=CreateDefaultSubobject<UPointLightComponent>(TEXT("Status"));Lamp->SetupAttachment(Root);
    Lamp->SetRelativeLocation(FVector(0,0,-18));Lamp->SetIntensity(160);Lamp->SetAttenuationRadius(140);Lamp->SetCastShadows(false);
}

void AMGSecurityCamera::Configure(int32 I){
    if(bSignalInitialised)return;
    PlacementIndex=FMath::Clamp(I,0,int32(UE_ARRAY_COUNT(Surveillance::Cameras))-1);
    Cycle.Time=Surveillance::Cameras[PlacementIndex].Phase;
    Pan->SetRelativeRotation(FRotator(Surveillance::Pitch,Cycle.Yaw(),0));
    PrepareVisuals();
    RefreshSignal();

    // Resolve once per camera. Never synchronously load a sound during detection.
    MotorCue=LoadObject<USoundBase>(nullptr,TEXT("/Game/Feedback/camera_servo.camera_servo"));
    WarningCue=LoadObject<USoundBase>(nullptr,TEXT("/Game/Feedback/camera_warn.camera_warn"));
    AlarmCue=LoadObject<USoundBase>(nullptr,TEXT("/Game/Feedback/camera_alarm.camera_alarm"));
    CueAttenuation=NewObject<USoundAttenuation>(this);
    auto& Audio=CueAttenuation->Attenuation;
    Audio.bSpatialize=true;
    Audio.bAttenuate=true;
    Audio.AttenuationShape=EAttenuationShape::Sphere;
    Audio.AttenuationShapeExtents=FVector(450,0,0);
    Audio.FalloffDistance=900.f;
}

void AMGSecurityCamera::PrepareVisuals(){
    auto* Bracket=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/camera_mount_v1.camera_mount_v1"));
    auto* Hood=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/camera_hood_v1.camera_hood_v1"));
    auto* Barrel=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/camera_optic_v1.camera_optic_v1"));
    auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_ConsoleHousingV1.M_ConsoleHousingV1"));
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_CoastalSurface.M_CoastalSurface"));

    auto Part=[this](USceneComponent* Parent,UStaticMesh* Asset,UMaterialInterface* Material,
                     FVector At,FRotator Rotation){
        auto* Piece=NewObject<UStaticMeshComponent>(this);
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetupAttachment(Parent);
        Piece->SetRelativeLocationAndRotation(At,Rotation);
        Piece->SetStaticMesh(Asset);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        if(Material)Piece->SetMaterial(0,Material);
        AddInstanceComponent(Piece);
        Piece->RegisterComponent();
        return Piece;
    };
    auto Paint=[this](UMaterialInterface* Base,FLinearColor Colour,float Roughness,float Metallic){
        auto* Mat=Base?UMaterialInstanceDynamic::Create(Base,this):nullptr;
        if(Mat){
            Mat->SetVectorParameterValue(TEXT("Color"),Colour);
            Mat->SetScalarParameterValue(TEXT("Roughness"),Roughness);
            Mat->SetScalarParameterValue(TEXT("Metallic"),Metallic);
        }
        return Mat;
    };

    if(Skin&&MGFoundry::ValidHousing(Bracket,FVector(16,9.5,14.875))&&
       MGFoundry::ValidHousing(Hood,FVector(19,11.5,11))&&
       MGFoundry::ValidHousing(Barrel,FVector(3.25,7.2,7.2))){
        auto* Black=Paint(Skin,FLinearColor(.055f,.077f,.081f),.52f,.48f);
        auto* Enamel=Paint(Skin,FLinearColor(.36f,.40f,.37f),.48f,.28f);
        auto* Glass=Paint(Skin,FLinearColor(.016f,.039f,.045f),.21f,.56f);
        if(Black&&Enamel&&Glass){
            const FRotator Wall(0,Surveillance::WallYaw(Surveillance::Cameras[PlacementIndex]),0);
            Part(Root,Bracket,Black,Wall.RotateVector(FVector(-6.5,0,15.125)),Wall);
            Part(Pan,Hood,Enamel,FVector::ZeroVector,FRotator::ZeroRotator);
            Part(Pan,Barrel,Glass,FVector(19.25,0,.7),FRotator::ZeroRotator);
            for(auto* Body:{Mount,Head,Lens})Body->SetVisibility(false,false);
            bFitted=true;
        }
    }
    if(!bFitted){
        auto Tint=[](UStaticMeshComponent* M,FLinearColor C){
            if(auto* Mat=M->CreateDynamicMaterialInstance(0))Mat->SetVectorParameterValue(TEXT("Color"),C);
        };
        Tint(Mount,FLinearColor(.08,.10,.11));Tint(Head,FLinearColor(.23,.27,.28));Tint(Lens,FLinearColor(.025,.06,.07));
    }
    // A steady geometric cue works with muted audio and no radar. Reuse one
    // material and three strips, including the diagonal cover during a jam.
    if(auto* Cube=Head->GetStaticMesh()){
        SignalMaterial=Paint(Finish?Finish:Cube->GetMaterial(0),FLinearColor::White,.4f,0.f);
        if(Finish&&SignalMaterial){
            SignalMaterial->SetScalarParameterValue(TEXT("Variation"),0.f);
            SignalMaterial->SetScalarParameterValue(TEXT("Emission"),1.8f);
        }
        for(int32 Index=0;Index<3;++Index){
            auto* Strip=Part(Pan,Cube,SignalMaterial,FVector::ZeroVector,FRotator::ZeroRotator);
            Strip->SetCastShadow(false);
            Indicators.Add(Strip);
        }
    }
}

void AMGSecurityCamera::RefreshSignal(){
    using namespace Surveillance;
    const auto Mode=ReadSignal(IsDisabled(),Threat());
    if(bSignalInitialised&&LastSignal==Mode)return;
    LastSignal=Mode;
    bSignalInitialised=true;
    const bool Closed=Mode==Signal::Disrupted;
    const FLinearColor Colour=Closed?FLinearColor(.12,.38,1):Mode==Signal::Lock?FLinearColor(1,.045,.025):
        Mode==Signal::Warning?FLinearColor(1,.55,.03):FLinearColor(.12,1,.35);
    Lamp->SetLightColor(Colour);
    if(SignalMaterial)SignalMaterial->SetVectorParameterValue(TEXT("Color"),Colour);
    const int32 Count=Closed?1:Bars(Mode);
    for(int32 I=0;I<Indicators.Num();++I){
        auto* Strip=Indicators[I];
        Strip->SetVisibility(I<Count,false);
        if(I>=Count)continue;
        const double Offset=(I-(Count-1)*.5)*(bFitted?6.:4.);
        const FVector At=Closed?FVector(bFitted?22.8:23.5,0,.7):
            FVector(bFitted?17.3:23.5,Offset,bFitted?-8.05:-4.);
        Strip->SetRelativeLocationAndRotation(At,FRotator(0,0,Closed?45:0));
        Strip->SetRelativeScale3D(FVector(.008,Closed?.16:bFitted?.048:.031,.021));
    }
}

FVector AMGSecurityCamera::Direction()const{return Pan->GetForwardVector();}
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

bool AMGSecurityCamera::Disrupt(float Seconds){
    if(!State.Jam(Seconds))return false;
    RefreshSignal();
    return true;
}
bool AMGSecurityCamera::Jam(){return Disrupt(Surveillance::JamTime);}

float AMGSecurityCamera::TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer){
    auto* Player=Cast<AMGPlayerCharacter>(Causer);
    if(!FMath::IsFinite(Amount)||Amount<=0||!Player)return 0;
    const bool WasActive=!IsDisabled();
    if(Disrupt(Surveillance::PulseTime)&&WasActive)
        Player->NotifyFeedback(TEXT("CAMERA DISRUPTED / TEMPORARY"),TEXT("camera_jam"));
    return Super::TakeDamage(Amount,Event,EventInstigator,Causer);
}

void AMGSecurityCamera::Tick(float Dt){
    Super::Tick(Dt);
    if(!bSignalInitialised||!FMath::IsFinite(Dt)||Dt<=0.f)return;
    const bool Turned=Cycle.Advance(Dt);
    Pan->SetRelativeRotation(FRotator(Surveillance::Pitch,Cycle.Yaw(),0));
    auto* Player=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
    if(!IsLocalTo(Player)){
        // No remote visibility work, but departure never pauses local memory.
        State.Step(Dt,false);
        RefreshSignal();
        return;
    }

    const FVector Origin=Pan->GetComponentLocation(),At=Player->GetActorLocation();
    const FVector Delta=At-Origin;
    const double Distance=Delta.Size2D();
    const float Dot=float(FVector::DotProduct(Direction().GetSafeNormal2D(),Delta.GetSafeNormal2D()));
    const bool WasDisabled=IsDisabled();
    const unsigned Before=Threat();
    const auto* Equipment=Player->GetEquipment();
    const bool Tracking=Equipment&&Equipment->HasTransmitter();
    const float Gain=Player->GetPreferences().FeedbackGain();
    const bool Candidate=!WasDisabled&&Surveillance::InView(Dot,float(Distance),true)&&
        !Player->IsBoxCameraConcealed(Before==0,Tracking,Distance);
    const bool Restart=WasDisabled&&State.Disabled<=Dt;
    const bool Audible=MotorCue&&Gain>0.f&&Distance<=Surveillance::Range&&(!WasDisabled||Restart)&&
        (Turned||Restart)&&Before==0&&!Player->IsCodecOpen()&&!Player->HasIncomingRadioOffer()&&
        (!Equipment||(!Equipment->IsItemWindowOpen()&&!Equipment->IsWeaponWindowOpen()));
    bool Clear=false;
    if(Candidate||Audible){
        FCollisionQueryParams Query(SCENE_QUERY_STAT(MGCameraVisibility),false,this);
        FHitResult Hit;
        const FVector Target=At+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.4);
        Clear=!GetWorld()->LineTraceSingleByChannel(Hit,Origin,Target,ECC_Visibility,Query)||Hit.GetActor()==Player;
    }
    const float Scan=Surveillance::ScanFactor(Player->GetVisibilityFactor(),Player->IsBoxActive());
    const bool Raised=State.Step(Dt,Candidate&&Clear,Tracking,Scan);
    if(Raised)Player->RecordMissionEvent(MissionRecord::Event::CameraAlarm);
    RefreshSignal();
    if(Raised||(!Before&&Threat()==1)){
        auto* Cue=Raised?AlarmCue:WarningCue;
        // Keep world warnings independent of the interface/action volume.
        if(Cue)UGameplayStatics::PlaySoundAtLocation(this,Cue,Origin,.85f,1.f,0.f,CueAttenuation);
        Player->NotifyFeedback(Raised?TEXT("CCTV ALERT / BREAK CONTACT"):(Tracking?TEXT("CCTV / UNUSUAL SIGNAL — CHECK EQUIPMENT"):TEXT("CCTV / BEING SCANNED")),NAME_None);
    }else if(Audible&&Clear&&!IsDisabled()&&Threat()==0){
        const auto Local=Player->ReadSecurityPresentation();
        if(!Local.Attack&&Local.Threat==0)
            UGameplayStatics::PlaySoundAtLocation(this,MotorCue,Origin,.17f*Gain,1.f,0.f,CueAttenuation);
    }
}
