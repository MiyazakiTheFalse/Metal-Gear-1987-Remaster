#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "MGKeycardRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"

void AMGGrayFoxMission::CreateDuckArena(){
    constexpr int Z=B2Drain::SecondZ;
    auto Sign=[this](FVector P,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(P);T->SetWorldRotation(FRotator(0,180,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(22.f);T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();return T;
    };
    auto Station=[this](B2Drain::Point P){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
        if(A)MGFoundry::DressConsole(A->GetStaticMeshComponent(),2,false);
        return A;
    };
    auto Proxy=[this](B2Drain::Point P,bool Enemy){
        auto* A=SpawnBlock(Enemy?TEXT("DetentionOpponent"):TEXT("ProtectedContact"),FVector(P.X,P.Y,B2Drain::SecondZ-11),FVector(.6,.6,1.78),false);
        if(A){
            A->SetActorRotation(FRotator(0,180,0));
            auto* M=A->GetStaticMeshComponent();M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            M->SetCollisionResponseToAllChannels(ECR_Ignore);M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);}
        return A;
    };
    DuckConsole=Station(Duck::Console);DuckReserve=Station(Duck::Reserve);
    DuckOpponent=Proxy(Duck::Target[0],true);
    for(auto P:Duck::Hostage)DuckHostages.Add(Proxy(P,false));
    Sign(FVector(65000,0,Z+160),UsesAuthoredLateCards()?TEXT("DETENTION / ACCESS 08"):TEXT("DETENTION / OPTIONAL TRIAL"));
    Sign(FVector(65200,-820,Z+130),TEXT("START / RETRY"));
    Sign(FVector(65200,820,Z+130),TEXT("HANDGUN RESERVE"));
    Sign(FVector(65700,650,Z+135),TEXT("NORTH OBSERVATION"));
    Sign(FVector(65700,-650,Z+135),TEXT("SOUTH OBSERVATION"));
    for(unsigned I=0;I<2;++I){auto P=Duck::Hostage[I];Sign(FVector(P.X,P.Y,Z+145),I==0?TEXT("CONTACT A / PROTECTED"):TEXT("CONTACT B / PROTECTED"));}
    DuckLabel=Sign(FVector(67200,0,Z+220),TEXT("STANDBY"));
    Sign(FVector(68400,0,Z+180),TEXT("TX-55 / OBSERVATION WING EAST"));
    for(int X:{65200,66200,67200,68200}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,Z+275));L->SetIntensity(5200.f);
        L->SetAttenuationRadius(1400.f);L->SetCastShadows(false);AddInstanceComponent(L);L->RegisterComponent();
    }
    RefreshDuck();
}
bool AMGGrayFoxMission::DuckReady()const{
    return IsValid(DuckConsole)&&IsValid(DuckReserve)&&IsValid(DuckOpponent)&&IsValid(DuckLabel)&&DuckHostages.Num()==2&&IsValid(DuckHostages[0])&&IsValid(DuckHostages[1]);
}
FString AMGGrayFoxMission::DuckStatus()const{
    if(UsesAuthoredLateCards()&&Duck::Has(DuckProgress,Duck::Victory))return LateAccessHint(8);
    if(Duck::Has(DuckProgress,Duck::Victory))return FString::Printf(TEXT("CONTACTS RELEASED / %u OF 2"),unsigned(Duck::Has(DuckProgress,Duck::RescueA))+unsigned(Duck::Has(DuckProgress,Duck::RescueB)));
    if(DuckTrial.Failed)return TEXT("CONTACT HIT / RETURN TO START AND RETRY");
    if(!DuckTrial.Active)return TEXT("STANDBY / START AT WEST STATION");
    const TCHAR* Cue=DuckTrial.At==Duck::Phase::Covered?TEXT("WAIT / PROTECTED"):
        DuckTrial.PressureUsed?(DuckTrial.At==Duck::Phase::North?TEXT("NORTH / RECOVERY"):TEXT("SOUTH / RECOVERY")):
        (DuckTrial.At==Duck::Phase::North?TEXT("NORTH / WARNING / COVER"):TEXT("SOUTH / WARNING / COVER"));
    return FString::Printf(TEXT("%u / 3   %s"),DuckTrial.Credits,Cue);
}
FString AMGGrayFoxMission::DuckAimHint(const AActor* Contact)const{
    for(auto* H:DuckHostages)if(Contact&&Contact==H)return TEXT("PROTECTED CONTACT / DO NOT FIRE");
    if(Contact&&Contact==DuckOpponent&&DuckTrial.Active)return DuckTrial.At==Duck::Phase::Covered?TEXT("PROTECTED / WAIT"):TEXT("EXPOSED OPPONENT");
    return FString();
}
void AMGGrayFoxMission::RefreshDuck(){
    if(!DuckReady())return;
    const bool Won=Duck::Has(DuckProgress,Duck::Victory);
    auto P=Duck::Target[DuckTrial.Position()];
    DuckOpponent->SetActorLocation(FVector(P.X,P.Y,B2Drain::SecondZ-11));
    const bool Covered=DuckTrial.At==Duck::Phase::Covered;
    MGFoundry::Pose(DuckOpponent->GetStaticMeshComponent(),Covered?20.f:0.f,Covered?10.f:0.f);
    DuckOpponent->SetActorHiddenInGame(!DuckTrial.Active||Won);
    DuckOpponent->SetActorEnableCollision(DuckTrial.Active&&!Won);
    for(unsigned I=0;I<2;++I){
        const bool Released=Duck::Has(DuckProgress,I==0?Duck::RescueA:Duck::RescueB);
        DuckHostages[I]->SetActorHiddenInGame(Released);DuckHostages[I]->SetActorEnableCollision(!Released);
    }
    DuckLabel->SetText(FText::FromString(DuckStatus()));
}
void AMGGrayFoxMission::TickDuck(float Dt,AMGPlayerCharacter* Player){
    const auto P=Player?Player->GetActorLocation():FVector::ZeroVector;
    const bool Local=Player&&Player->GetHealth()>0.f&&bB2Admitted&&RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&
        B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&Duck::Local(P.X,P.Y,P.Z)&&DuckReady();
    const auto Before=DuckTrial.At;const bool Active=DuckTrial.Active,Failed=DuckTrial.Failed;
    DuckTrial.Step(Dt,Local);
    if(Before!=DuckTrial.At||Active!=DuckTrial.Active||Failed!=DuckTrial.Failed)RefreshDuck();
    if(Local&&DuckTrial.PressureDue()){
        // Trace after refreshing the actual opponent position. Protected proxies
        // are not cover and cannot receive damage from the authored pulse.
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DuckPressureLOS),false,DuckOpponent);
        for(auto* H:DuckHostages)if(IsValid(H))Q.AddIgnoredActor(H);
        FHitResult Hit;
        const bool Visible=!GetWorld()->LineTraceSingleByChannel(Hit,DuckOpponent->GetActorLocation()+FVector(0,0,40),
            P+FVector(0,0,40),ECC_Visibility,Q)||Hit.GetActor()==Player;
        const bool Pressure=DuckTrial.ConsumePressure(true,Visible);
        RefreshDuck();
        if(Pressure)UGameplayStatics::ApplyDamage(Player,Duck::PressureDamage,nullptr,this,UDamageType::StaticClass());
    }
}
B2Drain::Use AMGGrayFoxMission::FocusedDuck(const AMGPlayerCharacter* Player)const{
    using B2Drain::Use;
    if(!Player||!Player->GetEquipment()||!Player->GetEquipment()->HasKeycard(6)||!DuckReady())return Use::None;
    if(CanReach(Player,DuckConsole,175.f))return Use::DuckStart;
    if(CanReach(Player,DuckReserve,175.f))return Use::DuckReserve;
    if(Duck::Has(DuckProgress,Duck::Victory)){
        if(!Duck::Has(DuckProgress,Duck::RescueA)&&CanReach(Player,DuckHostages[0],175.f))return Use::DuckRescueA;
        if(!Duck::Has(DuckProgress,Duck::RescueB)&&CanReach(Player,DuckHostages[1],175.f))return Use::DuckRescueB;
    }
    return Use::None;
}
bool AMGGrayFoxMission::InteractDuck(AMGPlayerCharacter* Player,B2Drain::Use A){
    using B2Drain::Use;
    if(!Player||Player->GetHealth()<=0.f||bCheckpointReadOnly||!DuckReady()||FocusedDrainage(Player)!=A)return false;
    if(bUnderAlert||DuckTrial.Active){Player->NotifyFeedback(TEXT("RETREAT AND BREAK CONTACT FIRST"),TEXT("denied"));return true;}
    if(A==Use::DuckReserve)return UseReserve(Player,TEXT("DETENTION RESERVE"));
    if(A==Use::DuckStart){
        if(Duck::Has(DuckProgress,Duck::Victory)){Player->NotifyFeedback(DuckStatus(),TEXT("select"));return true;}
        const unsigned Next=DuckProgress|Duck::Ready;
        const bool Saved=Next==DuckProgress?SaveProgress(Player):Keycards::Commit(DuckProgress,Next,[&]{return SaveProgress(Player);});
        if(!Saved||!DuckTrial.Begin(DuckProgress,true)){Player->NotifyFeedback(TEXT("TRIAL NOT STARTED / CHECKPOINT OR STATE"),TEXT("denied"));return true;}
        RefreshDuck();Player->NotifyFeedback(TEXT("PROTECT CONTACTS / USE COVER DURING WARNING"),TEXT("select"));return true;
    }
    if(A!=Use::DuckRescueA&&A!=Use::DuckRescueB)return false;
    const unsigned Next=Duck::Rescue(DuckProgress,A==Use::DuckRescueA?0:1);
    if(!Keycards::Commit(DuckProgress,Next,[&]{return SaveProgress(Player);})){
        Player->NotifyFeedback(TEXT("RELEASE NOT SAVED / RETRY"),TEXT("denied"));return true;
    }
    RefreshDuck();RefreshDrainage();Player->NotifyFeedback(UsesAuthoredLateCards()&&Keycards::Owns(ValidLateCards(LateCardFlags|Keycards::Bit(8)),8)?TEXT("CONTACTS CLEAR / ISSUE 08 EAST"):TEXT("CONTACT RELEASED"),TEXT("rescue"));return true;
}
bool AMGGrayFoxMission::HandleDuckShot(AMGPlayerCharacter* Player,AActor* Contact){
    if(!Contact)return false;
    Duck::Contact C=Contact==DuckOpponent?Duck::Contact::Opponent:Duck::Contact::Other;
    for(auto* H:DuckHostages)if(Contact==H)C=Duck::Contact::Hostage;
    if(C==Duck::Contact::Other)return false;
    if(!Player||!DuckReady())return true;
    auto P=Player->GetActorLocation();
    const bool Local=Player->GetHealth()>0.f&&bB2Admitted&&RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&
        B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&Duck::Local(P.X,P.Y,P.Z);
    // The actual muzzle trace already selected this actor; no target snapping.
    const auto Result=DuckTrial.Hit(C,Local,true);
    if(Result==Duck::Outcome::Finish){
        if(!Keycards::Commit(DuckProgress,DuckProgress|Duck::Victory,[&]{return SaveProgress(Player);})){
            Player->NotifyFeedback(TEXT("RESULT NOT SAVED / RETRY OPEN WINDOW"),TEXT("denied"));return true;
        }
    }
    DuckTrial.Apply(Result);RefreshDuck();
    Player->NotifyFeedback(Result==Duck::Outcome::Failed?TEXT("TRIAL FAILED / PROTECTED CONTACT HIT / RETRY"):
        Result==Duck::Outcome::Finish?TEXT("THREAT CLEARED / RELEASE BOTH CONTACTS"):
        Result==Duck::Outcome::Credit?TEXT("CREDIT / WAIT FOR NEXT WINDOW"):TEXT("NO VALID TRIAL CONTACT"),
        Result==Duck::Outcome::Credit||Result==Duck::Outcome::Finish?TEXT("impact"):TEXT("denied"));
    return true;
}
