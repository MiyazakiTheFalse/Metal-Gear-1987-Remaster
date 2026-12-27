#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGGuardActor.h"
#include "MGSecurityDoor.h"
#include "MGSocialStealthRules.h"
#include "MGAnnexRules.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"

void AMGGrayFoxMission::CreateSocialPost(){
    SpawnFixedBlock(TEXT("Annex3Floor"),FVector(12100,1525,-150),FVector(8,10.5,1),true);
    for(int X:{11700,12500})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(X,1525,90),FVector(.4,10.5,3.8),true);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(12100,2050,90),FVector(8,.4,3.8),true);
    // Close the portions of the utility wall outside the 4m entrance.
    auto* Door=GetWorld()->SpawnActor<AMGSecurityDoor>(FVector(12100,1500,90),FRotator::ZeroRotator);
    if(Door){Door->GetStaticMeshComponent()->SetWorldScale3D(FVector(8,.48,3.8));MGFoundry::DressBlock(Door->GetStaticMeshComponent(),TEXT("ServiceShutter"));SocialGate=Door;}
    SocialReserve=SpawnBlock(TEXT("Station"),FVector(12100,1900,-38),FVector(.7,.7,1.24),true);
    if(SocialReserve)MGFoundry::DressConsole(SocialReserve->GetStaticMeshComponent(),1,false);
    SpawnBlock(TEXT("Station"),FVector(12000,1310,-97),FVector(2,1.4,.04),false);
    auto Sign=[this](const FVector& At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetWorldSize(17.f);
        T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(12000,980,215),-90,TEXT("SERVICE PERSONNEL / OPTIONAL"));
    Sign(FVector(12100,1470,205),-90,TEXT("UNIFORM CHECK / HOLSTER WEAPON"));
    Sign(FVector(12100,1860,90),-90,TEXT("SERVICE RESERVE"));
    for(int Y:{1250,1800}){auto* L=NewObject<UPointLightComponent>(this);L->SetVolumetricScatteringIntensity(0.f);L->SetWorldLocation(FVector(12100,Y,240));L->SetIntensity(4200);L->SetAttenuationRadius(650);L->SetCastShadows(false);L->SetLightColor(FLinearColor(.8,.86,.76));AddInstanceComponent(L);L->RegisterComponent();}
}
void AMGGrayFoxMission::RefreshSocialPost(){
    if(!Annex3::LandingOpen(AnnexProgress)||IsValid(SocialSentry))return;
    SocialSentry=GetWorld()->SpawnActor<AMGGuardActor>(FVector(12400,1250,-11),FRotator(0,180,0));
    if(IsValid(SocialSentry))SocialSentry->ConfigureSocialSentry();
}
bool AMGGrayFoxMission::SocialEligible(const AMGPlayerCharacter* Player) const{
    if(!Player||!IsValid(SocialGate)||!IsValid(SocialSentry)||!GetWorld())return false;
    const FVector At=Player->GetActorLocation();
    if(!SocialStealth::InPost(At.X,At.Y,At.Z)||At.Y>=1500)return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MGSocialCheck),false,SocialSentry);
    Query.AddIgnoredActor(Player);
    const bool Clear=!GetWorld()->LineTraceTestByChannel(SocialSentry->GetActorLocation()+FVector(0,0,55),At+FVector(0,0,55),ECC_Visibility,Query);
    return SocialStealth::Eligible(Player->IsSociallyCompliant(),Player->GetVelocity().Size2D()<8.,Clear,
        !bUnderAlert&&SocialSentry->CanInspectUniform(),CanReach(Player,SocialGate,185),true);
}
bool AMGGrayFoxMission::InteractSocialPost(AMGPlayerCharacter* Player){
    if(!Player||!IsValid(SocialGate)||!CanReach(Player,SocialGate,185))return false;
    auto* Door=Cast<AMGSecurityDoor>(SocialGate);if(!Door)return false;
    if(Player->GetActorLocation().Y>1500){ // unconditional safe egress, including after reload
        SocialInspection.Open=true;Door->ApplyUnlockedState(true);SocialInspection.Left=0.f;return true;
    }
    if(!SocialEligible(Player)){
        Player->NotifyFeedback(TEXT("CHECK DENIED / WEAR ENEMY UNIFORM, HOLSTER, STAND STILL"),TEXT("denied"));return true;
    }
    if(SocialInspection.Start(true)==SocialStealth::Event::Started)Player->NotifyFeedback(TEXT("PERSONNEL CHECK / HOLD POSITION"),TEXT("social_check"));
    return true;
}
void AMGGrayFoxMission::TickSocialPost(float Dt,AMGPlayerCharacter* Player){
    if(!Player||!IsValid(SocialGate))return;
    auto* Door=Cast<AMGSecurityDoor>(SocialGate);if(!Door)return;
    const auto At=Player->GetActorLocation();
    if(SocialInspection.Open){
        // Never close on the player or inside the store. Return to public corridor to reset.
        if(At.Y<940||At.X<11650||At.X>12550){SocialInspection.Reset();Door->ApplyUnlockedState(false);}
        return;
    }
    if(SocialInspection.Left<=0.f)return;
    const auto Event=SocialInspection.Step(Dt,SocialEligible(Player));
    if(Event==SocialStealth::Event::Cancelled)Player->NotifyFeedback(TEXT("INSPECTION INTERRUPTED"),TEXT("denied"));
    if(Event==SocialStealth::Event::Accepted){Door->ApplyUnlockedState(true);Player->NotifyFeedback(TEXT("PERSONNEL CHECK ACCEPTED"),TEXT("select"));}
}
