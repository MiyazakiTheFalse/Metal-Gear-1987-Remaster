#include "MGPlayerCharacter.h"
#include "MGExteriorRules.h"
#include "MGRoofRules.h"
#include "MGRescueRankRules.h"
#include "MGFoundry.h"
#include "FoundryFieldPose.h"
#include "MGGrayFoxMission.h"
#include "MGGuardActor.h"
#include "MGMachinegunKid.h"
#include "MGHindD.h"
#include "MGGuardDog.h"
#include "MGSecurityCamera.h"
#include "MGEquipmentComponent.h"
#include "MGSocialStealthRules.h"
#include "MGPersonalKitRules.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CollisionShape.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Sound/SoundBase.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "MGCheckpointSlots.h"
#include "Misc/ConfigCacheIni.h"
#include "MGGrayFoxSaveGame.h"
#include "UObject/ConstructorHelpers.h"

AMGPlayerCharacter::AMGPlayerCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(35.f, 89.f);
    Equipment = CreateDefaultSubobject<UMGEquipmentComponent>(TEXT("Equipment"));
    // Reference height: 178 cm (official MG2 profile; provisional for 1995).
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
    GetCharacterMovement()->CrouchedHalfHeight = 55.f;
    GetCharacterMovement()->MaxWalkSpeed = 350.f;
    GetCharacterMovement()->MaxAcceleration = 1800.f;
    GetCharacterMovement()->BrakingDecelerationWalking = 2200.f;
    GetCharacterMovement()->GroundFriction = 7.f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.f, 650.f, 0.f);
    bUseControllerRotationYaw = false;

    PrototypeBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrototypeBody"));
    PrototypeBody->SetupAttachment(GetCapsuleComponent());
    PrototypeBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // UE BasicShapes Cylinder: 100 cm high at scale 1; Snake proxy = 178 cm.
    PrototypeBody->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.78f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (Cylinder.Succeeded()) PrototypeBody->SetStaticMesh(Cylinder.Object);

    CardboardMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CardboardBox"));
    CardboardMesh->SetupAttachment(GetCapsuleComponent());
    CardboardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxShape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(BoxShape.Succeeded())CardboardMesh->SetStaticMesh(BoxShape.Object);
    CardboardMesh->SetRelativeScale3D(FVector(.85,.85,1.1));
    CardboardMesh->SetHiddenInGame(true);
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 420.f;
    CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
    CameraBoom->SocketOffset = FVector(0.f, 65.f, 10.f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->ProbeSize = 12.f;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 12.f;
    CameraBoom->bEnableCameraRotationLag = true;
    CameraBoom->CameraRotationLagSpeed = 18.f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->FieldOfView = 85.f;
    // Eye-level view within the actual capsule; no spring-arm offset or remote scout camera.
    BinocularCamera=CreateDefaultSubobject<UCameraComponent>(TEXT("BinocularCamera"));
    BinocularCamera->SetupAttachment(GetCapsuleComponent());
    BinocularCamera->bUsePawnControlRotation=true;
    BinocularCamera->SetAutoActivate(false);
}

void AMGPlayerCharacter::SetRescueClass(unsigned Rank,bool RestoreFull){
    const float Previous=MaxHealth;
    MaxHealth=RescueRank::LifeCap(Rank);
    Health=RestoreFull?MaxHealth:RescueRank::LifeAfterRank(Health,Previous,MaxHealth);
    if(Equipment)Equipment->SetRescueClass(Rank);
}
void AMGPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();
    LoadPreferences();
    if(auto* Shape=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Greybox/cardboard_085.cardboard_085"))){
        CardboardMesh->SetStaticMesh(Shape);CardboardMesh->SetRelativeScale3D(FVector::OneVector);
    }
    RefreshFieldOutfit();
    if (GEngine && GEngine->GetGameUserSettings())
    {
        QualityPreset = FMath::Clamp(GEngine->GetGameUserSettings()->GetOverallScalabilityLevel(), 0, 3);
    }
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (APlayerCameraManager* CameraManager = PC->PlayerCameraManager)
        {
            CameraManager->ViewPitchMin = -65.f;
            CameraManager->ViewPitchMax = 55.f;
        }
    }
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        // Retain pause-compatible input for future UI; the transceiver itself never pauses play.
        PC->PrimaryActorTick.bTickEvenWhenPaused = true;
    }
    ApplyMenuTimeState();
    UpdateMovementState();
}

void AMGPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopIncomingRadio();
    StopAtmosphere();
    StopTitleTheme();
    // Ensure a checkpoint restart cannot inherit a slowed or paused world.
    if (GetWorld())
    {
        UGameplayStatics::SetGamePaused(this, false);
        UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
    }
    Super::EndPlay(EndPlayReason);
}

void AMGPlayerCharacter::RefreshFieldOutfit()
{
    const bool bHasRig=GetMesh() && GetMesh()->GetSkeletalMeshAsset()!=nullptr;
    const bool bSeized=!Equipment || Equipment->IsConfiscated();
    if(!bHasRig && (bVisualSeized!=bSeized || VisualUniform!=GetWornUniform())){
        bVisualSeized=bSeized;
        VisualUniform=GetWornUniform();
        bHasFoundrySuit=MGFoundry::DressPlayer(PrototypeBody,Uniforms.Worn==Wardrobe::Enemy,
                                               Uniforms.Worn==Wardrobe::Maintenance,bSeized);
    }
    const bool bStowed=IsBoxActive() || IsBinocularActive();
    PrototypeBody->SetHiddenInGame(bHasRig || bStowed,true);
    PrototypeBody->SetVisibility(!bHasFoundrySuit,false);
    if(GetMesh())GetMesh()->SetHiddenInGame(bStowed,true);
    CardboardMesh->SetHiddenInGame(!IsBoxActive(),true);
}

void AMGPlayerCharacter::UpdateFieldPerformance(float DeltaSeconds)
{
    RefreshFieldOutfit();
    const bool bHasRig=GetMesh() && GetMesh()->GetSkeletalMeshAsset()!=nullptr;
    const bool bArticulated=!bHasRig && bHasFoundrySuit;
    const bool bGrounded=GetCharacterMovement()->IsMovingOnGround();
    const FVector Local=GetPerformanceLocalVelocity();
    const int Plant=FieldMotion.Advance(DeltaSeconds,Local.X,Local.Y,bGrounded,bIsCrouched,
                                         bAiming,bInCover,bIsProne);
    const float Strike=FMath::Sin(FMath::Clamp(MeleeVisualTimer/.22f,0.f,1.f)*PI);
    const float Knock=FMath::Sin(FMath::Clamp(WallKnockVisualTimer/.30f,0.f,1.f)*PI);
    const double HalfHeight=GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    if(bArticulated){
        // Standing and crouch use the same centimetre scale. Prone is a
        // separate, bounded full-body placement after the clearance check.
        PrototypeBody->SetRelativeTransform(bIsProne ?
            FTransform(FRotator(-90.,0.,0.),FVector(0,0,19.-HalfHeight),FVector(.8)) :
            FTransform(FQuat::Identity,FVector(0,0,89.-HalfHeight)));
        const FieldGait::Pose Frame(FieldMotion,Performance.Lean,Performance.Bow,Performance.HeadYaw,
                                     GetPerformanceRecoil(),Strike,Knock,bIsProne);
        MGFoundry::PosePlayer(PrototypeBody,Frame);
    }else if(!bHasRig){
        // Keep a readable primitive if the procedural kit could not load.
        const FVector Scale=bIsProne?FVector(.5,.5,1.48):FVector(.7,.7,bIsCrouched?1.1:1.78);
        const FRotator Turn=bIsProne?FRotator(88,0,0):FRotator::ZeroRotator;
        const FVector Offset=FVector(17.*Strike,0,0)+CoverNormal*(4.f*Knock);
        PrototypeBody->SetRelativeTransform(FTransform(Turn,Offset,Scale));
    }

    // Reuse the floor material and mix. The animation never emits an AI
    // stimulus. Crawling, the optional rig and primitive retain their stride.
    const bool bActive=Health>0.f && !bOpeningCinematic && !bCodecOpen;
    const bool bUsePlant=bArticulated && !bIsProne;
    const bool bStep=FootstepStride.Step(DeltaSeconds,float(GetVelocity().Size2D()),bGrounded,
                                         bWading,bActive && !bUsePlant,bIsProne);
    if(bUsePlant ? (!Plant || !bActive || bWading || !bGrounded) : !bStep)return;
    const auto Surface=GetFootstepSurface();
    const TCHAR* Key=Surface==StealthFeedback::Surface::Metal?TEXT("step_metal"):
                     Surface==StealthFeedback::Surface::Wood?TEXT("step_wood"):TEXT("step_concrete");
    const FString Ref=FString::Printf(TEXT("/Game/Feedback/%s.%s"),Key,Key);
    const float Level=FMath::Clamp(GetNoiseFactor()*.65f,.08f,.65f);
    FVector Sole(0.,0.,-HalfHeight);
    if(bUsePlant){
        const auto Contact=FieldMotion.Sample(Plant).AnkleAt;
        Sole.X=Contact.X;
        Sole.Y=Contact.Y;
    }
    if(auto* Sound=LoadObject<USoundBase>(nullptr,*Ref))
        UGameplayStatics::PlaySoundAtLocation(this,Sound,GetActorTransform().TransformPosition(Sole),Level);
}

void AMGPlayerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(bTitleScreen){TickTitleTheme();return;}
    if(IsGameOver()||bCampaignClearScreen||PauseMenu.Active())return;
    TickIncomingRadio(DeltaSeconds);
    TickAtmosphere(DeltaSeconds);
    if(bBinocularActive){
        if(!Binoculars::Continue(true,CanUseBinoculars(),FMath::Abs(MoveForwardIntent)>.1f||FMath::Abs(MoveRightIntent)>.1f,IsCombatAlertActive()))
            ExitBinoculars();
        else BinocularCamera->SetRelativeLocation(FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-8.f));
    }
    if(bBoxRequested&&!IsBoxActive())ExitBox();
    BoxSettled=Cardboard::Settle(BoxSettled,DeltaSeconds,IsBoxActive()&&Cardboard::Still(GetVelocity().Size2D(),MoveForwardIntent,MoveRightIntent));
    const auto WaterAt=GetActorLocation();
    const bool OnBridge=Roof::Exposed(WaterAt.X,WaterAt.Y,WaterAt.Z);
    const float NewRoofLimit=OnBridge && GetWorld()
        ? Roof::ReadWind(GetWorld()->GetTimeSeconds(), Equipment && Equipment->IsBlastSuitEquipped()).SpeedLimit(OnBridge)
        : Roof::NoWindLimit;
    if(NewRoofLimit!=RoofSpeedLimit){RoofSpeedLimit=NewRoofLimit;UpdateMovementState();}
    const bool Wet=Exterior::InWater(WaterAt.X,WaterAt.Y);
    const bool Waders=Equipment&&Equipment->IsWadersEquipped();
    if(Wet!=bWading||Waders!=bWadingProtected){
        bWading=Wet;bWadingProtected=Waders;UpdateMovementState();
        if(Wet)NotifyFeedback(Waders?TEXT("SHALLOWS / WADERS REDUCE SPLASH"):TEXT("SHALLOWS / SLOW AND NOISY WITHOUT WADERS"),NAME_None);
    }
    if(bWading&&Health>0.f&&GetVelocity().Size2D()>25.f){
        SplashRemaining-=DeltaSeconds;
        if(SplashRemaining<=0.f){
            SplashRemaining=FMath::Clamp(95.f/float(GetVelocity().Size2D()),.23f,.75f);
            const TCHAR* Ref=bWadingProtected?TEXT("/Game/Feedback/water_soft.water_soft"):TEXT("/Game/Feedback/water_splash.water_splash");
            if(auto* Sound=LoadObject<USoundBase>(nullptr,Ref))
                UGameplayStatics::PlaySoundAtLocation(this,Sound,GetActorLocation()-FVector(0,0,65),bWadingProtected?.35f:.65f);
        }
    }else SplashRemaining=0.f;
    if(Evasion.Running())AddMovementInput(EvadeDirection,1.f);
    if(Evasion.Step(DeltaSeconds)){
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        UpdateMovementState();
    }
    CombatNoiseTimer = FMath::Max(0.f, CombatNoiseTimer - DeltaSeconds);
    QuietShotTimer=FMath::Max(0.f,QuietShotTimer-DeltaSeconds);
    const bool bRepeatAllowed=Health>0.f&&Controller&&bAiming&&!bOpeningCinematic&&!Evasion.Running()&&!bCodecOpen&&
        Equipment&&Equipment->IsSmgEquipped()&&Equipment->GetSmgRounds()>0&&
        !Equipment->IsWeaponWindowOpen()&&!Equipment->IsItemWindowOpen()&&!IsAimObstructed();
    if(FireInputState.Step(DeltaSeconds,bRepeatAllowed))FireStun();
    ChaffRadarSeconds=FMath::Max(0.f,ChaffRadarSeconds-DeltaSeconds);
    MeleeVisualTimer = FMath::Max(0.f, MeleeVisualTimer - DeltaSeconds);
    WallKnockVisualTimer = FMath::Max(0.f, WallKnockVisualTimer - DeltaSeconds);
    CoverReattachCooldown = FMath::Max(0.f, CoverReattachCooldown - DeltaSeconds);
    // Start prone only once CharacterMovement has established a valid crouch
    // base position. Never fake a prone pose with a standing collision capsule.
    if (bPendingProne && bIsCrouched && !bIsProne)
        EnterProneAfterCrouch();

    if(Equipment){Equipment->SetMaintenanceOwned(Uniforms.Owned);Equipment->SetEnemyOwned(Uniforms.EnemyOwned);}
    const int UniformResult=Uniforms.TickDurably(DeltaSeconds,Uniforms.Remaining<=0.f || CanChangeUniform(),[this]{
        auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass()));
        return !Mission||Mission->PersistUniform(this);
    });
    if(UniformResult==Wardrobe::ChangeSaveFailed)
        NotifyFeedback(TEXT("CHECKPOINT FAILED / PREVIOUS UNIFORM KEPT"),TEXT("denied"));
    else if(UniformResult<0) NotifyFeedback(TEXT("UNIFORM CHANGE INTERRUPTED"),TEXT("denied"));
    else if(UniformResult>0){
        NotifyFeedback(Uniforms.Worn==Wardrobe::Enemy?TEXT("ENEMY UNIFORM EQUIPPED"):Uniforms.Worn==Wardrobe::Maintenance?TEXT("MAINTENANCE COVERALLS EQUIPPED"):TEXT("FIELD FATIGUES EQUIPPED"),TEXT("select"));
    }
    VisualTime+=DeltaSeconds;
    FireVisualTimer=FMath::Max(0.f,FireVisualTimer-DeltaSeconds);
    HurtVisualTimer=FMath::Max(0.f,HurtVisualTimer-DeltaSeconds);
    SnakePerformance::Input Acting;
    Acting.Speed=float(GetVelocity().Size2D());
    Acting.ViewYaw=Controller?float(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,Controller->GetControlRotation().Yaw)):0.f;
    Acting.Clock=VisualTime;Acting.Recoil=FireVisualTimer/.16f;Acting.Hurt=HurtVisualTimer/.32f;
    Acting.Down=Health<=0;Acting.Evading=Evasion.Running();Acting.Prone=bIsProne;
    Acting.Cover=bInCover;Acting.Crouch=bIsCrouched;Acting.Aim=bAiming;Acting.Sprint=IsSprinting();
    Acting.Peek=IsCornerPeeking();Acting.Knock=IsWallKnocking();Acting.Melee=MeleeVisualTimer>0.f;
    Acting.Radio=bCodecOpen;Acting.Change=Uniforms.Remaining>0.f;
    const auto TargetPerformance=SnakePerformance::Resolve(Acting);
    Performance.State=TargetPerformance.State;
    const bool Snap=Acting.Prone||Acting.Down;
    Performance.Lean=Snap?TargetPerformance.Lean:FMath::FInterpTo(Performance.Lean,TargetPerformance.Lean,DeltaSeconds,14.f);
    Performance.Bow=Snap?TargetPerformance.Bow:FMath::FInterpTo(Performance.Bow,TargetPerformance.Bow,DeltaSeconds,14.f);
    Performance.HeadYaw=Snap||Acting.Aim?TargetPerformance.HeadYaw:FMath::FInterpTo(Performance.HeadYaw,TargetPerformance.HeadYaw,DeltaSeconds,10.f);
    UpdateFieldPerformance(DeltaSeconds);

    // Keep the shoulder camera on its own collision-tested pivot.
    const float TargetLength = bIsProne ? (bAiming ? 170.f : 275.f) :
        (bAiming ? 190.f : (bInCover ? 320.f : 420.f));
    const float TargetFOV = bAiming ? 65.f : 85.f;
    const float ShoulderWidth = bIsProne ? 24.f : (bInCover ? 46.f : (bAiming ? 58.f : 65.f));
    const float CornerCameraReach = (bInCover && bAiming) ? 18.f * CoverPeekAlpha : 0.f;
    const FVector PivotLocal(0.f, 0.f, bIsProne ? 18.f : (bIsCrouched ? 40.f : 65.f));
    FVector TargetSocket(0.f, ShoulderSign * (ShoulderWidth + CornerCameraReach),
                         bIsProne ? 8.f : (bAiming ? 18.f : 10.f));

    // Shoulder offset must also respect nearby cover. Spring-arm probe alone
    // handles camera distance, but the sideways socket needs its own sweep.
    if (GetWorld())
    {
        const FVector Pivot = CameraBoom->GetComponentLocation();
        const FVector SideWorld = CameraBoom->GetComponentRotation().RotateVector(
            FVector(0.f, TargetSocket.Y, 0.f));
        FCollisionQueryParams Params(SCENE_QUERY_STAT(MGCameraShoulderSweep), false, this);
        FHitResult Hit;
        if (GetWorld()->SweepSingleByChannel(Hit, Pivot, Pivot + SideWorld,
                FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(12.f), Params))
        {
            TargetSocket.Y *= FMath::Clamp(Hit.Time - 0.10f, 0.f, 1.f);
        }
    }

    const FVector TargetPivot = PivotLocal;
    CameraBoom->SetRelativeLocation(FMath::VInterpTo(CameraBoom->GetRelativeLocation(), TargetPivot, DeltaSeconds, 12.f));
    CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetLength, DeltaSeconds, 10.f);
    CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, TargetSocket, DeltaSeconds, 10.f);
    FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, 11.f));

    // Dedicated cover needs to remain attached to a real surface. Do not
    // magnetise through a wall or continue covering after turning away.
    if (bInCover && GetWorld())
    {
        FHitResult Check;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(MGCoverContinuity), false, this);
        const FVector From = GetActorLocation() + FVector(0.f, 0.f, 34.f);
        const bool bWall = GetWorld()->LineTraceSingleByChannel(Check,
            From, From - CoverNormal * 115.f, ECC_Visibility, Query);
        if (!bWall || FMath::Abs(Check.ImpactNormal.Z) > 0.22f ||
            FVector::DotProduct(Check.ImpactNormal.GetSafeNormal2D(),
                                CoverNormal.GetSafeNormal2D()) < 0.70f)
            LeaveCover();
        else
            SetActorRotation(FMath::RInterpTo(GetActorRotation(),
                CoverNormal.Rotation(), DeltaSeconds, 14.f)); // Back against wall.
    }
    UpdateCornerPeek(DeltaSeconds);
}

void AMGPlayerCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    if(CheckpointSlots::TitleWorld(GetWorld())){
        Input->BindAction("TitleUp",IE_Pressed,this,&AMGPlayerCharacter::TitleUp);
        Input->BindAction("TitleDown",IE_Pressed,this,&AMGPlayerCharacter::TitleDown);
        Input->BindAction("TitleConfirm",IE_Pressed,this,&AMGPlayerCharacter::TitleConfirm);
        Input->BindAction("TitleBack",IE_Pressed,this,&AMGPlayerCharacter::TitleBack);
        return;
    }
    Input->BindAxis("MoveForward", this, &AMGPlayerCharacter::MoveForward);
    Input->BindAxis("MoveRight", this, &AMGPlayerCharacter::MoveRight);
    Input->BindAxis("Turn", this, &AMGPlayerCharacter::Turn);
    Input->BindAxis("LookUp", this, &AMGPlayerCharacter::LookUp);
    Input->BindAxis("TurnRate", this, &AMGPlayerCharacter::TurnRate);
    Input->BindAxis("LookUpRate", this, &AMGPlayerCharacter::LookUpRate);
    Input->BindAction("Aim", IE_Pressed, this, &AMGPlayerCharacter::AimStart);
    Input->BindAction("Aim", IE_Released, this, &AMGPlayerCharacter::AimStop);
    Input->BindAction("Sprint", IE_Pressed, this, &AMGPlayerCharacter::SprintStart);
    Input->BindAction("Sprint", IE_Released, this, &AMGPlayerCharacter::SprintStop);
    Input->BindAction("Crouch", IE_Pressed, this, &AMGPlayerCharacter::CrouchToggle);
    Input->BindAction("Evade", IE_Pressed, this, &AMGPlayerCharacter::StartEvade);
    Input->BindAction("ShoulderSwap", IE_Pressed, this, &AMGPlayerCharacter::ShoulderSwap);
    Input->BindAction("Fire", IE_Pressed, this, &AMGPlayerCharacter::FirePressed);
    Input->BindAction("Fire", IE_Released, this, &AMGPlayerCharacter::FireReleased);
    Input->BindAction("GraphicsPreset", IE_Pressed, this, &AMGPlayerCharacter::CycleGraphicsQuality);
    Input->BindAction("Interact", IE_Pressed, this, &AMGPlayerCharacter::Interact);
    Input->BindAction("RestartRescue", IE_Pressed, this, &AMGPlayerCharacter::RestartRescue);
    Input->BindAction("NewCampaign", IE_Pressed, this, &AMGPlayerCharacter::RequestNewCampaign);
    Input->BindAction("MissionLog", IE_Pressed, this, &AMGPlayerCharacter::ToggleMissionLog);
    Input->BindAction("WeaponWindow", IE_Pressed, this, &AMGPlayerCharacter::WeaponWindowStart);
    Input->BindAction("WeaponWindow", IE_Released, this, &AMGPlayerCharacter::WeaponWindowStop);
    Input->BindAction("ItemWindow", IE_Pressed, this, &AMGPlayerCharacter::ItemWindowStart);
    Input->BindAction("ItemWindow", IE_Released, this, &AMGPlayerCharacter::ItemWindowStop);
    Input->BindAction("SelectPrevious", IE_Pressed, this, &AMGPlayerCharacter::SelectionPrevious);
    Input->BindAction("SelectNext", IE_Pressed, this, &AMGPlayerCharacter::SelectionNext);
    Input->BindAction("UseItem", IE_Pressed, this, &AMGPlayerCharacter::UseItem);
    Input->BindAction("Melee", IE_Pressed, this, &AMGPlayerCharacter::MeleeAttack);
    Input->BindAction("Prone", IE_Pressed, this, &AMGPlayerCharacter::ToggleProne);
    Input->BindAction("Cover", IE_Pressed, this, &AMGPlayerCharacter::ToggleCover);
    FInputActionBinding& CodecBinding =
        Input->BindAction("Codec", IE_Pressed, this, &AMGPlayerCharacter::ToggleCodec);
    CodecBinding.bExecuteWhenPaused = true;
    // These share existing controller keys but must not consume ordinary gameplay input.
    auto& FailureNavigateBinding=Input->BindAction("FailureNavigate",IE_Pressed,this,&AMGPlayerCharacter::NavigateGameOver);
    FailureNavigateBinding.bExecuteWhenPaused=true;FailureNavigateBinding.bConsumeInput=false;
    auto& FailureConfirmBinding=Input->BindAction("FailureConfirm",IE_Pressed,this,&AMGPlayerCharacter::ConfirmGameOver);
    FailureConfirmBinding.bExecuteWhenPaused=true;FailureConfirmBinding.bConsumeInput=false;
    auto& PauseToggleBinding=Input->BindAction("PauseMenu",IE_Pressed,this,&AMGPlayerCharacter::TogglePauseMenu);
    PauseToggleBinding.bExecuteWhenPaused=true;
    auto& PauseUpBinding=Input->BindAction("TitleUp",IE_Pressed,this,&AMGPlayerCharacter::PauseUp);
    PauseUpBinding.bExecuteWhenPaused=true;PauseUpBinding.bConsumeInput=false;
    auto& PauseDownBinding=Input->BindAction("TitleDown",IE_Pressed,this,&AMGPlayerCharacter::PauseDown);
    PauseDownBinding.bExecuteWhenPaused=true;PauseDownBinding.bConsumeInput=false;
    auto& PausePressBinding=Input->BindAction("TitleConfirm",IE_Pressed,this,&AMGPlayerCharacter::PauseConfirmPressed);
    PausePressBinding.bExecuteWhenPaused=true;PausePressBinding.bConsumeInput=false;
    // Confirm on release so resuming with controller A cannot also punch.
    auto& PauseConfirmBinding=Input->BindAction("TitleConfirm",IE_Released,this,&AMGPlayerCharacter::PauseConfirm);
    PauseConfirmBinding.bExecuteWhenPaused=true;PauseConfirmBinding.bConsumeInput=false;
}
bool AMGPlayerCharacter::CanUseRoofTransfer() const
{
    return Health>0.f&&Controller&&Equipment&&!Equipment->IsConfiscated()&&!bOpeningCinematic&&!bCodecOpen&&
        !Evasion.Running()&&!bInCover&&!bIsProne&&!bPendingProne&&!bIsCrouched&&!bAiming&&!bSprinting&&!IsBoxActive()&&!IsBinocularActive()&&
        Uniforms.Remaining<=0.f&&!Equipment->IsWeaponWindowOpen()&&!Equipment->IsItemWindowOpen()&&GetCharacterMovement()->IsMovingOnGround();
}
void AMGPlayerCharacter::FinishRoofTransfer()
{
    FireInputState.Release();GetCharacterMovement()->StopMovementImmediately();ConsumeMovementInputVector();
    MoveForwardIntent=MoveRightIntent=0.f;RoofSpeedLimit=Roof::NoWindLimit;UpdateMovementState();
}
void AMGPlayerCharacter::SetOpeningCinematic(bool Active)
{
    if(Active&&bBinocularActive)ExitBinoculars();
    if(bOpeningCinematic==Active)return;
    bOpeningCinematic=Active;
    if(Active){CloseEquipmentWindows();ApplyMenuTimeState();StopIncomingRadio();StopAtmosphere();}
    if(Controller){Controller->SetIgnoreMoveInput(Active);Controller->SetIgnoreLookInput(Active);}
    if(Active){
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        MoveForwardIntent=MoveRightIntent=0.f;
    }
}
void AMGPlayerCharacter::MoveForward(float Value)
{
    if(bOpeningCinematic)return;
    MoveForwardIntent=Value;
    if(bBinocularActive){if(FMath::Abs(Value)<=.1f)return;ExitBinoculars();}
    if(Evasion.Running())return;
    if (Controller && !FMath::IsNearlyZero(Value))
    {
        const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
        const FVector Direction = FRotationMatrix(Yaw).GetUnitAxis(EAxis::X);
        if (bInCover) ApplyCoverMovement(Value, Direction);
        else if (bIsProne)
        {
            // The upright controller capsule alone does not cover a 1.5m body.
            // Require a forward-aligned prone clearance box at the next step.
            FCollisionQueryParams Query(SCENE_QUERY_STAT(MGProneMovement), false, this);
            FHitResult Hit;
            const FVector Delta = Direction * Value * 95.f *
                (GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f);
            const bool bHit = GetWorld() && GetWorld()->SweepSingleByChannel(
                Hit, GetActorLocation(), GetActorLocation()+Delta, GetActorQuat(),
                ECC_Pawn, FCollisionShape::MakeBox(FVector(74.f, 29.f, 27.f)), Query);
            if (!bHit) AddMovementInput(Direction, Value);
        }
        else if (!TryAutoEnterCover(Direction * FMath::Sign(Value)))
            AddMovementInput(Direction, Value);
    }
}
void AMGPlayerCharacter::MoveRight(float Value)
{
    if(bOpeningCinematic)return;
    MoveRightIntent=Value;
    if(bBinocularActive){if(FMath::Abs(Value)<=.1f)return;ExitBinoculars();}
    if(Evasion.Running())return;
    if (Controller && !FMath::IsNearlyZero(Value))
    {
        const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
        const FVector Direction = FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y);
        if (bInCover) ApplyCoverMovement(Value, Direction);
        else if (bIsProne)
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(MGProneMovement), false, this);
            FHitResult Hit;
            const FVector Delta = Direction * Value * 95.f *
                (GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f);
            const bool bHit = GetWorld() && GetWorld()->SweepSingleByChannel(
                Hit, GetActorLocation(), GetActorLocation()+Delta, GetActorQuat(),
                ECC_Pawn, FCollisionShape::MakeBox(FVector(74.f, 29.f, 27.f)), Query);
            if (!bHit) AddMovementInput(Direction, Value);
        }
        else if (!TryAutoEnterCover(Direction * FMath::Sign(Value)))
            AddMovementInput(Direction, Value);
    }
}
void AMGPlayerCharacter::Turn(float Value) { AddControllerYawInput(Value*Preferences.LookScale()*Binoculars::LookScale(bBinocularActive,ActiveOpticalFOV)); }
void AMGPlayerCharacter::LookUp(float Value) { AddControllerPitchInput(Value*Preferences.PitchScale()*Binoculars::LookScale(bBinocularActive,ActiveOpticalFOV)); }
// Unlike raw mouse deltas, gamepad sticks represent velocity and require delta time.
void AMGPlayerCharacter::TurnRate(float Value)
{
    if (GetWorld()) AddControllerYawInput(Value * 100.f * Preferences.LookScale()*GetWorld()->GetDeltaSeconds()*Binoculars::LookScale(bBinocularActive,ActiveOpticalFOV));
}
void AMGPlayerCharacter::LookUpRate(float Value)
{
    if (GetWorld()) AddControllerPitchInput(Value * 80.f * Preferences.PitchScale()*GetWorld()->GetDeltaSeconds()*Binoculars::LookScale(bBinocularActive,ActiveOpticalFOV));
}

void AMGPlayerCharacter::AimStart()
{
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    if(bOpeningCinematic)return;
    bAiming = true;
    bSprinting = false;
    UpdateMovementState();
}
void AMGPlayerCharacter::AimStop() { FireInputState.Release(); bAiming = false; UpdateMovementState(); }
void AMGPlayerCharacter::SprintStart()
{
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    if(bOpeningCinematic)return;
    if(Evasion.Running())return;
    if (!bAiming && !bIsCrouched && !bIsProne)
    {
        if (bInCover) LeaveCover();
        bSprinting = true;
        UpdateMovementState();
    }
}
void AMGPlayerCharacter::SprintStop() { bSprinting = false; UpdateMovementState(); }
void AMGPlayerCharacter::CrouchToggle()
{
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    if(bOpeningCinematic)return;
    // Existing B / Ctrl crouch input becomes a contextual evade when aiming.
    if(bAiming){StartEvade();return;}
    if(Evasion.Running())return;
    bSprinting = false;
    if (bIsProne)
    {
        ExitProneSafely(); // Prohibited under a low ceiling until space exists.
    }
    else if (bIsCrouched) UnCrouch();
    else Crouch();
    UpdateMovementState();
}
void AMGPlayerCharacter::ShoulderSwap()
{
    if(bOpeningCinematic)return;
    // While manually receiving a transceiver contact, Q / right-stick press
    // changes the station. Snake keeps movement/camera control.
    if (bCodecOpen)
    {
        TransceiverChannel = (TransceiverChannel + 1) % 2;
        ReceiveCodecTranscript();
        NotifyFeedback(TransceiverChannel == 0 ?
            TEXT("RADIO TUNED — SCHNEIDER / 120.79") :
            TEXT("RADIO TUNED — BIG BOSS / 120.85"), TEXT("select"));
        return;
    }
    ShoulderSign = -ShoulderSign;
}

void AMGPlayerCharacter::UpdateMovementState()
{
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = !bAiming && !bInCover;
    Movement->bUseControllerDesiredRotation = bAiming && !bInCover;
    Movement->MaxAcceleration=Evasion.Running()?Combat::EvadeAcceleration:Combat::NormalAcceleration;
    const float Terrain=Exterior::Speed(bWading,bWadingProtected);
    if(Evasion.Running()){
        Movement->MaxWalkSpeed=Movement->MaxWalkSpeedCrouched=FMath::Min(Combat::EvadeSpeed*Terrain,RoofSpeedLimit);
        return;
    }
    Movement->MaxWalkSpeed = bIsProne ? 95.f :
        (bInCover ? 120.f : (bIsCrouched ? 170.f :
            (bAiming ? 210.f : (bSprinting ? 600.f : 350.f))));
    // Crouched/prone cover must not bypass the current slow movement cap.
    Movement->MaxWalkSpeedCrouched = bIsProne ? 95.f : (bInCover ? 120.f : 170.f);
    Movement->MaxWalkSpeed*=Terrain;Movement->MaxWalkSpeedCrouched*=Terrain;
    if(IsBoxActive())Movement->MaxWalkSpeed=Movement->MaxWalkSpeedCrouched=85.f;
    Movement->MaxWalkSpeed=FMath::Min(Movement->MaxWalkSpeed,RoofSpeedLimit);
    Movement->MaxWalkSpeedCrouched=FMath::Min(Movement->MaxWalkSpeedCrouched,RoofSpeedLimit);
}
StealthFeedback::Surface AMGPlayerCharacter::GetFootstepSurface() const{
    const auto* Move=GetCharacterMovement();
    const auto* Floor=Move&&Move->IsMovingOnGround()?Move->CurrentFloor.HitResult.GetComponent():nullptr;
    if(Floor&&Floor->ComponentHasTag(TEXT("MG_Surface_Metal")))return StealthFeedback::Surface::Metal;
    if(Floor&&Floor->ComponentHasTag(TEXT("MG_Surface_Wood")))return StealthFeedback::Surface::Wood;
    return StealthFeedback::Surface::Concrete;
}
float AMGPlayerCharacter::GetNoiseFactor() const
{
    const float Speed = GetVelocity().Size2D();
    const float Base=Speed<15.f?0.f:bIsProne?.035f:bInCover?.10f:bIsCrouched?.08f:IsSprinting()?.95f:bAiming?.14f:.30f;
    const float Terrain=Speed<15.f?0.f:Exterior::Noise(Base,true,bWading,bWadingProtected,false);
    const float Movement=StealthFeedback::SurfaceMovement(Terrain,GetFootstepSurface(),bWading,GetCharacterMovement()->IsMovingOnGround());
    return StealthFeedback::Noise(Movement,Evasion.Running(),CombatNoiseTimer>0.f,QuietShotTimer>0.f);
}
float AMGPlayerCharacter::GetVisibilityFactor() const
{
    if (bIsProne) return 0.21f;
    if (bInCover) return bIsCrouched ? 0.31f : 0.65f;
    return bIsCrouched ? 0.36f : 1.f;
}

bool AMGPlayerCharacter::AcquireUniformDurably(Wardrobe::Uniform Kind,TFunctionRef<bool()> Save)
{
    // The checkpoint reads the wardrobe and mission flags. Publish ownership
    // to the equipment window only once those fields are durable.
    if(!Equipment||!Uniforms.AcquireDurably(Kind,Save))return false;
    Equipment->SetMaintenanceOwned(Uniforms.Owned);
    Equipment->SetEnemyOwned(Uniforms.EnemyOwned);
    return true;
}
void AMGPlayerCharacter::RestoreUniform(bool Owned,uint8 Worn,bool EnemyOwned)
{
    Uniforms.Restore(Owned,Worn,EnemyOwned);
    if(Equipment){Equipment->SetMaintenanceOwned(Owned);Equipment->SetEnemyOwned(EnemyOwned);}
}
float AMGPlayerCharacter::GetDisguiseVisibility(float Base,bool Calm,double Distance) const
{
    if(IsBoxActive())return Cardboard::BoxVisibility(Base,IsBoxConcealed(Calm,Distance));
    const auto Here=GetActorLocation();
    const bool Ordinary=!bAiming && !bIsProne && !bIsCrouched && !bInCover &&
        !IsSprinting() && CombatNoiseTimer<=0.f && QuietShotTimer<=0.f && GetVelocity().Size2D()>45.f;
    return Wardrobe::Recognition(Base,Uniforms.Worn==Wardrobe::Maintenance,
        Wardrobe::Industrial(Here.X,Here.Y),Calm,Ordinary,Distance);
}
bool AMGPlayerCharacter::IsSociallyCompliant() const{
    const bool Ordinary=Health>0.f&&!bAiming&&!bIsProne&&!bIsCrouched&&!bInCover&&!IsSprinting()&&!bWading&&!bCodecOpen&&!bOpeningCinematic&&
        !Evasion.Running()&&!IsBoxActive()&&!IsBinocularActive()&&Uniforms.Remaining<=0.f&&GetCharacterMovement()->IsMovingOnGround()&&
        Equipment&&!Equipment->IsItemWindowOpen()&&!Equipment->IsWeaponWindowOpen();
    return SocialStealth::Relaxed(Uniforms.Worn==Wardrobe::Enemy,Uniforms.EnemyOwned&&Equipment&&!Equipment->IsConfiscated(),
        Equipment&&Equipment->GetEquippedWeaponIndex()==0,Ordinary,CombatNoiseTimer>0.f||QuietShotTimer>0.f);
}
bool AMGPlayerCharacter::CanChangeUniform() const
{
    if(!GetWorld() || IsCombatAlertActive() || Evasion.Running() || bAiming || bIsProne || bIsCrouched || bInCover || bSprinting ||
       bCodecOpen || GetVelocity().Size2D()>15.f || CombatNoiseTimer>0.f || QuietShotTimer>0.f ||
       (Equipment && (Equipment->IsItemWindowOpen() || Equipment->IsWeaponWindowOpen())))return false;
    if(const auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass())))
        if(Mission->IsAnnexBossActive()||Mission->IsB2Observed(this))return false;
    for(TActorIterator<AMGSecurityCamera> It(GetWorld());It;++It)
        if(It->IsLocalTo(this)&&(It->IsWatchingPlayer()||It->Threat()>=3))return false;
    for(TActorIterator<AMGGuardActor> It(GetWorld());It;++It){
        if(It->IsIncapacitated()||!SecurityResponse::SameFloor(It->GetActorLocation().Z-GetActorLocation().Z))continue;
        if(It->GetAwarenessState()>=3)return false;
        const FVector Delta=GetActorLocation()-It->GetActorLocation();
        const double Distance=Delta.Size2D();
        if(Distance>1200.)continue;
        if(Distance>180. && FVector::DotProduct(It->GetActorForwardVector().GetSafeNormal2D(),Delta.GetSafeNormal2D())<.57)continue;
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(MGUniformPrivacy),false,*It);
        if(!GetWorld()->LineTraceSingleByChannel(Hit,It->GetActorLocation()+FVector(0,0,55),
            GetActorLocation()+FVector(0,0,55),ECC_Visibility,Query) || Hit.GetActor()==this)return false;
    }
    return true;
}
void AMGPlayerCharacter::RequestUniform(unsigned Id)
{
    if(Id==GetWornUniform()){NotifyFeedback(TEXT("UNIFORM ALREADY WORN"),TEXT("select"));return;}
    if(!Uniforms.Start(Id,CanChangeUniform())){
        NotifyFeedback(TEXT("CHANGE OUT OF SIGHT / STAND STILL"),TEXT("denied"));return;
    }
    NotifyFeedback(TEXT("CHANGING UNIFORM"),TEXT("select"));
}
void AMGPlayerCharacter::Interact()
{
    if(bBinocularActive)ExitBinoculars();
    if(Evasion.Running())return;
    if (AMGGrayFoxMission* Mission = Cast<AMGGrayFoxMission>(
        UGameplayStatics::GetActorOfClass(this, AMGGrayFoxMission::StaticClass())))
    {
        const uint32 PreviousFlags = Mission->GetMissionFlags();
        if (Mission->TryInteract(this))
        {
            const uint32 Changed = PreviousFlags ^ Mission->GetMissionFlags();
            // A destroyed wall must never leave Snake attached to nonexistent cover.
            if (bInCover && (Changed & (4u | 16u))) LeaveCover();
            if (Changed & 4u) NotifyFeedback(TEXT("WALL BREACHED — NEW ROUTE"), TEXT("breach"));
            else if (Changed & 8u) NotifyFeedback(TEXT("GRAY FOX RESCUED — INTEL LOG UPDATED"), TEXT("rescue"));
            else if (Changed & 16u) NotifyFeedback(TEXT("ESCAPE ROUTE OPEN"), TEXT("breach"));
        }
        else if (bInCover)
        {
            LeaveCover();
            NotifyFeedback(TEXT("LEFT COVER"), TEXT("select"));
        }
        else if (!TryEnterCover())
            NotifyFeedback(TEXT("NO ACTION AVAILABLE — MOVE CLOSER AND FACE TARGET"), TEXT("denied"));
    }
}

void AMGPlayerCharacter::ToggleMissionLog()
{
    if(bCodecOpen||IsGameOver()||bTitleScreen||bOpeningCinematic)return;
    const auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass()));
    if(!Mission){bShowMissionLog=false;MissionLogPage=0;return;}
    const unsigned IntelCount=unsigned(Mission->GetRescueIntelLines().Num()+Mission->GetLateContactIntelLines().Num()+(!Mission->GetMissionLogText().IsEmpty()?1:0));
    const unsigned RecordCount=unsigned(Mission->GetMissionRecordLines().Num());
    MissionLogPage=MissionRecord::JournalNext(bShowMissionLog?MissionLogPage:0u,IntelCount,RecordCount);
    bShowMissionLog=MissionLogPage!=0;
}

void AMGPlayerCharacter::RequestNewCampaign()
{
    if(IsGameOver()||bTitleScreen||!GetWorld())return;
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("Title"));
}
void AMGPlayerCharacter::RestartRescue()
{
    if(IsGameOver())return;
    if (AMGGrayFoxMission* Mission = Cast<AMGGrayFoxMission>(
        UGameplayStatics::GetActorOfClass(this, AMGGrayFoxMission::StaticClass())))
    {
        Mission->RestartMission();
    }
}


bool AMGPlayerCharacter::IsPerformanceSeized() const {return !Equipment||Equipment->IsConfiscated();}

FString AMGPlayerCharacter::GetPostureText() const
{
    if(IsBinocularActive())return TEXT("OBSERVING");
    if(IsBoxActive()){
        const auto At=GetActorLocation();
        if(IsCombatAlertActive())return TEXT("BOX / ALERT");
        if(!Cardboard::Zone(At.X,At.Y,At.Z))return TEXT("BOX / EXPOSED");
        return Cardboard::Settled(BoxSettled,Cardboard::Still(GetVelocity().Size2D(),MoveForwardIntent,MoveRightIntent))?TEXT("BOX / STILL"):TEXT("BOX / SETTLING");
    }
    if (Evasion.Running()) return TEXT("EVADING");
    if (bIsProne) return TEXT("PRONE");
    if (bInCover) return TEXT("WALL COVER");
    if (bIsCrouched) return TEXT("CROUCHED");
    return TEXT("STANDING");
}
void AMGPlayerCharacter::ApplyCoverMovement(float Value, const FVector& Direction)
{
    if (FMath::IsNearlyZero(Value)) return;
    const FVector Desired = Direction.GetSafeNormal2D() * Value;
    if (FVector::DotProduct(Desired, CoverNormal) > 0.76f)
    {
        LeaveCover();
        AddMovementInput(Direction, Value);
        return;
    }
    const FVector Tangent = FVector::CrossProduct(FVector::UpVector, CoverNormal).GetSafeNormal2D();
    const float AlongWall = FVector::DotProduct(Desired, Tangent);
    CoverIntent = AlongWall;
    CoverShuffleDirection = AlongWall;
    AddMovementInput(Tangent, AlongWall);
}
void AMGPlayerCharacter::EnterProneAfterCrouch()
{
    bPendingProne = false;
    if (!bIsCrouched || bIsProne) return;
    // Maintain capsule base height as its upper half shrinks.
    UCapsuleComponent* Capsule = GetCapsuleComponent();
    const float Before = Capsule->GetUnscaledCapsuleHalfHeight();
    const float ProneHalf = 38.f;
    if (Before <= ProneHalf) return;
    const float Delta = Before - ProneHalf;
    const FVector FutureCenter = GetActorLocation() - FVector(0.f, 0.f, Delta);
    FCollisionQueryParams Clearance(SCENE_QUERY_STAT(MGProneBodyClearance), false, this);
    if (GetWorld() && GetWorld()->OverlapBlockingTestByChannel(
        FutureCenter, GetActorQuat(), ECC_Pawn,
        FCollisionShape::MakeBox(FVector(74.f, 29.f, 27.f)), Clearance))
    {
        NotifyFeedback(TEXT("NOT ENOUGH ROOM TO LIE FLAT"), TEXT("denied"));
        return;
    }
    Capsule->SetCapsuleHalfHeight(ProneHalf, true);
    FHitResult Hit;
    const bool bMoved = SetActorLocation(
        GetActorLocation() - FVector(0.f, 0.f, Delta), true, &Hit);
    if (!bMoved || FVector::Dist(GetActorLocation(), FutureCenter) > 2.f)
    {
        // Preserve capsule height if the floor move was obstructed; no
        // teleporting into geometry just to complete a stance.
        Capsule->SetCapsuleHalfHeight(Before, true);
        NotifyFeedback(TEXT("CANNOT GO PRONE HERE"), TEXT("denied"));
        return;
    }
    bIsProne = true;
    if (bInCover) LeaveCover();
    bSprinting = false;
    UpdateMovementState();
    NotifyFeedback(TEXT("PRONE — LOW PROFILE / SLOW MOVEMENT"), TEXT("select"));
}
bool AMGPlayerCharacter::ExitProneSafely()
{
    if (!bIsProne || !GetWorld()) return false;
    UCapsuleComponent* Capsule = GetCapsuleComponent();
    const float CurrentHalf = Capsule->GetUnscaledCapsuleHalfHeight();
    const float CrouchedHalf = 55.f;
    if (CurrentHalf >= CrouchedHalf - 0.5f)
    {
        bIsProne = false;
        UpdateMovementState();
        return true;
    }
    const float Delta = CrouchedHalf - CurrentHalf;
    const FVector NewCenter = GetActorLocation() + FVector(0.f, 0.f, Delta);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MGProneRiseClearance), false, this);
    if (GetWorld()->OverlapBlockingTestByChannel(NewCenter, FQuat::Identity,
        ECC_Pawn, FCollisionShape::MakeCapsule(Capsule->GetUnscaledCapsuleRadius(), CrouchedHalf), Query))
    {
        NotifyFeedback(TEXT("NOT ENOUGH ROOM TO RISE"), TEXT("denied"));
        return false;
    }
    FHitResult Hit;
    if (!SetActorLocation(NewCenter, true, &Hit))
    {
        NotifyFeedback(TEXT("CANNOT RISE HERE"), TEXT("denied"));
        return false;
    }
    Capsule->SetCapsuleHalfHeight(CrouchedHalf, true);
    bIsProne = false;
    UpdateMovementState();
    NotifyFeedback(TEXT("CROUCHED — STANCE RESTORED"), TEXT("select"));
    return true;
}
void AMGPlayerCharacter::ToggleProne()
{
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    if(bOpeningCinematic)return;
    if(Evasion.Running())return;
    if (bIsProne) { ExitProneSafely(); return; }
    if (bPendingProne) return;
    bSprinting = false;
    if (!bIsCrouched)
    {
        bPendingProne = true;
        Crouch();
    }
    else EnterProneAfterCrouch();
    UpdateMovementState();
}
bool AMGPlayerCharacter::FindContactWall(const FVector& Direction, float Reach, FHitResult& OutHit) const
{
    if (!GetWorld()) return false;
    const FVector Dir = Direction.GetSafeNormal2D();
    if (Dir.IsNearlyZero()) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MGWallContact), false, this);
    Query.bReturnPhysicalMaterial = true;
    const FVector Waist = GetActorLocation() + FVector(0.f, 0.f, 40.f);
    if (!GetWorld()->LineTraceSingleByChannel(OutHit, Waist, Waist + Dir * Reach,
                                              ECC_Visibility, Query) ||
        !OutHit.bBlockingHit ||
        (IsValid(OutHit.GetActor()) && OutHit.GetActor()->ActorHasTag(TEXT("MG_Breachable"))) ||
        FMath::Abs(OutHit.ImpactNormal.Z) > 0.22f ||
        FVector::DotProduct(Dir, OutHit.ImpactNormal.GetSafeNormal2D()) > -0.72f)
        return false;
    // A low obstacle is not a full-height wall and must not attach Snake's back.
    FHitResult Chest;
    const FVector Upper = GetActorLocation() + FVector(0.f, 0.f, 105.f);
    return GetWorld()->LineTraceSingleByChannel(Chest, Upper, Upper + Dir * (Reach + 10.f),
                ECC_Visibility, Query) && Chest.bBlockingHit &&
           Chest.GetActor() == OutHit.GetActor();
}

bool AMGPlayerCharacter::TryAutoEnterCover(const FVector& WorldDirection)
{
    if (bInCover || bIsProne || bAiming || bSprinting || bCodecOpen ||
        CoverReattachCooldown > 0.f || !GetCharacterMovement()->IsMovingOnGround())
        return false;
    FHitResult Hit;
    // Attach only when the capsule is close enough to plausibly touch the wall.
    if (!FindContactWall(WorldDirection, 46.f, Hit)) return false;
    CoverNormal = Hit.ImpactNormal.GetSafeNormal2D();
    if (CoverNormal.IsNearlyZero()) return false;
    bInCover = true;
    UpdateMovementState();
    NotifyFeedback(TEXT("WALL CONTACT — F / A TO KNOCK"), TEXT("select"));
    return true;
}

bool AMGPlayerCharacter::TryEnterCover()
{
    if (bIsProne || !Controller) return false;
    const FVector TowardWall = FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f).Vector();
    FHitResult Hit;
    if (!FindContactWall(TowardWall, 100.f, Hit)) return false;
    CoverNormal = Hit.ImpactNormal.GetSafeNormal2D();
    bInCover = !CoverNormal.IsNearlyZero();
    bSprinting = false;
    UpdateMovementState();
    if (bInCover) NotifyFeedback(TEXT("WALL CONTACT — F / A TO KNOCK"), TEXT("select"));
    return bInCover;
}

void AMGPlayerCharacter::LeaveCover()
{
    bInCover = false;
    CoverNormal = FVector::ZeroVector;
    CoverPeekAlpha = 0.f;
    CoverIntent = 0.f;
    CoverShuffleDirection = 0.f;
    CoverReattachCooldown = 0.50f;
    UpdateMovementState();
}

void AMGPlayerCharacter::UpdateCornerPeek(float DeltaSeconds)
{
    float Target = 0.f;
    if (bInCover && bAiming && FMath::Abs(CoverIntent) > 0.25f && GetWorld())
    {
        const FVector Tangent = FVector::CrossProduct(FVector::UpVector, CoverNormal).GetSafeNormal2D();
        const FVector Ahead = GetActorLocation() +
            Tangent * (FMath::Sign(CoverIntent) * 78.f) + FVector(0.f, 0.f, 50.f);
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(MGPeekCorner), false, this);
        const bool bWallContinues = GetWorld()->LineTraceSingleByChannel(
            Hit, Ahead, Ahead - CoverNormal * 105.f, ECC_Visibility, Query) &&
            FVector::DotProduct(Hit.ImpactNormal.GetSafeNormal2D(), CoverNormal) > 0.65f;
        Target = bWallContinues ? 0.f : 1.f;
    }
    CoverPeekAlpha = FMath::FInterpTo(CoverPeekAlpha, Target, DeltaSeconds, 9.f);
    if (FMath::Abs(CoverIntent) < 0.05f)
        CoverShuffleDirection = FMath::FInterpTo(CoverShuffleDirection, 0.f, DeltaSeconds, 10.f);
    CoverIntent = 0.f;
}

void AMGPlayerCharacter::KnockOnWall()
{
    if (!bInCover || !GetWorld()) return;
    const float Now = GetWorld()->GetTimeSeconds();
    if (Now < NextWallKnockTime) return;
    FHitResult Hit;
    if (!FindContactWall(-CoverNormal, 115.f, Hit))
    {
        LeaveCover();
        return;
    }
    NextWallKnockTime = Now + 0.70f;
    WallKnockVisualTimer = 0.30f;
    CoverPeekAlpha = 0.f;
    const UPrimitiveComponent* Wall = Hit.GetComponent();
    const bool bMetal = Wall && Wall->ComponentHasTag(TEXT("MG_Surface_Metal"));
    const bool bWood = Wall && Wall->ComponentHasTag(TEXT("MG_Surface_Wood"));
    const TCHAR* SoundKey = bMetal ? TEXT("knock_metal") :
                            (bWood ? TEXT("knock_wood") : TEXT("knock_concrete"));
    const float HearingRadius = bMetal ? 1150.f : (bWood ? 650.f : 850.f);
    const FString SoundPath = FString::Printf(TEXT("/Game/Feedback/%s.%s"), SoundKey, SoundKey);
    if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *SoundPath))
        UGameplayStatics::PlaySoundAtLocation(this, Sound, Hit.ImpactPoint, 0.80f);
    NotifyFeedback(TEXT("KNOCK — LISTEN FOR THE GUARD'S RESPONSE"));
    // A sound stimulus reports the wall's impact point, not Snake's location.
    for (TActorIterator<AMGGuardActor> It(GetWorld()); It; ++It)
        if (IsValid(*It)) It->HearWallKnock(Hit.ImpactPoint, CoverNormal, HearingRadius, this);
}

void AMGPlayerCharacter::ToggleCover()
{
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    if(bOpeningCinematic)return;
    if(Evasion.Running())return;
    if (bInCover)
    {
        LeaveCover();
        NotifyFeedback(TEXT("LEFT COVER"), TEXT("select"));
    }
    else if (!TryEnterCover())
    {
        NotifyFeedback(TEXT("NO SUITABLE WALL WITHIN REACH"), TEXT("denied"));
    }
}

void AMGPlayerCharacter::StartEvade()
{
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    if(bOpeningCinematic)return;
    if(!Controller||Health<=0.f||Evasion.Running()||Evasion.Cooldown>0.f||
       !GetCharacterMovement()->IsMovingOnGround()||bCodecOpen||
       (Equipment&&(Equipment->IsItemWindowOpen()||Equipment->IsWeaponWindowOpen())))return;
    if(bIsProne&&!ExitProneSafely())return;
    if(!Evasion.Start(true))return;
    bPendingProne=false;
    Uniforms.Cancel();
    if(bInCover)LeaveCover();
    bSprinting=false;
    CoverReattachCooldown=Combat::EvadeCooldown;
    const FRotationMatrix Basis(FRotator(0.f,Controller->GetControlRotation().Yaw,0.f));
    EvadeDirection=(Basis.GetUnitAxis(EAxis::X)*MoveForwardIntent+
        Basis.GetUnitAxis(EAxis::Y)*MoveRightIntent).GetSafeNormal2D();
    if(EvadeDirection.IsNearlyZero())EvadeDirection=-Basis.GetUnitAxis(EAxis::X);
    GetCharacterMovement()->StopMovementImmediately();
    ConsumeMovementInputVector();
    UpdateMovementState();
    AddMovementInput(EvadeDirection,1.f);
    NotifyFeedback(TEXT("EVASIVE STEP"),NAME_None);
}
bool AMGPlayerCharacter::ResolveAim(FHitResult& Hit,bool& bBlocked) const
{
    bBlocked=false;
    if(!GetWorld()||!FollowCamera)return false;
    const FVector CameraStart=FollowCamera->GetComponentLocation();
    const FVector CameraEnd=CameraStart+FollowCamera->GetForwardVector()*14000.f;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MGStunAim),true,this);
    FHitResult CameraHit;
    const bool bCameraHit=GetWorld()->LineTraceSingleByChannel(CameraHit,CameraStart,CameraEnd,ECC_Visibility,Query);
    const FVector Target=bCameraHit?CameraHit.ImpactPoint:CameraEnd;
    const FVector Muzzle=GetActorLocation()+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.45);
    const FVector Direction=(Target-Muzzle).GetSafeNormal();
    const bool bMuzzleHit=GetWorld()->LineTraceSingleByChannel(Hit,Muzzle,Target+Direction*Combat::AimClearance,ECC_Visibility,Query);
    bBlocked=Combat::MuzzleBlocked(bCameraHit,bMuzzleHit,CameraHit.GetActor()==Hit.GetActor());
    return bMuzzleHit;
}
FString AMGPlayerCharacter::GetDuckAimHint() const{
    const auto P=GetActorLocation();
    if(!bAiming||!GetWorld()||!Duck::Local(P.X,P.Y,P.Z))return FString();
    FHitResult Hit;bool Blocked=false;
    if(!ResolveAim(Hit,Blocked)||Blocked)return FString();
    if(const auto* M=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass())))
        return M->DuckAimHint(Hit.GetActor());
    return FString();
}
bool AMGPlayerCharacter::IsAimObstructed() const
{
    if(!bAiming||Evasion.Running())return false;
    FHitResult Hit;bool bBlocked=false;
    ResolveAim(Hit,bBlocked);
    return bBlocked;
}
void AMGPlayerCharacter::FirePressed()
{
    FireInputState.Press(Equipment&&Equipment->IsSmgEquipped()&&bAiming&&Health>0.f&&
        !bOpeningCinematic&&!Evasion.Running()&&!bCodecOpen&&
        !Equipment->IsWeaponWindowOpen()&&!Equipment->IsItemWindowOpen());
    FireStun();
}
void AMGPlayerCharacter::FireReleased(){FireInputState.Release();}
void AMGPlayerCharacter::FireStun()
{
    if(bOpeningCinematic||Health<=0.f||IsBoxActive()||IsBinocularActive())return;
    if (!GetWorld() || !Controller || Evasion.Running() || bCodecOpen ||
        (Equipment&&(Equipment->IsItemWindowOpen()||Equipment->IsWeaponWindowOpen()))) return;
    if (!bAiming)
    {
        NotifyFeedback(TEXT("HOLD AIM BEFORE FIRING"), TEXT("denied"));
        return;
    }
    if(Equipment&&Equipment->IsGameMineEquipped()){
        NotifyFeedback(TEXT("MINE / INTERACT AT A GAME CONTACT MARKER"),TEXT("denied"));return;
    }
    if(Equipment&&Equipment->IsLauncherEquipped()){
        if(!FireInputState.Ready())return;
        FHitResult Contact;bool bBlocked=false;
        const bool bHit=ResolveAim(Contact,bBlocked);
        if(auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass())))
            {if(Mission->TrySpecialistContact(this,bHit?Contact.GetActor():nullptr,!bBlocked)){
                FireInputState.RecordSpecialist();FireVisualTimer=.16f;
            }}
        else NotifyFeedback(TEXT("NO COMPATIBLE SPECIALIST TARGET"),TEXT("denied"));
        return;
    }
    if (!Equipment || (!Equipment->IsHandgunEquipped()&&!Equipment->IsSmgEquipped()))
    {
        NotifyFeedback(Equipment && Equipment->IsConfiscated() ?
            TEXT("WEAPONS CONFISCATED") : TEXT("NO WEAPON EQUIPPED"), TEXT("denied"));
        return;
    }
    FHitResult MuzzleHit;bool bBlocked=false;
    const bool bHit=ResolveAim(MuzzleHit,bBlocked);
    if(bBlocked){NotifyFeedback(TEXT("MUZZLE BLOCKED — REPOSITION"),TEXT("denied"));return;}
    const bool bSmg=Equipment->IsSmgEquipped();
    if(!FireInputState.Ready())return; // A denied shot spends no stock and emits no cue.
    if (!(bSmg?Equipment->ConsumeSmgRound():Equipment->ConsumeHandgunRound()))
    {
        NotifyFeedback(TEXT("OUT OF AMMUNITION"), TEXT("denied"));
        return;
    }
    FireInputState.RecordShot(bSmg);
    RecordMissionEvent(MissionRecord::Event::SmallArmsShot);
    FireVisualTimer=.16f;
    const bool bQuiet=StealthFeedback::QuietShot(!bSmg,Equipment->IsItemEquipped(TEXT("SILENCER")));
    NotifyFeedback(bSmg?TEXT("SMG FIRED"):bQuiet?TEXT("HANDGUN / QUIET SHOT"):TEXT("HANDGUN FIRED"),
        bSmg?TEXT("smg_fire"):bQuiet?TEXT("quiet_shot"):TEXT("handgun_fire"));
    if(bQuiet)QuietShotTimer=.55f;
    else CombatNoiseTimer=FMath::Max(CombatNoiseTimer,bSmg?0.95f:0.55f);
    if(bHit&&MuzzleHit.GetActor()){
        if(auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass())))
            if(Mission->HandleFinalShot(this,MuzzleHit.GetActor())||Mission->HandleDuckShot(this,MuzzleHit.GetActor()))return;
    }
    if(bHit&&MuzzleHit.GetActor())
        UGameplayStatics::ApplyDamage(MuzzleHit.GetActor(),Combat::ShotDamage(bSmg,MuzzleHit.GetActor()->IsA<AMGGuardActor>()),Controller,this,UDamageType::StaticClass());
}

void AMGPlayerCharacter::RecordMissionEvent(MissionRecord::Event Event){
    if(!GetWorld()||IsGameOver()||bTitleScreen)return;
    if(auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass())))
        Mission->RecordMissionEvent(Event);
}
void AMGPlayerCharacter::NotifyFeedback(const FString& Message, FName CueName)
{
    if (Equipment) Equipment->SetFeedback(Message);
    if (CueName.IsNone()) return;
    // Asset pipeline imports original placeholder WAVs to /Game/Feedback.
    // Absence is safe: visible feedback still works. No extracted licensed SFX
    // are included in the public repository.
    const FString Name = CueName.ToString();
    const FString ObjectRef = FString::Printf(
        TEXT("/Game/Feedback/%s.%s"), *Name, *Name);
    if(Preferences.FeedbackGain()<=0.f)return;
    if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *ObjectRef))
        UGameplayStatics::PlaySound2D(this, Sound, 0.65f*Preferences.FeedbackGain());
}
void AMGPlayerCharacter::NotifyAcquisition(const FString& Message)
{
    // The existing feedback slot is deliberately reused: no modal, queue,
    // automatic equip or reward sound on an unsuccessful transaction.
    if(IsGameOver()||!Equipment||Message.IsEmpty())return;
    StopIncomingRadio();
    StopAtmosphere();
    NotifyFeedback(FString(TEXT("ACQUIRED / "))+Message,TEXT("item_acquired"));
}
void AMGPlayerCharacter::WeaponWindowStart()
{
    if(bBinocularActive)ExitBinoculars();
    if(bOpeningCinematic)return;
    if(Evasion.Running())return;
    if (bCodecOpen) return;
    if (Equipment)
    {
        Equipment->OpenWeaponWindow();
        ApplyMenuTimeState();
        NotifyFeedback(TEXT("WEAPON SELECTION — TIME SLOWED"), TEXT("menu"));
    }
}
void AMGPlayerCharacter::WeaponWindowStop()
{
    if(!Equipment)return;
    using R=InventoryRules::WindowResult;
    const auto Result=Equipment->CloseWeaponWindow();
    if(Result==R::Ignored)return;
    ApplyMenuTimeState();
    const bool Confirmed=Result==R::Confirmed;
    NotifyFeedback(Confirmed?TEXT("WEAPON CONFIRMED"):TEXT("WEAPON UNAVAILABLE"),Confirmed?TEXT("select"):TEXT("denied"));
}
void AMGPlayerCharacter::ItemWindowStart()
{
    if(bBinocularActive)ExitBinoculars();
    if(bOpeningCinematic)return;
    if(Evasion.Running())return;
    if (bCodecOpen) return;
    if (Equipment)
    {
        Equipment->OpenItemWindow();
        ApplyMenuTimeState();
        NotifyFeedback(TEXT("ITEM SELECTION — TIME SLOWED"), TEXT("menu"));
    }
}
void AMGPlayerCharacter::ItemWindowStop()
{
    if(!Equipment)return;
    using R=InventoryRules::WindowResult;
    const auto Result=Equipment->CloseItemWindow();
    if(Result==R::Ignored)return;
    ApplyMenuTimeState();
    const bool Confirmed=Result==R::Confirmed;
    NotifyFeedback(Confirmed?TEXT("ITEM CONFIRMED"):TEXT("ITEM UNAVAILABLE"),Confirmed?TEXT("select"):TEXT("denied"));
}
void AMGPlayerCharacter::SelectionPrevious()
{
    if(bBinocularActive){ActiveOpticalFOV=Binoculars::Zoom(ActiveOpticalFOV,false);BinocularCamera->SetFieldOfView(ActiveOpticalFOV);return;}
    if (Equipment && (Equipment->IsItemWindowOpen() || Equipment->IsWeaponWindowOpen()))
    { Equipment->SelectionPrevious(); NotifyFeedback(TEXT("SELECTION MOVED"), TEXT("menu")); }
}
void AMGPlayerCharacter::SelectionNext()
{
    if(bBinocularActive){ActiveOpticalFOV=Binoculars::Zoom(ActiveOpticalFOV,true);BinocularCamera->SetFieldOfView(ActiveOpticalFOV);return;}
    if (Equipment && (Equipment->IsItemWindowOpen() || Equipment->IsWeaponWindowOpen()))
    { Equipment->SelectionNext(); NotifyFeedback(TEXT("SELECTION MOVED"), TEXT("menu")); }
}
void AMGPlayerCharacter::UseItem()
{
    if(bOpeningCinematic)return;
    if(Evasion.Running())return;
    if(Equipment && !Equipment->IsItemWindowOpen() && !Equipment->IsWeaponWindowOpen()){
        const auto& Items=Equipment->GetItems();
        const int32 Index=Equipment->GetEquippedItemIndex();
        if(Items.IsValidIndex(Index)){
            const auto Id=Items[Index].Id;
            if(Id==FName(TEXT("CIGARETTES"))){
                // Optional inventory character detail, not a health/timer modifier.
                // No smoking animation, reward, time dilation or forced dialogue.
                const bool Busy=bAiming||bInCover||bIsProne||bPendingProne||bWading||bCodecOpen||
                    bSprinting||IsBoxActive()||IsBinocularActive()||Uniforms.Remaining>0.f;
                const bool Still=GetVelocity().Size2D()<8.f&&FMath::Abs(MoveForwardIntent)<.05f&&FMath::Abs(MoveRightIntent)<.05f;
                bool Calm=!IsCombatAlertActive();
                for(TActorIterator<AMGGuardActor> It(GetWorld());It;++It)
                    if(!It->IsIncapacitated()&&It->GetAwarenessState()>=1&&
                        FVector::DistSquared(It->GetActorLocation(),GetActorLocation())<FMath::Square(1200.))Calm=false;
                for(TActorIterator<AMGSecurityCamera> It(GetWorld());It;++It)
                    if(It->IsLocalTo(this)&&(It->IsWatchingPlayer()||It->Threat()>0))Calm=false;
                if(const auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass())))
                    if(Mission->IsAnnexBossActive())Calm=false;
                if(!PersonalKit::CanInspect(Equipment->IsItemEquipped(Id),Health>0.f,
                    GetCharacterMovement()->IsMovingOnGround(),Busy,Calm,Still)){
                    NotifyFeedback(TEXT("PERSONAL KIT / INSPECT WHEN SAFE AND STILL"),NAME_None);return;
                }
                NotifyFeedback(TEXT("CIGARETTES / PERSONAL EFFECTS. NO TACTICAL USE."),TEXT("pack_inspect"));
                return;
            }
            if(Id==FName(TEXT("BINOCULARS"))){
                if(bBinocularActive){ExitBinoculars();NotifyFeedback(TEXT("OPTICS STOWED"),TEXT("select"));return;}
                if(!CanUseBinoculars()||IsCombatAlertActive()||FMath::Abs(MoveForwardIntent)>.1f||FMath::Abs(MoveRightIntent)>.1f){
                    NotifyFeedback(TEXT("BINOCULARS / STOP ON DRY GROUND"),TEXT("denied"));return;
                }
                FireInputState.Release();bSprinting=false;
                GetCharacterMovement()->StopMovementImmediately();ConsumeMovementInputVector();
                BinocularCamera->SetRelativeLocation(FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-8.f));
                ActiveOpticalFOV=Binoculars::FieldOfView(BinocularFOV);BinocularCamera->SetFieldOfView(ActiveOpticalFOV);
                bBinocularActive=true;FollowCamera->Deactivate();BinocularCamera->Activate();
                NotifyFeedback(TEXT("OPTICS / SCROLL OR D-PAD TO ZOOM"),TEXT("optics_use"));return;
            }
            if(Id==FName(TEXT("CARDBOARD_BOX"))){
                if(bBoxRequested){ExitBox();NotifyFeedback(TEXT("BOX REMOVED"),TEXT("select"));return;}
                if(!Equipment->IsItemEquipped(Id)||!bIsCrouched||bIsProne||bInCover||bAiming||bWading||bCodecOpen||IsCombatAlertActive()){
                    NotifyFeedback(TEXT("BOX / CROUCH IN A CALM DRY AREA"),TEXT("denied"));return;
                }
                bBoxRequested=true;BoxSettled=0.f;FireInputState.Release();UpdateMovementState();
                NotifyFeedback(TEXT("BOX / STOP IN MARKED STORAGE BAY"),TEXT("box_rustle"));return;
            }
            if(Id==FName(TEXT("UNIFORM_FIELD"))){RequestUniform(Wardrobe::Field);return;}
            if(Id==FName(TEXT("UNIFORM_MAINT"))){RequestUniform(Wardrobe::Maintenance);return;}
            if(Id==FName(TEXT("UNIFORM_ENEMY"))){RequestUniform(Wardrobe::Enemy);return;}
            if(Id==FName(TEXT("TRANSMITTER"))){
                if(auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass()))){
                    const auto Result=Mission->DiscardTransmitter(this);
                    if(Result==InventoryRules::AwardResult::Committed){NotifyFeedback(TEXT("TRANSMITTER DISCARDED / NORMAL CCTV SENSITIVITY"),TEXT("select"));return;}
                    if(Result==InventoryRules::AwardResult::SaveFailed){NotifyFeedback(TEXT("CHECKPOINT FAILED / TRANSMITTER KEPT"),TEXT("denied"));return;}
                }
                NotifyFeedback(TEXT("TRANSMITTER UNAVAILABLE"),TEXT("denied"));return;
            }
            if(Id==FName(TEXT("WADERS"))){NotifyFeedback(Equipment->IsWadersEquipped()?TEXT("WADERS / REDUCED SPLASH WHILE EQUIPPED"):TEXT("WADERS UNAVAILABLE"),TEXT("select"));return;}
            if(Id==FName(TEXT("GAS_MASK"))){NotifyFeedback(Equipment->IsGasMaskEquipped()?TEXT("GAS MASK / PROTECTION ACTIVE WHILE EQUIPPED"):TEXT("GAS MASK UNAVAILABLE"),TEXT("select"));return;}
            if(Id==FName(TEXT("INFRARED"))){NotifyFeedback(TEXT("INFRARED / EQUIPPED GOGGLES REVEAL BEAMS"),TEXT("select"));return;}
            if(Id==FName(TEXT("BLAST_SUIT"))){
                NotifyFeedback(Equipment->IsBlastSuitEquipped()?TEXT("BLAST SUIT / WIND AND EXHAUST PROTECTION"):TEXT("BLAST SUIT UNAVAILABLE"),TEXT("select"));return;
            }
            if(Id==FName(TEXT("PARACHUTE"))){
                NotifyFeedback(TEXT("PARACHUTE / SELECT AT THE ROOF DEPARTURE POINT"),TEXT("select"));return;
            }
            if(Id==FName(TEXT("MINE_DETECTOR"))){
                NotifyFeedback(TEXT("MINE DETECTOR / KEEP SELECTED FOR HAZARD SURVEY"),TEXT("select"));return;
            }
            if(Id==FName(TEXT("CHAFF"))){
                if(!Equipment->IsAvailable(Items[Index])){NotifyFeedback(TEXT("NO CHAFF AVAILABLE"),TEXT("denied"));return;}
                TArray<AMGSecurityCamera*> Targets;
                for(TActorIterator<AMGSecurityCamera> It(GetWorld());It;++It)
                    if(It->CanJamFrom(this))Targets.Add(*It);
                if(Targets.IsEmpty()){NotifyFeedback(TEXT("NO ACTIVE CAMERA IN JAM RANGE"),TEXT("denied"));return;}
                if(Equipment->ConsumeChaff()){
                    for(auto* Camera:Targets)Camera->Jam();
                    ChaffRadarSeconds=Surveillance::JamTime;
                    NotifyFeedback(TEXT("CHAFF / CAMERAS JAMMED FOR 8 SECONDS"),TEXT("camera_jam"));
                }
                return;
            }
        }
    }
    if (!Equipment || Equipment->IsConfiscated())
    { NotifyFeedback(TEXT("ITEMS CONFISCATED"), TEXT("denied")); return; }
    if (Health >= MaxHealth)
    { NotifyFeedback(TEXT("HEALTH FULL"), TEXT("denied")); return; }
    if (Equipment->ConsumeRation())
    {
        Health = FMath::Min(MaxHealth, Health + 45.f);
        NotifyFeedback(TEXT("RATION USED — HEALTH RESTORED"), TEXT("select"));
    }
    else NotifyFeedback(TEXT("EQUIP A RATION FIRST"), TEXT("denied"));
}
bool AMGPlayerCharacter::TryTapProp(const FVector& Origin,const FVector& Forward,float Now)
{
    // Existing melee input, only after actual guard/boss contact is excluded.
    // The low trace reaches the bed frame or truck panel, not decorative art.
    const FVector Start=Origin+FVector(0,0,-30);
    FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(MGPropTap),false,this);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Forward*165.f,ECC_Visibility,Query))return false;
    const auto* Actor=Hit.GetActor();const auto* Surface=Hit.GetComponent();
    if(!IsValid(Actor)||!IsValid(Surface))return false;
    const bool Metal=Actor->ActorHasTag(TEXT("TruckCab"))&&Surface->ComponentHasTag(TEXT("MG_Surface_Metal"));
    const bool Wood=Actor->ActorHasTag(TEXT("Bed"))&&Surface->ComponentHasTag(TEXT("MG_Surface_Wood"));
    if(!SecurityResponse::PropTap(Metal||Wood,Actor->ActorHasTag(TEXT("MG_Breachable")),Hit.bBlockingHit,Hit.Distance,Hit.ImpactNormal.Z))return false;
    MeleeVisualTimer=0.f;MeleeComboStep=0;LastMeleeTime=-100.f;
    // Share the wall-knock cooldown; alternating objects is not a stun lock.
    if(Now<NextWallKnockTime)return true;
    NextWallKnockTime=Now+.70f;WallKnockVisualTimer=.30f;
    const TCHAR* Ref=Metal?TEXT("/Game/Feedback/knock_metal.knock_metal"):TEXT("/Game/Feedback/knock_wood.knock_wood");
    if(auto* Sound=LoadObject<USoundBase>(nullptr,Ref))
        UGameplayStatics::PlaySoundAtLocation(this,Sound,Hit.ImpactPoint,.70f);
    NotifyFeedback(Metal?TEXT("METAL PANEL / CLANG"):TEXT("BED FRAME / TAP"),NAME_None);
    for(TActorIterator<AMGGuardActor> It(GetWorld());It;++It)
        if(IsValid(*It))It->HearEnvironmentalSound(Hit.ImpactPoint,Hit.ImpactNormal,SecurityResponse::PropRadius(Metal),Origin.Z,this);
    return true;
}
void AMGPlayerCharacter::MeleeAttack()
{
    if(!GetWorld()||!Controller||!Combat::CanMelee(Health>0.f,GetCharacterMovement()->IsMovingOnGround(),
        bOpeningCinematic,Evasion.Running(),bCodecOpen,Equipment&&(Equipment->IsItemWindowOpen()||Equipment->IsWeaponWindowOpen())))return;
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    if (bInCover) { KnockOnWall(); return; }
    if (bIsProne)
    {
        NotifyFeedback(TEXT("UNABLE TO STRIKE WHILE PRONE"), TEXT("denied"));
        return;
    }
    const float Now = GetWorld()->GetTimeSeconds();
    if (Now < MeleeNextTime) return;
    MeleeNextTime = Now + 0.35f;
    MeleeComboStep = (Now - LastMeleeTime > 1.0f) ? 1 : (MeleeComboStep % 3) + 1;
    LastMeleeTime = Now;
    MeleeVisualTimer = 0.22f;
    const FVector Forward = FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f).Vector();
    const FVector Origin = GetActorLocation();
    AMGGuardActor* Target = nullptr;
    float Best = 165.f;
    for (TActorIterator<AMGGuardActor> It(GetWorld()); It; ++It)
    {
        AMGGuardActor* Guard = *It;
        if (!IsValid(Guard) || Guard->IsIncapacitated()) continue;
        const FVector Diff = Guard->GetActorLocation() - Origin;
        const float Distance = Diff.Size2D();
        if(Distance>=Best||!Combat::MeleeContact(Distance,Diff.Z,FVector::DotProduct(Forward.GetSafeNormal2D(),Diff.GetSafeNormal2D())))continue;
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(MGUnarmedLOS), false, this);
        const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit,
            Origin + FVector(0.f, 0.f, 44.f),
            Guard->GetActorLocation() + FVector(0.f, 0.f, 44.f),
            ECC_Visibility, Query);
        if (bBlocked && Hit.GetActor() != Guard) continue;
        Target = Guard;
        Best = Distance;
    }
    if (Target)
    {
        CombatNoiseTimer=0.45f;
        const float ComboCredit[3] = {35.f, 35.f, 40.f};
        const bool Down=Target->ApplyUnarmedContact(ComboCredit[MeleeComboStep-1],this);
        if(Down)RecordMissionEvent(MissionRecord::Event::Knockout);
        NotifyFeedback(Down?TEXT("GUARD DOWN / TEMPORARY"):TEXT("MELEE IMPACT"),TEXT("impact"));
    }
    else{
        // Optional zero-ammo approach to this boss only; same authored contact
        // distance, facing and visibility checks as the ordinary melee action.
        for(TActorIterator<AMGMachinegunKid> It(GetWorld());It;++It){
            if(It->IsDefeated()||!It->IsEngaged())continue;
            const FVector Diff=It->GetActorLocation()-Origin;
            const double Dot=FVector::DotProduct(Forward.GetSafeNormal2D(),Diff.GetSafeNormal2D());
            if(!KidRules::MeleeContact(true,FMath::Abs(Diff.Z)<110.,Diff.Size2D(),Dot))continue;
            FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(MGUnarmedKidLOS),false,this);
            const bool Clear=!GetWorld()->LineTraceSingleByChannel(Hit,Origin+FVector(0,0,44),
                It->GetActorLocation()+FVector(0,0,44),ECC_Visibility,Q)||Hit.GetActor()==*It;
            if(!Clear)continue;
            CombatNoiseTimer=0.45f;
            UGameplayStatics::ApplyDamage(*It,35.f,Controller,this,UDamageType::StaticClass());return;
        }
        if(TryTapProp(Origin,Forward,Now))return;
        CombatNoiseTimer=0.45f;
        NotifyFeedback(TEXT("UNARMED STRIKE — NO TARGET"),TEXT("whoosh"));
    }
}
float AMGPlayerCharacter::TakeDamage(float Amount, const FDamageEvent& Event,
                                     AController* Instigator, AActor* Causer)
{
    const float Accepted = Super::TakeDamage(Amount, Event, Instigator, Causer);
    if (!FMath::IsFinite(Amount)||Amount<=0.f||Health<=0.f||IsGameOver())return Accepted;
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    Uniforms.Cancel();
    if(Evasion.Running()){
        Evasion.Cancel();
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        UpdateMovementState();
    }
    HurtVisualTimer=.32f;
    Health = FMath::Max(0.f, Health - Amount);
    if(Health<=0.f)BeginGameOver(Failure::Reason::Life);
    else NotifyFeedback(TEXT("INJURED — TAKE COVER"),TEXT("hurt"));
    return Accepted;
}


void AMGPlayerCharacter::LoadPreferences(){
    if(!GConfig)return;
    const TCHAR* Section=TEXT("MGRemaster.PlayerPreferences");
    GConfig->GetInt(Section,TEXT("Sensitivity"),Preferences.Sensitivity,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("InvertY"),Preferences.InvertY,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("AutomaticHints"),Preferences.AutomaticHints,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("RadarAssist"),Preferences.RadarAssist,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("ScoreVolume"),Preferences.ScoreVolume,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("RadioRingVolume"),Preferences.RadioRingVolume,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("FeedbackVolume"),Preferences.FeedbackVolume,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("ReducedPresentationMotion"),Preferences.ReducedPresentationMotion,GGameUserSettingsIni);
    Preferences.Normalize();
}
void AMGPlayerCharacter::SavePreferences(){
    if(!GConfig)return;
    const TCHAR* Section=TEXT("MGRemaster.PlayerPreferences");
    GConfig->SetInt(Section,TEXT("Sensitivity"),Preferences.Sensitivity,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("InvertY"),Preferences.InvertY,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("AutomaticHints"),Preferences.AutomaticHints,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("RadarAssist"),Preferences.RadarAssist,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("ScoreVolume"),Preferences.ScoreVolume,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("RadioRingVolume"),Preferences.RadioRingVolume,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("FeedbackVolume"),Preferences.FeedbackVolume,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("ReducedPresentationMotion"),Preferences.ReducedPresentationMotion,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void AMGPlayerCharacter::InitializeTitle(){
    bTitleScreen=true;
    SetOpeningCinematic(true);
    GetCharacterMovement()->DisableMovement();SetActorEnableCollision(false);
    const FString Slot=CheckpointSlots::Name(false);
    const bool Exists=UGameplayStatics::DoesSaveGameExist(Slot,0);
    const auto* Save=Exists?Cast<UMGGrayFoxSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot,0)):nullptr;
    const bool Readable=Save&&(Save->SchemaVersion==1||Save->SchemaVersion==2);
    TitleFlow.Initialize(!Exists?FrontEnd::Slot::Empty:Readable?FrontEnd::Slot::Readable:FrontEnd::Slot::Unavailable);
}
void AMGPlayerCharacter::TitleUp(){if(bTitleScreen)TitleFlow.Move(-1);}
void AMGPlayerCharacter::TitleDown(){if(bTitleScreen)TitleFlow.Move(1);}
void AMGPlayerCharacter::TitleBack(){if(bTitleScreen)TitleFlow.Back();}
void AMGPlayerCharacter::TitleConfirm(){
    if(!bTitleScreen||!GetWorld())return;
    if(TitleFlow.At==FrontEnd::Page::Options){Preferences.Change(TitleFlow.OptionRow);SavePreferences();return;}
    const auto Action=TitleFlow.Confirm();
    if(Action==FrontEnd::Action::None)return;
    StopTitleTheme();
    if(Action==FrontEnd::Action::Quit){
        if(auto* PC=Cast<APlayerController>(Controller))UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        else TitleFlow.Committed=false;
        return;
    }
    const FString Options=Action==FrontEnd::Action::Resume?FString(TEXT("CampaignContinue")):
        Action==FrontEnd::Action::StartNew?FString::Printf(TEXT("NewCampaign?Difficulty=%d"),int(TitleFlow.SelectedDifficulty)):FString(TEXT("RescuePractice"));
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,Options);
}
void AMGPlayerCharacter::BeginCampaignClear(){
    if(!GetWorld()||IsGameOver()||bCampaignClearScreen)return;
    bCampaignClearScreen=true;PauseMenu.Close();
    if(bBinocularActive)ExitBinoculars();if(bBoxRequested)ExitBox();
    Uniforms.Cancel();Evasion.Cancel();FireInputState.Release();
    CloseEquipmentWindows();bCodecOpen=false;CodecTranscript.Empty();bShowMissionLog=false;MissionLogPage=0;
    bAiming=false;bSprinting=false;MoveForwardIntent=MoveRightIntent=0.f;
    GetCharacterMovement()->StopMovementImmediately();ConsumeMovementInputVector();
    StopIncomingRadio();StopAtmosphere();SetOpeningCinematic(true);ApplyMenuTimeState();
    UGameplayStatics::SetGamePaused(this,true);
}
void AMGPlayerCharacter::BeginGameOver(Failure::Reason Reason){
    if(!GetWorld()||bCampaignClearScreen||!FailureFlow.Start(Reason))return;
    PauseMenu.Close();
    if(bBinocularActive)ExitBinoculars();
    if(bBoxRequested)ExitBox();
    Uniforms.Cancel();Evasion.Cancel();FireInputState.Release();
    CloseEquipmentWindows();bCodecOpen=false;CodecTranscript.Empty();bShowMissionLog=false;MissionLogPage=0;
    bAiming=false;bSprinting=false;MoveForwardIntent=MoveRightIntent=0.f;
    GetCharacterMovement()->StopMovementImmediately();ConsumeMovementInputVector();
    SetOpeningCinematic(true);
    ApplyMenuTimeState();
    // Failure owns the modal screen. Never write or delete a save here.
    NotifyFeedback(TEXT("MISSION FAILED / TRANSMISSION LOST"),TEXT("game_over"));
    UGameplayStatics::SetGamePaused(this,true);
}
void AMGPlayerCharacter::NavigateGameOver(){
    if(!IsGameOver()||FailureFlow.Committed)return;
    FailureFlow.Navigate();NotifyFeedback(TEXT(""),TEXT("menu"));
}
void AMGPlayerCharacter::ConfirmGameOver(){
    if(!GetWorld())return;
    if(bCampaignClearScreen){
        UGameplayStatics::SetGamePaused(this,false);UGameplayStatics::SetGlobalTimeDilation(this,1.f);
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("Title"));return;
    }
    if(!FailureFlow.Confirm())return;
    const bool Practice=CheckpointSlots::IsPractice(GetWorld());
    UGameplayStatics::SetGamePaused(this,false);
    UGameplayStatics::SetGlobalTimeDilation(this,1.f);
    const FString Options=FailureFlow.Selected==Failure::Choice::Exit?FString(TEXT("Title")):
        Practice?FString(TEXT("RescuePractice")):FString::Printf(TEXT("CampaignRetry?Difficulty=%d"),int(CampaignDifficulty));
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,Options);
}
StealthFeedback::SecurityRead AMGPlayerCharacter::ReadSecurityPresentation() const
{
    StealthFeedback::SecurityRead Read;
    if(!GetWorld())return Read;
    for(TActorIterator<AMGGuardActor> It(GetWorld());It;++It){
        if(It->IsIncapacitated()||!SecurityResponse::SameFloor(It->GetActorLocation().Z-GetActorLocation().Z))continue;
        Read.Add(It->GetAwarenessState(),It->GetRecoveryRemaining(),It->GetSuspicion());
        Read.Attack|=It->IsWindingUpAttack();
    }
    for(TActorIterator<AMGSecurityCamera> It(GetWorld());It;++It)
        if(It->IsLocalTo(this))Read.Add(It->Threat(),It->Recovery(),It->Suspicion());
    for(TActorIterator<AMGGuardDog> It(GetWorld());It;++It)
        if(It->Threat()>Read.Threat)Read.Add(It->Threat(),0.f,1.f);
    return Read;
}

void AMGPlayerCharacter::StopAtmosphere()
{
    if(AtmosphereSound.IsValid())AtmosphereSound->Stop();
    AtmosphereSound.Reset();
    Atmosphere={};
}

void AMGPlayerCharacter::TickAtmosphere(float Dt)
{
    const bool Selecting=Equipment&&(Equipment->IsItemWindowOpen()||Equipment->IsWeaponWindowOpen());
    if(Preferences.ScoreGain()<=0.f||!IsLocallyControlled()||Health<=0.f||bOpeningCinematic||bCodecOpen||Selecting||RadioOffer.Visible()){
        StopAtmosphere();return;
    }
    // Existing boss/encounter warning cues have priority; no competing score.
    const auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass()));
    if(Mission&&Mission->HasEncounterPresentationPriority(GetActorLocation())){
        StopAtmosphere();return;
    }
    const auto Read=ReadSecurityPresentation();
    const auto Decision=Atmosphere.Step(Dt,Read.Threat,true);
    if(Decision.Stop&&AtmosphereSound.IsValid()){AtmosphereSound->Stop();AtmosphereSound.Reset();}
    if(Read.Attack||CombatNoiseTimer>0.f||QuietShotTimer>0.f||HurtVisualTimer>0.f){
        if(AtmosphereSound.IsValid()){AtmosphereSound->Stop();AtmosphereSound.Reset();}
        return;
    }
    using StealthFeedback::Accent;
    const TCHAR* Key=Decision.Play==Accent::Caution?TEXT("score_caution"):
        Decision.Play==Accent::Alert?TEXT("score_alert"):
        Decision.Play==Accent::Search?TEXT("score_search"):
        Decision.Play==Accent::Relief?TEXT("score_relief"):nullptr;
    if(!Key||AtmosphereSound.IsValid())return;
    const FString Ref=FString::Printf(TEXT("/Game/Feedback/%s.%s"),Key,Key);
    if(auto* Sound=LoadObject<USoundBase>(nullptr,*Ref))
        AtmosphereSound=UGameplayStatics::SpawnSound2D(this,Sound,.16f*Preferences.ScoreGain(),1.f,0.f,nullptr,false,true);
}

bool AMGPlayerCharacter::IsCombatAlertActive() const
{
    if (!GetWorld()) return false;
    for(TActorIterator<AMGGrayFoxMission> It(GetWorld());It;++It)if(It->IsTankEngaged())return true;
    for(TActorIterator<AMGHindD> It(GetWorld());It;++It)if(It->IsEngaged())return true;
    for(TActorIterator<AMGGuardDog> It(GetWorld());It;++It)if(It->Threat()>=3)return true;
    for(TActorIterator<AMGSecurityCamera> It(GetWorld());It;++It)if(It->IsLocalTo(this)&&It->Threat()>=3)return true;
    for (TActorIterator<AMGGuardActor> It(GetWorld()); It; ++It)
        if (!It->IsIncapacitated() && It->GetAwarenessState() >= 3&&SecurityResponse::SameFloor(It->GetActorLocation().Z-GetActorLocation().Z))
            return true;
    return false;
}

void AMGPlayerCharacter::CloseEquipmentWindows()
{
    if (!Equipment) return;
    Equipment->CancelEquipmentWindows();
}

void AMGPlayerCharacter::ApplyMenuTimeState()
{
    if (!GetWorld()) return;
    const bool bSelecting = Equipment &&
        (Equipment->IsWeaponWindowOpen() || Equipment->IsItemWindowOpen());
    if(bSelecting){StopIncomingRadio();StopAtmosphere();}
    const float Desired = (!bCodecOpen && bSelecting) ?
        FMath::Clamp(EquipmentTimeScale, 0.10f, 1.0f) : 1.0f;
    // Global time dilation affects AI, movement and physics together.
    // Equipment menu rendering/input remains live. A real pause is separate.
    UGameplayStatics::SetGlobalTimeDilation(this, Desired);
}

void AMGPlayerCharacter::ToggleCodec()
{
    if(IsGameOver()||PauseMenu.Active())return;
    if(bBinocularActive)ExitBinoculars();
    if(bOpeningCinematic)return;
    if(Evasion.Running())return;
    if (!GetWorld()) return;
    if (bCodecOpen)
    {
        bCodecOpen = false;
        CodecStatus.Empty();
        CodecTranscript.Empty();
        ApplyMenuTimeState();
        NotifyFeedback(TEXT("TRANSCEIVER CLOSED"), TEXT("select"));
        return;
    }

    // 1995 transceiver: separate from seized inventory and weapons, and never
    // treated as an implanted 2005-era Codec. Manual, optional, replayable,
    // non-pausing: players remain free to move and solve the wall immediately.
    CloseEquipmentWindows();
    ApplyMenuTimeState();
    const auto* Mission=Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass()));
    if(RadioOffer.Visible())TransceiverChannel=0;
    RadioOffer.Answer(Mission&&Mission->HasIncomingTransceiverPrompt());
    StopIncomingRadio();
    bCodecOpen = true;
    StopAtmosphere();
    // Retain the last tuned contact for this deployment, but resolve a fresh call.
    ReceiveCodecTranscript();
    CodecStatus = TEXT("TRANSCEIVER ACTIVE — CHANGE CHANNEL Q / RS; CLOSE C / START");
    NotifyFeedback(TransceiverChannel==0?TEXT("TRANSCEIVER OPEN — SCHNEIDER / 120.79"):TEXT("TRANSCEIVER OPEN — BIG BOSS / 120.85"), TEXT("select"));
}

void AMGPlayerCharacter::StopIncomingRadio()
{
    if(RadioRing.IsValid())RadioRing->Stop();
    RadioRing.Reset();
    RadioOffer.Remaining=0.f;
}
void AMGPlayerCharacter::TickIncomingRadio(float Dt)
{
    if(RadioOffer.Offered&&!RadioOffer.Visible())return;
    const auto* Mission=GetWorld()?Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass())):nullptr;
    const bool Eligible=Mission&&Mission->HasIncomingTransceiverPrompt();
    const bool Selecting=Equipment&&(Equipment->IsItemWindowOpen()||Equipment->IsWeaponWindowOpen());
    const bool Quiet=IsLocallyControlled()&&Health>0.f&&!bOpeningCinematic&&!bCodecOpen&&!Selecting&&
        !bShowMissionLog&&!bBinocularActive&&!Evasion.Running()&&!bAiming&&
        CombatNoiseTimer<=0.f&&QuietShotTimer<=0.f&&HurtVisualTimer<=0.f&&ReadSecurityPresentation().Threat==0;
    if(!Eligible||!Quiet){StopIncomingRadio();return;}
    if(!RadioOffer.Step(Dt,Eligible,Quiet))return;
    // The visual offer and answer window are unaffected by a muted ring.
    if(Preferences.RingGain()<=0.f)return;
    if(auto* Sound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Feedback/radio_incoming.radio_incoming")))
        RadioRing=UGameplayStatics::SpawnSound2D(this,Sound,.32f*Preferences.RingGain(),1.f,0.f,nullptr,false,true);
}
void AMGPlayerCharacter::ReceiveCodecTranscript()
{
    const auto* Mission=GetWorld()?Cast<AMGGrayFoxMission>(UGameplayStatics::GetActorOfClass(this,AMGGrayFoxMission::StaticClass())):nullptr;
    CodecTranscript=Mission?Mission->GetTransceiverDialogue(TransceiverChannel):TEXT("NO SIGNAL — LOCAL CONTACTS UNAVAILABLE");
    // Preserve useful advice. Optional character details belong to this
    // manually received snapshot, never a new objective or incoming call.
    if(Mission){
        const FString Aside=Mission->GetOptionalTransceiverAside(TransceiverChannel,this);
        if(!Aside.IsEmpty()){
            TArray<FString> AdviceLines,AsideLines;
            CodecTranscript.ParseIntoArrayLines(AdviceLines,true);
            Aside.ParseIntoArrayLines(AsideLines,true);
            // The existing HUD supports eight rows; omit optional material
            // rather than truncate essential advice.
            if(AdviceLines.Num()+AsideLines.Num()<=8){
                CodecTranscript+=TEXT("\n");CodecTranscript+=Aside;
            }
        }
    }
}

void AMGPlayerCharacter::CycleGraphicsQuality()
{
    if (!GEngine) return;
    UGameUserSettings* Settings = GEngine->GetGameUserSettings();
    if (!Settings) return;
    QualityPreset = (QualityPreset + 1) % 4;
    static constexpr float Scales[] = {70.f, 85.f, 100.f, 100.f};
    Settings->SetOverallScalabilityLevel(QualityPreset);
    Settings->SetResolutionScaleValueEx(Scales[QualityPreset]);
    Settings->ApplySettings(false);
    Settings->SaveSettings();
    if (GEngine)
    {
        const TCHAR* Labels[] = {TEXT("Performance"), TEXT("Balanced"), TEXT("High"), TEXT("Ultra")};
        GEngine->AddOnScreenDebugMessage(91, 4.f, FColor::White, FString::Printf(TEXT("Graphics: %s"), Labels[QualityPreset]));
    }
}

bool AMGPlayerCharacter::IsBoxActive() const{
    return bBoxRequested&&Equipment&&Equipment->IsItemEquipped(TEXT("CARDBOARD_BOX"))&&Health>0.f&&
        bIsCrouched&&!bIsProne&&!bInCover&&!bAiming&&!bWading&&!bOpeningCinematic&&!bCodecOpen&&!Evasion.Running();
}
bool AMGPlayerCharacter::IsBoxConcealed(bool Calm,double Distance) const{
    const auto At=GetActorLocation();
    return Cardboard::Concealed(IsBoxActive(),Cardboard::Zone(At.X,At.Y,At.Z),Cardboard::Settled(BoxSettled,Cardboard::Still(GetVelocity().Size2D(),MoveForwardIntent,MoveRightIntent)),Calm,Distance);
}
bool AMGPlayerCharacter::IsBoxCameraConcealed(bool Calm,bool Tracked,double Distance) const{
    const auto At=GetActorLocation();
    return Cardboard::CameraConcealed(IsBoxActive(),Cardboard::Zone(At.X,At.Y,At.Z),Cardboard::Settled(BoxSettled,Cardboard::Still(GetVelocity().Size2D(),MoveForwardIntent,MoveRightIntent)),Calm,Tracked,Distance);
}
void AMGPlayerCharacter::ExitBox(){
    bBoxRequested=false;BoxSettled=0.f;UpdateMovementState();
}

bool AMGPlayerCharacter::CanUseBinoculars() const{
    const bool Blocked=bOpeningCinematic||bCodecOpen||bAiming||bWading||bInCover||bIsProne||bPendingProne||
        Evasion.Running()||IsBoxActive()||Uniforms.Remaining>0.f||
        (Equipment&&(Equipment->IsItemWindowOpen()||Equipment->IsWeaponWindowOpen()));
    return Binoculars::Eligible(Equipment&&Equipment->IsItemEquipped(TEXT("BINOCULARS")),Health>0.f,
        Controller&&GetCharacterMovement()->IsMovingOnGround(),Blocked,GetVelocity().Size2D()<8.f);
}
void AMGPlayerCharacter::ExitBinoculars(){
    if(!bBinocularActive)return;
    bBinocularActive=false;
    BinocularCamera->Deactivate();FollowCamera->Activate();
    UpdateMovementState();
}

void AMGPlayerCharacter::TogglePauseMenu()
{
    if(!GetWorld()||IsGameOver()||bTitleScreen||bCampaignClearScreen)return;
    if(PauseMenu.Active()){ApplyPauseAction(PauseMenu.Back());return;}
    // Do not compete with an authored camera handoff or another pause owner.
    if(bOpeningCinematic||UGameplayStatics::IsGamePaused(this))return;
    if(!UGameplayStatics::SetGamePaused(this,true))return;
    PauseMenu.Open();
    // A held input may be released while paused. Cancel only transient
    // input/selection, never the encounter, posture, checkpoint or timer.
    CloseEquipmentWindows();
    FireInputState.Release();bAiming=false;bSprinting=false;
    MoveForwardIntent=MoveRightIntent=0.f;CoverIntent=0.f;
    ConsumeMovementInputVector();UpdateMovementState();
    StopIncomingRadio();StopAtmosphere();
    ApplyMenuTimeState();
}
void AMGPlayerCharacter::PauseUp(){if(PauseMenu.Active()&&!IsGameOver())PauseMenu.Move(-1);}
void AMGPlayerCharacter::PauseDown(){if(PauseMenu.Active()&&!IsGameOver())PauseMenu.Move(1);}
void AMGPlayerCharacter::PauseConfirmPressed()
{
    if(PauseMenu.Active()&&!IsGameOver())PauseMenu.PressConfirm();
}
void AMGPlayerCharacter::PauseConfirm()
{
    if(!PauseMenu.Active()||IsGameOver()||!PauseMenu.ReleaseConfirm())return;
    if(PauseMenu.At==FrontEnd::PausePage::Options){
        Preferences.Change(PauseMenu.OptionRow);SavePreferences();return;
    }
    ApplyPauseAction(PauseMenu.Confirm());
}
void AMGPlayerCharacter::ApplyPauseAction(FrontEnd::PauseAction Action)
{
    if(Action==FrontEnd::PauseAction::None||!PauseMenu.Active()||IsGameOver()||!GetWorld())return;
    if(!UGameplayStatics::SetGamePaused(this,false)){
        if(Action==FrontEnd::PauseAction::Exit)PauseMenu.At=FrontEnd::PausePage::ConfirmExit;
        return;
    }
    PauseMenu.Close();
    ApplyMenuTimeState();
    if(Action==FrontEnd::PauseAction::Exit){
        // Same protected title route as F10; no checkpoint mutation.
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("Title"));
    }
}

void AMGPlayerCharacter::StopTitleTheme()
{
    if(TitleTheme.IsValid())TitleTheme->Stop();
    TitleTheme.Reset();
}
void AMGPlayerCharacter::TickTitleTheme()
{
    // Title music is a local presentation owner, never a deployment timer.
    if(!bTitleScreen||!IsLocallyControlled()||TitleFlow.Committed||Preferences.ScoreGain()<=0.f){
        StopTitleTheme();return;
    }
    if(TitleTheme.IsValid()&&TitleTheme->IsPlaying()){
        TitleTheme->SetVolumeMultiplier(.20f*Preferences.ScoreGain());return;
    }
    TitleTheme.Reset();
    if(bTitleThemeUnavailable)return;
    auto* Sound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Feedback/title_theme.title_theme"));
    if(!Sound){bTitleThemeUnavailable=true;return;}
    // Auto-destroy; never persist across level transitions. The original
    // cue has a quiet seam, not a forced 32-second intro or loading wait.
    TitleTheme=UGameplayStatics::SpawnSound2D(this,Sound,.20f*Preferences.ScoreGain(),1.f,0.f,nullptr,false,true);
    if(!TitleTheme.IsValid())bTitleThemeUnavailable=true;
}
