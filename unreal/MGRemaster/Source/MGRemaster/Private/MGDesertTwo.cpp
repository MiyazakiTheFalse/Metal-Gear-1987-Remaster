#include "MGGrayFoxMission.h"
#include "MGEquipmentComponent.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "MGKeycardRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
void AMGGrayFoxMission::CreateDesertTwo(){
    constexpr int Z=B2Drain::SecondZ;
    auto Sign=[this](FVector At,const TCHAR* Text,float Yaw=180.f){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(24.f);T->SetText(FText::FromString(Text));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();
    };
    auto Station=[this](B2Drain::Point P){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),1,false);}
        return A;
    };
    if(!DesertTwo::Has(DesertTwoProgress,DesertTwo::Compass))SurveyCompassCache=Station(DesertTwo::CompassSite);
    SurveyNorthPost=Station(DesertTwo::NorthSite);SurveySouthPost=Station(DesertTwo::SouthSite);
    SurveyThresholdPost=Station(DesertTwo::Threshold);
    Sign(FVector(52200,0,Z+180),TEXT("DESERT II / SURVEY / B2 WEST"));
    Sign(FVector(52400,-820,Z+135),TEXT("SURVEY COMPASS"),90);
    Sign(FVector(52800,730,Z+135),TEXT("NORTH / RIDGE ROUTE"));
    Sign(FVector(52800,-730,Z+135),TEXT("SOUTH / SERVICE POSTS"));
    Sign(FVector(54500,840,Z+145),TEXT("NORTH / RIDGE / EAST"),-90);
    Sign(FVector(54500,-840,Z+145),TEXT("SOUTH / POSTS / EAST"),90);
    Sign(FVector(55650,0,Z+250),TEXT("OLD MAST / OUT OF SERVICE"));
    Sign(FVector(57600,0,Z+160),TEXT("BUILDING 3 / EAST"));
    Sign(FVector(58400,0,Z+160),TEXT("THRESHOLD / FLOODED SERVICE WING EAST"));
    Sign(FVector(57700,0,Z+130),TEXT("BUILDING 2 / WEST"),0);
    SpawnBlock(TEXT("B2Machine"),FVector(54500,0,Z+100),FVector(1.5,1.5,3.8),false);
    for(int X:{53400,54000,55200,56200})SpawnBlock(TEXT("Station"),FVector(X,-940,Z+30),FVector(.18,.18,2.4),false);
    for(int X:{53400,54700,55700})SpawnBlock(TEXT("Annex3Structure"),FVector(X,940,Z+80),FVector(1.3,.24,3.2),false);
    for(int X:{52400,53800,55200,56600,58200}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,Z+300));
        L->SetIntensity(5800.f);L->SetAttenuationRadius(1600.f);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(1.f,.89f,.72f));AddInstanceComponent(L);L->RegisterComponent();
    }
}

B2Drain::Use AMGGrayFoxMission::FocusedDesertTwo(const AMGPlayerCharacter* Player)const{
    using B2Drain::Use;
    if(!Player||!Player->GetEquipment()||!Player->GetEquipment()->HasKeycard(6))return Use::None;
    const auto P=Player->GetActorLocation();
    if(!bB2Admitted||!B2Drain::Has(WorksProgress,B2Drain::OnSecond)||!DesertTwo::Local(P.X,P.Y,P.Z))return Use::None;
    if(!DesertTwo::Has(DesertTwoProgress,DesertTwo::Compass)&&CanReach(Player,SurveyCompassCache,175.f))return Use::SurveyCompass;
    if(CanReach(Player,SurveyNorthPost,175.f))return Use::SurveyNorth;
    if(CanReach(Player,SurveySouthPost,175.f))return Use::SurveySouth;
    if(CanReach(Player,SurveyThresholdPost,175.f))return Use::SurveyThreshold;
    return Use::None;
}
bool AMGGrayFoxMission::InteractDesertTwo(AMGPlayerCharacter* Player,B2Drain::Use Action){
    using B2Drain::Use;
    if(!Player||!Player->GetEquipment()||Player->GetHealth()<=0.f||bCheckpointReadOnly||Action==Use::None||FocusedDesertTwo(Player)!=Action)return false;
    if(bUnderAlert){Player->NotifyFeedback(TEXT("SURVEY / BREAK CONTACT FIRST"),TEXT("denied"));return true;}
    const auto Bit=Action==Use::SurveyCompass?DesertTwo::Compass:Action==Use::SurveyNorth?DesertTwo::North:
        Action==Use::SurveySouth?DesertTwo::South:DesertTwo::Arrival;
    const unsigned Next=DesertTwo::Mark(DesertTwoProgress,Bit,true,bB2Admitted,WorksProgress);
    if(Action==Use::SurveyCompass){
        const auto Result=Player->GetEquipment()->AwardDurably(TEXT("COMPASS"),1,false,[&]{
            return Keycards::Commit(DesertTwoProgress,Next,[&]{return SaveProgress(Player);});
        });
        if(Result!=InventoryRules::AwardResult::Committed){Player->NotifyFeedback(TEXT("COMPASS / CHECKPOINT FAILED OR UNAVAILABLE"),TEXT("denied"));return true;}
        if(IsValid(SurveyCompassCache)){SurveyCompassCache->Destroy();SurveyCompassCache=nullptr;}
        Player->NotifyFeedback(TEXT("COMPASS / EQUIP TO READ BEARING"),TEXT("select"));return true;
    }
    if(Next!=DesertTwoProgress&&!Keycards::Commit(DesertTwoProgress,Next,[&]{return SaveProgress(Player);})){
        Player->NotifyFeedback(TEXT("SURVEY / NOTE NOT SAVED"),TEXT("denied"));return true;
    }
    Dialogue=Action==Use::SurveyNorth?TEXT("NORTH RIDGE: The old mast is out of service. Both routes meet east."):
        Action==Use::SurveySouth?TEXT("SOUTH POSTS: The old mast is out of service. Both routes meet east."):
        TEXT("BUILDING 3: Flooded service wing ahead. Return west through either marked route.");
    DialogueTimeRemaining=5.f;Player->NotifyFeedback(TEXT("SURVEY / FACT RECORDED"),TEXT("select"));return true;
}
TArray<FString> AMGGrayFoxMission::DesertTwoNotes()const{
    TArray<FString> Lines;
    if(DesertTwo::Has(DesertTwoProgress,DesertTwo::North)||DesertTwo::Has(DesertTwoProgress,DesertTwo::South))
        Lines.Add(TEXT("SURVEY: North ridge and south posts converge east; old mast out of service."));
    if(DesertTwo::Has(DesertTwoProgress,DesertTwo::Arrival))
        Lines.Add(TEXT("SURVEY: Building 3 threshold reached; return west remains open."));
    return Lines;
}
