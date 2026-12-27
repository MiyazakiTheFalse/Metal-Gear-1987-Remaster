#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGSecurityDoor.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"

void AMGGrayFoxMission::CreateB2Entry(){
    using namespace B2Entry;
    SpawnFixedBlock(TEXT("Annex3Floor"),FVector((Start+End)*.5,0,-150),FVector(14,20,1),true);
    for(int Y:{-990,990})SpawnFixedBlock(TEXT("Annex3Structure"),FVector((Start+End)*.5,Y,90),FVector(14,.4,3.8),true);
    CreateDrainage(); // Owns the split east wall and return opening.
    for(int Y:{-600,600})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(Gate,Y,90),FVector(.48,8,3.8),true);
    auto* Door=GetWorld()->SpawnActor<AMGSecurityDoor>(FVector(Gate,0,90),FRotator::ZeroRotator);
    if(Door){Door->GetStaticMeshComponent()->SetWorldScale3D(FVector(.48,4,3.8));MGFoundry::DressBlock(Door->GetStaticMeshComponent(),TEXT("ServiceShutter"));Door->ApplyUnlockedState(false);B2Gate=Door;}
    // A private changing screen faces the approach, not the inspection line.
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(32980,-360,45),FVector(3.6,.35,2.9),true);
    SpawnBlock(TEXT("Station"),FVector(32920,-790,-38),FVector(.85,.7,1.24),true);
    // Static booth operator proxy: no killable mandatory NPC and no fabricated
    // combat AI. A physically occludable observation ray drives the check.
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(33260,790,0),FVector(2.8,1.3,2),true);
    SpawnBlock(TEXT("Station"),FVector(33260,655,-55),FVector(2.6,.55,.9),true);
    B2Clerk=SpawnBlock(TEXT("Station"),FVector(33260,650,25),FVector(.45,.35,1.1),false);
    if(B2Clerk)MGFoundry::DressSuit(B2Clerk->GetStaticMeshComponent(),true);
    SpawnBlock(TEXT("Station"),FVector(Gate-120,0,-96),FVector(1.5,2.8,.04),false);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(33850,-700,0),FVector(2.4,1.8,2),true);
    auto Sign=[this](FVector At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetWorldSize(18.f);
        T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(32835,0,205),180,TEXT("BUILDING TWO / PERSONNEL"));
    Sign(FVector(33360,0,210),180,TEXT("PERSONNEL CHECK"));
    Sign(FVector(33850,0,215),180,TEXT("RECEIVING"));
    for(int X:{32950,33300,33850}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetVolumetricScatteringIntensity(0.f);L->SetWorldLocation(FVector(X,0,250));
        L->SetIntensity(4500);L->SetAttenuationRadius(750);L->SetCastShadows(false);AddInstanceComponent(L);L->RegisterComponent();
    }
}
bool AMGGrayFoxMission::IsB2Observed(const AMGPlayerCharacter* Player)const{
    if(!Player||!IsValid(B2Clerk)||!GetWorld()||!RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt))return false;
    const auto At=Player->GetActorLocation();
    if(!B2Entry::InSightZone(At.X,At.Y,At.Z))return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(B2ClerkSight),false,Player);
    Q.AddIgnoredActor(B2Clerk);
    return !GetWorld()->LineTraceTestByChannel(B2Clerk->GetActorLocation()+FVector(0,0,45),At+FVector(0,0,55),ECC_Visibility,Q);
}
bool AMGGrayFoxMission::B2Eligible(const AMGPlayerCharacter* Player)const{
    if(!Player||!IsValid(B2Gate)||!IsValid(B2Clerk))return false;
    const auto At=Player->GetActorLocation();
    return B2Entry::Eligible(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt),TankProgress>=TankGame::Goals,
        Player->IsSociallyCompliant(),Player->GetVelocity().Size2D()<8.,IsB2Observed(Player)&&CanReach(Player,B2Gate,190),
        B2Entry::AtCheck(At.X,At.Y,At.Z),!bUnderAlert);
}
bool AMGGrayFoxMission::FocusedB2Entry(const AMGPlayerCharacter* Player)const{
    if(!Player||bOpeningActive||!RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)||!IsValid(B2Gate))return false;
    const auto At=Player->GetActorLocation();
    return B2Entry::InArea(At.X,At.Y,At.Z)&&CanReach(Player,B2Gate,190);
}
FString AMGGrayFoxMission::B2Prompt(const AMGPlayerCharacter* Player)const{
    if(Player&&B2Entry::Inside(Player->GetActorLocation().X,Player->GetActorLocation().Y,Player->GetActorLocation().Z))return TEXT("E / X   Release exit shutter");
    if(B2Check.Open)return TEXT("PERSONNEL CHECK / CLEARED");
    if(B2Check.Left>0)return TEXT("PERSONNEL CHECK / HOLD POSITION");
    if(B2Check.Retry>0)return TEXT("PERSONNEL CHECK / WAIT");
    return TEXT("E / X   Report to personnel checkpoint");
}
bool AMGGrayFoxMission::InteractB2Entry(AMGPlayerCharacter* Player){
    if(!FocusedB2Entry(Player)||Player->GetHealth()<=0.f)return false;
    auto* Door=Cast<AMGSecurityDoor>(B2Gate);if(!Door)return false;
    const auto At=Player->GetActorLocation();
    if(B2Entry::Inside(At.X,At.Y,At.Z)){
        B2Check.Reset();B2Check.Open=true;Door->ApplyUnlockedState(true);return true;
    }
    if(B2Check.Open||B2Check.Left>0.f||B2Check.Retry>0.f)return true;
    if(TankProgress<TankGame::Goals){Player->NotifyFeedback(TEXT("ENTRY SUSPENDED / VEHICLE POST NOT SECURE"),TEXT("denied"));return true;}
    if(!B2Eligible(Player)){
        Dialogue=TEXT("CHECKPOINT OFFICER: Personnel only. Standard uniform. Weapons away.");
        DialogueTimeRemaining=4.f;
        Player->NotifyFeedback(TEXT("CHECK DENIED / STAND ON THE INSPECTION MARK"),TEXT("denied"));return true;
    }
    if(B2Check.Start(true)==B2Entry::Event::Started){
        Dialogue=TEXT("CHECKPOINT OFFICER: Hold there a moment.");
        DialogueTimeRemaining=2.f;Player->NotifyFeedback(TEXT("PERSONNEL CHECK"),TEXT("social_check"));
    }
    return true;
}
void AMGGrayFoxMission::TickB2Entry(float Dt,AMGPlayerCharacter* Player){
    if(!Player||!IsValid(B2Gate))return;
    auto* Door=Cast<AMGSecurityDoor>(B2Gate);if(!Door)return;
    const auto At=Player->GetActorLocation();
    if(B2Check.Open){
        if(B2Entry::CloseSafe(At.X,At.Y,At.Z)){B2Check.Reset();Door->ApplyUnlockedState(false);}
        return;
    }
    const auto Event=B2Check.Step(Dt,B2Eligible(Player));
    if(Event==B2Entry::Event::Interrupted){
        Dialogue=TEXT("CHECKPOINT OFFICER: Stand still. We'll try again.");
        DialogueTimeRemaining=3.f;Player->NotifyFeedback(TEXT("INSPECTION INTERRUPTED"),TEXT("denied"));
    }
    if(Event==B2Entry::Event::Ready){
        if(!B2Entry::Admit(bB2Admitted,B2Check,[&]{return SaveProgress(Player);})){
            Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / TRY AGAIN"),TEXT("denied"));return;
        }
        Door->ApplyUnlockedState(true);
        Dialogue=TEXT("CHECKPOINT OFFICER: All right. Through you go.");
        DialogueTimeRemaining=3.f;Player->NotifyFeedback(TEXT("PERSONNEL CLEARED"),TEXT("select"));
    }
}
