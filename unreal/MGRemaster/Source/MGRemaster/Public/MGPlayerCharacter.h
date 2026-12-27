#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Templates/Function.h"
#include "MGWardrobeRules.h"
#include "MGCombatRules.h"
#include "MGSnakePerformance.h"
#include "MGFireInputRules.h"
#include "MGStealthFeedbackRules.h"
#include "MGBoxRules.h"
#include "MGBinocularRules.h"
#include "MGRoofRules.h"
#include "MGPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UMGEquipmentComponent;
class UAnimSequence;
class UMGProductionCharacterPack;

UCLASS()
class MGREMASTER_API AMGPlayerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AMGPlayerCharacter();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
    virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void SetOpeningCinematic(bool Active);
    bool CanUseRoofTransfer() const;
    void FinishRoofTransfer();
    bool IsAiming() const { return bAiming; }
    // Read-only rendering policy; never feeds visibility, damage or AI state.
    bool WantsClearPresentation() const {
        return bAiming || Evasion.Running() || bBinocularActive ||
            FireVisualTimer>0.f || HurtVisualTimer>0.f || Health<=0.f || IsCombatAlertActive();
    }
    bool IsEvading() const { return Evasion.Running(); }
    float GetEvadeCooldown() const { return Evasion.Cooldown; }
    bool IsAimObstructed() const;
    bool IsSprinting() const { return bSprinting && !bIsCrouched && !bAiming; }
    bool IsMissionLogVisible() const { return bShowMissionLog; }
    bool IsCodecOpen() const { return bCodecOpen; }
    FString GetCodecStatus() const { return CodecStatus; }
    int32 GetTransceiverChannel() const { return TransceiverChannel; }
    float GetEquipmentTimeScale() const { return EquipmentTimeScale; }
    float GetNoiseFactor() const;
    float GetHealth() const { return Health; }
    float GetMaxHealth() const {return MaxHealth;}
    void SetRescueClass(unsigned Rank,bool RestoreFull=false);
    void RestoreTransferHealth(float Value) { Health=FMath::IsFinite(Value)?FMath::Clamp(Value,1.f,MaxHealth):MaxHealth; }
    bool IsProne() const { return bIsProne; }
    bool IsInCover() const { return bInCover; }
    // Read by animation blueprints once the finished character rig is imported.
    UFUNCTION(BlueprintPure, Category="Stealth|Wall")
    bool IsCornerPeeking() const { return CoverPeekAlpha > 0.35f; }
    UFUNCTION(BlueprintPure, Category="Stealth|Wall")
    float GetCoverPeekAlpha() const { return CoverPeekAlpha; }
    // Native-only command: portable interaction enum is not reflected by UHT.
    void PlayInteractionPerformance(SnakePerformance::Interaction Action) {
        InteractionAction=Action;
        InteractionDuration=Action==SnakePerformance::Interaction::Breach?.48f:.85f;
        InteractionRemaining=InteractionDuration;
    }
    UFUNCTION(BlueprintPure, Category="Stealth|Wall")
    bool IsWallKnocking() const { return WallKnockVisualTimer > 0.f; }
    UFUNCTION(BlueprintPure, Category="Stealth|Wall")
    float GetCoverShuffleDirection() const { return CoverShuffleDirection; }
    // Animation Blueprint inputs; gameplay state remains authoritative.
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    FName GetPerformanceBeat() const {return FName(ANSI_TO_TCHAR(SnakePerformance::Name(Performance.State)));}
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    FName GetPerformanceStance() const {return bIsProne?FName(TEXT("Prone")):bInCover?FName(TEXT("Cover")):bIsCrouched?FName(TEXT("Crouch")):FName(TEXT("Stand"));}
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    bool IsPerformanceAiming() const {return bAiming;}
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    float GetPerformanceHeadYaw() const {return Performance.HeadYaw;}
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    float GetPerformanceLean() const {return Performance.Lean;}
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    float GetPerformanceRecoil() const {return FireVisualTimer/.16f;}
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    float GetPerformanceHurt() const {return HurtVisualTimer/.32f;}
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    FVector GetPerformanceLocalVelocity() const {return GetActorTransform().InverseTransformVectorNoScale(GetVelocity());}
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    bool IsPerformanceSeized() const;
    UFUNCTION(BlueprintPure, Category="Snake|Performance")
    uint8 GetPerformanceUniform() const {return GetWornUniform();}
    FString GetPostureText() const;
    bool TryEnterCover();
    void LeaveCover();
    UMGEquipmentComponent* GetEquipment() const { return Equipment; }
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;
    void NotifyFeedback(const FString& Message, FName CueName = NAME_None);

    float GetVisibilityFactor() const;
    UFUNCTION(BlueprintPure, Category="Equipment")
    bool IsBoxActive() const;
    UFUNCTION(BlueprintPure, Category="Equipment")
    bool IsBinocularActive() const {return bBinocularActive;}
    bool IsBoxConcealed(bool Calm,double Distance) const;
    bool IsBoxCameraConcealed(bool Calm,bool Tracked,double Distance) const;
    float GetChaffRadarSeconds() const { return ChaffRadarSeconds; }
    float GetDisguiseVisibility(float Base,bool Calm,double Distance) const;
    UFUNCTION(BlueprintPure, Category="Equipment|Disguise")
    bool IsSociallyCompliant() const;
    bool HasMaintenanceUniform() const { return Uniforms.Owned; }
    uint8 GetWornUniform() const { return static_cast<uint8>(Uniforms.Worn); }
    float GetUniformChangeRemaining() const { return Uniforms.Remaining; }
    bool AcquireUniformDurably(Wardrobe::Uniform Kind,TFunctionRef<bool()> Save);
    bool HasEnemyUniform() const { return Uniforms.EnemyOwned; }
    void RestoreUniform(bool Owned,uint8 Worn,bool EnemyOwned=false);

private:
    Wardrobe::State Uniforms;
    Combat::Evade Evasion;
    FVector EvadeDirection=FVector::ZeroVector;
    float MoveForwardIntent=0.f, MoveRightIntent=0.f;
    void StartEvade();
    bool ResolveAim(FHitResult& Hit,bool& bBlocked) const;
    float ChaffRadarSeconds=0.f;
    uint8 VisualUniform = 255;
    bool CanChangeUniform() const;
    void RequestUniform(unsigned Id);
    bool bHasFoundrySuit = false;
    bool bUsesFootAnchoredRig = false;
    UPROPERTY(Transient)
    TObjectPtr<UMGProductionCharacterPack> ProductionPack;
    bool bCrouchGaitMoving = false;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> CrouchWalkGait;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> CrouchAimWalkGait;
    void SyncRecoveredRigFootAnchor();
    bool bVisualSeized = true;
    SnakePerformance::Interaction InteractionAction=SnakePerformance::Interaction::None;
    float InteractionDuration=1.f, InteractionRemaining=0.f;
    float VisualTime = 0.f;
    float FireVisualTimer=0.f,HurtVisualTimer=0.f;
    SnakePerformance::Pose Performance{SnakePerformance::Beat::Observe,0,0,0};
    UPROPERTY(VisibleAnywhere, Category="Camera")
    USpringArmComponent* CameraBoom;
    UPROPERTY(VisibleAnywhere, Category="Camera")
    UCameraComponent* FollowCamera;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Equipment|Optics", meta=(AllowPrivateAccess="true"))
    UCameraComponent* BinocularCamera;
    UPROPERTY(EditAnywhere, Category="Equipment|Optics", meta=(ClampMin="25",ClampMax="55"))
    float BinocularFOV=35.f;
    bool bBinocularActive=false;
    bool CanUseBinoculars() const;
    void ExitBinoculars();
    UPROPERTY(VisibleAnywhere, Category="Prototype")
    UStaticMeshComponent* PrototypeBody;
    UPROPERTY(VisibleAnywhere, Category="Equipment")
    UMGEquipmentComponent* Equipment;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Equipment", meta=(AllowPrivateAccess="true"))
    UStaticMeshComponent* CardboardMesh;
    bool bBoxRequested=false;
    float BoxSettled=0.f;
    void ExitBox();

    UPROPERTY(EditAnywhere, Category="Controls|Time")
    float EquipmentTimeScale = 0.20f; // Engineering default, not a canonical franchise speed.
    bool bOpeningCinematic=false;
    bool bWading=false,bWadingProtected=false;
    float RoofSpeedLimit=Roof::NoWindLimit;
    float SplashRemaining=0.f;
    bool bCodecOpen = false;
    bool bIsProne = false;
    bool bPendingProne = false;
    bool bInCover = false;
    FVector CoverNormal = FVector::ZeroVector;
    float CoverReattachCooldown = 0.f;
    float NextWallKnockTime = 0.f;
    float WallKnockVisualTimer = 0.f;
    float CoverPeekAlpha = 0.f;
    float CoverShuffleDirection = 0.f;
    float CoverIntent = 0.f;
    float PreferredShoulderSign = 1.f;
    FString CodecStatus;
    int32 TransceiverChannel = 0; // 0: Kyle Schneider 120.79, 1: Big Boss 120.85
    bool bShowMissionLog = false;
    bool bAiming = false;
    bool bSprinting = false;
    float ShoulderSign = 1.f;
    int32 QualityPreset = 0;
    float Health = 100.f;
    float MaxHealth = 100.f;
    float MeleeNextTime = 0.f;
    float LastMeleeTime = -100.f;
    float MeleeVisualTimer = 0.f;
    float CombatNoiseTimer = 0.f;
    float QuietShotTimer=0.f;
    int32 MeleeComboStep = 0;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void TurnRate(float Value);
    void LookUpRate(float Value);
    void AimStart();
    void AimStop();
    void SprintStart();
    void SprintStop();
    void CrouchToggle();
    void ShoulderSwap();
    FireInput::State FireInputState;
    void FirePressed();
    void FireReleased();
    void FireStun();
    void Interact();
    void RestartRescue();
    void RequestNewCampaign();
    double NewCampaignConfirmUntil=0.;
    void ToggleMissionLog();
    void CycleGraphicsQuality();
    void WeaponWindowStart();
    void WeaponWindowStop();
    void ItemWindowStart();
    void ItemWindowStop();
    void SelectionPrevious();
    void SelectionNext();
    void UseItem();
    void MeleeAttack();
    void ToggleProne();
    void ToggleCover();
    void EnterProneAfterCrouch();
    bool ExitProneSafely();
    void ApplyCoverMovement(float Value, const FVector& WorldDirection);
    bool TryAutoEnterCover(const FVector& WorldDirection);
    bool FindContactWall(const FVector& Direction, float Reach, FHitResult& OutHit) const;
    void KnockOnWall();
    void UpdateCornerPeek(float DeltaSeconds);
    void ToggleCodec();
    void ApplyMenuTimeState();
    bool IsCombatAlertActive() const;
    void CloseEquipmentWindows();

    void UpdateMovementState();
};
