#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Templates/Function.h"
#include "MGWardrobeRules.h"
#include "MGCombatRules.h"
#include "MGSnakePerformance.h"
#include "MGFieldGait.h"
#include "MGFireInputRules.h"
#include "MGStealthFeedbackRules.h"
#include "MGCodecExpansion.h"
#include "MGBoxRules.h"
#include "MGBinocularRules.h"
#include "MGRoofRules.h"
#include "MGFailureRules.h"
#include "MGFrontEndRules.h"
#include "MGMissionRecordRules.h"
#include "MGPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UMGEquipmentComponent;
class UAudioComponent;

UCLASS()
class MGREMASTER_API AMGPlayerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AMGPlayerCharacter();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void SetOpeningCinematic(bool Active);
    bool CanUseRoofTransfer() const;
    void FinishRoofTransfer();
    bool IsAiming() const { return bAiming; }
    bool IsEvading() const { return Evasion.Running(); }
    float GetEvadeCooldown() const { return Evasion.Cooldown; }
    bool IsAimObstructed() const;
    FString GetDuckAimHint() const;
    bool IsSprinting() const { return bSprinting && !bIsCrouched && !bAiming; }
    bool IsMissionLogVisible() const { return bShowMissionLog; }
    unsigned GetMissionLogPage() const { return MissionLogPage; }
    bool IsCodecOpen() const { return bCodecOpen; }
    bool HasIncomingRadioOffer()const{return RadioOffer.Visible()&&!bCodecOpen;}
    FString GetCodecStatus() const { return CodecStatus; }
    const FString& GetCodecTranscript() const { return CodecTranscript; }
    int32 GetTransceiverChannel() const { return TransceiverChannel; }
    float GetEquipmentTimeScale() const { return EquipmentTimeScale; }
    float GetNoiseFactor() const;
    StealthFeedback::SecurityRead ReadSecurityPresentation() const;
    StealthFeedback::Surface GetFootstepSurface() const;
    float GetHealth() const { return Health; }
    bool IsGameOver()const{return FailureFlow.Active();}
    bool IsCampaignClearScreen()const{return bCampaignClearScreen;}
    void BeginCampaignClear();
    bool IsTitleScreen()const{return bTitleScreen;}
    const FrontEnd::Flow& GetTitleFlow()const{return TitleFlow;}
    const FrontEnd::PauseFlow& GetPauseFlow()const{return PauseMenu;}
    void InitializeTitle();
    Difficulty::Mode GetCampaignDifficulty()const{return CampaignDifficulty;}
    void SetCampaignDifficulty(Difficulty::Mode Mode){CampaignDifficulty=Mode;}
    const Difficulty::Preferences& GetPreferences()const{return Preferences;}
    const Failure::Flow& GetFailureFlow()const{return FailureFlow;}
    void BeginGameOver(Failure::Reason Reason);
    void RecordMissionEvent(MissionRecord::Event Event);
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
    float GetPerformanceGaitPhase() const {return float(FieldMotion.Cycle);}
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
    // Call only after the owning inventory/milestone transaction commits.
    void NotifyAcquisition(const FString& Message);

    float GetVisibilityFactor() const;
    UFUNCTION(BlueprintPure, Category="Equipment")
    bool IsBoxActive() const;
    UFUNCTION(BlueprintPure, Category="Equipment")
    bool IsBinocularActive() const {return bBinocularActive;}
    float GetOpticalFOV() const {return ActiveOpticalFOV;}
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
    void RefreshFieldOutfit();
    void UpdateFieldPerformance(float DeltaSeconds);
    FieldGait::Motion FieldMotion;
    bool bHasFoundrySuit = false;
    bool bVisualSeized = true;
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
    float ActiveOpticalFOV=35.f;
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
    StealthFeedback::Stride FootstepStride;
    StealthFeedback::Atmosphere Atmosphere;
    TWeakObjectPtr<UAudioComponent> AtmosphereSound;
    void StopAtmosphere();
    void TickAtmosphere(float Dt);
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
    FString CodecTranscript;
    void ReceiveCodecTranscript();
    CodecExpansion::IncomingCall RadioOffer;
    TWeakObjectPtr<UAudioComponent> RadioRing;
    void TickIncomingRadio(float Dt);
    void StopIncomingRadio();
    int32 TransceiverChannel = 0; // 0: Kyle Schneider 120.79, 1: Big Boss 120.85
    bool bShowMissionLog = false;
    unsigned MissionLogPage=0;
    bool bAiming = false;
    bool bSprinting = false;
    float ShoulderSign = 1.f;
    int32 QualityPreset = 0;
    Failure::Flow FailureFlow;
    bool bCampaignClearScreen=false;
    FrontEnd::Flow TitleFlow;
    TWeakObjectPtr<UAudioComponent> TitleTheme;
    bool bTitleThemeUnavailable=false;
    void TickTitleTheme();void StopTitleTheme();
    FrontEnd::PauseFlow PauseMenu;
    void TogglePauseMenu();void PauseUp();void PauseDown();void PauseConfirmPressed();void PauseConfirm();
    void ApplyPauseAction(FrontEnd::PauseAction Action);
    Difficulty::Mode CampaignDifficulty=Difficulty::Mode::Normal;
    Difficulty::Preferences Preferences;
    void LoadPreferences();void SavePreferences();
    bool bTitleScreen=false;
    void TitleUp();void TitleDown();void TitleConfirm();void TitleBack();
    void NavigateGameOver();
    void ConfirmGameOver();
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
    bool TryTapProp(const FVector& Origin,const FVector& Forward,float Now);
    void UpdateCornerPeek(float DeltaSeconds);
    void ToggleCodec();
    void ApplyMenuTimeState();
    bool IsCombatAlertActive() const;
    void CloseEquipmentWindows();

    void UpdateMovementState();
};
