#include "MGGrayFoxMission.h"
#include "MGRescuePrisoner.h"
#include "MGFoundry.h"
#include "FirstActLookdev.h"
#include "Tideworks.h"
#include "FreightRules.h"
#include "RescueRounds.h"
#include "MaintenanceGallery.h"
#include "Components/PointLightComponent.h"
#include "FoundrySuit.h"

#include "MGGuardActor.h"
#include "MGGuardDog.h"
#include "MGAnnexRules.h"
#include "MGOpeningRules.h"
#include "MGKeycardRules.h"
#include "MGExteriorRules.h"
#include "MGVentilationRules.h"
#include "MGUpperWingRules.h"
#include "MGShotmaker.h"
#include "MGSecurityCamera.h"
#include "MGEquipmentComponent.h"
#include "MGSpecialistRules.h"
#include "MGFireTrooperRules.h"
#include "MGCommandRules.h"
#include "MGHindD.h"
#include "MGTank.h"
#include "MGCodecExpansion.h"
#include "MGGrayFoxSaveGame.h"
#include "MGCheckpointSlots.h"
#include "MGLateCampaignIntegration.h"
#include "MGPlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "mg_legacy_core.h"

namespace
{
    // Wall and floor positions are illustrative 3D blockout, not original 2D coordinates.
    const FVector CellStart(-950.f, 0.f, -11.f);


    uint32 FallbackStep(uint32 Flags, uint32 Action)
    {
        // Mirror the Rust transaction, fail closed on skipped or repeated steps.
        const uint32 Known = 63u;
        if (Flags & ~Known) return Flags;
        if (Action == MG_FOX_CAPTURE && !(Flags & MG_FOX_CAPTURED))
            return Flags | MG_FOX_CAPTURED | MG_FOX_CONFISCATED;
        if (Action == MG_FOX_BREACH_FIRST_WALL
            && (Flags & MG_FOX_CAPTURED) && !(Flags & MG_FOX_FIRST_WALL_BREACHED))
            return Flags | MG_FOX_FIRST_WALL_BREACHED;
        if (Action == MG_FOX_RESCUE
            && (Flags & MG_FOX_FIRST_WALL_BREACHED) && !(Flags & MG_FOX_RESCUED))
            return Flags | MG_FOX_RESCUED;
        if (Action == MG_FOX_BREACH_EXIT_WALL
            && (Flags & MG_FOX_RESCUED) && !(Flags & MG_FOX_EXIT_WALL_BREACHED))
            return Flags | MG_FOX_EXIT_WALL_BREACHED;
        if (Action == MG_FOX_ESCAPE
            && (Flags & MG_FOX_EXIT_WALL_BREACHED) && !(Flags & MG_FOX_LEFT_PRISON))
            return Flags | MG_FOX_LEFT_PRISON;
        return Flags;
    }
}

AMGGrayFoxMission::AMGGrayFoxMission()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) BlockMesh = Cube.Object;
}

AStaticMeshActor* AMGGrayFoxMission::SpawnBlock(
    FName Tag, const FVector& Centre, const FVector& Scale, bool bBlockMovement)
{
    if (!GetWorld() || !BlockMesh) return nullptr;
    AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Centre, FRotator::ZeroRotator);
    if (!Actor) return nullptr;
    Actor->Tags.Add(Tag);
    // Breakable mission geometry must remain an interaction, never automatic cover.
    if (Tag.ToString().StartsWith(TEXT("WeakWall_")))
        Actor->Tags.Add(TEXT("MG_Breachable"));
    UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(BlockMesh);
    // Optional acoustics metadata on greybox walls; independently replaceable by artists.
    if (Tag.ToString().Contains(TEXT("Boundary")) || Tag == FName(TEXT("Divider")) ||
        Tag==TEXT("B2DrainDeck")||Tag==TEXT("B2RoofDeck")||Tag==TEXT("B2BasementDeck")||
        Tag==TEXT("ServiceTread")||Tag==TEXT("LiftPlatform")||Tag==TEXT("TruckCab"))
        Mesh->ComponentTags.Add(TEXT("MG_Surface_Metal"));
    else if (Tag == FName(TEXT("Bed")))
        Mesh->ComponentTags.Add(TEXT("MG_Surface_Wood"));
    Mesh->SetWorldScale3D(Scale);
    Mesh->SetCollisionProfileName(bBlockMovement ? TEXT("BlockAll") : TEXT("NoCollision"));
    MGFoundry::DressBlock(Mesh, Tag);
    return Actor;
}

void AMGGrayFoxMission::CreateGreybox()
{
    // Unreal's basic cube is 100cm at scale 1. Floor top is -100cm.
    // Three functional areas: prison cell, Fox cell, guarded escape corridor.
    SpawnBlock(TEXT("Floor"), FVector(75.f, 0.f, -150.f), FVector(26.5f, 10.f, 1.f), true);
    SpawnBlock(TEXT("NorthBoundary"), FVector(75.f, 500.f, 90.f), FVector(26.5f, 0.4f, 3.8f), true);
    SpawnBlock(TEXT("SouthBoundary"), FVector(75.f, -500.f, 90.f), FVector(26.5f, 0.4f, 3.8f), true);
    SpawnBlock(TEXT("WestBoundary"), FVector(-1250.f, 0.f, 90.f), FVector(0.4f, 10.f, 3.8f), true);
    SpawnBlock(TEXT("AnnexFloor"), FVector(3500.f,0.f,-150.f), FVector(42.f,24.f,1.f),true);

    for (const float X : {-300.f, 470.f, 1400.f})
    {
        SpawnBlock(TEXT("Divider"), FVector(X, -322.5f, 90.f), FVector(0.4f, 3.55f, 3.8f), true);
        SpawnBlock(TEXT("Divider"), FVector(X, 322.5f, 90.f), FVector(0.4f, 3.55f, 3.8f), true);
    }
    WeakWall = SpawnBlock(TEXT("WeakWall_A"), FVector(-300.f, 0.f, 90.f),
                          FVector(0.4f, 2.9f, 3.8f), true);
    EscapeWall = SpawnBlock(TEXT("WeakWall_B"), FVector(470.f, 0.f, 90.f),
                            FVector(0.4f, 2.9f, 3.8f), true);
    // Restrained 3D blockout: not a claim about exact 1995 room measurements.
    FoxProxy = SpawnBlock(TEXT("GrayFoxProxy"), FVector(130.f, 0.f, -11.f),
                          FVector(0.5f, 0.5f, 1.78f), false);
    // Proxy is visible, not an actual authored character rig or animation.
    SpawnBlock(TEXT("Bed"), FVector(-900.f, 240.f, -62.f),
               FVector(1.8f, 0.9f, 0.75f), true);
    SpawnBlock(TEXT("Bed"), FVector(110.f, 240.f, -62.f),
               FVector(1.8f, 0.9f, 0.75f), true);
    SpawnBlock(TEXT("AnnexBlock"),FVector(3880,-1550,-150),FVector(30,7,1),true);
    for(const auto& B:Gallery::Walls){
        const bool bLocker=Gallery::IsCabinet(B);
        auto* Part=SpawnBlock(bLocker?TEXT("UniformLocker"):TEXT("AnnexBlock"),FVector(B.X,B.Y,B.H*.5-100),FVector(B.W,B.D,B.H)*.01,true);
        if(bLocker){
            UniformLocker=Part;
            UniformKit=SpawnBlock(TEXT("UniformKit"),FVector(B.X,B.Y+96,59),FVector(.76,.09,.24),false);
        }
        if(B.X==Gallery::Desk.X && B.Y==Gallery::Desk.Y)Switchboard=Part;
    }
    auto AddDoor=[this](const Tideworks::Rect& D){
        auto* A=SpawnBlock(TEXT("Shutter"),FVector(D.X,D.Y,90),FVector(.4,2.8,3.8),true);
        if(A)A->SetActorRotation(FRotator(0,90,0));
        return A;
    };
    GalleryWest=AddDoor(Gallery::Doors[0]);
    GalleryEast=AddDoor(Gallery::Doors[1]);
    LineLamp=NewObject<UPointLightComponent>(this);
    LineLamp->SetWorldLocation(FVector(3810,-1740,116));
    LineLamp->SetIntensityUnits(ELightUnits::Lumens);
    LineLamp->SetLightColor(FLinearColor(.14f,1.f,.65f));
    LineLamp->SetAttenuationRadius(258);
    LineLamp->SetCastShadows(false);
    LineLamp->SetIntensity(0);
    LineLamp->RegisterComponent();
    for (const auto& B : Tideworks::Blocks)
    {
        if(Gallery::Replaced(B))continue;
        if(B.X==5600 && B.Y==0){
            for(int Side:{-1,1})
                SpawnBlock(TEXT("Annex3Structure"),FVector(5600,Side*700,90),FVector(.4,10,3.8),true);
            continue;
        }
        auto* Block = SpawnBlock(B.Gate ? TEXT("Shutter") : TEXT("AnnexBlock"),
            FVector(B.X,B.Y,B.H*.5-100),FVector(B.W,B.D,B.H)*.01,true);
        if (B.X==Tideworks::DocketDesk.X && B.Y==Tideworks::DocketDesk.Y)DocketDesk=Block;
        if (Block && B.X==Tideworks::TagLocker.X && B.Y==Tideworks::TagLocker.Y){
            // The room owns the permanent cabinet. Only the spare slip is
            // attached to the existing, hidden interaction proxy.
            TagLocker=Block;
            MGFoundry::DressBlock(Block->GetStaticMeshComponent(),TEXT("SpareTag"));
        }
        if (B.Gate && Block)
        {
            Block->Tags.Add(TEXT("MG_Breachable"));
            Shutters.Add(B.Gate,Block);
        }
    }
    ExitGlow=NewObject<UPointLightComponent>(this);
    ExitGlow->SetWorldLocation(FVector(387,-72,67));
    ExitGlow->SetIntensityUnits(ELightUnits::Lumens);
    ExitGlow->SetIntensity(0);
    ExitGlow->SetLightColor(FLinearColor(.25f,.85f,1.f));
    ExitGlow->SetAttenuationRadius(292);
    ExitGlow->SetCastShadows(false);
    ExitGlow->RegisterComponent();
    Stations.SetNumZeroed(UE_ARRAY_COUNT(Tideworks::Controls));
    CreateAnnex();
}

static void SyncSpareTag(AStaticMeshActor* Rack,uint32 Mission,uint32 Service)
{
    if(IsValid(Rack))
        Rack->GetStaticMeshComponent()->SetHiddenInGame(!RescueRounds::CanTakeTag(Mission,Service),true);
}

void AMGGrayFoxMission::RefreshService()
{
    SyncSpareTag(TagLocker,Flags,ServiceFlags);
    if(IsValid(GalleryWest)&&Gallery::West(ServiceFlags)){GalleryWest->Destroy();GalleryWest=nullptr;}
    if(IsValid(GalleryEast)&&Gallery::East(ServiceFlags,bCrewLine)){GalleryEast->Destroy();GalleryEast=nullptr;}
    if(LineLamp)LineLamp->SetIntensity(FirstActLookdev::CrewLight(bCrewLine));
    for (auto& Pair : Shutters)
        if ((Pair.Key & ServiceFlags) && IsValid(Pair.Value))
        {
            Pair.Value->Destroy();
            Pair.Value = nullptr;
        }
    for (int32 I=0; I<Stations.Num(); ++I)
    {
        const auto& C=Tideworks::Controls[I];
        const bool Used=(ServiceFlags & C.Bit)!=0 || (!C.Bit && (Flags & MG_FOX_LEFT_PRISON));
        if (IsValid(Stations[I]))
        {
            if (Stations[I]->ActorHasTag(TEXT("Spent"))==Used) continue;
            Stations[I]->Destroy();
        }
        auto* A=SpawnBlock(TEXT("Station"),FVector(C.X,C.Y,-38),FVector(.5,.5,1.24),true);
        Stations[I]=A;
        if (!A) continue;
        A->Tags.Add(TEXT("MG_Breachable"));
        if (Used) A->Tags.Add(TEXT("Spent"));
        MGFoundry::DressConsole(A->GetStaticMeshComponent(),C.Marks,Used);
    }
}

int32 AMGGrayFoxMission::FocusedStation(const AMGPlayerCharacter* Player) const
{
    if (!Player || !bPlayerInitialised) return INDEX_NONE;
    for (int32 I=0; I<Stations.Num(); ++I)
    {
        const auto Bit=Tideworks::Controls[I].Bit;
        if (!(ServiceFlags & Bit) && CanReach(Player,Stations[I],Bit?175.f:210.f)) return I;
    }
    return INDEX_NONE;
}

AMGGrayFoxMission::EOptionalItem AMGGrayFoxMission::FocusedItem(const AMGPlayerCharacter* Player) const
{
    if(Flags&MG_FOX_EXIT_WALL_BREACHED){
        if(Gallery::West(ServiceFlags) && Gallery::Inside(Player->GetActorLocation().X,Player->GetActorLocation().Y) &&
           !Player->HasMaintenanceUniform() && CanReach(Player,UniformLocker,180.f))return EOptionalItem::Uniform;
        if(!bCrewLine && Gallery::West(ServiceFlags) && CanReach(Player,Switchboard,174.f))return EOptionalItem::Line;
        if(CanReach(Player,GalleryWest,186.f))return EOptionalItem::WestDoor;
        if(CanReach(Player,GalleryEast,186.f))return EOptionalItem::EastDoor;
    }
    if(RescueRounds::CanReadSeal(Flags,bCopiedSeal)&&CanReach(Player,DocketDesk,176.f))return EOptionalItem::Seal;
    if(RescueRounds::CanTakeTag(Flags,ServiceFlags)&&CanReach(Player,TagLocker,152.f))return EOptionalItem::Tag;
    return EOptionalItem::None;
}

FString AMGGrayFoxMission::InteractionPrompt(const AMGPlayerCharacter* Player) const
{
    if (!Player || !bPlayerInitialised) return FString();
    if(bOpeningActive&&IsOpeningIntro())return OpeningPrompt(Player);
    if(FocusedRescue(Player))return TEXT("E / X   Rescue prisoner / optional intelligence");
    if(bOpeningActive)return OpeningPrompt(Player);
    if(const auto A=FocusedLateContact(Player);A!=LateContact::Action::None)return LateContactPrompt(A);
    if(const auto Action=FocusedDrainage(Player);Action!=B2Drain::Use::None)return DrainagePrompt(Action);
    if(FocusedB2Entry(Player))return B2Prompt(Player);
    if(const int32 T=FocusedTank(Player);T!=INDEX_NONE)return TankPrompt(T);
    if(FocusedDesert(Player))return TEXT("E / X   Check lorry ammunition");
    const int32 JourneyAction=FocusedRoofJourney(Player);
    if(JourneyAction!=INDEX_NONE)return RoofJourneyPrompt(JourneyAction);
    const int32 UpperAction=FocusedUpper(Player);
    if(UpperAction!=INDEX_NONE)return UpperPrompt(UpperAction);
    const int32 AnnexAction=FocusedAnnex(Player);
    if(AnnexAction!=INDEX_NONE)return AnnexPrompt(AnnexAction);
    if ((Flags & MG_FOX_LEFT_PRISON) && FocusedStation(Player)==int32(UE_ARRAY_COUNT(Tideworks::Controls))-1){
        if(VictorySave.Pending())return TEXT("Transfer 047 awaits the victory checkpoint.");
        return TransferOutcome?TEXT("E / X   Replay Transfer 047 as Vale"):TEXT("E / X   Investigate Transfer 047 as Vale (optional)");
    }
    const auto Item=FocusedItem(Player);
    if(Item==EOptionalItem::Line)return (ServiceFlags&Tideworks::Record)?TEXT("E / X   Ask the crew to hold the cab"):TEXT("E / X   Connect the crew line and open the passage");
    if(Item==EOptionalItem::WestDoor)return TEXT("Maintenance gallery   /   Tag III or quay record required");
    if(Item==EOptionalItem::EastDoor)return Gallery::Inside(CurrentLocation.X,CurrentLocation.Y)
        ?TEXT("Connect the reels at the gallery switchboard"):TEXT("Recover the quay record to open this passage");
    if(Item==EOptionalItem::Uniform)return TEXT("E / X   Inspect crew issue locker");
    if(Item==EOptionalItem::Seal)return TEXT("E / X   Copy seal 047 (optional)");
    if(Item==EOptionalItem::Tag)return TEXT("E / X   Take spare tag for centre shutter III");
    if (!(Flags & MG_FOX_FIRST_WALL_BREACHED) && CanReach(Player,WeakWall,240.f))
        return TEXT("E / X   Inspect the seam");
    if ((Flags & MG_FOX_FIRST_WALL_BREACHED) && !(Flags & MG_FOX_RESCUED) && CanReach(Player,FoxProxy,210.f))
        return TEXT("E / X   Speak to the prisoner");
    if ((Flags & MG_FOX_RESCUED) && !(Flags & MG_FOX_EXIT_WALL_BREACHED) && CanReach(Player,EscapeWall,240.f))
        return TEXT("E / X   Open the second panel");
    const int32 Index=FocusedStation(Player);
    if (Index==INDEX_NONE) return FString();
    const auto& Station=Tideworks::Controls[Index];
    if(!Tideworks::CanUse(ServiceFlags,Station))return FString(UTF8_TO_TCHAR(Station.Denied));
    if(Station.Bit==Tideworks::Record && bCopiedSeal)return TEXT("E / X   Compare 047 with the desk copy");
    if(Station.Bit==Tideworks::Tag)return TEXT("E / X   Tag III   /   Gallery, centre route and caller");
    return FString(TEXT("E / X   ")) + UTF8_TO_TCHAR(Station.Label);
}

bool AMGGrayFoxMission::CommitService(uint32 Next,AMGPlayerCharacter* Player,bool bConnect)
{
    if(!Player||!Gallery::CommitProgress(ServiceFlags,bCrewLine,Next,bConnect,[&]{return SaveProgress(Player);}))
        return false;
    ElapsedSinceBeat=SecondsSinceExploration=0.f;
    RefreshService();
    return true;
}

void AMGGrayFoxMission::SpawnPerimeterGuards()
{
    if(!GetWorld())return;
    for(int32 I=0;I<RescueRounds::Count;++I){
        const auto& Start=RescueRounds::Rounds[I].Stops[0];
        if(auto* Worker=GetWorld()->SpawnActor<AMGGuardActor>(FVector(Start.X,Start.Y,-11),FRotator(0,Start.Yaw,0)))
            Worker->AssignRound(I);
    }
}

void AMGGrayFoxMission::BeginPlay()
{
    Super::BeginPlay();
    const bool Practice=CheckpointSlots::IsPractice(GetWorld());
    SaveSlot=CheckpointSlots::Name(Practice);
    const bool ForceOpening=!Practice&&GetWorld()->URL.HasOption(TEXT("NewCampaign"));
    const FString ModeOption=GetWorld()->URL.GetOption(TEXT("Difficulty="),TEXT("1"));
    CampaignDifficulty=Practice?Difficulty::Mode::Normal:Difficulty::Decode(ModeOption==TEXT("0")?0:ModeOption==TEXT("2")?2:1);
    const bool HasSave=UGameplayStatics::DoesSaveGameExist(SaveSlot,0);
    UMGGrayFoxSaveGame* Existing=Cast<UMGGrayFoxSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlot,0));
    if(ForceOpening&&HasSave){
        const FString Backup=TEXT("GrayFoxBackup_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
        TArray<uint8> Original,ReadBack;
        if(!UGameplayStatics::LoadDataFromSlot(Original,SaveSlot,0)||Original.IsEmpty()||
            !UGameplayStatics::SaveDataToSlot(Original,Backup,0)||
            !UGameplayStatics::LoadDataFromSlot(ReadBack,Backup,0)||ReadBack!=Original){
            bCheckpointReadOnly=true;
            UE_LOG(LogTemp,Error,TEXT("New campaign aborted: checkpoint backup not verified"));
            UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("Title?BackupFailed"));
            return;
        }
    }
    if(Existing&&!ForceOpening){
        const UMGGrayFoxSaveGame* Save=Existing;
        CampaignDifficulty=Practice?Difficulty::Mode::Normal:Difficulty::Decode(Save->CampaignDifficulty);
        // Reject unknown bits and structurally impossible checkpoints.
        const uint32 F = Save->MissionFlags;
        const bool bValid = (F & ~63u) == 0
            && (!(F & MG_FOX_CAPTURED) || (F & MG_FOX_CONFISCATED))
            && (!(F & MG_FOX_FIRST_WALL_BREACHED) || (F & MG_FOX_CAPTURED))
            && (!(F & MG_FOX_RESCUED) || (F & MG_FOX_FIRST_WALL_BREACHED))
            && (!(F & MG_FOX_EXIT_WALL_BREACHED) || (F & MG_FOX_RESCUED))
            && (!(F & MG_FOX_LEFT_PRISON) || (F & MG_FOX_EXIT_WALL_BREACHED));
        // Never trust legacy coordinates after a layout change. Completed
        // v1 saves stay complete. All other saves resume at a legal anchor.
        const bool Legacy=Save->SchemaVersion==1;
        const auto OpeningStock=Save->ReadOpeningStock();
        const auto FieldStock=Save->ReadFieldStock();
        const uint32 R=Legacy ? ((F & MG_FOX_LEFT_PRISON) ?
            uint32(Tideworks::Intake|Tideworks::Relay|Tideworks::Quay) : 0u) : Save->ServiceFlags;
        if(!ForceOpening&&!Legacy&&Save->SchemaVersion==2){
            const bool OpeningProvenance=Save->bOpeningCampaign&&Opening::Valid(Save->OpeningProgress)&&
                ((F==0&&R==0&&Save->AnnexProgress==0&&Save->UpperProgress==0)||
                 (bValid&&(F&MG_FOX_CAPTURED)&&Opening::CanCapture(Save->OpeningProgress)));
            const bool UpperUnlocked=bValid&&(F&MG_FOX_LEFT_PRISON)&&Tideworks::Valid(R)&&(R&Tideworks::Quay)&&
                Annex3::LandingOpen(Save->AnnexProgress);
            // Reconstruct late eligibility before rank-dependent stock clamps.
            // Use the same progression predicates as the subsequent world load.
            const bool LateUpper=UpperUnlocked&&UpperWing::Valid(Save->UpperProgress);
            const unsigned Roof=RoofJourney::Restore(Save->RoofJourneyState,LateUpper&&UpperWing::RoofReady(Save->UpperProgress),UpperWing::Has(Save->UpperProgress,UpperWing::Parachute));
            const bool Landed=RoofJourney::Has(Roof,RoofJourney::Landed);
            const bool Admitted=LateUpper&&B2Entry::ValidAdmission(Landed,
                TankGame::RestoreProgress(Landed,Landed&&Save->bGameMinesOwned,Save->TankProgress)>=TankGame::Goals,
                Annex3::Has(Save->AnnexProgress,Annex3::Uniform),Save->bB2Admitted);
            const unsigned Works=B2Drain::Restore(Save->B2Works,Admitted,RoofJourney::Has(Roof,RoofJourney::AtCourt));
            // Late card ownership is independently reconstructed before rank;
            // specialist ownership does not depend on its rank-bounded stock.
            const bool Six=B2Drain::Has(Works,B2Drain::Six);
            const unsigned Pair=Brad::Restore(Save->BradProgress,Admitted&&Six&&
                UpperWing::Has(Save->UpperProgress,UpperWing::KidDefeated)&&Save->bLauncherOwned);
            const unsigned Detention=Duck::Restore(Save->DuckProgress,Admitted,Works);
            const unsigned LateCards=Keycards::LateMask(Save->LateCardFlags,OpeningProvenance&&Admitted&&!Practice,
                Six,Brad::Done(Pair),Duck::Has(Detention,Duck::Victory)&&Duck::Has(Detention,Duck::RescueA)&&Duck::Has(Detention,Duck::RescueB));
            Rescue=RescueRank::Restore(Save->RescuedPrisoners,Save->HarmedPrisoners,
                RescueRank::AllowedMask(OpeningProvenance,UpperUnlocked,Admitted&&!Practice,
                    B2Drain::Has(Works,B2Drain::Card),Six,Keycards::Owns(LateCards,7),Keycards::Owns(LateCards,8)));
        }
        if(!Legacy&&Save->SchemaVersion==2&&Save->bOpeningCampaign&&Opening::Valid(Save->OpeningProgress)){
            const bool PreCapture=F==0&&R==0&&Save->AnnexProgress==0&&Save->UpperProgress==0;
            if(PreCapture||((F&MG_FOX_CAPTURED)&&Opening::CanCapture(Save->OpeningProgress))){
                bOpeningCampaign=true;
                bOpeningRestored=PreCapture;
                if(PreCapture){SavedWeaponId=Save->EquippedWeaponId;SavedItemId=Save->EquippedItemId;}
                OpeningProgress=Save->OpeningProgress;
                bWadersOwned=Save->bWadersOwned;
                bBinocularsOwned=Opening::Has(OpeningProgress,Opening::Brief)&&Save->bBinocularsOwned;
                bSilencerOwned=Opening::Gate1(OpeningProgress)&&Save->bSilencerOwned;
                bCardboardOwned=Opening::Gate1(OpeningProgress)&&Save->bCardboardOwned;
                bMercenariesDefeated=Opening::Gate2(OpeningProgress)&&Save->bMercenariesDefeated;
                OpeningAmmo=Opening::Has(OpeningProgress,Opening::Weapon)?FMath::Clamp(OpeningStock[InventoryCheckpoint::Handgun],0,RescueRank::AmmoCap(Rescue.Class())):0;
                OpeningRations=(Opening::Has(OpeningProgress,Opening::Ration)||Opening::Has(OpeningProgress,Opening::GasRation))?FMath::Clamp(OpeningStock[InventoryCheckpoint::Ration],0,RescueRank::RationCap(Rescue.Class())):0;
            }
        }
        if (bValid && (Legacy || Save->SchemaVersion==2) && (F & MG_FOX_CAPTURED)
            && Tideworks::Valid(R) && (!(R & Tideworks::Intake) || (F & MG_FOX_EXIT_WALL_BREACHED))
            && (!(F & MG_FOX_LEFT_PRISON) || (R & Tideworks::Quay)))
        {
            Flags=F;
            bCopiedSeal=!Legacy && (F & MG_FOX_FIRST_WALL_BREACHED) && Save->bCopiedSeal;
            if (Freight::CompletedRescue(Save->SchemaVersion,F,R) && Save->TransferOutcome<=3)
            {
                TransferOutcome=Save->TransferOutcome;
                bHeardTape=TransferOutcome!=0 && Save->bHeardTape;
            }
            ServiceFlags=R;
            bSavedMaintenance=!Legacy && Save->bMaintenanceUniform && Gallery::West(R) && (F & MG_FOX_EXIT_WALL_BREACHED);
            if(!Legacy && (F&MG_FOX_LEFT_PRISON) && Annex3::Valid(Save->AnnexProgress)){
                AnnexProgress=Save->AnnexProgress;
                bUnwantedTransmitter=Annex3::Has(AnnexProgress,Annex3::Gear)&&Save->bUnwantedTransmitter;
                SavedAnnexAmmo=FMath::Clamp(FieldStock[InventoryCheckpoint::Handgun],0,RescueRank::AmmoCap(Rescue.Class()));
                SavedAnnexRations=FMath::Clamp(FieldStock[InventoryCheckpoint::Ration],0,RescueRank::RationCap(Rescue.Class()));
                SavedChaff=FMath::Clamp(FieldStock[InventoryCheckpoint::Chaff],0,2);
                if(Annex3::LandingOpen(AnnexProgress)&&UpperWing::Valid(Save->UpperProgress)){
                    UpperProgress=Save->UpperProgress;
                    SavedSmgAmmo=UpperWing::Has(UpperProgress,UpperWing::Smg)?FMath::Clamp(FieldStock[InventoryCheckpoint::Smg],0,2*RescueRank::AmmoCap(Rescue.Class())):0;
                    const auto Stock=Specialist::Restore(!Legacy&&UpperWing::Has(UpperProgress,UpperWing::KidDefeated),Save->bLauncherOwned,FieldStock[InventoryCheckpoint::Launcher],Rescue.Class());
                    bLauncherOwned=Stock.Owned;SavedLauncherAmmo=Stock.Rounds;
                    bHindDefeated=UpperWing::RoofReady(UpperProgress)&&bLauncherOwned&&Save->bHindDefeated;
                    HindCredits=HindRules::RestoreCredits(UpperWing::RoofReady(UpperProgress),bLauncherOwned,bHindDefeated,Save->HindCredits);
                    RoofJourneyState=RoofJourney::Restore(Legacy?0u:Save->RoofJourneyState,UpperWing::RoofReady(UpperProgress),UpperWing::Has(UpperProgress,UpperWing::Parachute));
                    const bool Landed=RoofJourney::Has(RoofJourneyState,RoofJourney::Landed);
                    bSavedGameMines=!Legacy&&Landed&&Save->bGameMinesOwned;
                    SavedGameMineStock=TankGame::RestoreStock(Landed,bSavedGameMines,FieldStock[InventoryCheckpoint::Mine]);
                    TankProgress=TankGame::RestoreProgress(Landed,bSavedGameMines,Save->TankProgress);
                    bB2Admitted=!Legacy&&B2Entry::ValidAdmission(Landed,TankProgress>=TankGame::Goals,Annex3::Has(AnnexProgress,Annex3::Uniform),Save->bB2Admitted);
                    WorksProgress=B2Drain::Restore(Save->B2Works,bB2Admitted,RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt));
                    LateContacts=LateContact::Restore(Save->LateContacts,bB2Admitted,WorksProgress);
                    BradProgress=Brad::Restore(Save->BradProgress,bB2Admitted&&bLauncherOwned&&B2Drain::Has(WorksProgress,B2Drain::Six));
                    FireTrooperCredits=FireTrooper::Restore(Save->FireTrooperCredits,bB2Admitted&&B2Drain::Has(WorksProgress,B2Drain::Six));
                    DesertTwoProgress=DesertTwo::Restore(Save->DesertTwoProgress,bB2Admitted,WorksProgress);
                    FloodedProgress=Flooded::Restore(Save->FloodedProgress,bB2Admitted,WorksProgress);
                    DuckProgress=Duck::Restore(Save->DuckProgress,bB2Admitted,WorksProgress);
                    LateCardFlags=ValidLateCards(Save->LateCardFlags);
                    TX55Progress=TX55::Restore(Save->TX55Progress,bB2Admitted,WorksProgress);
                    bTX55Disabled=TX55::RestoreDisabled(Save->bTX55Disabled,UsesAuthoredLateCards(),SurveyBriefingState()==LateContact::Briefing::Ready,TX55Progress);
                    FinalProgress=EscapeRehearsal::RestoreFinal(Save->FinalProgress,UsesAuthoredLateCards(),bTX55Disabled);
                    CampaignClear=EscapeRehearsal::RestoreClear(Save->CampaignClear,UsesAuthoredLateCards(),FinalProgress);
                    EscapeRehearsalProgress=EscapeRehearsal::Restore(Save->EscapeRehearsalProgress,bB2Admitted,WorksProgress);
                }
            }
            SavedUniform=Wardrobe::Valid(Save->WornUniform,bSavedMaintenance,Annex3::Has(AnnexProgress,Annex3::Uniform))
                ?Save->WornUniform:0;
            bCrewLine=!Legacy && Save->bCrewLine && Gallery::ValidLine(R);
            const auto Spawn=Gallery::Resume(R,F,bCrewLine);
            const auto AnnexAnchor=Annex3::Anchor(AnnexProgress);
            SavedPosition=AnnexProgress?FVector(AnnexAnchor.X,AnnexAnchor.Y,-11):FVector(Spawn.X,Spawn.Y,-11);
            if(UpperProgress){
                const auto P=UpperWing::Anchor(UpperProgress);SavedPosition=FVector(P.X,P.Y,-11);
            }
            if(RoofJourney::Has(RoofJourneyState,RoofJourney::Landed)){
                const auto P=RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)?RoofJourney::CourtArrival:RoofJourney::RoofArrival;
                SavedPosition=FVector(P.X,P.Y,-11);
            }
            if(bB2Admitted&&RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&
               (B2Drain::Has(WorksProgress,B2Drain::OnRoof)||B2Drain::Has(WorksProgress,B2Drain::Below)||B2Drain::Has(WorksProgress,B2Drain::OnSecond)||(Save->bB2LiftCheckpoint&&Save->B2Works==WorksProgress))){
                const bool OnWorksRoof=B2Drain::Has(WorksProgress,B2Drain::OnRoof);
                const bool InBasement=B2Drain::Has(WorksProgress,B2Drain::Below);
                const bool OnSecond=B2Drain::Has(WorksProgress,B2Drain::OnSecond);
                const auto LandingPoint=OnSecond?B2Drain::SecondArrival:InBasement?B2Drain::BasementArrival:B2Drain::Landing(OnWorksRoof);
                SavedPosition=FVector(LandingPoint.X,LandingPoint.Y,(OnSecond?B2Drain::SecondZ:InBasement?-B2Drain::Rise:OnWorksRoof?B2Drain::Rise:0)-11);
            }
            // Validated local recovery pads; never restore a raw wet or obstructed position.
            if(bB2Admitted&&RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&B2Drain::Has(WorksProgress,B2Drain::OnSecond)){
                const auto P=Save->CheckpointLocation;
                const LateCampaign::Notes Notes{LateContacts,BradProgress,DesertTwoProgress,FloodedProgress,DuckProgress,TX55Progress,EscapeRehearsalProgress};
                const auto Pad=UsesAuthoredLateCards()?
                    LateCampaign::ResumeAuthored(Notes,bB2Admitted,true,WorksProgress,bLauncherOwned,LateCardFlags,P.X,P.Y,P.Z):
                    LateCampaign::Resume(Notes,bB2Admitted,true,WorksProgress,bLauncherOwned,P.X,P.Y,P.Z);
                SavedPosition=FVector(Pad.X,Pad.Y,B2Drain::SecondZ-11);
            }
            // Only exact, earned service-link landings can override the ordinary anchor.
            if(LateContact::Has(LateContacts,LateContact::LinkOpen)){
                const bool East=RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt);
                const auto P=Save->CheckpointLocation;
                if(East==B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&LateContact::AtAnchor(P.X,P.Y,P.Z,East))SavedPosition=P;
            }
            // Only explicit optional-mode return overrides the canonical milestone anchor.
            // Ordinary death/reload still uses the validated progression checkpoint.
            bReturningFromTransfer=!RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&GetWorld()->URL.HasOption(TEXT("ReturnFrom047")) &&
                Freight::CompletedRescue(Save->SchemaVersion,F,R) && TransferOutcome!=0;
            if(bReturningFromTransfer){
                const auto Lift=Tideworks::Anchor(R,F);
                SavedPosition=FVector(Lift.X,Lift.Y,-11);
                TransferReturnHealth=Save->TransferReturnHealth;
            }
            if(!Legacy){SavedWeaponId=Save->EquippedWeaponId;SavedItemId=Save->EquippedItemId;}
            bHasLoadedSave=true;
        }
    }
    if(!ForceOpening&&!bHasLoadedSave&&!bOpeningRestored&&(HasSave||GetWorld()->URL.HasOption(TEXT("CampaignContinue")))){
        bCheckpointReadOnly=true;
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("Title?CheckpointUnavailable"));
        return;
    }
    // Restore only an accepted checkpoint, never an invalid/aborted candidate.
    if(!ForceOpening&&Existing&&(bHasLoadedSave||bOpeningRestored))Record=Existing->ReadMissionRecord();
    else Record.FromDeployment=!Practice;
    if(!bHasLoadedSave&&(ForceOpening||bOpeningRestored||!Practice)){
        bOpeningCampaign=bOpeningActive=true;
        if(!bOpeningRestored){OpeningProgress=0;OpeningAmmo=OpeningRations=0;Rescue={};bWadersOwned=false;bBinocularsOwned=false;bSilencerOwned=false;bMercenariesDefeated=false;bCardboardOwned=false;}
        CreateOpening();
        CreateRescuePrisoners(true);
        InitializePlayerIfReady();
        return;
    }
    if(!bHasLoadedSave)Rescue={};
    CreateGreybox();
    SpawnPerimeterGuards();
    RestoreVisualState();
    RefreshService();
    RefreshAnnex();
    CreateRescuePrisoners(false);
    if (IsValid(FoxProxy))
    {
        // Face the arrival side. Restores should never replay the reaction.
        FoxProxy->SetActorRotation(FRotator(0,180,0));
        if (Flags & MG_FOX_RESCUED)
        {
            RescueSeconds = 1.35f;
            MGFoundry::Pose(FoxProxy->GetStaticMeshComponent(),5.f,0.f);
        }
    }
    InitializePlayerIfReady();
}

void AMGGrayFoxMission::RestoreVisualState()
{
    if ((Flags & MG_FOX_FIRST_WALL_BREACHED) && IsValid(WeakWall))
        WeakWall->Destroy();
    if ((Flags & MG_FOX_EXIT_WALL_BREACHED) && IsValid(EscapeWall))
        EscapeWall->Destroy();
}

void AMGGrayFoxMission::InitializePlayerIfReady()
{
    if (bPlayerInitialised) return;
    AMGPlayerCharacter* Player =
        Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (!Player) return;
    Player->SetCampaignDifficulty(CampaignDifficulty);
    RestoreRescueRank(Player);
    if(bOpeningActive){InitializeOpening(Player);return;}
    Player->SetActorLocation(bHasLoadedSave ? SavedPosition : CellStart,
                             false, nullptr, ETeleportType::TeleportPhysics);
    if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
        PC->SetControlRotation(FRotator(-8.f, B2Drain::Has(WorksProgress,B2Drain::Below)?180.f:0.f, 0.f));
    bPlayerInitialised = true;
    if(bReturningFromTransfer)Player->RestoreTransferHealth(TransferReturnHealth);
    Player->RestoreUniform(bSavedMaintenance,SavedUniform,Annex3::Has(AnnexProgress,Annex3::Uniform));
    if(Annex3::Has(AnnexProgress,Annex3::Gear)&&Player->GetEquipment())
        Player->GetEquipment()->RestoreAnnexEquipment(SavedAnnexAmmo,SavedAnnexRations,
            Annex3::Has(AnnexProgress,Annex3::Card),
            Annex3::CarriesCharge(AnnexProgress),SavedChaff);
    if(Player->GetEquipment()){
        Player->GetEquipment()->SetPersonalKit(bOpeningCampaign&&Annex3::Has(AnnexProgress,Annex3::Gear));
        Player->GetEquipment()->SetTransmitterOwned(bUnwantedTransmitter);
        Player->GetEquipment()->SetSilencerOwned(Annex3::Has(AnnexProgress,Annex3::Gear)&&bSilencerOwned);
        Player->GetEquipment()->SetCardboardOwned(Annex3::Has(AnnexProgress,Annex3::Gear)&&bCardboardOwned);
        Player->GetEquipment()->SetWadersOwned(Annex3::Has(AnnexProgress,Annex3::Gear)&&bWadersOwned);
        Player->GetEquipment()->SetBinocularsOwned(Annex3::Has(AnnexProgress,Annex3::Gear)&&bBinocularsOwned);
        Player->GetEquipment()->SetGasMaskOwned(Annex3::Has(AnnexProgress,Annex3::Gear)&&Opening::Has(OpeningProgress,Opening::GasMask));
    }
    if(Player->GetEquipment())Player->GetEquipment()->SyncUpperItems(
        UpperWing::Has(UpperProgress,UpperWing::Blast),UpperWing::Has(UpperProgress,UpperWing::Infrared),
        UpperWing::Has(UpperProgress,UpperWing::Parachute));
    if(auto* E=Player->GetEquipment())
        E->RestoreCardMask(Keycards::FieldMask(Annex3::Has(AnnexProgress,Annex3::Gear),bOpeningCampaign,Opening::Has(OpeningProgress,Opening::Card1),Opening::Has(OpeningProgress,Opening::Card2),Annex3::Has(AnnexProgress,Annex3::Card),RoofJourney::Has(RoofJourneyState,RoofJourney::Card4),B2Drain::Has(WorksProgress,B2Drain::Card),B2Drain::Has(WorksProgress,B2Drain::Six),LateCardFlags));
    if(Player->GetEquipment()){
        Player->GetEquipment()->RestoreSmg(UpperWing::Has(UpperProgress,UpperWing::Smg),SavedSmgAmmo);
        Player->GetEquipment()->RestoreLauncher(bLauncherOwned,SavedLauncherAmmo);
        Player->GetEquipment()->RestoreGameMines(bSavedGameMines,SavedGameMineStock);
        if(RoofJourney::Has(RoofJourneyState,RoofJourney::Detector))Player->GetEquipment()->AwardItem(TEXT("MINE_DETECTOR"),1);
        // Cards 1–8 restore from validated milestones; late cards require explicit collection.
        if(B2Drain::Has(WorksProgress,B2Drain::Antenna))Player->GetEquipment()->AwardItem(TEXT("ANTENNA"),1);
        // Restore selections only after all owned items have been reconstructed.
        if(DesertTwo::Has(DesertTwoProgress,DesertTwo::Compass))Player->GetEquipment()->AwardItem(TEXT("COMPASS"),1);
        if(Flooded::Has(FloodedProgress,Flooded::Gear))Player->GetEquipment()->AwardItem(TEXT("OXYGEN"),1);
        Player->GetEquipment()->RestoreEquippedIds(SavedWeaponId,SavedItemId);
    }
    if(bSavedMaintenance && IsValid(UniformKit)){UniformKit->Destroy();UniformKit=nullptr;}

    if (!bHasLoadedSave)
    {
        ApplyAction(MG_FOX_CAPTURE, Player);
        Dialogue = TEXT("Equipment confiscated. Find a way out.");
        DialogueTimeRemaining = 6.f;
    }
    else
    {
        if(GetWorld()->URL.HasOption(TEXT("FromOpeningCapture"))){
            if(auto* PC=Cast<APlayerController>(Player->GetController()))
                if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(1.f,0.f,.8f,FLinearColor::Black,false,false);
        }
        if(GetWorld()->URL.HasOption(TEXT("FromOpeningCapture")))
            Dialogue=TEXT("Equipment confiscated. Find a way out.");
        else if(bReturningFromTransfer)Dialogue=TEXT("TRANSFER 047 / Returned to the quay.");
        else if(bB2Admitted&&B2Drain::District(SavedPosition.X,SavedPosition.Y,SavedPosition.Z))
            Dialogue=B2Drain::Has(WorksProgress,B2Drain::OnSecond)?TEXT("Second-floor safe checkpoint restored."):B2Drain::Has(WorksProgress,B2Drain::Below)?TEXT("Basement checkpoint restored."):
                B2Drain::Has(WorksProgress,B2Drain::OnRoof)?
                TEXT("North lift / Roof checkpoint restored."):TEXT("Lift junction / First floor checkpoint restored.");
        else if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt))Dialogue=TEXT("Courtyard checkpoint restored.");
        else Dialogue=AnnexProgress?TEXT("Security annex checkpoint restored."):TEXT("Prison checkpoint restored.");
        DialogueTimeRemaining = 3.f;
    }
    if(CampaignClear)Player->BeginCampaignClear();
}

bool AMGGrayFoxMission::SaveProgress(AMGPlayerCharacter* Player,float ProjectedHealth)
{
    // Never replace the last checkpoint with spent stock and a live boss
    // while its victory is still waiting for the next write attempt.
    if(bCheckpointReadOnly||VictorySave.Pending()||(Player&&Player->IsGameOver()))return false;
    if(!EscapeRehearsal::CheckpointAllowed(CampaignEscapeRun.At,CampaignClear!=0,Player&&Player->IsCampaignClearScreen()))return false;
    if(bOpeningActive)return SaveOpening(Player);
    UMGGrayFoxSaveGame* Save = Cast<UMGGrayFoxSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UMGGrayFoxSaveGame::StaticClass()));
    if (!Save) return false;
    Save->bOpeningCampaign=bOpeningCampaign;
    Save->OpeningProgress=OpeningProgress;
    Save->bWadersOwned=bWadersOwned;
    Save->bBinocularsOwned=bBinocularsOwned;
    Save->bSilencerOwned=bSilencerOwned;
    Save->bCardboardOwned=bCardboardOwned;
    Save->bMercenariesDefeated=bMercenariesDefeated;
    Save->OpeningAmmo=OpeningAmmo;
    Save->OpeningRations=OpeningRations;
    Save->AnnexProgress=AnnexProgress;
    Save->UpperProgress=UpperProgress;
    Save->RescuedPrisoners=Rescue.Rescued;
    Save->HarmedPrisoners=Rescue.Harmed;
    Save->bUnwantedTransmitter=bUnwantedTransmitter;
    Save->TransferReturnHealth=ProjectedHealth>=0.f?ProjectedHealth:Player?Player->GetHealth():100.f;
    int32 NextAmmo=SavedAnnexAmmo,NextRations=SavedAnnexRations,NextChaff=SavedChaff,NextSmg=SavedSmgAmmo;
    if(Annex3::Has(AnnexProgress,Annex3::Gear)&&Player&&Player->GetEquipment()){
        NextAmmo=FMath::Clamp(Player->GetEquipment()->GetStunRounds(),0,RescueRank::AmmoCap(Rescue.Class()));
        NextRations=FMath::Clamp(Player->GetEquipment()->GetRationCount(),0,RescueRank::RationCap(Rescue.Class()));
        NextChaff=FMath::Clamp(Player->GetEquipment()->GetChaffCount(),0,2);
    }
    if(Player&&Player->GetEquipment()&&UpperWing::Has(UpperProgress,UpperWing::Smg))NextSmg=FMath::Clamp(Player->GetEquipment()->GetSmgRounds(),0,2*RescueRank::AmmoCap(Rescue.Class()));
    Save->SmgAmmo=NextSmg;
    const auto Launcher=Specialist::Restore(Annex3::LandingOpen(AnnexProgress)&&UpperWing::Valid(UpperProgress)&&UpperWing::Has(UpperProgress,UpperWing::KidDefeated),bLauncherOwned,
        Player&&Player->GetEquipment()?Player->GetEquipment()->GetLauncherRounds():SavedLauncherAmmo,Rescue.Class());
    Save->bLauncherOwned=Launcher.Owned;Save->LauncherAmmo=Launcher.Rounds;
    Save->bHindDefeated=UpperWing::RoofReady(UpperProgress)&&Launcher.Owned&&bHindDefeated;
    Save->HindCredits=HindRules::RestoreCredits(UpperWing::RoofReady(UpperProgress),Launcher.Owned,Save->bHindDefeated,HindCredits);
    Save->RoofJourneyState=RoofJourney::Restore(RoofJourneyState,UpperWing::RoofReady(UpperProgress),UpperWing::Has(UpperProgress,UpperWing::Parachute));
    const bool Landed=RoofJourney::Has(Save->RoofJourneyState,RoofJourney::Landed);
    const auto* MineEquipment=Player?Player->GetEquipment():nullptr;
    Save->bGameMinesOwned=Landed&&(MineEquipment?MineEquipment->HasGameMines():bSavedGameMines);
    Save->GameMineStock=TankGame::RestoreStock(Landed,Save->bGameMinesOwned,MineEquipment?MineEquipment->GetGameMineStock():SavedGameMineStock);
    Save->TankProgress=TankGame::RestoreProgress(Landed,Save->bGameMinesOwned,TankProgress);
    Save->bB2Admitted=B2Entry::ValidAdmission(Landed,Save->TankProgress>=TankGame::Goals,Annex3::Has(AnnexProgress,Annex3::Uniform),bB2Admitted);
    const bool AtCourt=RoofJourney::Has(Save->RoofJourneyState,RoofJourney::AtCourt);
    Save->B2Works=B2Drain::Restore(WorksProgress,Save->bB2Admitted,AtCourt);
    if(Save->B2Works!=WorksProgress)return false;
    Save->LateContacts=LateContact::Restore(LateContacts,Save->bB2Admitted,Save->B2Works);
    if(Save->LateContacts!=LateContacts)return false;
    Save->BradProgress=Brad::Restore(BradProgress,Save->bB2Admitted&&Save->bLauncherOwned&&B2Drain::Has(Save->B2Works,B2Drain::Six));
    if(Save->BradProgress!=BradProgress)return false;
    Save->FireTrooperCredits=FireTrooper::Restore(FireTrooperCredits,Save->bB2Admitted&&B2Drain::Has(Save->B2Works,B2Drain::Six));
    if(Save->FireTrooperCredits!=FireTrooperCredits)return false;
    Save->DesertTwoProgress=DesertTwo::Restore(DesertTwoProgress,Save->bB2Admitted,Save->B2Works);
    if(Save->DesertTwoProgress!=DesertTwoProgress)return false;
    Save->FloodedProgress=Flooded::Restore(FloodedProgress,Save->bB2Admitted,Save->B2Works);
    if(Save->FloodedProgress!=FloodedProgress)return false;
    Save->DuckProgress=Duck::Restore(DuckProgress,Save->bB2Admitted,Save->B2Works);
    if(Save->DuckProgress!=DuckProgress)return false;
    Save->LateCardFlags=ValidLateCards(LateCardFlags);
    if(Save->LateCardFlags!=LateCardFlags)return false;
    const auto RankAllowed=RescueRank::AllowedMask(bOpeningCampaign,Annex3::LandingOpen(AnnexProgress),Save->bB2Admitted&&UsesAuthoredLateCards(),
        B2Drain::Has(Save->B2Works,B2Drain::Card),B2Drain::Has(Save->B2Works,B2Drain::Six),
        Keycards::Owns(Save->LateCardFlags,7),Keycards::Owns(Save->LateCardFlags,8));
    if(!Rescue.Valid()||((Rescue.Rescued|Rescue.Harmed)&~RankAllowed))return false;
    Save->TX55Progress=TX55::Restore(TX55Progress,Save->bB2Admitted,Save->B2Works);
    if(Save->TX55Progress!=TX55Progress)return false;
    Save->bTX55Disabled=TX55::RestoreDisabled(bTX55Disabled,UsesAuthoredLateCards(),SurveyBriefingState()==LateContact::Briefing::Ready,Save->TX55Progress);
    if(Save->bTX55Disabled!=bTX55Disabled)return false;
    Save->FinalProgress=EscapeRehearsal::RestoreFinal(FinalProgress,UsesAuthoredLateCards(),Save->bTX55Disabled);
    if(Save->FinalProgress!=FinalProgress)return false;
    Save->CampaignClear=EscapeRehearsal::RestoreClear(CampaignClear,UsesAuthoredLateCards(),Save->FinalProgress);
    if(Save->CampaignClear!=CampaignClear)return false;
    Save->EscapeRehearsalProgress=EscapeRehearsal::Restore(EscapeRehearsalProgress,Save->bB2Admitted,Save->B2Works);
    if(Save->EscapeRehearsalProgress!=EscapeRehearsalProgress)return false;
    if(Player&&Save->bB2Admitted&&AtCourt){
        const FVector At=Player->GetActorLocation();
        Save->bB2LiftCheckpoint=At.X>=B2Drain::RoofStart&&B2Drain::District(At.X,At.Y,At.Z);
    }
    if(Player&&Player->GetEquipment()){
        Save->EquippedWeaponId=Player->GetEquipment()->GetEquippedWeaponId();
        Save->EquippedItemId=Player->GetEquipment()->GetEquippedItemId();
    }else{
        Save->EquippedWeaponId=SavedWeaponId;
        Save->EquippedItemId=SavedItemId;
    }
    Save->AnnexAmmo=NextAmmo;
    Save->AnnexRations=NextRations;
    Save->AnnexChaff=NextChaff;
    Save->bMaintenanceUniform=Player?Player->HasMaintenanceUniform():bSavedMaintenance;
    Save->WornUniform=Player?Player->GetWornUniform():SavedUniform;
    Save->TransferOutcome=TransferOutcome;
    Save->bCopiedSeal=bCopiedSeal;
    Save->bHeardTape=bHeardTape;
    Save->bCrewLine=bCrewLine;
    Save->SchemaVersion=2;
    Save->CampaignDifficulty=uint8(CampaignDifficulty);
    Save->WriteMissionRecord(Record);
    Save->ServiceFlags=ServiceFlags;
    Save->MissionFlags = Flags;
    Save->CheckpointLocation = Player ? Player->GetActorLocation() : CellStart;
    Save->WriteStockMaps(true);
    if (!UGameplayStatics::SaveGameToSlot(Save, SaveSlot, 0)){
        UE_LOG(LogTemp, Warning, TEXT("Gray Fox: could not save mission checkpoint"));return false;
    }
    SavedAnnexAmmo=NextAmmo;SavedAnnexRations=NextRations;SavedChaff=NextChaff;SavedSmgAmmo=NextSmg;SavedLauncherAmmo=Launcher.Rounds;
    bSavedGameMines=Save->bGameMinesOwned;SavedGameMineStock=Save->GameMineStock;
    return true;
}

bool AMGGrayFoxMission::ApplyAction(uint32 Action, AMGPlayerCharacter* Player)
{
    uint32 Next = Flags;
#if MG_WITH_RUST
    if (mg_core_abi_version() != 1 || !mg_gray_fox_transition(Flags, Action, &Next))
        return false;
#else
    Next = FallbackStep(Flags, Action);
    if (Next == Flags) return false;
#endif
    // Practice boot has no prior playable state. In-campaign capture already
    // committed before travel. Interactions must remain retryable on failure.
    if(Action==MG_FOX_CAPTURE){
        Flags=Next;
        if(!SaveProgress(Player)&&Player)
            Player->NotifyFeedback(TEXT("PRACTICE CHECKPOINT NOT SAVED"),TEXT("denied"));
    }else if(!Keycards::Commit(Flags,Next,[&]{return SaveProgress(Player);})){
        if(Player)Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / RETRY INTERACTION"),TEXT("denied"));
        return true; // Consume the press without triggering a second interaction.
    }
    ElapsedSinceBeat = 0.f;
    SecondsSinceExploration = 0.f;
    bHasObservedPlayer = false;
    SyncSpareTag(TagLocker,Flags,ServiceFlags);

    switch (Action)
    {
    case MG_FOX_CAPTURE:
        Dialogue = TEXT("You are unarmed. Observe the cell and look for an exit.");
        break;
    case MG_FOX_BREACH_FIRST_WALL:
        if (IsValid(WeakWall)) WeakWall->Destroy();
        Dialogue = TEXT("The weakened wall gives way. Someone is in the adjacent cell.");
        break;
    case MG_FOX_RESCUE:
        // Placeholder original prose, not a published game-script transcription.
        Dialogue = TEXT("GRAY FOX: Metal Gear is real. Find the scientist behind it.");
        break;
    case MG_FOX_BREACH_EXIT_WALL:
        if (IsValid(EscapeWall)) EscapeWall->Destroy();
        Dialogue = TEXT("The outer passage is open. Stay low. Guards are nearby.");
        break;
    case MG_FOX_ESCAPE:
        RefreshService();
        RefreshAnnex();
        Dialogue = TEXT("PRISON ESCAPED — Checkpoint secured. East access unlocked.");
        break;
    default: break;
    }
    // Short subtitle holds are placeholder reading windows; dialogue never locks control.
    DialogueTimeRemaining = Action == MG_FOX_RESCUE ? 7.f : 4.5f;
    return true;
}

bool AMGGrayFoxMission::CanReach(
    const AMGPlayerCharacter* Player, const AActor* Target, float MaxDistanceCm) const
{
    if (!Player || !IsValid(Target) || !GetWorld()) return false;
    FVector Delta = Target->GetActorLocation() - Player->GetActorLocation();
    if (Delta.Size2D() > MaxDistanceCm) return false;

    const APlayerController* PC = Cast<APlayerController>(Player->GetController());
    const FVector Facing = PC ?
        PC->GetControlRotation().Vector().GetSafeNormal2D() :
        Player->GetActorForwardVector().GetSafeNormal2D();
    if (FVector::DotProduct(Facing, Delta.GetSafeNormal2D()) < 0.20f)
        return false;

    // Prevent interaction through intact security walls.
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FoxInteractionLOS), true, Player);
    const FVector Start = Player->GetActorLocation() + FVector(0.f, 0.f, 45.f);
    const FVector End = Target->GetActorLocation() + FVector(0.f, 0.f, 45.f);
    const bool bBlocked = GetWorld()->LineTraceSingleByChannel(
        Hit, Start, End, ECC_Visibility, Query);
    return !bBlocked || Hit.GetActor() == Target;
}

InventoryRules::AwardResult AMGGrayFoxMission::DiscardTransmitter(AMGPlayerCharacter* Player){
    auto* E=Player?Player->GetEquipment():nullptr;
    if(!bUnwantedTransmitter||!E||!E->IsItemEquipped(TEXT("TRANSMITTER")))
        return InventoryRules::AwardResult::Rejected;
    return E->MutateDurably([&]{
        E->SetTransmitterOwned(false);
        return !E->HasTransmitter();
    },[&]{return Keycards::Commit(bUnwantedTransmitter,false,[&]{return SaveProgress(Player);});});
}
bool AMGGrayFoxMission::PersistUniform(AMGPlayerCharacter* Player)
{
    return bPlayerInitialised&&Player&&SaveProgress(Player);
}
bool AMGGrayFoxMission::UseReserve(AMGPlayerCharacter* Player,const TCHAR* Label)
{
    auto* E=Player?Player->GetEquipment():nullptr;
    if(!E||Player->GetHealth()<=0.f)return false;
    // SaveProgress dispatches to the opening or post-capture checkpoint.
    const auto Result=E->ResupplyDurably([&]{return SaveProgress(Player);});
    if(Result==InventoryRules::AwardResult::Committed)
        Player->NotifyFeedback(FString::Printf(TEXT("%s / %d HANDGUN ROUNDS"),Label,E->GetHandgunRounds()),TEXT("select"));
    else if(Result==InventoryRules::AwardResult::SaveFailed)
        Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / RESERVE UNCHANGED / RETRY"),TEXT("denied"));
    else Player->NotifyFeedback(TEXT("AMMUNITION SUFFICIENT OR UNAVAILABLE"),TEXT("denied"));
    return true;
}
bool AMGGrayFoxMission::TryInteract(AMGPlayerCharacter* Player)
{
    if (!bPlayerInitialised || !Player) return false;
    if(bOpeningActive&&IsOpeningIntro())return InteractOpening(Player);
    if(bCheckpointReadOnly){Player->NotifyFeedback(TEXT("CHECKPOINT PROTECTED / BACKUP REQUIRED"),TEXT("denied"));return true;}
    if(auto* Prisoner=FocusedRescue(Player)){
        // The focused interaction owns this input even if its write is denied;
        // never fall through to cover or replace the rescue failure feedback.
        ResolvePrisoner(Prisoner,Player,false);return true;
    }
    if(bOpeningActive)return InteractOpening(Player);
    if(const auto A=FocusedLateContact(Player);A!=LateContact::Action::None)return InteractLateContact(Player,A);
    if(const auto Action=FocusedDrainage(Player);Action!=B2Drain::Use::None)return InteractDrainage(Player,Action);
    if(FocusedB2Entry(Player))return InteractB2Entry(Player);
    if(const int32 T=FocusedTank(Player);T!=INDEX_NONE)return InteractTank(Player,T);
    if(FocusedDesert(Player))return InteractDesert(Player);
    const int32 JourneyAction=FocusedRoofJourney(Player);
    if(JourneyAction!=INDEX_NONE)return InteractRoofJourney(Player,JourneyAction);
    const int32 UpperAction=FocusedUpper(Player);
    if(UpperAction!=INDEX_NONE)return InteractUpper(Player,UpperAction);
    const int32 AnnexAction=FocusedAnnex(Player);
    if(AnnexAction!=INDEX_NONE)return InteractAnnex(Player,AnnexAction);
    const auto Item=FocusedItem(Player);
    if(Item==EOptionalItem::WestDoor||Item==EOptionalItem::EastDoor){
        Player->NotifyFeedback(InteractionPrompt(Player),TEXT("denied"));
        return true;
    }
    if(Item==EOptionalItem::Line){
        if(!CommitService(Gallery::Connect(ServiceFlags),Player,true)){
            Player->NotifyFeedback(TEXT("CREW LINE NOT SAVED / RETRY AT SWITCHBOARD"),TEXT("denied"));return true;
        }
        Player->NotifyFeedback(TEXT("Crew   /   047 was empty. Both doors open. We'll hold the cab for three seconds."),TEXT("select"));
        return true;
    }
    if(Item==EOptionalItem::Uniform){
        if(Player->AcquireUniformDurably(Wardrobe::Maintenance,[&]{return SaveProgress(Player);})){
            bSavedMaintenance=true;
            if(IsValid(UniformKit)){UniformKit->Destroy();UniformKit=nullptr;}
            Player->NotifyAcquisition(TEXT("MAINT. COVERALLS / LB ITEMS, SELECT, Y TO CHANGE"));
        }else Player->NotifyFeedback(TEXT("COVERALLS NOT SAVED / RETRY AT LOCKER"),TEXT("denied"));
        return true;
    }
    if(Item==EOptionalItem::Seal){
        if(!Keycards::Commit(bCopiedSeal,true,[&]{return SaveProgress(Player);})){
            Player->NotifyFeedback(TEXT("COPY NOT SAVED / RETRY AT DESK"),TEXT("denied"));return true;
        }
        Player->NotifyFeedback(TEXT("047   /   22:50   SEALED EMPTY   /   Signed L.   Copy retained"),TEXT("select"));
        return true;
    }
    if(Item==EOptionalItem::Tag){
        if(!CommitService(ServiceFlags|Tideworks::Tag,Player)){
            Player->NotifyFeedback(TEXT("TAG NOT SAVED / RETRY AT LOCKER"),TEXT("denied"));return true;
        }
        Player->NotifyFeedback(TEXT("Tag III   /   North gallery, centre override and one shift call"),TEXT("select"));
        return true;
    }
    if ((Flags & MG_FOX_FIRST_WALL_BREACHED) == 0
        && CanReach(Player, WeakWall, 240.f))
        return ApplyAction(MG_FOX_BREACH_FIRST_WALL, Player);
    if ((Flags & MG_FOX_FIRST_WALL_BREACHED) && (Flags & MG_FOX_RESCUED) == 0
        && CanReach(Player, FoxProxy, 210.f))
        return ApplyAction(MG_FOX_RESCUE, Player);
    if ((Flags & MG_FOX_RESCUED) && (Flags & MG_FOX_EXIT_WALL_BREACHED) == 0
        && CanReach(Player, EscapeWall, 240.f))
        return ApplyAction(MG_FOX_BREACH_EXIT_WALL, Player);
    const int32 Index=FocusedStation(Player);
    if (Index!=INDEX_NONE)
    {
        const auto& C=Tideworks::Controls[Index];
        if (!Tideworks::CanUse(ServiceFlags,C))
        {
            Player->NotifyFeedback(UTF8_TO_TCHAR(C.Denied),TEXT("denied"));
            return true;
        }
        if (!C.Bit)
        {
            if (!(Flags & MG_FOX_EXIT_WALL_BREACHED)) return false;
            if (!(Flags & MG_FOX_LEFT_PRISON)) return ApplyAction(MG_FOX_ESCAPE,Player);
            if(bUnderAlert || Player->GetHealth()<=0.f){
                Player->NotifyFeedback(TEXT("BREAK CONTACT BEFORE TRANSFER"),TEXT("denied"));return true;
            }
            // A second interaction explicitly opts into the playable cutaway.
            // Upgrade a legacy checkpoint here, before leaving the mission world.
            if(VictorySave.Pending()){Player->NotifyFeedback(TEXT("CHECKPOINT PENDING / WAIT TO TRANSFER"),TEXT("denied"));return true;}
            if(!SaveProgress(Player)){Player->NotifyFeedback(TEXT("Checkpoint unavailable. Try the lift again."),TEXT("denied"));return true;}
            const auto* Saved=Cast<UMGGrayFoxSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlot,0));
            if (!Saved || !Saved->StockMapsMatchLegacy() || !Freight::CompletedRescue(Saved->SchemaVersion,Saved->MissionFlags,Saved->ServiceFlags)
                || Saved->bOpeningCampaign!=bOpeningCampaign || Saved->OpeningProgress!=OpeningProgress || Saved->RescuedPrisoners!=Rescue.Rescued || Saved->HarmedPrisoners!=Rescue.Harmed || Saved->bUnwantedTransmitter!=bUnwantedTransmitter || Saved->ServiceFlags!=ServiceFlags || Saved->TransferOutcome!=TransferOutcome || Saved->bCopiedSeal!=bCopiedSeal || Saved->bHeardTape!=bHeardTape || Saved->bCrewLine!=bCrewLine || Saved->AnnexProgress!=AnnexProgress || Saved->bMercenariesDefeated!=bMercenariesDefeated || Saved->bBinocularsOwned!=bBinocularsOwned || Saved->bCardboardOwned!=bCardboardOwned || Saved->bSilencerOwned!=bSilencerOwned || Saved->SmgAmmo!=SavedSmgAmmo || Saved->bLauncherOwned!=bLauncherOwned || Saved->LauncherAmmo!=SavedLauncherAmmo || Saved->bHindDefeated!=bHindDefeated || Saved->HindCredits!=HindCredits || Saved->RoofJourneyState!=RoofJourneyState || Saved->TankProgress!=TankProgress || Saved->bB2Admitted!=bB2Admitted || Saved->B2Works!=WorksProgress || Saved->LateContacts!=LateContacts || Saved->BradProgress!=BradProgress || Saved->FireTrooperCredits!=FireTrooperCredits || Saved->DesertTwoProgress!=DesertTwoProgress || Saved->FloodedProgress!=FloodedProgress || Saved->DuckProgress!=DuckProgress || Saved->LateCardFlags!=LateCardFlags || Saved->TX55Progress!=TX55Progress || Saved->bTX55Disabled!=bTX55Disabled || Saved->FinalProgress!=FinalProgress || Saved->CampaignClear!=CampaignClear || Saved->EscapeRehearsalProgress!=EscapeRehearsalProgress || Saved->bB2LiftCheckpoint || Saved->bGameMinesOwned!=bSavedGameMines || Saved->GameMineStock!=SavedGameMineStock || (Player->GetEquipment()&&(Saved->EquippedWeaponId!=Player->GetEquipment()->GetEquippedWeaponId()||Saved->EquippedItemId!=Player->GetEquipment()->GetEquippedItemId())) || Saved->UpperProgress!=UpperProgress || Saved->AnnexAmmo!=SavedAnnexAmmo || Saved->AnnexRations!=SavedAnnexRations || Saved->AnnexChaff!=SavedChaff || Saved->WornUniform!=Player->GetWornUniform() || Saved->bMaintenanceUniform!=Player->HasMaintenanceUniform() || !FMath::IsNearlyEqual(Saved->TransferReturnHealth,Player->GetHealth()))
            {
                Player->NotifyFeedback(TEXT("Checkpoint unavailable. Try the lift again."),TEXT("denied"));
                return true;
            }
            UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,
                CheckpointSlots::IsPractice(GetWorld())?TEXT("game=/Script/MGRemaster.FreightMode?YardOnly?FromRescue?RescuePractice"):TEXT("game=/Script/MGRemaster.FreightMode?YardOnly?FromRescue"));
            return true;
        }
        if(!CommitService(ServiceFlags|C.Bit,Player)){
            Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / RETRY AT STATION"),TEXT("denied"));return true;
        }
        if(C.Bit==Tideworks::Record)
            Player->NotifyFeedback(bCopiedSeal?TEXT("047   /   North gallery open. Both copies ready for Len."):
                TEXT("047 amended at 23:40. North gallery open."),TEXT("select"));
        else Player->NotifyFeedback(UTF8_TO_TCHAR(C.Result),TEXT("select"));
        return true;
    }
    return false;
}

bool AMGGrayFoxMission::HasEquipmentConfiscated() const
{
    return (Flags & MG_FOX_CONFISCATED) != 0 && !Annex3::Has(AnnexProgress,Annex3::Gear);
}

void AMGGrayFoxMission::UpdateGuardAlert()
{
    bUnderAlert = false;
    if (!GetWorld()) return;
    if(IsTankEngaged()||(IsValid(Hind)&&Hind->IsEngaged())){bUnderAlert=true;return;}
    for(TActorIterator<AMGGuardDog> It(GetWorld());It;++It)if(It->Threat()>=3){bUnderAlert=true;return;}
    const auto* Player=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
    for(TActorIterator<AMGSecurityCamera> It(GetWorld());It;++It)if(It->IsLocalTo(Player)&&It->Threat()>=3){bUnderAlert=true;return;}
    for (TActorIterator<AMGGuardActor> It(GetWorld()); It; ++It)
        if (It->GetAwarenessState() >= 3 && !It->IsIncapacitated()&&
            (!Player||SecurityResponse::SameFloor(It->GetActorLocation().Z-Player->GetActorLocation().Z)))
        {
            bUnderAlert = true;
            break;
        }
}

uint32 AMGGrayFoxMission::GetPacingPhase() const
{
#if MG_WITH_RUST
    MgGrayFoxPacing Report = {};
    if (mg_core_abi_version() == 1 &&
        mg_gray_fox_pacing(Flags, ElapsedSinceBeat, bUnderAlert ? 1u : 0u, &Report))
        return Report.phase;
#endif
    if (!(Flags & MG_FOX_CAPTURED)) return 0;
    if (!(Flags & MG_FOX_FIRST_WALL_BREACHED)) return 1;
    if (!(Flags & MG_FOX_RESCUED)) return 2;
    if (!(Flags & MG_FOX_EXIT_WALL_BREACHED)) return 3;
    if (!(Flags & MG_FOX_LEFT_PRISON)) return 4;
    return 5;
}

uint32 AMGGrayFoxMission::GetHintLevel() const
{
    if (bUnderAlert || (Flags & MG_FOX_LEFT_PRISON)) return 0;
    // Engine and Rust use matching candidates. These are hypotheses pending
    // first-time player tests, not canonical 'correct' hint delays.
    uint32 Level = ElapsedSinceBeat >= 75.f ? 2u : (ElapsedSinceBeat >= 28.f ? 1u : 0u);
#if MG_WITH_RUST
    MgGrayFoxPacing Report = {};
    if (mg_core_abi_version() == 1 &&
        mg_gray_fox_pacing(Flags, ElapsedSinceBeat, bUnderAlert ? 1u : 0u, &Report))
        Level = Report.hint_level;
#endif
    // Sustained navigation / looking around means the player is still testing
    // hypotheses. Delay help until they pause; hard caps avoid indefinite silence.
    if (Level >= 2 && SecondsSinceExploration < 10.f && ElapsedSinceBeat < 150.f)
        Level = 1;
    if (Level >= 1 && SecondsSinceExploration < 6.f && ElapsedSinceBeat < 100.f)
        Level = 0;
    return Level;
}

FString AMGGrayFoxMission::GetPhaseText() const
{
    if(bOpeningActive&&CurrentLocation.Y>=1000)return BellPhase();
    if(bOpeningActive&&CurrentLocation.X<-9600)return Exterior::InWater(CurrentLocation.X,CurrentLocation.Y)?TEXT("COAST / SHALLOW WATER"):TEXT("COAST / SUPPLY LORRIES");
    if(bOpeningActive&&Ventilation::InWing(CurrentLocation.X,CurrentLocation.Y)){
        if(Opening::Has(OpeningProgress,Opening::VentOff))return TEXT("B1 / CHEMICAL STORE — VENT ISOLATED");
        if(Ventilation::InGas(CurrentLocation.X,CurrentLocation.Y))return bGasWarning?TEXT("B1 / TOXIC AIR — MASK REQUIRED"):TEXT("B1 / TOXIC AIR — MASK ACTIVE");
        return TEXT("B1 / CLEAN-AIR VESTIBULE");
    }
    if(bOpeningActive)return CurrentLocation.X<-7200?TEXT("OUTER HEAVEN / PERIMETER"):CurrentLocation.X<-5200?TEXT("SECURITY WING"):TEXT("TRANSFER CORRIDOR");
    if(bB2Admitted&&EscapeRehearsal::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return UsesAuthoredLateCards()?TEXT("B3 / EAST SERVICE PASSAGE"):TEXT("B3 / ESCAPE REHEARSAL");
    if(bB2Admitted&&TX55::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("B3 / TX-55 OBSERVATION CHAMBER");
    if(bB2Admitted&&Duck::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return UsesAuthoredLateCards()?TEXT("B3 / DETENTION"):TEXT("B3 / DETENTION TRIAL");
    if(bB2Admitted&&Flooded::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("B3 / FLOODED SERVICE WING");
    if(bB2Admitted&&DesertTwo::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("DESERT II / SURVEY APPROACH");
    if(bB2Admitted&&B2Drain::Second(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("B2 / SECOND FLOOR");
    if(bB2Admitted&&B2Drain::Basement(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))
        return CurrentLocation.X<36500?TEXT("B2 BASEMENT / RECORDS"):TEXT("B2 BASEMENT / PUMP HALL");
    if(bB2Admitted&&B2Drain::Upstairs(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))
        return CurrentLocation.X>40600?TEXT("B2 ROOF / ISSUE STORE"):
            CurrentLocation.X>40000&&CurrentLocation.Y<-360?TEXT("B2 ROOF / SOUTH LIFT"):TEXT("B2 ROOF / PLANT");
    if(bB2Admitted&&B2Drain::Ground(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))
        return CurrentLocation.X>B2Drain::Gate?TEXT("B2 / LOWER LOBBY"):CurrentLocation.X>37500?TEXT("B2 / NORTH LIFT"):
            CurrentLocation.Y<-240?TEXT("B2 / DRAIN WALK"):TEXT("B2 / WEIGHBRIDGE");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&B2Entry::InArea(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return B2Entry::Inside(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z)?TEXT("BUILDING TWO / RECEIVING"):TEXT("BUILDING TWO / PERSONNEL ENTRY");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&TankGame::InArena(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("DESERT I / VEHICLE POST");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&Desert::InSector(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("DESERT I / SUPPLY ROAD");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt))return TEXT("B1 / COURTYARD");
    if(RoofJourney::InDetector(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("ROOF / SURVEY STORE");
    if(Annex3::LandingOpen(AnnexProgress)&&CurrentLocation.X>11420)return CurrentLocation.X>=Roof::BridgeEnd?TEXT("ROOF LOOKOUT"):CurrentLocation.X>=Roof::DeckStart?TEXT("ROOF SERVICE DECK"):CurrentLocation.X>=16700?TEXT("ROOF EQUIPMENT STORE"):CurrentLocation.X>=14400?TEXT("MACHINEGUN KID / BARRACKS"):TEXT("UTILITY AND SECURITY WING");
    if(Annex3::LandingOpen(AnnexProgress)&&CurrentLocation.X>10020)return TEXT("UPPER-FLOOR SERVICE LANDING");
    if(CurrentLocation.X>=5600 && (Flags&MG_FOX_LEFT_PRISON))return TEXT("SECURITY ANNEX");
    switch (GetPacingPhase())
    {
    case 0: return TEXT("CAPTURE");
    case 1: return TEXT("CELL DISCOVERY");
    case 2: return TEXT("BREAKTHROUGH");
    case 3: return TEXT("REVELATION");
    case 4:
        if (Gallery::Inside(CurrentLocation.X,CurrentLocation.Y))return TEXT("MAINTENANCE GALLERY");
        if (CurrentLocation.X>=3920) return TEXT("FREIGHT QUAY");
        if (CurrentLocation.X>=2140) return TEXT("PUMP HALL");
        if (CurrentLocation.X>=1400) return TEXT("INTAKE");
        return TEXT("TRANSFER");
    default: return TEXT("RECOVERY");
    }
}

FString AMGGrayFoxMission::GetCommandOrderText() const
{
    Command::Evidence E;
    E.ready=bPlayerInitialised&&!bCheckpointReadOnly;
    E.opening=bOpeningActive;
    E.foxRescued=(Flags&MG_FOX_RESCUED)!=0;
    E.escapedPrison=(Flags&MG_FOX_LEFT_PRISON)!=0;
    E.scientistMet=UsesAuthoredLateCards()&&LateContact::Has(LateContacts,LateContact::Request);
    E.authoredFinal=UsesAuthoredLateCards()&&bTX55Disabled;E.finalOrderIssued=E.authoredFinal;
    E.crossedRefusalThreshold=FinalProgress!=0;E.betrayalConfirmed=FinalProgress!=0;
    switch(Command::Read(E)){
    case Command::Order::LocateFox:return TEXT("Locate Gray Fox.");
    case Command::Order::RegainFreedom:return TEXT("Regain your freedom.");
    case Command::Order::FindScientist:return TEXT("Find the scientist.");
    case Command::Order::Investigate:return TEXT("Continue the investigation.");
    case Command::Order::Abort:return TEXT("End the operation.");
    case Command::Order::Disconnected:return TEXT("Contact unavailable.");
    default:return FString();
    }
}

FString AMGGrayFoxMission::LateAccessHint(int Card) const
{
    using Cue=LateCampaign::GateCue;
    switch(LateCampaign::Guidance(Card,UsesAuthoredLateCards()&&bB2Admitted,
            B2Drain::Has(WorksProgress,B2Drain::Six),LateCardFlags,BradProgress,DuckProgress)){
    case Cue::Pair:return TEXT("Clear both units for Card 7. Check the west store.");
    case Cue::Protect:return TEXT("Protect both contacts. Wait for a clear shot.");
    case Cue::Both:return TEXT("Release contacts A and B in either order.");
    case Cue::First:return TEXT("Release contact A on the south side.");
    case Cue::Second:return TEXT("Release contact B on the north side.");
    case Cue::Collect:return Card==7?TEXT("Collect Card 7 at Issue 07 to the east."):TEXT("Collect Card 8 at Issue 08 to the east.");
    case Cue::Open:return Card==7?TEXT("Card 7 secured. The eastern road is open."):TEXT("Card 8 secured. The gallery is open.");
    default:return FString();
    }
}

FString AMGGrayFoxMission::GetObjectiveText() const
{
    if(bCheckpointReadOnly)return TEXT("Checkpoint backup failed. Back up the save manually before restarting.");
    if(VictorySave.Pending())return TEXT("Victory not saved. Retrying before the exit opens.");
    if(ArrivalSave.Pending())return TEXT("Arrival not saved. Stay here to retry the checkpoint.");
    if(bOpeningActive)return OpeningObjective();
    if (!(Flags & MG_FOX_FIRST_WALL_BREACHED))
        return TEXT("Search your cell for a way out.");
    if (!(Flags & MG_FOX_RESCUED))
        return TEXT("Find the prisoner behind the screen.");
    if (!(Flags & MG_FOX_EXIT_WALL_BREACHED))
        return TEXT("Find a route into the outer passage.");
    if (!(Flags & MG_FOX_LEFT_PRISON))
    {
        if (Gallery::Inside(CurrentLocation.X,CurrentLocation.Y))
            return bCrewLine?TEXT("Crew connected. East to the quay, west to the pumps."):
                TEXT("Inspect the twin reels or return through the open door.");
        if (CurrentLocation.X<1400) return TEXT("Cross the corridor to the striped arch.");
        if (ServiceFlags&Tideworks::Quay){
            if(CurrentLocation.X<3920)return TEXT("Return through any open shutter to the quay.");
            if(ServiceFlags&Tideworks::Record)return !bCrewLine?TEXT("Lift south or try the north gallery for crew help."):TEXT("Record secured. Follow the chevrons to the lift.");
            return bCopiedSeal?TEXT("Lift south or compare seal 047 at the north archive."):
                TEXT("Lift south or recover the optional record in the north.");
        }
        if (ServiceFlags & Tideworks::Open)
        {
            if ((ServiceFlags&Tideworks::Open)&((ServiceFlags&Tideworks::Open)-1))
                return TEXT("Choose any open shutter to reach the quay.");
            if (ServiceFlags & Tideworks::Override) return TEXT("Cross the centre shutter III to the quay.");
            if (ServiceFlags & Tideworks::Wheel) return TEXT("Cross south shutter II to the quay.");
            return TEXT("Cross north shutter I to the quay.");
        }
        if (ServiceFlags & Tideworks::Vent) return TEXT("Turn wheel II beyond the staggered pumps.");
        if (ServiceFlags & Tideworks::Tag) return TEXT("I archive   II lift   III centre or north gallery");
        return TEXT("I north for records or II south for the lift. No tag needed.");
    }
    if(CurrentLocation.X<5600)return TEXT("East to security annex. Transfer 047 remains optional.");
    using namespace Annex3;
    if(!Has(AnnexProgress,Gear))return TEXT("Find the confiscated equipment in the armoury.");
    if(!Has(AnnexProgress,Defeated))return TEXT("Observe Shoot Gunner. Evade, then counterattack.");
    if(!Has(AnnexProgress,Card))return TEXT("Recover security card 3.");
    if(!Has(AnnexProgress,Charge))return TEXT("Search the security store for a breach charge.");
    if(!Has(AnnexProgress,Breach))return TEXT("Find the repaired panel in the east wall.");
    if(!Has(AnnexProgress,Uniform))return TEXT("Inspect the concealed equipment room.");
    if(bB2Admitted&&EscapeRehearsal::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return UsesAuthoredLateCards()?FinalStatus():TEXT("Optional timed route: start west, confirm either marker, finish east.");
    if(bB2Admitted&&TX55::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return bTX55Disabled?TEXT("TX-55 offline. Find the eastern escape approach."):SurveyBriefingState()!=LateContact::Briefing::Ready?SurveyBriefingHint():UsesAuthoredLateCards()&&TX55::Complete(TX55Progress)?TEXT("Confirm the objective at the east station."):TEXT("Read the survey chart; record the three matching displays in any order.");
    if(bB2Admitted&&Duck::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z)){
        const FString Hint=LateAccessHint(8);
        if(!Hint.IsEmpty())return Hint;
        return Duck::Has(DuckProgress,Duck::Victory)?DuckStatus():TEXT("Observe the protected contacts. Release them after a clean trial.");
    }
    if(bB2Admitted&&Brad::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z)){
        const FString Hint=LateAccessHint(7);
        if(!Hint.IsEmpty())return Hint;
    }
    if(bB2Admitted&&Flooded::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Reach the next dry refuge. Either outer walkway remains safe.");
    if(bB2Admitted&&DesertTwo::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Follow the ridge or the service posts east to Building 3.");
    if(bB2Admitted&&B2Drain::Second(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z)){
        if(UsesAuthoredLateCards()&&!LateContact::Has(LateContacts,LateContact::Reported))return SurveyBriefingHint();
        return TEXT("Survey the thermal and paired security wings. Return lift stays open.");
    }
    if(bB2Admitted&&B2Drain::Basement(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))
        return B2Drain::Has(WorksProgress,B2Drain::Six)?TEXT("Card 6 secured. Return to 1F by the north lift."):
            TEXT("Search the records room west of the pumps.");
    if(bB2Admitted&&B2Drain::Upstairs(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))
        return B2Drain::Has(WorksProgress,B2Drain::Card)?TEXT("Card 5 secured. Take the south lift beside the store."):TEXT("Find the issue store beyond the roof plant.");
    if(bB2Admitted&&B2Drain::Ground(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z)){
        if(B2Drain::Has(WorksProgress,B2Drain::Six))return TEXT("Card 6 secured. Use the signed 2F lift east of Door 05.");
        if(CurrentLocation.X>B2Drain::Gate)return TEXT("Take the south lift to the basement. Radio spares in the drain.");
        if(B2Drain::Has(WorksProgress,B2Drain::Card))return TEXT("Card 5 opens the lower lobby east of the lift.");
        return CurrentLocation.X<37500?TEXT("Reach the north lift via the lane or drain walk."):TEXT("Take the north lift to the roof issue store.");
    }
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&B2Entry::InArea(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return B2Entry::Inside(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z)?TEXT("Follow the works signs east to the north lift."):TEXT("Personnel inspection at the shutter.");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&TankGame::InArena(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TankProgress>=TankGame::Goals?TEXT("Vehicle post secure. B2 entrance ahead."):TEXT("Observe the vehicle post. The supply lorry carries mines.");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&Desert::InSector(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Survey the supply road. East checkpoint ahead.");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt))return RoofJourney::Has(RoofJourneyState,RoofJourney::Card4)?TEXT("Card 4 secured. Survey the courtyard or return."):TEXT("Search the service rooms for Card 4.");
    if(CurrentLocation.X>11420)return UpperObjective();
    return CurrentLocation.X>10020?TEXT("Continue east to the utility wing; reserve available."):
        TEXT("Enemy uniform recovered. Continue east to the service landing.");
}

FString AMGGrayFoxMission::GetPacingHint() const
{
    if(VictorySave.Pending()||ArrivalSave.Pending())return FString();
    if(bOpeningActive&&CurrentLocation.Y>=1000)return BellHint();
    if(bOpeningActive&&CurrentLocation.X<-9600)return bWadersOwned?TEXT("Equip waders for the shallow route; the dry road remains open."):TEXT("Lorry 01 holds optional waders. Observe the road patrol before crossing.");
    if(bOpeningActive&&Ventilation::InWing(CurrentLocation.X,CurrentLocation.Y))return Opening::Has(OpeningProgress,Opening::VentOff)?TEXT("Ventilation isolated. Both exits lead back to security."):TEXT("Gas mask equipped protects you. Both airlocks remain open.");
    if(bOpeningActive)return IsOpeningIntro()?TEXT("E / X   Skip briefing"):TEXT("Observe patrols. Use cover and check supply consoles.");
    if(bB2Admitted&&EscapeRehearsal::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z)){
        if(!UsesAuthoredLateCards())return TEXT("The practice clock is separate from the campaign. Return west at any time.");
        if(CampaignEscapeRun.At==EscapeRehearsal::State::Running)return TEXT("Leaving west cancels the clock. Either route leads east.");
        if(FinalFight.Active)return TEXT("Use cover during warning. Counter during recovery.");
        return TEXT("West supply and return remain available.");
    }
    if(bB2Admitted&&TX55::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return SurveyBriefingState()==LateContact::Briefing::Ready?TEXT("The chart is repeatable. Both side routes and the west refuge remain open."):SurveyBriefingHint();
    if(bB2Admitted&&Duck::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Wait for a clear contact; the west reserve and return stay open.");
    if(bB2Admitted&&Flooded::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Equip diving air for the longer marked crossing, or use a dry edge.");
    if(bB2Admitted&&DesertTwo::Local(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Follow the ridge or service posts. Both routes return west.");
    if(bB2Admitted&&B2Drain::Second(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Read sector signs before crossing; use either safe edge. Return lift to the west.");
    if(bB2Admitted&&B2Drain::Basement(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))
        return B2Drain::Has(WorksProgress,B2Drain::Antenna)?TEXT("Call Schneider or follow the floor stripes."):
            TEXT("Radio spares in the 1F drain. The north lift works without them.");
    if(bB2Admitted&&B2Drain::Upstairs(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))
        return TEXT("Both paths reach the store. The south lift is outside its door.");
    if(bB2Admitted&&B2Drain::Ground(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))
        return B2Drain::Has(WorksProgress,B2Drain::Parked)?TEXT("Bay 01 is clear around the parked machine."):
            TEXT("Pass in a bay or follow the drain grilles.");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&B2Entry::InArea(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return B2Entry::Inside(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z)?TEXT("West shutter provides return access."):TEXT("Personnel check. Change out of sight behind the south screen.");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&TankGame::InArena(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Read the vehicle movement. Return west for supplies.");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&Desert::InSector(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return TEXT("Survey with detector; lorry on south road. Return west freely.");
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt))return TEXT("East service passage. West maintenance return.");
    if(Annex3::LandingOpen(AnnexProgress)&&CurrentLocation.X>11420){
        if(CurrentLocation.X<14400)return TEXT("Power switch or side walkway. Equipment in both stores.");
        if(!UpperWing::Has(UpperProgress,UpperWing::KidDefeated))return TEXT("Avoid suppression. Counter during reload. Reserve west.");
        if(CurrentLocation.X>=Roof::BridgeEnd)return TEXT("Parachute selected for departure. Retreat west if unprepared.");
        if(CurrentLocation.X>=Roof::DeckStart)return TEXT("Suit for the direct catwalk, or follow the sheltered service catwalk.");
        return TEXT("Parachute store east. Return west at any time.");
    }
    const uint32 Level = GetHintLevel();
    if (!Level) return FString();
    if (!(Flags & MG_FOX_FIRST_WALL_BREACHED))
        return Level == 1 ? TEXT("The concrete has not all aged the same way.")
                          : TEXT("Look for an altered join in the wall. Examine it up close.");
    if (!(Flags & MG_FOX_RESCUED))
        return Level == 1 ? TEXT("Someone is waiting further inside this room.")
                          : TEXT("The prisoner near the middle of the room is Gray Fox.");
    if (!(Flags & MG_FOX_EXIT_WALL_BREACHED))
        return Level == 1 ? TEXT("Old work and new repairs might meet again.")
                          : TEXT("Investigate the unusual section of the next barrier.");
    if((Flags&MG_FOX_LEFT_PRISON)&&CurrentLocation.X>=5600){
        using namespace Annex3;
        if(!Has(AnnexProgress,Gear))return TEXT("Find the armoury console.");
        if(!Has(AnnexProgress,Defeated))return TEXT("Use the recovery window. Retreat west for ammunition.");
        if(!Has(AnnexProgress,Card))return TEXT("Observe the camera sweep near Card 3.");
        if(!Has(AnnexProgress,Charge))return TEXT("The next store holds the charge.");
        if(!Has(AnnexProgress,Breach))return TEXT("Look for altered concrete in the east wall.");
        if(!Has(AnnexProgress,Uniform))return TEXT("Inspect the concealed cache.");
        return CurrentLocation.X>10020?TEXT("Utility wing east; return west at any time."):TEXT("The service landing is through the east door.");
    }
    if (Gallery::Inside(CurrentLocation.X,CurrentLocation.Y))
        return bCrewLine?TEXT("The crew can back up the register entry."):TEXT("Find the two reels beneath three amber strips.");
    if (CurrentLocation.X<1400) return TEXT("Pass the screen and head through the striped arch.");
    if (CurrentLocation.X>3920) return TEXT("The lift is in the south-east corner.");
    if (ServiceFlags & Tideworks::Open) return TEXT("Cross an open shutter. All routes lead to the lift.");
    if (ServiceFlags & Tideworks::Vent) return TEXT("Loop around the tall tanks. The wheel is near II.");
    if (ServiceFlags & Tideworks::Tag) return TEXT("Three bars mark the centre override. Face the lit post.");
    return Level==1 ? TEXT("Match the bars on each post to a shutter.")
                    : TEXT("Look along the north wall for the single-bar relay.");
}

void AMGGrayFoxMission::RecordMissionEvent(MissionRecord::Event Event){
    if(!bPlayerInitialised||bCheckpointReadOnly||!GetWorld())return;
    if(CampaignClear)return;
    Record.Record(Event);
}
TArray<FString> AMGGrayFoxMission::GetMissionRecordLines()const{
    using MissionRecord::Event;
    const unsigned Seconds=unsigned(Record.FieldSeconds);
    const TCHAR* Scope=CheckpointSlots::IsPractice(GetWorld())?TEXT("PRACTICE"):
        Record.FromDeployment?TEXT("DEPLOYMENT"):TEXT("PARTIAL HISTORY");
    const unsigned Finds=unsigned(bWadersOwned)+unsigned(bBinocularsOwned)+unsigned(bSilencerOwned)+unsigned(bCardboardOwned);
    return {
        FString::Printf(TEXT("RECORD / %s   FIELD %02u:%02u:%02u   CLASS %u"),Scope,Seconds/3600,(Seconds/60)%60,Seconds%60,Rescue.Class()),
        FString::Printf(TEXT("GUARD SIGHTINGS %u   CCTV ALARMS %u   REPORTS %u"),Record.Get(Event::GuardSight),Record.Get(Event::CameraAlarm),Record.Get(Event::Report)),
        FString::Printf(TEXT("KNOCKOUTS %u   GUARD DEFEATS %u   ROUNDS %u"),Record.Get(Event::Knockout),Record.Get(Event::GuardDefeat),Record.Get(Event::SmallArmsShot)),
        FString::Printf(TEXT("RESCUED %u   HARMED %u   OPTIONAL KIT %u/4"),RescueRank::Count(Rescue.Rescued),RescueRank::Count(Rescue.Harmed),Finds)
    };
}
FString AMGGrayFoxMission::GetMissionLogText() const
{
    if(bOpeningActive&&BellHouse::YardOpen(OpeningProgress))return Opening::Has(OpeningProgress,Opening::Intel)?
        TEXT("Yard return open by the lift. Prisoner reported a transfer to the secret cells."):
        TEXT("Yard return open by the lift. The supply passage works both ways.");
    if(bOpeningActive)return Opening::Has(OpeningProgress,Opening::Intel)?TEXT("Prisoner intel: Gray Fox was moved to the secret cells."):TEXT("Operation Intrude N313: locate Gray Fox and investigate Outer Heaven.");
    if (!(Flags & MG_FOX_RESCUED)) return FString();
    if(CurrentLocation.X>=5600&&(Flags&MG_FOX_LEFT_PRISON)){
        const FString Lead=TransferOutcome?FString(UTF8_TO_TCHAR(Freight::Lead(TransferOutcome))):FString(TEXT("Gray Fox: locate the scientist. Transfer 047 optional."));
        return GetObjectiveText()+TEXT(" / ")+Lead;
    }
    if (TransferOutcome){
        const FString Lead(UTF8_TO_TCHAR(Freight::Lead(TransferOutcome)));
        return bHeardTape?Lead+TEXT("    Tape cut from 9 min to 11 sec."):Lead;
    }
    if (Flags & MG_FOX_LEFT_PRISON) return TEXT("The scientist's equipment is listed on 047. Use the lift again to follow Vale's account.");
    if (bCopiedSeal && (ServiceFlags&Tideworks::Record))
        return TEXT("047   /   Sealed empty at 22:50. Vale added at 23:40. Both copies can be shown directly to Len.");
    if (bCopiedSeal) return TEXT("Scientist lead   /   047 sealed empty at 22:50. Compare the copy with the freight register.");
    if (ServiceFlags & Tideworks::Record) return TEXT("047   /   Control added Vale at 23:40. Compare the entry with the yard register.");
    if (ServiceFlags & Tideworks::Intake) return TEXT("I   North relay     II   Vent + wheel     III   Service tag     /     Lift at south-east end");
    // Temporary paraphrase; not a verbatim line from the licensed J2ME script.
    return TEXT("GRAY FOX INTEL: Metal Gear is real. Seek the scientist who designed it. "
                "Your equipment is still missing. Continue the infiltration.");
}

FString AMGGrayFoxMission::GetRecentDialogue() const
{
    return DialogueTimeRemaining > 0.f ? Dialogue : FString();
}


FString AMGGrayFoxMission::GetTransceiverDialogue(int32 Channel) const
{
    if(VictorySave.Pending()||ArrivalSave.Pending())return GetObjectiveText();
    CodecExpansion::Evidence E;
    E.finalDirective=UsesAuthoredLateCards()&&bTX55Disabled;E.finalRefused=FinalProgress!=0;
    E.finalEscape=CampaignEscapeRun.At==EscapeRehearsal::State::Running;
    E.opening=bOpeningActive;E.atCourt=RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt);
    const auto P=CurrentLocation;
    // Local optional contact calls use the same checked-in paired transcript register.
    E.lateLocal=(E.atCourt&&(LateContact::LabContact(P.X,P.Y,P.Z)||LateContact::EastLinkLocal(P.X,P.Y,P.Z)))||
        (!E.atCourt&&(LateContact::B1Contact(P.X,P.Y,P.Z)||LateContact::WestLinkLocal(P.X,P.Y,P.Z)));
    E.lateRequest=LateContact::Has(LateContacts,LateContact::Request);
    E.lateReleased=LateContact::Has(LateContacts,LateContact::Released);
    E.lateReported=LateContact::Has(LateContacts,LateContact::Reported);
    E.lateLink=LateContact::Has(LateContacts,LateContact::LinkOpen);
    E.survey=E.atCourt&&bB2Admitted&&B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&DesertTwo::Local(P.X,P.Y,P.Z);
    E.surveySeen=DesertTwo::Has(DesertTwoProgress,DesertTwo::North)||DesertTwo::Has(DesertTwoProgress,DesertTwo::South);
    E.surveyArrival=DesertTwo::Has(DesertTwoProgress,DesertTwo::Arrival);
    E.works=bB2Admitted&&B2Drain::District(P.X,P.Y,P.Z);
    E.basement=B2Drain::Basement(P.X,P.Y,P.Z);
    E.antenna=B2Drain::Has(WorksProgress,B2Drain::Antenna);
    E.card6=B2Drain::Has(WorksProgress,B2Drain::Six);
    E.worksRoof=B2Drain::Upstairs(P.X,P.Y,P.Z);
    E.hold=B2Drain::Has(WorksProgress,B2Drain::Parked);E.card5=B2Drain::Has(WorksProgress,B2Drain::Card);
    E.b2=B2Entry::InArea(P.X,P.Y,P.Z);E.b2Inside=B2Entry::Inside(P.X,P.Y,P.Z);
    E.tank=TankGame::InArena(P.X,P.Y,P.Z);E.tankWon=TankProgress>=TankGame::Goals;
    E.desert=Desert::InSector(P.X,P.Y,P.Z);E.card4=RoofJourney::Has(RoofJourneyState,RoofJourney::Card4);
    E.roofReady=UpperWing::RoofReady(UpperProgress);
    E.detectorRoom=RoofJourney::InDetector(P.X,P.Y,P.Z);E.detector=RoofJourney::Has(RoofJourneyState,RoofJourney::Detector);
    E.lookout=P.X>=Roof::BridgeEnd&&P.X<Roof::End&&Roof::Level(P.Z);
    E.hindWon=bHindDefeated;E.deck=P.X>=Roof::DeckStart&&P.X<Roof::BridgeEnd&&Roof::Level(P.Z);
    const bool LateFloor=E.atCourt&&bB2Admitted&&B2Drain::Has(WorksProgress,B2Drain::OnSecond);
    E.flooded=LateFloor&&Flooded::Local(P.X,P.Y,P.Z);
    E.floodGear=Flooded::Has(FloodedProgress,Flooded::Gear);
    E.floodExit=Flooded::Has(FloodedProgress,Flooded::Exit);
    E.duck=LateFloor&&Duck::Local(P.X,P.Y,P.Z);
    E.duckWon=Duck::Has(DuckProgress,Duck::Victory);
    E.duckReleased=Duck::Has(DuckProgress,Duck::RescueA)&&Duck::Has(DuckProgress,Duck::RescueB);
    E.tx=LateFloor&&TX55::Local(P.X,P.Y,P.Z);
    E.briefingNeeded=UsesAuthoredLateCards()&&LateFloor&&!E.lateReported&&(E.tx||P.X<45800);
    E.txChart=TX55::Has(TX55Progress,TX55::Brief);
    E.txComplete=TX55::Complete(TX55Progress);
    E.txCampaign=UsesAuthoredLateCards();E.txDisabled=bTX55Disabled;
    E.escape=LateFloor&&EscapeRehearsal::Local(P.X,P.Y,P.Z);
    E.escapeComplete=EscapeRehearsal::Has(EscapeRehearsalProgress,EscapeRehearsal::Completed);
    const auto Context=CodecExpansion::Select(E);
    if(Context!=CodecExpansion::Context::None){
        const char* Line=CodecExpansion::Reply(Context,Channel==0,E.txCampaign&&E.lateRequest);
        return FString(UTF8_TO_TCHAR(Line));
    }
    if(!bOpeningActive&&CurrentLocation.X>11420){
        if(UpperWing::Has(UpperProgress,UpperWing::KidDefeated)){
            if(Channel==0)return TEXT("SCHNEIDER: The outer walkway skirts the vents. Follow it to the sheltered crossing.");
            if(!UpperWing::Has(UpperProgress,UpperWing::Parachute))
                return TEXT("BIG BOSS: Recover the parachute before you attempt to leave the roof.");
            return TEXT("BIG BOSS: Keep the parachute packed. Wear the blast suit to cross in the wind.");
        }
        if(Channel==0)return TEXT("SCHNEIDER: The security floor can be isolated. Use the goggles to see the beam.");
        return TEXT("BIG BOSS: Watch his movement. He cannot keep firing while he reloads.");
    }
    if(bOpeningActive&&CurrentLocation.Y>=1000&&Channel==0)return BellHint();
    if(bOpeningActive)return Channel==0?TEXT("SCHNEIDER: Supply consoles and numbered doors are worth checking."):
        TEXT("BIG BOSS: Avoid patrols. Your mission is to locate Gray Fox.");
    // Remake-authored dialogue; Schneider knows architecture, not this prison layout.
    if((Flags&MG_FOX_LEFT_PRISON)&&CurrentLocation.X>=5600){
        if(Channel==0)return Annex3::Has(AnnexProgress,Annex3::Defeated)?
            TEXT("SCHNEIDER: Look for repair seams in the security store.\nSNAKE: I'll check the walls."):
            TEXT("SCHNEIDER: Use the machinery as cover.\nSNAKE: I'll watch his movements.");
        if(E.txCampaign&&E.lateRequest)
            return FString(UTF8_TO_TCHAR(CodecExpansion::Read(CodecExpansion::Context::LateRequest).Command));
        return Annex3::Has(AnnexProgress,Annex3::Gear)?
            TEXT("BIG BOSS: Keep moving. Find the scientist.\nSNAKE: Understood."):
            TEXT("BIG BOSS: Recover your equipment first.\nSNAKE: On my way.");
    }
    if (Channel == 0)
    {
        if (!(Flags & MG_FOX_FIRST_WALL_BREACHED))
            return TEXT("SCHNEIDER: I helped design parts of Outer Heaven.\n"
                        "SCHNEIDER: Before they altered the plans.\n"
                        "SNAKE: Altered how?\n"
                        "SCHNEIDER: They sealed old passages with new work.\n"
                        "SCHNEIDER: Some of it was rushed. I never saw\n"
                        "SCHNEIDER: the prison plans, Snake.\n"
                        "SNAKE: Understood.");
        if (!(Flags & MG_FOX_RESCUED))
            return TEXT("SCHNEIDER: You found a way through?\n"
                        "SCHNEIDER: Keep your bearings. I never saw the\n"
                        "SCHNEIDER: prison plans. I can't map your route.");
        if (!(Flags & MG_FOX_EXIT_WALL_BREACHED))
            return TEXT("SCHNEIDER: If they've modified this area,\n"
                        "SCHNEIDER: the original structure might show it.\n"
                        "SCHNEIDER: I can't tell you where.");
        return TEXT("SCHNEIDER: Stay alert. I don't know this area.\n"
                    "SCHNEIDER: Use what the building tells you.");
    }

    if (!(Flags & MG_FOX_FIRST_WALL_BREACHED))
        return TEXT("BIG BOSS: Snake, you're in a tight spot.\n"
                    "BIG BOSS: Check the wall. There may be a way through.\n"
                    "SNAKE: How do you know?\n"
                    "BIG BOSS: You're on site. See what you can find.");
    if (!(Flags & MG_FOX_RESCUED))
        return TEXT("BIG BOSS: Find Gray Fox. Don't lose sight of\n"
                    "BIG BOSS: the objective.");
    return TEXT("BIG BOSS: Continue the mission, Snake.\n"
                "BIG BOSS: Stay alert.");
}

bool AMGGrayFoxMission::HasIncomingTransceiverPrompt() const
{
    // Accessibility preference suppresses unsolicited prompts, not manual radio.
    if(const auto* P=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));P&&!P->GetPreferences().AutomaticHints)return false;
    // Optional prompt, never an automatic/interruption-triggered radio call.
    return bPlayerInitialised && !bUnderAlert && (Flags & MG_FOX_CAPTURED) &&
           !(Flags & MG_FOX_FIRST_WALL_BREACHED) && GetHintLevel() >= 1;
}


void AMGGrayFoxMission::Tick(float Dt)
{
    Super::Tick(Dt);
    InitializePlayerIfReady();
    if (!bPlayerInitialised) return;
    const auto* RecordPlayer=Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
    if(RecordPlayer&&RecordPlayer->IsGameOver())return;
    if(CampaignClear)return;
    if(RecordPlayer&&RecordPlayer->GetHealth()>0.f){
        const auto* E=RecordPlayer->GetEquipment();
        Record.Advance(Dt,!IsOpeningIntro()&&!RecordPlayer->IsCodecOpen()&&!RecordPlayer->IsMissionLogVisible()&&
            (!E||(!E->IsItemWindowOpen()&&!E->IsWeaponWindowOpen())));
    }
    if(bOpeningActive){
        DialogueTimeRemaining=FMath::Max(0.f,DialogueTimeRemaining-Dt);
        TickOpening(Dt,Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0)));
        TickLocationIdentity(Dt,RecordPlayer);
        return;
    }
    ElapsedSinceBeat += FMath::Max(0.f, Dt);
    DialogueTimeRemaining = FMath::Max(0.f, DialogueTimeRemaining - Dt);
    if (IsValid(FoxProxy))
    {
        if (Flags & MG_FOX_RESCUED)
            RescueSeconds = FMath::Min(1.35f, RescueSeconds + FMath::Max(0.f, Dt));
        const Foundry::Posture Stance = Foundry::Recovery(RescueSeconds);
        const float Breath = .85f * FMath::Sin(GetWorld()->GetTimeSeconds() * 2.1f);
        MGFoundry::Pose(FoxProxy->GetStaticMeshComponent(),float(Stance.Lean) + Breath, float(Stance.Bow));
    }
    if(ExitGlow){
        const float Fade=FMath::SmoothStep(0.f,1.35f,RescueSeconds);
        ExitGlow->SetIntensity(FirstActLookdev::ExitLight((Flags&MG_FOX_RESCUED)!=0,(Flags&MG_FOX_EXIT_WALL_BREACHED)!=0,Fade));
    }
    UpdateGuardAlert();
    AMGPlayerCharacter* Player =
        Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (Player)
    {
        const FVector CurrentPosition = Player->GetActorLocation();
        const APlayerController* PC = Cast<APlayerController>(Player->GetController());
        const FRotator View = PC ? PC->GetControlRotation() : Player->GetActorRotation();
        // Count purposeful movement or camera scanning as engagement. No hint
        // is given just because a curious player spends 28 seconds exploring.
        const bool bExploring = bHasObservedPlayer &&
            (FVector::Dist2D(CurrentPosition, LastObservedPlayerLocation) > 2.5f ||
             FMath::Abs(FMath::FindDeltaAngleDegrees(View.Yaw, LastObservedViewRotation.Yaw)) > 0.35f ||
             FMath::Abs(View.Pitch - LastObservedViewRotation.Pitch) > 0.35f);
        SecondsSinceExploration = bExploring ? 0.f :
            SecondsSinceExploration + FMath::Max(0.f, Dt);
        LastObservedPlayerLocation = CurrentPosition;
        LastObservedViewRotation = View;
        bHasObservedPlayer = true;
    }
    if (Player)
    {
        CurrentLocation=Player->GetActorLocation();
        TickUpperWing(Dt,Player);
        TickDesert(Player);
        TickTank(Dt,Player);
        TickB2Entry(Dt,Player);
        TickDrainage(Dt,Player);
        TickVictoryCheckpoint(Dt,Player);
        if((Flags&MG_FOX_EXIT_WALL_BREACHED)&&!(Flags&MG_FOX_LEFT_PRISON)&&!bCheckpointReadOnly&&Player->GetHealth()>0.f){
            const uint32 Next=Gallery::Enter(ServiceFlags,CurrentLocation.X,CurrentLocation.Y);
            if(Next==ServiceFlags)ArrivalSave={};
            else{
                const bool WasPending=ArrivalSave.Pending();
                ArrivalSave.Tick(Dt,[&]{return CommitService(Next,Player);});
                if(!WasPending&&ArrivalSave.Pending())Player->NotifyFeedback(TEXT("ARRIVAL NOT SAVED / RETRYING"),TEXT("denied"));
                else if(WasPending&&!ArrivalSave.Pending())Player->NotifyFeedback(TEXT("CHECKPOINT SAVED"),TEXT("select"));
            }
        }
    }
    TickLocationIdentity(Dt,RecordPlayer);
}

void AMGGrayFoxMission::StartNewCampaign()
{
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("NewCampaign"));
}
void AMGGrayFoxMission::RestartMission()
{
    if(bCheckpointReadOnly)return;
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,
        CheckpointSlots::IsPractice(GetWorld())?FString(TEXT("RescuePractice")):FString::Printf(TEXT("CampaignRetry?Difficulty=%d"),int(CampaignDifficulty)));
}

LocationIdentity::Id AMGGrayFoxMission::ReadLocationIdentity(const FVector& P) const
{
    using Id=LocationIdentity::Id;
    if(!bPlayerInitialised||bCheckpointReadOnly)return Id::None;
    if(bOpeningActive){
        if(P.Y>=1000)return Id::BellHouse;
        if(P.X<-9600)return Id::Coast;
        return P.X<-7200?Id::Perimeter:Id::Security;
    }
    const bool Court=RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt);
    if(bB2Admitted&&Court){
        if(B2Drain::Has(WorksProgress,B2Drain::OnSecond)){
            if(EscapeRehearsal::Local(P.X,P.Y,P.Z))return Id::Rehearsal;
            if(TX55::Local(P.X,P.Y,P.Z))return Id::Observation;
            if(Duck::Local(P.X,P.Y,P.Z))return Id::Detention;
            if(Flooded::Local(P.X,P.Y,P.Z))return Id::Flooded;
            if(DesertTwo::Local(P.X,P.Y,P.Z))return Id::DesertTwo;
            if(B2Drain::Second(P.X,P.Y,P.Z))return Id::B2Second;
        }
        if(B2Drain::Basement(P.X,P.Y,P.Z))return Id::B2Basement;
        if(B2Drain::Upstairs(P.X,P.Y,P.Z))return Id::B2Roof;
        if(B2Drain::Ground(P.X,P.Y,P.Z))return Id::B2Works;
    }
    if(Court){
        if(B2Entry::InArea(P.X,P.Y,P.Z))return Id::B2Receiving;
        if(TankGame::InArena(P.X,P.Y,P.Z)||Desert::InSector(P.X,P.Y,P.Z))return Id::DesertOne;
        if(RoofJourney::InCourt(P.X,P.Y,P.Z))return Id::Courtyard;
        return Id::None;
    }
    if(Annex3::LandingOpen(AnnexProgress)&&P.X>=Roof::DeckStart&&P.X<=Roof::End)return Id::Roof;
    if(Annex3::LandingOpen(AnnexProgress)&&P.X>10020&&P.X<Roof::DeckStart)return Id::Utility;
    if((Flags&MG_FOX_LEFT_PRISON)&&P.X>=5600&&P.X<=10020)return Id::Annex;
    if((Flags&MG_FOX_EXIT_WALL_BREACHED)&&P.X>=1400&&P.X<5600)return Id::Tideworks;
    if(P.X<1400)return Id::Prison;
    return Id::None;
}
void AMGGrayFoxMission::TickLocationIdentity(float Dt,const AMGPlayerCharacter* Player)
{
    if(!Player||Player->IsTitleScreen()||Player->IsGameOver()||Player->GetHealth()<=0.f){
        LocationArrival.Clear();return;
    }
    const auto* E=Player->GetEquipment();
    const auto Local=ReadLocationIdentity(Player->GetActorLocation());
    // Leave existing arrival fades, camera handoff, dialogue, danger cues and
    // the checkpoint transaction alone. Never take control for a location card.
    const bool Quiet=!IsOpeningIntro()&&!ServiceCar.Moving&&!bUnderAlert&&
        !IsAnnexBossActive()&&!IsTankEngaged()&&!BradCycle.Active&&!DuckTrial.Active&&
        EscapeRun.At!=EscapeRehearsal::State::Running&&CampaignEscapeRun.At!=EscapeRehearsal::State::Running&&!FinalFight.Active&&
        !(GetHind()&&GetHind()->IsEngaged())&&!ThermalCycle.Enabled&&!bFloodedWet&&!bGasWarning&&
        !ArrivalSave.Pending()&&!VictorySave.Pending()&&DialogueTimeRemaining<=0.f&&
        !Player->IsCodecOpen()&&!Player->IsMissionLogVisible()&&!Player->IsBinocularActive()&&
        !Player->IsAiming()&&!Player->IsEvading()&&!Player->HasIncomingRadioOffer()&&
        Player->GetPerformanceHurt()<=0.f&&Player->GetPerformanceRecoil()<=0.f&&
        (!E||(!E->IsItemWindowOpen()&&!E->IsWeaponWindowOpen()&&E->GetEquipmentFeedback().IsEmpty()))&&
        Player->ReadSecurityPresentation().Threat==0;
    LocationArrival.Step(Dt,Local,Quiet);
}
FString AMGGrayFoxMission::GetArrivalTitle() const
{
    using Id=LocationIdentity::Id;
    // Deliberately use local physical names rather than future events,
    // objectives, boss identities, plot revelations or claimed canon.
    switch(LocationArrival.Shown){
    case Id::Coast:return TEXT("OUTER HEAVEN / COAST");
    case Id::Perimeter:return TEXT("BUILDING 1 / PERIMETER");
    case Id::Security:return TEXT("BUILDING 1 / SECURITY WING");
    case Id::BellHouse:return TEXT("BUILDING 1 / BELL HOUSE");
    case Id::Prison:return TEXT("BUILDING 1 / DETENTION");
    case Id::Tideworks:return TEXT("TIDEWORKS / SERVICE COMPLEX");
    case Id::Annex:return TEXT("BUILDING 1 / SECURITY ANNEX");
    case Id::Utility:return TEXT("BUILDING 1 / UPPER SERVICE WING");
    case Id::Roof:return TEXT("BUILDING 1 / ROOF");
    case Id::Courtyard:return TEXT("BUILDING 1 / COURTYARD");
    case Id::DesertOne:return TEXT("DESERT I / SUPPLY ROAD");
    case Id::B2Receiving:return TEXT("BUILDING 2 / RECEIVING");
    case Id::B2Works:return TEXT("BUILDING 2 / WORKS");
    case Id::B2Roof:return TEXT("BUILDING 2 / ROOF");
    case Id::B2Basement:return TEXT("BUILDING 2 / BASEMENT");
    case Id::B2Second:return TEXT("BUILDING 2 / EAST SERVICE WING");
    case Id::DesertTwo:return TEXT("DESERT II / SURVEY APPROACH");
    case Id::Flooded:return TEXT("BUILDING 3 / FLOODED SERVICE WING");
    case Id::Detention:return UsesAuthoredLateCards()?TEXT("BUILDING 3 / DETENTION"):TEXT("BUILDING 3 / DETENTION TRIAL");
    case Id::Observation:return TEXT("BUILDING 3 / OBSERVATION GALLERY");
    case Id::Rehearsal:return UsesAuthoredLateCards()?TEXT("BUILDING 3 / EAST SERVICE PASSAGE"):TEXT("BUILDING 3 / ESCAPE REHEARSAL");
    default:return FString();
    }
}

FString AMGGrayFoxMission::GetOptionalTransceiverAside(int32 Channel,const AMGPlayerCharacter* Player) const
{
    if(!Player||!bPlayerInitialised||bCheckpointReadOnly)return FString();
    const auto* E=Player->GetEquipment();
    const FVector P=Player->GetActorLocation();
    const bool Quiet=Player->GetHealth()>0.f&&!Player->IsGameOver()&&!Player->IsTitleScreen()&&
        !IsOpeningIntro()&&!ServiceCar.Moving&&!bUnderAlert&&!IsAnnexBossActive()&&
        !ArrivalSave.Pending()&&!VictorySave.Pending()&&DialogueTimeRemaining<=0.f&&!bGasWarning&&
        !Player->IsAiming()&&!Player->IsEvading()&&!Player->IsBinocularActive()&&
        Player->GetVelocity().Size2D()<8.f&&Player->GetNoiseFactor()<=.01f&&
        Player->GetPerformanceHurt()<=0.f&&Player->ReadSecurityPresentation().Threat==0&&
        E&&!E->IsItemWindowOpen()&&!E->IsWeaponWindowOpen();
    return CodecExpansion::PackingAside(Channel==0&&Player->IsCodecOpen(),bOpeningActive,
        CodecExpansion::PackingLocal(P.X,P.Y,P.Z),bCardboardOwned,
        E&&E->IsItemEquipped(TEXT("CARDBOARD_BOX")),Quiet)
        ?FString(UTF8_TO_TCHAR(CodecExpansion::PackingDialogue)):FString();
}

bool AMGGrayFoxMission::HasEncounterPresentationPriority(const FVector& P) const
{
    // Existing encounter controllers own warning and recovery timing.
    // Optional trials only own presentation inside their actual sector.
    return IsAnnexBossActive()||IsTankEngaged()||
        (GetHind()&&GetHind()->IsEngaged())||IsBradActive()||
        (ThermalCycle.Enabled&&FireSector::InApproach(P.X,P.Y,P.Z))||
        (DuckTrial.Active&&Duck::Local(P.X,P.Y,P.Z))||
        (FinalFight.Active&&EscapeRehearsal::FinalLocal(P.X,P.Y,P.Z))||
        (CampaignEscapeRun.At==EscapeRehearsal::State::Running)||
        (EscapeRun.At==EscapeRehearsal::State::Running&&EscapeRehearsal::Local(P.X,P.Y,P.Z));
}
