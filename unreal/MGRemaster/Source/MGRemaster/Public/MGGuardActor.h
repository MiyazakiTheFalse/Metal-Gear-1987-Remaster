#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGSecurityResponseRules.h"
#include "MGRestraintRules.h"
#include "MGMissionRecordRules.h"
#include "Engine/EngineTypes.h"
#include "MGGuardActor.generated.h"

class UStaticMeshComponent;
class UCapsuleComponent;
namespace Freight { struct Gait; }

UCLASS()
class MGREMASTER_API AMGGuardActor : public AActor
{
    GENERATED_BODY()
public:
    AMGGuardActor();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
                             AController* EventInstigator, AActor* DamageCauser) override;

    void AssignRound(int32 Index);
    void ConfigureMercenary(int32 Index);
    void ConfigureOpeningSecurity(bool Resting);
    void ConfigureSocialSentry();
    void ConfigureUtilityPatrol();
    bool IsSocialSentry() const{return bSocialSentry;}
    bool CanInspectUniform() const{return bSocialSentry&&!IsIncapacitated()&&!bCombatMemory&&AwarenessState<=1&&StaggerSeconds<=0.f;}
    bool IsResting() const{return bResting;}
    bool IsReporting() const{return RadioReport.Left>0.f;}
    bool IsRespondingToCall() const{return InvestigationEvidence==SecurityResponse::Evidence::Radio&&DistractionPhase!=EDistractionPhase::None;}
    bool IsMercenary() const {return MercenaryIndex!=INDEX_NONE;}
    bool IsIncapacitated() const { return bIncapacitated||RestraintState.Incapacitated(); }
    bool IsTemporarilyDown()const{return !bIncapacitated&&RestraintState.Incapacitated();}
    bool IsRising()const{return IsTemporarilyDown()&&RestraintState.At==Restraint::Phase::Rising;}
    bool ApplyUnarmedContact(float Credit,AActor* Causer);
    void SecureForEncounter();
    uint32 GetAwarenessState() const { return AwarenessState; }
    float GetSuspicion() const { return Suspicion; }
    bool IsWindingUpAttack() const { return AttackWindup > 0.f; }
    float GetRecoveryRemaining() const { return RecoveryRemaining; }
    // Sound stimulus carries a world location, never Snake's position.
    void HearWallKnock(const FVector& SoundLocation, const FVector& WallNormal, float HearingRadius, AActor* SoundInstigator);
    void HearEnvironmentalSound(const FVector& SoundLocation,const FVector& SurfaceNormal,float HearingRadius,double SourceFloorZ,AActor* SoundInstigator);
    bool IsInvestigatingNoise() const { return DistractionPhase != EDistractionPhase::None; }

private:
    enum class EDistractionPhase : uint8 { None, React, Approach, Search, Return };
    EDistractionPhase DistractionPhase = EDistractionPhase::None;
    FVector DistractionLocation = FVector::ZeroVector;
    FVector ReturnToPatrol = FVector::ZeroVector;
    float DistractionTimer = 0.f;
    SecurityResponse::TravelClock InvestigationTravel;
    SecurityResponse::Evidence InvestigationEvidence=SecurityResponse::Evidence::None;
    float SearchAnchorYaw=0.f,SearchElapsed=0.f;
    void EndInvestigation();
    int32 ConsecutiveKnocks = 0;
    FVector LastKnockSource = FVector::ZeroVector;
    bool bHasKnockSource = false;
    bool AdvanceNoiseInvestigation(float DeltaSeconds);
    void MoveToward(const FVector& Destination, float Speed, float DeltaSeconds);

    UPROPERTY(VisibleAnywhere, Category="Prototype")
    UCapsuleComponent* CollisionCapsule;

    UPROPERTY(VisibleAnywhere, Category="Prototype")
    UStaticMeshComponent* ProxyBody;

    UPROPERTY(EditAnywhere, Category="Prototype")
    bool bShowPatrolDebug=false;
    TSharedPtr<Freight::Gait> Walking;
    FVector LastStridePosition=FVector::ZeroVector;
    int32 RoundIndex=INDEX_NONE;
    int32 MercenaryIndex=INDEX_NONE;
    bool bSocialSentry=false,bUtilityPatrol=false;
    bool bSecurityEnabled=false,bResting=false,bReserve=false,bBodyReported=false;
    float BodyScanTimer=0.f,RestCueTimer=0.f,WakeDelay=0.f;
    SecurityResponse::Report RadioReport;
    void WakeFromRest();
    void PlaySecurityCue(const TCHAR* Cue,float Volume);
    void DiscoverBody();
    int RadioResponseRank(const FVector& Evidence)const;
    void ReceiveMercenaryCall(const FVector& Evidence);
    int32 NextStop=0;
    float PauseLeft=0.f;
    float BlockedTime=0.f;
    void WalkRound(float Dt);
    FVector PatrolOrigin = FVector::ZeroVector;
    FVector LastKnownPlayerPosition = FVector::ZeroVector;
    bool bPatrolForward = true;
    bool bIncapacitated = false; // permanent removal for this session or committed encounter
    Restraint::State RestraintState;
    ECollisionEnabled::Type AwakeCapsuleCollision=ECollisionEnabled::QueryAndPhysics;
    void ReactToContact(AActor* Causer);
    void EnterDownPose();
    void TickRestraint(float Dt);
    float Suspicion = 0.f;
    float Health = 100.f;
    float StaggerSeconds = 0.f;
    float AttackCooldown = 0.f;
    float AttackWindup = 0.f;
    // Confirmation memory is distinct from current sight and ordinary sound.
    bool bCombatMemory = false;
    MissionRecord::SightLatch RecordSight;
    float LostSightSeconds = 0.f;
    float RecoveryRemaining = 0.f;
    float FootstepInvestigationCooldown = 0.f;
    uint32 AwarenessState = 0;
};
