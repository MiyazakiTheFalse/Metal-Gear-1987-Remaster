#include "MGGrayFoxMission.h"
#include "MGEquipmentComponent.h"
#include "MGEquipmentPickup.h"
#include "MGFoundry.h"
#include "MGKeycardRules.h"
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
        SpawnBlock(TEXT("Annex3Structure"),FVector(R.X,R.Y,Z+90),FVector(R.W*.01,R.D*.01,3.8),true);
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
    for(auto R:D::GroundWalls)Wall(R,0);
    for(auto R:D::RoofWalls)Wall(R,D::Rise);
    for(int Z:{0,D::Rise}){
        for(int X=Z?38100:34500;X<(Z?D::RoofEnd:D::End);X+=900){
            auto* Light=NewObject<UPointLightComponent>(this);
            Light->SetWorldLocation(FVector(X,0,Z+275));Light->SetIntensity(5600.f);
            Light->SetAttenuationRadius(1150.f);Light->SetCastShadows(false);
            Light->SetLightColor(Z?FLinearColor(.74f,.86f,1.f):FLinearColor(1.f,.79f,.52f));
            AddInstanceComponent(Light);Light->RegisterComponent();
        }
    }
    ScaleDesk=Station(D::Desk,0,1);
    LiftDownstairs=Station(D::Departure(false),0,2);
    LiftUpstairs=Station(D::Departure(true),D::Rise,2);
    WorksDoor=CreateNumberedDoor(FVector(D::Gate,0,90),FVector(.48,4,3.8),5);
    if(!D::Has(WorksProgress,D::Card)){
        auto* Box=GetWorld()->SpawnActor<AMGEquipmentPickup>(
            FVector(D::Locker.X,D::Locker.Y,D::Rise-38),FRotator::ZeroRotator);
        if(Box){
            Box->EquipmentId=TEXT("CARD5");Box->Quantity=1;
            Box->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
            MGFoundry::DressConsole(Box->GetStaticMeshComponent(),3,false);
            RoofCardBox=Box;
        }
    }
    Sign(34168,0,222,180,TEXT("NORTH LIFT / WORKS"));
    Sign(34666,-646,110,180,TEXT("DRAIN WALK"));
    Sign(34666,535,110,180,TEXT("PASSING BAYS"));
    Sign(D::West,745,127,-90,TEXT("01 / HOLD ON SCALE"));
    Sign(36100,745,127,-90,TEXT("02 / KEEP CLEAR"));
    Sign(37000,745,127,-90,TEXT("03 / KEEP CLEAR"));
    Sign(37532,-595,148,0,TEXT("DRAIN / RECEIVING"));
    Sign(38130,620,136,-90,TEXT("NORTH LIFT / ROOF"));
    Sign(38130,620,D::Rise+136,-90,TEXT("NORTH LIFT / ARRIVALS"));
    Sign(38130,-640,136,90,TEXT("SOUTH LIFT / ARRIVALS"));
    Sign(40320,-915,D::Rise+136,90,TEXT("SOUTH LIFT / 1F"));
    Sign(40574,-530,D::Rise+108,180,TEXT("SOUTH LIFT"));
    Sign(38985,0,D::Rise+128,180,TEXT("ISSUE STORE / BOTH SIDES"));
    Sign(40577,0,D::Rise+186,180,TEXT("ISSUE STORE"));
    Sign(41100,590,D::Rise+110,-90,TEXT("SECURITY / 05"));
    Sign(39565,0,122,180,TEXT("LOWER LOBBY / CLOSED"));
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

void AMGGrayFoxMission::RefreshDrainage(){
    const bool Card=B2Drain::Has(WorksProgress,B2Drain::Card);
    if(auto* Door=Cast<AMGSecurityDoor>(WorksDoor))Door->ApplyCardState(Card?Keycards::Bit(5):0u,bB2Admitted);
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
    if(!D::District(P.X,P.Y,P.Z)||Up!=D::Has(WorksProgress,D::OnRoof))return D::Use::None;
    if(CanReach(Player,Up?LiftUpstairs:LiftDownstairs,175.f))return Up?D::Use::Down:D::Use::Up;
    if(Up){
        if(!D::Has(WorksProgress,D::Card)&&CanReach(Player,RoofCardBox,175.f))return D::Use::TakeCard;
    }else{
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
    case Use::Locked:return TEXT("CARD 05 / ISSUE STORE ON ROOF");
    default:return FString();
    }
}

bool AMGGrayFoxMission::InteractDrainage(AMGPlayerCharacter* Player,B2Drain::Use Action){
    namespace D=B2Drain;
    if(!Player||!Player->GetEquipment()||Player->GetHealth()<=0.f||bCheckpointReadOnly
       ||Action==D::Use::None||Action!=FocusedDrainage(Player))return false;
    const FVector P=Player->GetActorLocation();
    const unsigned Next=D::Next(Action,WorksProgress,bB2Admitted,true,D::Upstairs(P.X,P.Y,P.Z),WorksCycle.OnScale());
    if(Next==WorksProgress){Player->NotifyFeedback(DrainagePrompt(Action),TEXT("denied"));return true;}
    auto Save=[&]{return Keycards::Commit(WorksProgress,Next,[&]{return SaveProgress(Player);});};
    if(Action==D::Use::Up||Action==D::Use::Down)return TravelWorksLift(Player,Next);
    if(Action==D::Use::Hold){
        if(!Save()){Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / SCALE RELEASED"),TEXT("denied"));return true;}
        WorksCycle.Park();
        WorksSound(WorksMachine,TEXT("works_stop"));
        Player->NotifyFeedback(TEXT("SCALE HELD / PASS THROUGH BAY 01"),TEXT("select"));
        return true;
    }
    auto* Box=Cast<AMGEquipmentPickup>(RoofCardBox);
    if(!Box)return false;
    const auto Result=Box->TryAwardDurably(Player->GetEquipment(),Save);
    if(Result==InventoryRules::AwardResult::Committed){
        RefreshDrainage();
        Player->NotifyFeedback(TEXT("CARD 5 / 1F LOWER LOBBY OPEN"),TEXT("select"));
    }else Player->NotifyFeedback(TEXT("CARD 5 RETAINED AT STORE / RETRY"),TEXT("denied"));
    return true;
}

bool AMGGrayFoxMission::TravelWorksLift(AMGPlayerCharacter* Player,unsigned Next){
    namespace D=B2Drain;
    const bool Up=D::Has(Next,D::OnRoof);
    if(!Player->CanUseRoofTransfer()||!IsValid(Up?LiftUpstairs:LiftDownstairs)){
        Player->NotifyFeedback(TEXT("LIFT / STAND CLEAR AND CLOSE EQUIPMENT"),TEXT("denied"));return true;
    }
    const auto* Cap=Player->GetCapsuleComponent();
    const auto To=D::Landing(Up);
    const FVector Target(To.X,To.Y,(Up?D::Rise:0)-11);
    const FVector Previous=Player->GetActorLocation();
    const FRotator Rotation=Player->GetActorRotation();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(B2WorksLift),false,Player);
    auto Undo=[&]{Player->SetActorLocationAndRotation(Previous,Rotation,false,nullptr,ETeleportType::TeleportPhysics);};
    auto Move=[&]{
        if(!Cap||GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q)
            ||!GetWorld()->LineTraceTestByChannel(Target,Target-FVector(0,0,120),ECC_Visibility,Q))return false;
        if(!Player->TeleportTo(Target,FRotator(0,0,0),false,false))return false;
        if(!Player->GetActorLocation().Equals(Target,2.)){Undo();return false;}
        return true;
    };
    if(!D::Travel(WorksProgress,Next,Move,[&]{return SaveProgress(Player);},Undo)){
        Player->NotifyFeedback(TEXT("LIFT UNAVAILABLE / JOURNEY CANCELLED"),TEXT("denied"));return true;
    }
    Player->FinishRoofTransfer();CurrentLocation=Player->GetActorLocation();bUpperPrevious=false;
    if(auto* PC=Cast<APlayerController>(Player->GetController())){
        PC->SetControlRotation(FRotator(-8,0,0));
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(1.f,0.f,.35f,FLinearColor::Black,false,false);
    }
    Player->NotifyFeedback(Up?TEXT("NORTH LIFT / ROOF"):TEXT("SOUTH LIFT / 1F"),TEXT("select"));
    return true;
}
