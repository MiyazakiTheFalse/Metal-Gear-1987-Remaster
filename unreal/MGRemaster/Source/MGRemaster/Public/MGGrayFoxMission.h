#pragma once
#include "CoreMinimal.h"
#include "MGDifficultyRules.h"
#include "MGMissionRecordRules.h"
#include "MGLocationIdentityRules.h"
#include "GameFramework/Actor.h"
#include "MGInventoryRules.h"
#include "MGRescueRankRules.h"
#include "MGBellHouseRules.h"
#include "MGSocialStealthRules.h"
#include "MGUtilityRules.h"
#include "MGRoofRules.h"
#include "MGRoofJourneyRules.h"
#include "MGDesertRules.h"
#include "MGTankRules.h"
#include "MGB2EntryRules.h"
#include "MGB2DrainageRules.h"
#include "MGFireSectorRules.h"
#include "MGLateContactRules.h"
#include "MGBloodyBradRules.h"
#include "MGDesertTwoRules.h"
#include "MGFloodedRules.h"
#include "MGCowardDuckRules.h"
#include "MGTX55SurveyRules.h"
#include "MGEscapeRehearsalRules.h"
#include "MGGrayFoxMission.generated.h"

class AStaticMeshActor;
class AMGPlayerCharacter;
class AMGShotmaker;
class AMGSecurityCamera;
class UStaticMesh;
class UPointLightComponent;
class ACameraActor;
class AMGMachinegunKid;
class AMGHindD;
class AMGFireTrooper;
class AMGTank;
class AMGRescuePrisoner;

/**
 * Self-contained, provisional Gray Fox prison greybox.
 * Original MSX2 event structure; J2ME room geometry has NOT been verified.
 */
UCLASS()
class MGREMASTER_API AMGGrayFoxMission : public AActor
{
    GENERATED_BODY()
public:
    AMGGrayFoxMission();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    bool TryInteract(AMGPlayerCharacter* Player);
    bool PersistUniform(AMGPlayerCharacter* Player);
    bool HasEquipmentConfiscated() const;
    uint32 GetMissionFlags() const { return Flags; }
    bool HasCrewLine() const { return bCrewLine; }
    uint32 GetServiceFlags() const { return ServiceFlags; }
    FString InteractionPrompt(const AMGPlayerCharacter* Player) const;
    FString GetObjectiveText() const;
    FString GetCommandOrderText() const;
    FString GetPacingHint() const;
    FString GetRecentDialogue() const;
    // Optional 1995-era transceiver: dialogue is remake-authored, not original transcription.
    FString GetTransceiverDialogue(int32 Channel) const;
    FString GetOptionalTransceiverAside(int32 Channel,const AMGPlayerCharacter* Player) const;
    bool HasIncomingTransceiverPrompt() const;
    FString GetMissionLogText() const;
    TArray<FString> GetMissionRecordLines()const;
    void RecordMissionEvent(MissionRecord::Event Event);
    FString GetPhaseText() const;
    FString GetArrivalTitle() const;
    void RestartMission();
    void StartNewCampaign();
    bool ResolvePrisoner(AMGRescuePrisoner* Prisoner,AMGPlayerCharacter* Player,bool Harm);
    InventoryRules::AwardResult DiscardTransmitter(AMGPlayerCharacter* Player);
    bool TrySpecialistContact(AMGPlayerCharacter* Player,AActor* Contact,bool bClear);
    unsigned GetRescueClass() const {return Rescue.Class();}
    unsigned GetRescueCount() const {return RescueRank::Count(Rescue.Rescued);}
    FString GetRescueStatusText() const;
    TArray<FString> GetRescueIntelLines() const;
    TArray<FString> GetLateContactIntelLines() const;
    bool IsOpening() const {return bOpeningActive;}
    bool IsOpeningIntro() const {return bOpeningActive&&IntroRemaining>0.f;}
    uint32 GetOpeningProgress() const {return OpeningProgress;}
    bool IsCarOpen(bool Top) const {return ServiceCar.Open(Top);}
    FString GetOpeningIntroText() const;
    uint32 GetUpperProgress() const {return UpperProgress;}
    uint32 GetRoofJourney() const {return RoofJourneyState;}
    uint32 GetDesertSpent()const{return DesertSpent;}
    uint32 GetTankProgress()const{return TankProgress;}
    const AMGTank* GetTank()const;
    int32 GetTankToken()const{return TankToken;}
    bool IsTankEngaged()const;
    bool IsB2Observed(const AMGPlayerCharacter* Player)const;
    unsigned GetWorksProgress() const {return WorksProgress;}
    const B2Drain::Cycle& GetWorksCycle() const {return WorksCycle;}
    bool HasWorksMachine() const;
    FString WorksStatus() const;
    FString ThermalStatus() const;
    FString BradStatus() const;
    bool IsBradActive() const {return BradCycle.Active;}
    unsigned GetBradProgress() const {return BradProgress;}
    unsigned GetDesertTwoProgress() const {return DesertTwoProgress;}
    float GetFloodedAir() const {return float(FloodedBreath.Remaining);}
    bool IsFloodedWet() const {return bFloodedWet;}
    bool HandleDuckShot(AMGPlayerCharacter* Player,AActor* Contact);
    FString DuckStatus() const;
    FString TX55Status() const;
    bool IsTX55Disabled()const{return bTX55Disabled;}
    FString EscapeRehearsalStatus() const;
    const EscapeRehearsal::Run& GetEscapePracticeRun()const{return EscapeRun;}
    bool IsFinalCampaignArea()const{return UsesAuthoredLateCards();}
    bool IsFinalConfrontationActive()const{return FinalFight.Active;}
    bool HandleFinalShot(AMGPlayerCharacter* Player,AActor* Contact);
    FString FinalStatus()const;
    bool IsCampaignCleared()const{return CampaignClear!=0;}
    unsigned GetCampaignClear()const{return CampaignClear;}
    const EscapeRehearsal::Run& GetCampaignEscapeRun()const{return CampaignEscapeRun;}
    FString DuckAimHint(const AActor* Contact) const;
    const AMGFireTrooper* GetFireTrooper() const;
    bool CommitFireTrooperCredit(const AMGFireTrooper* Owner,AMGPlayerCharacter* Player,unsigned Next);
    bool HasB2Admission()const{return bB2Admitted;}
    bool IsB2GateOpen()const{return B2Check.Open;}
    const AMGMachinegunKid* GetMachinegunKid() const;
    const AMGHindD* GetHind() const;
    uint32 GetAnnexProgress() const { return AnnexProgress; }
    const AMGShotmaker* GetAnnexBoss() const;
    bool IsAnnexBossActive() const;
    // Presentation priority only; never changes combat, perception or progression.
    bool HasEncounterPresentationPriority(const FVector& P) const;

private:
    bool bOpeningCampaign=false,bOpeningActive=false,bOpeningRestored=false;
    bool bCheckpointReadOnly=false;
    FString SaveSlot=TEXT("GrayFoxSliceV1");
    Difficulty::Mode CampaignDifficulty=Difficulty::Mode::Normal;
    MissionRecord::State Record;
    LocationIdentity::Arrival LocationArrival;
    LocationIdentity::Id ReadLocationIdentity(const FVector& P) const;
    void TickLocationIdentity(float Dt,const AMGPlayerCharacter* Player);
    RescueRank::State Rescue;
    bool bUnwantedTransmitter=false;
    UPROPERTY(Transient) TArray<AMGRescuePrisoner*> RescuePrisoners;
    void CreateRescuePrisoners(bool OpeningZone);
    bool RescueSiteAvailable(unsigned Id,const AMGPlayerCharacter* Player) const;
    AMGRescuePrisoner* FocusedRescue(const AMGPlayerCharacter* Player) const;
    void RestoreRescueRank(AMGPlayerCharacter* Player) const;
    bool bWadersOwned=false;
    bool bBinocularsOwned=false;
    UPROPERTY(Transient) AStaticMeshActor* ExteriorBinoculars=nullptr;
    bool bSilencerOwned=false;
    bool bCardboardOwned=false;
    UPROPERTY(Transient) AStaticMeshActor* LoftBoxCache=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* OpeningSilencer=nullptr;
    bool bMercenariesDefeated=false;
    float MercenarySaveRetryAt=0.f;
    UPROPERTY(Transient) TArray<class AMGGuardActor*> Mercenaries;
    void CreateMercenaryStore();
    void TickMercenaryStore(AMGPlayerCharacter* Player);
    UPROPERTY(Transient) AStaticMeshActor* ExteriorWaders=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* ExteriorManifest=nullptr;
    void CreateExterior();
    void RefreshExterior();
    int32 FocusedExterior(const AMGPlayerCharacter* Player) const;
    FString ExteriorPrompt(int32 Action) const;
    bool InteractExterior(AMGPlayerCharacter* Player,int32 Action);
    uint32 OpeningProgress=0;
    int32 OpeningAmmo=0,OpeningRations=0;
    float IntroRemaining=0.f;
    UPROPERTY(Transient) ACameraActor* OpeningCamera=nullptr;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> OpeningTargets;
    UPROPERTY(Transient) AStaticMeshActor* OpeningGate1=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* OpeningGate2=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* GasMaskCache=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* GasVentControl=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* GasRationCache=nullptr;
    UPROPERTY(Transient) TArray<UPointLightComponent*> GasLamps;
    float GasExposure=0.f;
    bool bGasWarning=false;
    BellHouse::Lift ServiceCar;
    UPROPERTY(Transient) AStaticMeshActor* CarBase=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* CarBottomDoor=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* CarTopDoor=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* LoftCardDoor=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* YardShutter=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* ReturnDesk=nullptr;
    UPROPERTY(Transient) UPointLightComponent* ReturnLamp=nullptr;
    UPROPERTY(Transient) UPointLightComponent* LowerLandingLamp=nullptr;
    UPROPERTY(Transient) UPointLightComponent* UpperLandingLamp=nullptr;
    enum class EBellUse : uint8 { None, Call, Board, Ride, Busy, Release, Released, Yard, Card, Box };
    void CreateBellHouse();
    void RefreshBellHouse();
    void TickServiceCar(float Dt, AMGPlayerCharacter* Player);
    EBellUse FocusedBellHouse(const AMGPlayerCharacter* Player) const;
    FString BellPrompt(EBellUse Use) const;
    bool InteractBellHouse(AMGPlayerCharacter* Player, EBellUse Use);
    FString BellPhase() const;
    FString BellHint() const;

    void CreateOpeningVentilation();
    void RefreshOpeningVentilation();
    void TickOpeningVentilation(float Dt,AMGPlayerCharacter* Player);
    int32 FocusedVentilation(const AMGPlayerCharacter* Player) const;
    FString VentilationPrompt(int32 Action) const;
    bool InteractVentilation(AMGPlayerCharacter* Player,int32 Action);
    void CreateOpening();
    void RefreshOpening();
    void InitializeOpening(AMGPlayerCharacter* Player);
    void TickOpening(float Dt,AMGPlayerCharacter* Player);
    void FinishOpeningIntro(AMGPlayerCharacter* Player);
    int32 FocusedOpening(const AMGPlayerCharacter* Player) const;
    bool InteractOpening(AMGPlayerCharacter* Player);
    FString OpeningPrompt(const AMGPlayerCharacter* Player) const;
    FString OpeningObjective() const;
    bool SaveOpening(AMGPlayerCharacter* Player,bool Capture=false);
    uint32 UpperProgress=0;
    uint32 RoofJourneyState=0;
    UPROPERTY(Transient) AStaticMeshActor* DetectorCache=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* DeparturePost=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* CourtyardReturn=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* CourtyardCard=nullptr;
    uint32 DesertSpent=0;
    bool bDesertPrevious=false;
    FVector DesertPrevious=FVector::ZeroVector;
    uint32 DesertShown=0;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> DesertMarkers;
    UPROPERTY(Transient) AStaticMeshActor* DesertReserve=nullptr;
    unsigned TankProgress=0;
    bool bSavedGameMines=false;
    int32 SavedGameMineStock=0;
    int32 TankToken=INDEX_NONE;
    bool bTankContactPaid=false,bTankEngaged=false;
    TankGame::Cycle TankCycle;
    UPROPERTY(Transient) AMGTank* Tank=nullptr;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> TankTiles;
    UPROPERTY(Transient) AStaticMeshActor* TankSupply=nullptr;
    unsigned WorksProgress=0;
    unsigned LateContacts=0;
    UPROPERTY(Transient) AStaticMeshActor* InterviewNote=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* ScientistContact=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* EllenContact=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* EllenProxy=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* WestServiceLink=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* EastServiceLink=nullptr;
    void CreateServiceLink(bool East);
    bool TravelServiceLink(AMGPlayerCharacter* Player,bool East);
    void CreateLateScientist();
    void CreateLateEllen();
    LateContact::Action FocusedLateContact(const AMGPlayerCharacter* Player) const;
    FString LateContactPrompt(LateContact::Action Action) const;
    bool InteractLateContact(AMGPlayerCharacter* Player,LateContact::Action Action);
    FString LateContactSummary() const;
    LateContact::Briefing SurveyBriefingState() const;
    FString SurveyBriefingHint() const;
    B2Drain::Cycle WorksCycle;
    bool bSawWorksMachine=false;
    UPROPERTY(Transient) AStaticMeshActor* WorksMachine=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* WorksBlade=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* ScaleDesk=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* LiftDownstairs=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* LiftUpstairs=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* RoofCardBox=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* WorksDoor=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* WorksAntenna=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* LowerCardBox=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* BasementDown=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* BasementUp=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* SecondUp=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* SecondDown=nullptr;
    FireSector::Cycle ThermalCycle;
    unsigned FireTrooperCredits=0;
    Brad::Pair BradCycle;
    unsigned BradProgress=0;
    unsigned LateCardFlags=0;
    UPROPERTY(Transient) AStaticMeshActor* LateCardSeven=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* LateCardEight=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* LateDoorSeven=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* LateDoorEight=nullptr;
    FString LateAccessHint(int Card) const;
    bool UsesAuthoredLateCards() const;
    unsigned ValidLateCards(unsigned Raw) const;
    UPROPERTY(Transient) AStaticMeshActor* BradConsole=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* BradReserve=nullptr;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> BradUnits;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> BradPads;
    UPROPERTY(Transient) TArray<class UTextRenderComponent*> BradLabels;
    void CreateBradArena();
    void CreateDesertTwo();
    void CreateFloodedSector();
    void CreateDuckArena();
    void CreateTX55Survey();
    void CreateEscapeRehearsal();
    void TickEscapeRehearsal(float Dt,AMGPlayerCharacter* Player);
    bool EscapeRehearsalReady() const;
    B2Drain::Use FocusedEscapeRehearsal(const AMGPlayerCharacter* Player) const;
    bool InteractEscapeRehearsal(AMGPlayerCharacter* Player,B2Drain::Use Action);
    unsigned EscapeRehearsalProgress=0;
    unsigned FinalProgress=0;
    unsigned CampaignClear=0;
    EscapeRehearsal::Run CampaignEscapeRun;
    EscapeRehearsal::Confrontation FinalFight;
    UPROPERTY(Transient) AStaticMeshActor* FinalReserveActor=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* FinalOpponentActor=nullptr;
    UPROPERTY(Transient) class UTextRenderComponent* FinalLabel=nullptr;
    bool FinalVisible(const AMGPlayerCharacter* Player)const;
    void RefreshFinal();
    EscapeRehearsal::Run EscapeRun;
    UPROPERTY(Transient) AStaticMeshActor* EscapeStartStation=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* EscapeNorthStation=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* EscapeSouthStation=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* EscapeFinishStation=nullptr;
    void TickTX55(float Dt,AMGPlayerCharacter* Player);
    void RefreshTX55();
    bool TX55Ready() const;
    B2Drain::Use FocusedTX55(const AMGPlayerCharacter* Player) const;
    bool InteractTX55(AMGPlayerCharacter* Player,B2Drain::Use Action);
    unsigned TX55Progress=0;
    bool bTX55Disabled=false;
    UPROPERTY(Transient) TArray<UPointLightComponent*> TX55CoreLights;
    TX55::Cycle TX55Cycle;
    UPROPERTY(Transient) AStaticMeshActor* TX55Chart=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* TX55Core=nullptr;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> TX55Stations;
    UPROPERTY(Transient) TArray<class UTextRenderComponent*> TX55Labels;
    void TickDuck(float Dt,AMGPlayerCharacter* Player);
    void RefreshDuck();
    bool DuckReady() const;
    B2Drain::Use FocusedDuck(const AMGPlayerCharacter* Player) const;
    bool InteractDuck(AMGPlayerCharacter* Player,B2Drain::Use Action);
    unsigned DuckProgress=0;
    Duck::Trial DuckTrial;
    UPROPERTY(Transient) AStaticMeshActor* DuckConsole=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* DuckReserve=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* DuckOpponent=nullptr;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> DuckHostages;
    UPROPERTY(Transient) class UTextRenderComponent* DuckLabel=nullptr;
    void TickFlooded(float Dt,AMGPlayerCharacter* Player);
    bool FloodedReady() const;
    B2Drain::Use FocusedFlooded(const AMGPlayerCharacter* Player) const;
    bool InteractFlooded(AMGPlayerCharacter* Player,B2Drain::Use Action);
    unsigned FloodedProgress=0;
    Flooded::Breath FloodedBreath;
    bool bFloodedWet=false;
    UPROPERTY(Transient) AStaticMeshActor* FloodedGear=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* FloodedRefuge=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* FloodedExit=nullptr;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> FloodedPads;
    UPROPERTY(Transient) TArray<class UTextRenderComponent*> FloodedLabels;
    unsigned DesertTwoProgress=0;
    UPROPERTY(Transient) AStaticMeshActor* SurveyCompassCache=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* SurveyNorthPost=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* SurveySouthPost=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* SurveyThresholdPost=nullptr;
    B2Drain::Use FocusedDesertTwo(const AMGPlayerCharacter* Player) const;
    bool InteractDesertTwo(AMGPlayerCharacter* Player,B2Drain::Use Action);
    TArray<FString> DesertTwoNotes() const;
    void TickBrad(float Dt,AMGPlayerCharacter* Player);
    void RefreshBrad();
    bool BradReady() const;
    bool BradVisible(const AMGPlayerCharacter* Player,unsigned Unit) const;
    bool InteractBrad(AMGPlayerCharacter* Player,bool Reserve);
    bool TryBradContact(AMGPlayerCharacter* Player,AActor* Contact,bool Clear);
    UPROPERTY(Transient) AStaticMeshActor* HeatVent=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* FireTrialConsole=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* FireReserveConsole=nullptr;
    UPROPERTY(Transient) AMGFireTrooper* FireTrooperActor=nullptr;
    UPROPERTY(Transient) TArray<AStaticMeshActor*> HeatPads;
    UPROPERTY(Transient) TArray<class UTextRenderComponent*> HeatLabels;
    bool ThermalReady() const;
    void CreateThermalApproach();
    void TickThermalApproach(float Dt,AMGPlayerCharacter* Player);
    void RefreshThermalLabels();
    void CreateDrainage();
    void RefreshDrainage();
    void TickDrainage(float Dt,AMGPlayerCharacter* Player);
    B2Drain::Use FocusedDrainage(const AMGPlayerCharacter* Player)const;
    FString DrainagePrompt(B2Drain::Use Action)const;
    bool InteractDrainage(AMGPlayerCharacter* Player,B2Drain::Use Action);
    bool TravelWorksLift(AMGPlayerCharacter* Player,unsigned Next);
    bool bB2Admitted=false;
    B2Entry::Check B2Check;
    UPROPERTY(Transient) AStaticMeshActor* B2Gate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* B2Clerk=nullptr;
    void CreateB2Entry();
    void TickB2Entry(float Dt,AMGPlayerCharacter* Player);
    bool FocusedB2Entry(const AMGPlayerCharacter* Player)const;
    bool B2Eligible(const AMGPlayerCharacter* Player)const;
    bool InteractB2Entry(AMGPlayerCharacter* Player);
    FString B2Prompt(const AMGPlayerCharacter* Player)const;
    void CreateTankArena();
    void TickTank(float Dt,AMGPlayerCharacter* Player);
    int32 FocusedTank(const AMGPlayerCharacter* Player)const;
    FString TankPrompt(int32 Action)const;
    bool InteractTank(AMGPlayerCharacter* Player,int32 Action);
    void CreateDesert();
    void TickDesert(AMGPlayerCharacter* Player);
    bool FocusedDesert(const AMGPlayerCharacter* Player)const;
    bool InteractDesert(AMGPlayerCharacter* Player);
    void CreateRoofJourney();
    void RefreshRoofJourney();
    bool InteractRoofJourney(AMGPlayerCharacter* Player,int32 Action);
    int32 FocusedRoofJourney(const AMGPlayerCharacter* Player) const;
    FString RoofJourneyPrompt(int32 Action) const;
    bool TransferRoofJourney(AMGPlayerCharacter* Player,bool ToCourt);
    int32 SavedSmgAmmo=0;
    bool bLauncherOwned=false;
    int32 SavedLauncherAmmo=0;
    UPROPERTY(Transient) AStaticMeshActor* LauncherCache=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* LauncherReserve=nullptr;
    bool bHindDefeated=false;
    uint32 HindCredits=0;
    UPROPERTY(Transient) AMGHindD* Hind=nullptr;
    void CreateSpecialistStore();
    void RefreshSpecialistStore();
    bool InteractSpecialistStore(AMGPlayerCharacter* Player,bool Refill);
    FName SavedWeaponId=NAME_None;
    FName SavedItemId=NAME_None;
    UPROPERTY(Transient) AStaticMeshActor* UpperSmg=nullptr;
    float UpperHazardCooldown=0.f,UpperBeamAlert=0.f;
    FVector UpperPrevious=FVector::ZeroVector;
    bool bUpperPrevious=false;
    double UtilityClock=0.;
    Utility::Exposure UtilityExposure;
    UPROPERTY(Transient) class UTextRenderComponent* UtilityStatus=nullptr;
    UPROPERTY(Transient) class AMGGuardActor* UtilityPatrol=nullptr;
    void CreateUtilityPassage();
    void RefreshUtilityPassage();
    UPROPERTY(Transient) AStaticMeshActor* UpperEntry=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperArenaGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperExitGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperBlast=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperInfrared=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperPower=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperReserve=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperChute=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperHazard=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* UpperBeam=nullptr;
    UPROPERTY(Transient) AMGMachinegunKid* UpperBoss=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* SocialGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* SocialReserve=nullptr;
    UPROPERTY(Transient) class AMGGuardActor* SocialSentry=nullptr;
    void CreateSocialPost();
    void RefreshSocialPost();
    void TickSocialPost(float Dt,AMGPlayerCharacter* Player);
    bool SocialEligible(const AMGPlayerCharacter* Player) const;
    bool InteractSocialPost(AMGPlayerCharacter* Player);
    SocialStealth::Inspection SocialInspection;
    UPROPERTY(Transient) AStaticMeshActor* RoofBridgeGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* RoofShelterGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* RoofReserve=nullptr;
    UPROPERTY(Transient) class UTextRenderComponent* RoofWindSign=nullptr;
    UPROPERTY(Transient) class UTextRenderComponent* RoofWindReturnSign=nullptr;
    Utility::Exposure RoofExposure;
    Roof::Wind PreviousRoofWind;
    bool bRoofExposed=false,bRoofSignsOpen=false;
    void CreateRoof();
    void RefreshRoof();
    void TickRoof(float Dt,AMGPlayerCharacter* Player);
    void CreateUpperWing();
    void RefreshUpperWing();
    void TickUpperWing(float Dt,AMGPlayerCharacter* Player);
    int32 FocusedUpper(const AMGPlayerCharacter* Player) const;
    FString UpperPrompt(int32 Action) const;
    bool InteractUpper(AMGPlayerCharacter* Player,int32 Action);
    bool CommitUpper(uint32 Bit,AMGPlayerCharacter* Player);
    FString UpperObjective() const;
    uint32 AnnexProgress=0;
    InventoryRules::CheckpointRetry VictorySave;
    int32 SavedAnnexAmmo=8, SavedAnnexRations=1, SavedChaff=2;
    UPROPERTY(Transient) TArray<AMGSecurityCamera*> AnnexCameras;
    bool CameraHoldsAccess(int32 Index) const;
    UPROPERTY(Transient) AStaticMeshActor* AnnexEntry=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexArmoury=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexArenaGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexVictoryGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexCardGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexCard=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexCharge=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexPanel=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexUniform=nullptr;
    UPROPERTY(Transient) AMGShotmaker* AnnexBoss=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexLandingGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexLandingReserve=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* AnnexLandingBrief=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* KennelDirectory=nullptr;
    UPROPERTY(Transient) class AMGGuardDog* KennelDog=nullptr;
    void CreateKennel();
    UPROPERTY(Transient) AStaticMeshActor* BasementWestGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* BasementEastGate=nullptr;
    UPROPERTY(Transient) AStaticMeshActor* BasementDirectory=nullptr;
    void CreateBasementReturn();
    void RefreshBasementReturn();
    AStaticMeshActor* CreateNumberedDoor(const FVector& At,const FVector& Scale,int32 Card,bool bAddSigns=true);
    void CreateAnnex();
    void RefreshAnnex();
    int32 FocusedAnnex(const AMGPlayerCharacter* Player) const;
    bool InteractAnnex(AMGPlayerCharacter* Player,int32 Action);
    bool CommitAnnex(uint32 Bit,AMGPlayerCharacter* Player);
    void TickVictoryCheckpoint(float Dt,AMGPlayerCharacter* Player);
    bool UseReserve(AMGPlayerCharacter* Player,const TCHAR* Label);
    FString AnnexPrompt(int32 Action) const;
    UPROPERTY(Transient)
    UStaticMesh* BlockMesh = nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* WeakWall = nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* EscapeWall = nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* FoxProxy = nullptr;
    UPROPERTY(Transient)
    TArray<AStaticMeshActor*> Stations;
    UPROPERTY(Transient)
    TMap<uint32,AStaticMeshActor*> Shutters;
    uint32 ServiceFlags = 0;
    FVector CurrentLocation = FVector::ZeroVector;
    void RefreshService();
    int32 FocusedStation(const AMGPlayerCharacter* Player) const;
    InventoryRules::CheckpointRetry ArrivalSave;
    bool CommitService(uint32 Next,AMGPlayerCharacter* Player,bool bConnect=false);

    UPROPERTY(Transient)
    AStaticMeshActor* DocketDesk=nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* TagLocker=nullptr;
    UPROPERTY(Transient)
    UPointLightComponent* ExitGlow=nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* Switchboard=nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* GalleryWest=nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* GalleryEast=nullptr;
    UPROPERTY(Transient)
    UPointLightComponent* LineLamp=nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* UniformLocker=nullptr;
    UPROPERTY(Transient)
    AStaticMeshActor* UniformKit=nullptr;
    bool bSavedMaintenance=false;
    uint8 SavedUniform=0;
    bool bCrewLine=false;
    bool bCopiedSeal=false;
    bool bHeardTape=false;
    enum class EOptionalItem : uint8 { None, Seal, Tag, Line, WestDoor, EastDoor, Uniform };
    EOptionalItem FocusedItem(const AMGPlayerCharacter* Player) const;
    uint32 TransferOutcome = 0;
    uint32 Flags = 0;
    bool bPlayerInitialised = false;
    bool bHasLoadedSave = false;
    bool bReturningFromTransfer = false;
    float TransferReturnHealth=100.f;
    bool bUnderAlert = false;
    float RescueSeconds = 0.f;
    float ElapsedSinceBeat = 0.f;
    // Hints are offered when exploration stalls, not simply after entering a room.
    float SecondsSinceExploration = 0.f;
    FVector LastObservedPlayerLocation = FVector::ZeroVector;
    FRotator LastObservedViewRotation = FRotator::ZeroRotator;
    bool bHasObservedPlayer = false;
    float DialogueTimeRemaining = 0.f;
    FVector SavedPosition = FVector::ZeroVector;
    FString Dialogue;

    AStaticMeshActor* SpawnBlock(FName Tag, const FVector& Centre,
                                  const FVector& Scale, bool bBlockMovement);
    void CreateGreybox();
    void SpawnPerimeterGuards();
    void InitializePlayerIfReady();
    bool ApplyAction(uint32 Action, AMGPlayerCharacter* Player);
    void RestoreVisualState();
    bool SaveProgress(AMGPlayerCharacter* Player,float ProjectedHealth=-1.f);
    bool CanReach(const AMGPlayerCharacter* Player, const AActor* Target,
                  float MaxDistanceCm) const;
    uint32 GetPacingPhase() const;
    uint32 GetHintLevel() const;
    void UpdateGuardAlert();
};
