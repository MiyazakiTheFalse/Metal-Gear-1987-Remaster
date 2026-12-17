#include "MGGrayFoxMission.h"
#include "MGFireTrooper.h"
#include "MGEquipmentComponent.h"
#include "MGEquipmentPickup.h"
#include "MGFoundry.h"
#include "MGKeycardRules.h"
#include "MGCheckpointSlots.h"
#include "MGPlayerCharacter.h"
#include "MGSecurityDoor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace {
void WorksSound(const AActor* Source,const TCHAR* Cue){
    if(!IsValid(Source))return;
    const FString Ref=FString::Printf(TEXT("/Game/Feedback/%s.%s"),Cue,Cue);
    if(auto* S=LoadObject<USoundBase>(nullptr,*Ref))
        UGameplayStatics::PlaySoundAtLocation(Source,S,Source->GetActorLocation(),.65f);
}
}

void AMGGrayFoxMission::CreateDrainage(){
    namespace D=B2Drain;
    auto Deck=[this](FName Tag,D::Rect P,int Z){
        SpawnBlock(Tag,FVector(P.X,P.Y,Z-150),FVector(P.W*.01,P.D*.01,1),true);
    };
    auto Wall=[this](D::Rect R,int Z){
        const bool Pump=Z==-D::Rise&&R.X==D::PumpIsland.X&&R.Y==D::PumpIsland.Y;
        SpawnBlock(Pump?TEXT("B2PumpIsland"):TEXT("Annex3Structure"),FVector(R.X,R.Y,Z+90),FVector(R.W*.01,R.D*.01,3.8),true);
    };
    auto Sign=[this](int X,int Y,int Z,int Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(FVector(X,Y,Z));T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(20.f);T->SetText(FText::FromString(Label));
        T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();
    };
    auto Station=[this](D::Point P,int Z,int Marks){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,Z-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),Marks,false);}
        return A;
    };
    Deck(TEXT("B2DrainDeck"),D::GroundFloor,0);
    Deck(TEXT("B2RoofDeck"),D::RoofFloor,D::Rise);
    Deck(TEXT("B2BasementDeck"),D::BasementFloor,-D::Rise);
    Deck(TEXT("Annex3Floor"),D::SecondFloor,D::SecondZ);
    for(auto R:D::SecondWalls)Wall(R,D::SecondZ);
    for(auto R:D::BasementWalls)Wall(R,-D::Rise);
    for(auto R:D::GroundWalls)Wall(R,0);
    for(auto R:D::RoofWalls)Wall(R,D::Rise);
    for(int Z:{-D::Rise,0,D::Rise}){
        for(int X=Z>0?38100:Z<0?36000:34500;X<(Z>0?D::RoofEnd:D::End);X+=900){
            auto* Light=NewObject<UPointLightComponent>(this);
            Light->SetWorldLocation(FVector(X,Z<0?((X/900)%2?600:-600):0,Z+275));Light->SetIntensity(5600.f);
            Light->SetAttenuationRadius(1150.f);Light->SetCastShadows(false);
            Light->SetLightColor(Z?FLinearColor(.74f,.86f,1.f):FLinearColor(1.f,.79f,.52f));
            AddInstanceComponent(Light);Light->RegisterComponent();
        }
    }
    ScaleDesk=Station(D::Desk,0,1);
    LiftDownstairs=Station(D::Departure(false),0,2);
    LiftUpstairs=Station(D::Departure(true),D::Rise,2);
    BasementDown=Station(D::ToBasement,0,2);
    BasementUp=Station(D::ToFirst,-D::Rise,2);
    SecondUp=Station(D::ToSecond,0,3);
    SecondDown=Station(D::SecondReturn,D::SecondZ,2);
    for(int X:{42500,43400,44400,45300}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,D::SecondZ+275));
        L->SetIntensity(4600.f);L->SetAttenuationRadius(1000.f);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(.78f,.86f,.91f));AddInstanceComponent(L);L->RegisterComponent();
    }
    Sign(39100,815,140,-90,TEXT("2F / CARD 06"));
    Sign(42500,-820,D::SecondZ+140,90,TEXT("RETURN LIFT / 1F"));
    Sign(43100,700,D::SecondZ+140,-90,TEXT("NORTH SERVICE WALK"));
    Sign(43100,-700,D::SecondZ+140,90,TEXT("SOUTH SERVICE WALK"));
    Sign(45400,0,D::SecondZ+180,180,TEXT("THERMAL SERVICE WING / SAFE EDGES"));
    CreateThermalApproach();
    CreateBradArena();
    CreateDesertTwo();
    CreateFloodedSector();
    CreateDuckArena();
    CreateTX55Survey();
    CreateEscapeRehearsal();
    // The space is present, but neither exit substitutes for a verified event.
    InterviewNote=Station(D::ContactDesk,-D::Rise,1);
    CreateLateScientist();
    WorksDoor=CreateNumberedDoor(FVector(D::Gate,0,90),FVector(.48,4,3.8),5);
    auto Supply=[this](D::Point P,int Z,FName Id,D::Bit Bit)->AMGEquipmentPickup*{
        if(D::Has(WorksProgress,Bit))return nullptr;
        auto* Box=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(P.X,P.Y,Z-38),FRotator::ZeroRotator);
        if(Box){
            Box->EquipmentId=Id;Box->Quantity=1;
            Box->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
            MGFoundry::DressConsole(Box->GetStaticMeshComponent(),Bit==D::Antenna?1:3,false);
        }
        return Box;
    };
    if(UsesAuthoredLateCards()){
        auto LateSupply=[&](D::Point P,FName Id,int Card)->AMGEquipmentPickup*{
            if(Keycards::Owns(LateCardFlags,Card))return nullptr;
            auto* Box=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(P.X,P.Y,D::SecondZ-38),FRotator::ZeroRotator);
            if(Box){Box->EquipmentId=Id;Box->Quantity=1;
                Box->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
                MGFoundry::DressConsole(Box->GetStaticMeshComponent(),3,false);}
            return Box;
        };
        LateCardSeven=LateSupply(D::CardSevenSite,TEXT("CARD7"),7);
        LateCardEight=LateSupply(D::CardEightSite,TEXT("CARD8"),8);
        LateDoorSeven=CreateNumberedDoor(FVector(D::DoorSevenX,0,D::SecondZ+90),FVector(.48,10,3.8),7);
        LateDoorEight=CreateNumberedDoor(FVector(D::DoorEightX,0,D::SecondZ+90),FVector(.48,10,3.8),8);
        Sign(51500,0,D::SecondZ+145,180,TEXT("ISSUE 07 / PAIR CLEARANCE"));
        Sign(68150,0,D::SecondZ+145,180,TEXT("ISSUE 08 / CONTACT CLEARANCE"));
    }
    RoofCardBox=Supply(D::Locker,D::Rise,TEXT("CARD5"),D::Card);
    WorksAntenna=Supply(D::RadioBox,0,TEXT("ANTENNA"),D::Antenna);
    LowerCardBox=Supply(D::CardSixBox,-D::Rise,TEXT("CARD6"),D::Six);
    Sign(34168,0,222,180,TEXT("NORTH LIFT / WORKS"));
    Sign(34666,-646,110,180,TEXT("DRAIN WALK"));
    Sign(34666,535,110,180,TEXT("PASSING BAYS"));
    Sign(D::West,745,127,-90,TEXT("01 / HOLD ON SCALE"));
    Sign(36100,745,127,-90,TEXT("02 / KEEP CLEAR"));
    Sign(37000,745,127,-90,TEXT("03 / KEEP CLEAR"));
    Sign(37532,-595,148,0,TEXT("DRAIN / RECEIVING"));
    Sign(38130,620,136,-90,TEXT("NORTH LIFT / ROOF"));
    Sign(38130,620,D::Rise+136,-90,TEXT("NORTH LIFT / ARRIVALS"));
    Sign(38130,-640,136,90,TEXT("1F / ARRIVALS"));
    Sign(40320,-915,D::Rise+136,90,TEXT("SOUTH LIFT / 1F"));
    Sign(40574,-530,D::Rise+108,180,TEXT("SOUTH LIFT"));
    Sign(38985,0,D::Rise+128,180,TEXT("ISSUE STORE / BOTH SIDES"));
    Sign(40577,0,D::Rise+186,180,TEXT("ISSUE STORE"));
    Sign(41100,590,D::Rise+110,-90,TEXT("SECURITY / 05"));
    Sign(35380,-940,103,90,TEXT("RADIO / SPARES"));
    Sign(39100,-765,116,90,TEXT("SOUTH LIFT / BASEMENT"));
    Sign(39565,0,122,180,TEXT("SOUTH LIFT / RADIO SPARES IN DRAIN"));
    Sign(38400,875,-D::Rise+122,-90,TEXT("NORTH LIFT / 1F"));
    Sign(38190,0,-D::Rise+120,0,TEXT("ISSUE / WEST"));
    Sign(36524,0,-D::Rise+203,0,TEXT("RECORDS"));
    Sign(36000,586,-D::Rise+112,-90,TEXT("SECURITY / 06"));
    Sign(36524,-680,-D::Rise+203,0,TEXT("INTERVIEW"));
    if(D::Has(WorksProgress,D::Parked))WorksCycle.Park();
    WorksMachine=SpawnBlock(TEXT("B2Machine"),FVector(WorksCycle.X,0,20),FVector(4,3.4,2.4),true);
    // The hull owns the whole swept shape. The blade moves inside its footprint.
    if(WorksMachine){
        WorksMachine->Tags.Add(TEXT("MG_Breachable"));
        WorksMachine->GetStaticMeshComponent()->CanCharacterStepUpOn=ECB_No;
        WorksBlade=SpawnBlock(TEXT("B2Blade"),FVector(WorksCycle.X-182,0,-45),FVector(.32,3.4,1),false);
    }
    RefreshDrainage();
}

bool AMGGrayFoxMission::UsesAuthoredLateCards()const{
    return bOpeningCampaign&&!CheckpointSlots::IsPractice(GetWorld());
}
unsigned AMGGrayFoxMission::ValidLateCards(unsigned Raw)const{
    return Keycards::LateMask(Raw,UsesAuthoredLateCards()&&bB2Admitted,
        B2Drain::Has(WorksProgress,B2Drain::Six),Brad::Done(BradProgress),
        Duck::Has(DuckProgress,Duck::Victory)&&Duck::Has(DuckProgress,Duck::RescueA)&&Duck::Has(DuckProgress,Duck::RescueB));
}
void AMGGrayFoxMission::RefreshDrainage(){
    if(auto* Door=Cast<AMGSecurityDoor>(LateDoorSeven))Door->ApplyCardState(LateCardFlags,true);
    if(auto* Door=Cast<AMGSecurityDoor>(LateDoorEight))Door->ApplyCardState(LateCardFlags,true);
    auto RefreshLate=[&](AStaticMeshActor*& Box,int Card){
        if(!IsValid(Box))return;
        if(Keycards::Owns(LateCardFlags,Card)){Box->Destroy();Box=nullptr;return;}
        const bool Available=Keycards::Owns(ValidLateCards(LateCardFlags|Keycards::Bit(Card)),Card);
        Box->SetActorHiddenInGame(!Available);Box->SetActorEnableCollision(Available);
    };
    RefreshLate(LateCardSeven,7);RefreshLate(LateCardEight,8);
    const bool Card=B2Drain::Has(WorksProgress,B2Drain::Card);
    if(auto* Door=Cast<AMGSecurityDoor>(WorksDoor))Door->ApplyCardState(Card?Keycards::Bit(5):0u,bB2Admitted);
    if(B2Drain::Has(WorksProgress,B2Drain::Antenna)&&IsValid(WorksAntenna)){WorksAntenna->Destroy();WorksAntenna=nullptr;}
    if(B2Drain::Has(WorksProgress,B2Drain::Six)&&IsValid(LowerCardBox)){LowerCardBox->Destroy();LowerCardBox=nullptr;}
    if(Card&&IsValid(RoofCardBox)){RoofCardBox->Destroy();RoofCardBox=nullptr;}
}

bool AMGGrayFoxMission::HasWorksMachine()const{return IsValid(WorksMachine);}

FString AMGGrayFoxMission::WorksStatus()const{
    using B2Drain::Phase;
    switch(WorksCycle.At){
    case Phase::WarnWest:return TEXT("DOZER / TWO NOTES / WESTBOUND");
    case Phase::Advance:return TEXT("DOZER / MOVING WEST");
    case Phase::Weigh:return TEXT("DOZER / ON SCALE / BAY 01");
    case Phase::WarnEast:return TEXT("DOZER / REVERSING SOON");
    case Phase::Reverse:return TEXT("DOZER / MOVING EAST");
    case Phase::Rest:return TEXT("DOZER / IDLING");
    case Phase::Held:return TEXT("DOZER / HELD AT BAY 01");
    default:return FString();
    }
}

void AMGGrayFoxMission::TickDrainage(float Dt,AMGPlayerCharacter* Player){
    namespace D=B2Drain;
    TickThermalApproach(Dt,Player);
    TickBrad(Dt,Player);
    TickFlooded(Dt,Player);
    TickDuck(Dt,Player);
    TickTX55(Dt,Player);
    TickEscapeRehearsal(Dt,Player);
    if(!Player||!bB2Admitted||!HasWorksMachine()||WorksCycle.At==D::Phase::Held)return;
    const FVector P=Player->GetActorLocation();
    const bool Local=RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&D::Ground(P.X,P.Y,P.Z)
        &&P.X<38000&&Player->GetHealth()>0.f;
    // cin.11.dozer observes the actual lane. Neither this cue nor a call starts the cycle.
    if(Local&&!bSawWorksMachine&&!bUnderAlert&&D::Mouth(P.X,P.Y,P.Z)){
        if(auto* PC=Cast<APlayerController>(Player->GetController())){
            FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
            const FVector Target=WorksMachine->GetActorLocation();
            FCollisionQueryParams Query(SCENE_QUERY_STAT(B2WorksReveal),false,Player);
            Query.AddIgnoredActor(WorksMachine);
            const bool Facing=FVector::DotProduct(View.Vector(),(Target-Eye).GetSafeNormal())>.82;
            const bool Visible=!GetWorld()->LineTraceTestByChannel(Eye,Target,ECC_Visibility,Query);
            if(D::Reveal(bSawWorksMachine,D::Has(WorksProgress,D::Parked),true,Facing,Visible)){
                bSawWorksMachine=true;
                Dialogue=TEXT("[Bulldozer lane. Three numbered passing bays.]");
                DialogueTimeRemaining=3.f;
            }
        }
    }
    const auto Before=WorksCycle.At;
    const double OldX=WorksCycle.X;
    WorksCycle.Step(Dt,Local,P.X,P.Y,Player->GetCapsuleComponent()->GetScaledCapsuleRadius()+3.);
    if(!Local)return;
    if(OldX!=WorksCycle.X)WorksMachine->SetActorLocation(FVector(WorksCycle.X,0,20));
    const bool Warning=WorksCycle.At==D::Phase::WarnWest||WorksCycle.At==D::Phase::WarnEast;
    if(IsValid(WorksBlade)){
        const double Height=Warning?22.*(1.-WorksCycle.Left/D::Warning):WorksCycle.Moving()?22.:0.;
        WorksBlade->SetActorLocation(FVector(WorksCycle.X-182,0,-45+Height));
    }
    if(WorksCycle.At!=Before){
        if(Warning)WorksSound(WorksMachine,WorksCycle.Westbound?TEXT("works_double"):TEXT("works_reverse"));
        else WorksSound(WorksMachine,WorksCycle.Moving()?TEXT("works_motor"):TEXT("works_stop"));
    }
}

B2Drain::Use AMGGrayFoxMission::FocusedDrainage(const AMGPlayerCharacter* Player)const{
    namespace D=B2Drain;
    if(!Player||!bB2Admitted||!RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt))return D::Use::None;
    const FVector P=Player->GetActorLocation();
    const bool Up=D::Upstairs(P.X,P.Y,P.Z);
    const bool Below=D::Basement(P.X,P.Y,P.Z),Second=D::Second(P.X,P.Y,P.Z);
    if(!D::District(P.X,P.Y,P.Z)||Up!=D::Has(WorksProgress,D::OnRoof)||Below!=D::Has(WorksProgress,D::Below)||Second!=D::Has(WorksProgress,D::OnSecond))return D::Use::None;
    if(Second){
        if(CanReach(Player,SecondDown,175.f))return D::Use::From2F;
        if(UsesAuthoredLateCards()){
            if(!Keycards::Owns(LateCardFlags,7)&&Keycards::Owns(ValidLateCards(LateCardFlags|Keycards::Bit(7)),7)&&CanReach(Player,LateCardSeven,175.f))return D::Use::TakeSeven;
            if(!Keycards::Owns(LateCardFlags,8)&&Keycards::Owns(ValidLateCards(LateCardFlags|Keycards::Bit(8)),8)&&CanReach(Player,LateCardEight,175.f))return D::Use::TakeEight;
            if(!Keycards::Owns(LateCardFlags,7)&&CanReach(Player,LateDoorSeven,185.f))return D::Use::LockedSeven;
            if(!Keycards::Owns(LateCardFlags,8)&&CanReach(Player,LateDoorEight,185.f))return D::Use::LockedEight;
        }
        if(EscapeRehearsal::Local(P.X,P.Y,P.Z))return FocusedEscapeRehearsal(Player);
        if(TX55::Local(P.X,P.Y,P.Z))return FocusedTX55(Player);
        if(Duck::Local(P.X,P.Y,P.Z))return FocusedDuck(Player);
        if(Flooded::Local(P.X,P.Y,P.Z))return FocusedFlooded(Player);
        if(DesertTwo::Local(P.X,P.Y,P.Z))return FocusedDesertTwo(Player);
        if(Brad::Local(P.X,P.Y,P.Z)){
            if(CanReach(Player,BradReserve,175.f))return D::Use::BradReserve;
            if(BradReady()&&CanReach(Player,BradConsole,175.f))return D::Use::BradTrial;
        }
        if(ThermalReady()&&FireSector::InApproach(P.X,P.Y,P.Z)){
            if(CanReach(Player,FireReserveConsole,175.f))return D::Use::FireReserve;
            if(IsValid(FireTrooperActor)&&CanReach(Player,FireTrialConsole,175.f))return D::Use::FireTrial;
            if(CanReach(Player,HeatVent,175.f))return D::Use::VentHeat;
        }
        return D::Use::None;
    }
    if(Below){
        if(CanReach(Player,BasementUp,175.f))return D::Use::Ascend;
        if(!D::Has(WorksProgress,D::Six)&&CanReach(Player,LowerCardBox,175.f))return D::Use::TakeSix;
        return D::Use::None;
    }
    if(CanReach(Player,Up?LiftUpstairs:LiftDownstairs,175.f))return Up?D::Use::Down:D::Use::Up;
    if(Up){
        if(!D::Has(WorksProgress,D::Card)&&CanReach(Player,RoofCardBox,175.f))return D::Use::TakeCard;
    }else{
        if(P.X>D::Gate&&CanReach(Player,SecondUp,175.f))return D::Has(WorksProgress,D::Six)?D::Use::To2F:D::Use::LockedSix;
        if(D::Has(WorksProgress,D::Card)&&P.X>D::Gate&&CanReach(Player,BasementDown,175.f))return D::Use::Descend;
        if(!D::Has(WorksProgress,D::Antenna)&&CanReach(Player,WorksAntenna,175.f))return D::Use::TakeAntenna;
        if(HasWorksMachine()&&!D::Has(WorksProgress,D::Parked)&&CanReach(Player,ScaleDesk,175.f))return D::Use::Hold;
        if(!D::Has(WorksProgress,D::Card)&&CanReach(Player,WorksDoor,185.f))return D::Use::Locked;
    }
    return D::Use::None;
}

FString AMGGrayFoxMission::DrainagePrompt(B2Drain::Use Action)const{
    using B2Drain::Use;
    switch(Action){
    case Use::Hold:return WorksCycle.OnScale()?TEXT("E / X   Hold bulldozer on scale"):TEXT("SCALE 01 / WAIT FOR THE WEST STOP");
    case Use::Up:return TEXT("E / X   North lift to roof");
    case Use::Down:return B2Drain::Has(WorksProgress,B2Drain::Card)?TEXT("E / X   South lift to first floor"):TEXT("E / X   Return to 1F without Card 5");
    case Use::TakeCard:return TEXT("E / X   Take security card 5");
    case Use::TakeAntenna:return TEXT("E / X   Take radio antenna");
    case Use::Descend:return TEXT("E / X   South lift to basement");
    case Use::Ascend:return TEXT("E / X   North lift to first floor");
    case Use::TakeSix:return TEXT("E / X   Take security card 6");
    case Use::TakeSeven:return TEXT("E / X   Take security card 7");
    case Use::TakeEight:return TEXT("E / X   Take security card 8");
    case Use::LockedSeven:return TEXT("CARD 07 / PAIRED SECURITY ISSUE");
    case Use::LockedEight:return TEXT("CARD 08 / RELEASE BOTH CONTACTS");
    case Use::To2F:return TEXT("E / X   Card 06 lift to second floor");
    case Use::From2F:return TEXT("E / X   Return lift to first floor");
    case Use::LockedSix:return TEXT("CARD 06 REQUIRED / BASEMENT RECORDS");
    case Use::VentHeat:return ThermalCycle.CanRedirect()?TEXT("E / X   Redirect next heat cycle"):TEXT("VENT / WAIT FOR CLEAR OR COOLING");
    case Use::FireReserve:return TEXT("E / X   Refill handgun reserve");
    case Use::SurveyCompass:return TEXT("E / X   Recover survey compass");
    case Use::SurveyNorth:return TEXT("E / X   Read north survey marker");
    case Use::SurveySouth:return TEXT("E / X   Read south survey marker");
    case Use::SurveyThreshold:return TEXT("E / X   Inspect Building 3 approach");
    case Use::WaterGear:return TEXT("E / X   Recover diving air kit");
    case Use::WaterRefuge:return TEXT("E / X   Save at dry air refuge");
    case Use::WaterExit:return TEXT("E / X   Save at dry exit vestibule");
    case Use::DuckStart:return Duck::Has(DuckProgress,Duck::Victory)?TEXT("TRIAL COMPLETE / RELEASE CONTACTS"):DuckTrial.Active?TEXT("TRIAL ACTIVE"):(UsesAuthoredLateCards()?TEXT("E / X   Start detention rescue"):TEXT("E / X   Start optional rescue trial"));
    case Use::DuckReserve:return TEXT("E / X   Refill handgun reserve");
    case Use::DuckRescueA:case Use::DuckRescueB:return TEXT("E / X   Release protected contact");
    case Use::TxDisable:return bTX55Disabled?TEXT("TX-55 / OFFLINE / RECORDED"):SurveyBriefingState()==LateContact::Briefing::Ready?TEXT("E / X   Confirm TX-55 objective"):SurveyBriefingHint();
    case Use::TxChart:return SurveyBriefingState()==LateContact::Briefing::Ready?TEXT("E / X   Read display survey chart"):SurveyBriefingHint();
    case Use::TxNorth:case Use::TxSouth:case Use::TxEast:return SurveyBriefingState()==LateContact::Briefing::Ready?TEXT("E / X   Record matching display"):SurveyBriefingHint();
    case Use::FinalReserve:return TEXT("E / X   Refill handgun reserve");
    case Use::EscapeStart:if(UsesAuthoredLateCards())return !bTX55Disabled?TEXT("DEVELOPMENT OBJECTIVE INCOMPLETE"):EscapeRehearsal::FinalWon(FinalProgress)?(CampaignEscapeRun.At==EscapeRehearsal::State::Running?TEXT("ESCAPE ACTIVE"):TEXT("E / X   Begin timed extraction")):FinalFight.Active?TEXT("CONTACT ACTIVE"):TEXT("E / X   Continue through service passage");return EscapeRun.At==EscapeRehearsal::State::Running?TEXT("REHEARSAL ACTIVE"):TEXT("E / X   Start optional timed route");
    case Use::EscapeNorth:case Use::EscapeSouth:return TEXT("E / X   Confirm route marker");
    case Use::EscapeFinish:return UsesAuthoredLateCards()?TEXT("E / X   Confirm extraction"):TEXT("E / X   Finish optional rehearsal");
    case Use::BradReserve:return bLauncherOwned?TEXT("E / X   Refill specialist stock"):TEXT("E / X   Recover specialist launcher");
    case Use::BradTrial:return Brad::Done(BradProgress)?TEXT("BRAD TRIAL / COMPLETE"):BradCycle.Active?TEXT("BRAD TRIAL / ACTIVE"):(UsesAuthoredLateCards()?TEXT("E / X   Engage paired security"):TEXT("E / X   Optional paired trial"));
    case Use::FireTrial:return IsValid(FireTrooperActor)&&FireTrooperActor->IsDefeated()?TEXT("FIRE TROOPER / COMPLETE / RECORDED"):IsValid(FireTrooperActor)&&FireTrooperActor->IsEngaged()?TEXT("FIRE TRIAL / ACTIVE"):TEXT("E / X   Optional Fire Trooper trial (uses ammo)");
    case Use::Locked:return TEXT("CARD 05 / ISSUE STORE ON ROOF");
    default:return FString();
    }
}

bool AMGGrayFoxMission::InteractDrainage(AMGPlayerCharacter* Player,B2Drain::Use Action){
    namespace D=B2Drain;
    if(!Player||!Player->GetEquipment()||Player->GetHealth()<=0.f||bCheckpointReadOnly
       ||Action==D::Use::None||Action!=FocusedDrainage(Player))return false;
    const FVector P=Player->GetActorLocation();
    if(Action==D::Use::LockedSeven||Action==D::Use::LockedEight){
        Player->NotifyFeedback(DrainagePrompt(Action),TEXT("denied"));return true;
    }
    if(Action==D::Use::TakeSeven||Action==D::Use::TakeEight){
        const int Card=Action==D::Use::TakeSeven?7:8;
        auto* Box=Cast<AMGEquipmentPickup>(Card==7?LateCardSeven:LateCardEight);
        const unsigned Next=LateCardFlags|Keycards::Bit(Card);
        if(bUnderAlert||!Box||ValidLateCards(Next)!=Next){
            Player->NotifyFeedback(TEXT("ISSUE / CLEAR CONTACT FIRST"),TEXT("denied"));return true;
        }
        const auto Result=Box->TryAwardDurably(Player->GetEquipment(),[&]{
            return Keycards::Commit(LateCardFlags,Next,[&]{return SaveProgress(Player);});
        });
        if(Result==InventoryRules::AwardResult::Committed){
            RefreshDrainage();
            CreateRescuePrisoners(false);
            Player->NotifyAcquisition(Card==7?TEXT("CARD 7 / SURVEY ACCESS OPEN"):TEXT("CARD 8 / DEVELOPMENT WING OPEN"));
        }else Player->NotifyFeedback(TEXT("PICKUP RETAINED / RETRY"),TEXT("denied"));
        return true;
    }
    if(Action==D::Use::EscapeStart||Action==D::Use::EscapeNorth||Action==D::Use::EscapeSouth||Action==D::Use::EscapeFinish||Action==D::Use::FinalReserve)return InteractEscapeRehearsal(Player,Action);
    if(Action==D::Use::TxChart||Action==D::Use::TxNorth||Action==D::Use::TxSouth||Action==D::Use::TxEast||Action==D::Use::TxDisable)return InteractTX55(Player,Action);
    if(Action==D::Use::DuckStart||Action==D::Use::DuckReserve||Action==D::Use::DuckRescueA||Action==D::Use::DuckRescueB)return InteractDuck(Player,Action);
    if(Action==D::Use::WaterGear||Action==D::Use::WaterRefuge||Action==D::Use::WaterExit)return InteractFlooded(Player,Action);
    if(Action==D::Use::SurveyCompass||Action==D::Use::SurveyNorth||Action==D::Use::SurveySouth||Action==D::Use::SurveyThreshold)return InteractDesertTwo(Player,Action);
    if(Action==D::Use::BradReserve||Action==D::Use::BradTrial)return InteractBrad(Player,Action==D::Use::BradReserve);
    if(Action==D::Use::FireReserve)return UseReserve(Player,TEXT("THERMAL RESERVE"));
    if(Action==D::Use::FireTrial){
        if(!IsValid(FireTrooperActor)||!ThermalReady()||!ThermalCycle.Enabled||!FireTrooperActor->BeginEncounter(true))
            Player->NotifyFeedback(DrainagePrompt(Action),TEXT("denied"));
        else{
            // Start from clear, never surprise the player with an already active sector.
            ThermalCycle.Reset();ThermalCycle.Enabled=true;
            FireTrooperActor->ObserveThermal(true,ThermalCycle);RefreshThermalLabels();
            Player->NotifyFeedback(TEXT("OPTIONAL TRIAL / COOLING PANEL / OPPOSITE DRY EDGE"),TEXT("select"));
        }
        return true;
    }
    if(Action==D::Use::VentHeat){
        if(!ThermalCycle.Redirect())Player->NotifyFeedback(DrainagePrompt(Action),TEXT("denied"));
        else{
            RefreshThermalLabels();
            Player->NotifyFeedback(ThermalCycle.NextNorth?TEXT("NEXT HEAT / NORTH SECTOR"):TEXT("NEXT HEAT / SOUTH SECTOR"),TEXT("select"));
        }
        return true;
    }
    const unsigned Next=D::Next(Action,WorksProgress,bB2Admitted,true,D::Upstairs(P.X,P.Y,P.Z),WorksCycle.OnScale(),D::Basement(P.X,P.Y,P.Z),D::Second(P.X,P.Y,P.Z));
    if(Action==D::Use::To2F&&!Player->GetEquipment()->HasKeycard(6)){Player->NotifyFeedback(TEXT("CARD 06 REQUIRED"),TEXT("denied"));return true;}
    if(Next==WorksProgress){Player->NotifyFeedback(DrainagePrompt(Action),TEXT("denied"));return true;}
    auto Save=[&]{return Keycards::Commit(WorksProgress,Next,[&]{return SaveProgress(Player);});};
    if(Action==D::Use::Up||Action==D::Use::Down||Action==D::Use::Descend||Action==D::Use::Ascend||Action==D::Use::To2F||Action==D::Use::From2F)
        return TravelWorksLift(Player,Next);
    if(Action==D::Use::Hold){
        if(!Save()){Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / SCALE RELEASED"),TEXT("denied"));return true;}
        WorksCycle.Park();
        WorksSound(WorksMachine,TEXT("works_stop"));
        Player->NotifyFeedback(TEXT("SCALE HELD / PASS THROUGH BAY 01"),TEXT("select"));
        return true;
    }
    auto* Box=Cast<AMGEquipmentPickup>(Action==D::Use::TakeSix?LowerCardBox:
        Action==D::Use::TakeAntenna?WorksAntenna:RoofCardBox);
    if(!Box)return false;
    const auto Result=Box->TryAwardDurably(Player->GetEquipment(),Save);
    if(Result==InventoryRules::AwardResult::Committed){
        RefreshDrainage();
        Player->NotifyAcquisition(Action==D::Use::TakeSix?TEXT("CARD 6 / RETURN BY NORTH LIFT"):
            Action==D::Use::TakeAntenna?TEXT("ANTENNA / BASEMENT CONTACT RESTORED"):
            TEXT("CARD 5 / 1F LOWER LOBBY OPEN"));
    }else Player->NotifyFeedback(TEXT("PICKUP RETAINED / RETRY"),TEXT("denied"));
    return true;
}

bool AMGGrayFoxMission::TravelWorksLift(AMGPlayerCharacter* Player,unsigned Next){
    namespace D=B2Drain;
    const bool Up=D::Has(Next,D::OnRoof);
    const bool Below=D::Has(Next,D::Below),Second=D::Has(Next,D::OnSecond);
    // Do not travel into a dead end if its only return console failed to spawn.
    if(!Player->CanUseRoofTransfer()||!IsValid(Second?SecondDown:Below?BasementUp:Up?LiftUpstairs:LiftDownstairs)){
        Player->NotifyFeedback(TEXT("LIFT / STAND CLEAR AND CLOSE EQUIPMENT"),TEXT("denied"));return true;
    }
    const auto* Cap=Player->GetCapsuleComponent();
    const auto To=Second?D::SecondArrival:Below?D::BasementArrival:D::Landing(Up);
    const FVector Target(To.X,To.Y,(Second?D::SecondZ:Below?-D::Rise:Up?D::Rise:0)-11);
    const float Facing=Below?180.f:0.f;
    const FVector Previous=Player->GetActorLocation();
    const FRotator Rotation=Player->GetActorRotation();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(B2WorksLift),false,Player);
    auto Undo=[&]{Player->SetActorLocationAndRotation(Previous,Rotation,false,nullptr,ETeleportType::TeleportPhysics);};
    auto Move=[&]{
        if(!Cap||GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q)
            ||!GetWorld()->LineTraceTestByChannel(Target,Target-FVector(0,0,120),ECC_Visibility,Q))return false;
        if(!Player->TeleportTo(Target,FRotator(0,Facing,0),false,false))return false;
        if(!Player->GetActorLocation().Equals(Target,2.)){Undo();return false;}
        return true;
    };
    if(!D::Travel(WorksProgress,Next,Move,[&]{return SaveProgress(Player);},Undo)){
        Player->NotifyFeedback(TEXT("LIFT UNAVAILABLE / JOURNEY CANCELLED"),TEXT("denied"));return true;
    }
    Player->FinishRoofTransfer();CurrentLocation=Player->GetActorLocation();bUpperPrevious=false;
    if(auto* PC=Cast<APlayerController>(Player->GetController())){
        PC->SetControlRotation(FRotator(-8,Facing,0));
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(1.f,0.f,.35f,FLinearColor::Black,false,false);
    }
    Player->NotifyFeedback(Second?TEXT("CARD 06 LIFT / SECOND FLOOR"):Below?TEXT("SOUTH LIFT / BASEMENT"):Up?TEXT("NORTH LIFT / ROOF"):TEXT("1F / LIFT JUNCTION"),TEXT("select"));
    return true;
}
