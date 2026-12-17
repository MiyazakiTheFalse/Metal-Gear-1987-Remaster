#include "MGGrayFoxMission.h"
#include "MGOpeningRules.h"
#include "MGVentilationRules.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGKeycardRules.h"
#include "MGFoundry.h"
#include "B1Lookdev.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

namespace {enum VentAction{MaskAction,VentActionUse,RationAction};}

void AMGGrayFoxMission::CreateOpeningVentilation(){
    using namespace Ventilation;
    SpawnBlock(TEXT("VentFloor"),FVector(-6200,-1600,-150),FVector(18,12,1),true);
    for(const auto& B:Blocks)
        SpawnBlock(TEXT("VentStructure"),FVector(B.X,B.Y,B.H*.5-100),FVector(B.W,B.D,B.H)*.01,true);
    auto Cache=[this](Point P,int Marks){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),Marks,false);}
        return A;
    };
    GasMaskCache=Cache(Mask,1);GasVentControl=Cache(Vent,2);GasRationCache=Cache(Ration,3);
    // Permanent industrial labels and striped threshold markers are independent of colour.
    auto Sign=[this](const FVector& At,float Yaw,const FString& Text){
        auto* A=SpawnBlock(TEXT("VentSign"),At,FVector(.03,1.65,.42),false);
        if(!A)return;
        A->SetActorRotation(FRotator(0,Yaw,0));
        auto* T=NewObject<UTextRenderComponent>(A);
        T->SetWorldLocation(At+A->GetActorForwardVector()*4.);
        T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(16.f);T->SetTextRenderColor(FColor::White);
        T->SetText(FText::FromString(Text));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        A->AddInstanceComponent(T);T->RegisterComponent();
    };
    for(auto P:{WestDoor,EastDoor}){
        SpawnBlock(TEXT("VentLintel"),FVector(P.X,-1000,220),FVector(2.7,.4,.3),true);
        Sign(FVector(P.X,-976,220),90.f,TEXT("GAS / MASK"));
        Sign(FVector(P.X,-1024,220),-90.f,TEXT("CLEAN AIR"));
    }
    Sign(FVector(Mask.X,Mask.Y,57),90.f,TEXT("RESPIRATOR"));
    Sign(FVector(Vent.X,Vent.Y,57),90.f,TEXT("VENT ISOLATION"));
    Sign(FVector(Ration.X,Ration.Y,57),90.f,TEXT("EMERGENCY SUPPLY"));
    // Overhead trunk and wall-mounted extraction units establish room function.
    SpawnBlock(TEXT("VentDuct"),FVector(-6200,-2080,220),FVector(15,.6,.45),false);
    for(int X:{-6800,-6200,-5600}){
        SpawnBlock(TEXT("VentExtractor"),FVector(X,-2150,125),FVector(1.2,.35,1.2),false);
        SpawnBlock(TEXT("VentDuct"),FVector(X,-1930,220),FVector(.45,3,.35),false);
    }
    for(int X=-7000;X<=-5400;X+=160){
        SpawnBlock(TEXT("VentThreshold"),FVector(X,-1340,-97),FVector(.8,.12,.035),false);
    }
    for(int X:{-6750,-6200,-5650}){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetMobility(EComponentMobility::Movable);L->SetWorldLocation(FVector(X,-1780,235));L->SetIntensityUnits(ELightUnits::Lumens);
        L->SetIntensity(4600);L->SetAttenuationRadius(770);L->SetSourceRadius(45.f);L->SetCastShadows(false);
        AddInstanceComponent(L);L->RegisterComponent();GasLamps.Add(L);
    }
}
void AMGGrayFoxMission::RefreshOpeningVentilation(){
    using namespace Opening;
    if(Has(OpeningProgress,GasMask)&&IsValid(GasMaskCache)){GasMaskCache->Destroy();GasMaskCache=nullptr;}
    if(Has(OpeningProgress,GasRation)&&IsValid(GasRationCache)){GasRationCache->Destroy();GasRationCache=nullptr;}
    const unsigned C=B1Lookdev::GasColour(Has(OpeningProgress,VentOff));
    for(auto* L:GasLamps)if(IsValid(L))L->SetLightColor(FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)));
}
int32 AMGGrayFoxMission::FocusedVentilation(const AMGPlayerCharacter* Player) const{
    if(!Opening::Gate1(OpeningProgress))return INDEX_NONE;
    if(CanReach(Player,GasMaskCache,175.f))return MaskAction;
    if(CanReach(Player,GasVentControl,175.f))return VentActionUse;
    if(CanReach(Player,GasRationCache,175.f))return RationAction;
    return INDEX_NONE;
}
FString AMGGrayFoxMission::VentilationPrompt(int32 Action) const{
    switch(Action){
    case MaskAction:return TEXT("E / X   Take gas mask / equip from item window");
    case VentActionUse:return Opening::Has(OpeningProgress,Opening::VentOff)?TEXT("Ventilation isolated / clean air"):TEXT("E / X   Isolate chemical-store ventilation");
    case RationAction:return TEXT("E / X   Take emergency ration (optional)");
    default:return FString();
    }
}
bool AMGGrayFoxMission::InteractVentilation(AMGPlayerCharacter* Player,int32 Action){
    if(!Player||!Player->GetEquipment()||!Opening::Gate1(OpeningProgress))return false;
    auto* E=Player->GetEquipment();
    const auto Bit=Action==MaskAction?Opening::GasMask:Action==VentActionUse?Opening::VentOff:Opening::GasRation;
    const auto Next=Opening::Acquire(OpeningProgress,Bit);
    if(Next==OpeningProgress)return true;
    if(Action==RationAction&&E->GetRationCount()>=E->GetRationCapacity()){
        Player->NotifyFeedback(TEXT("RATION CAPACITY FULL / CACHE LEFT IN PLACE"),TEXT("denied"));return true;
    }
    const auto Result=E->MutateDurably([&]{
        if(Action==RationAction&&!E->AwardItem(TEXT("RATION"),1))return false;
        E->SetGasMaskOwned(Opening::Has(Next,Opening::GasMask));
        return true;
    },[&]{return Keycards::Commit(OpeningProgress,Next,[&]{return SaveOpening(Player);});});
    if(Result!=InventoryRules::AwardResult::Committed){
        Player->NotifyFeedback(TEXT("VENTILATION ACTION NOT SAVED / RETRY"),TEXT("denied"));return true;
    }
    RefreshOpeningVentilation();
    if(Action==VentActionUse)Player->NotifyFeedback(TEXT("VENTILATION ISOLATED / SHORTCUT SAFE"),TEXT("select"));
    else Player->NotifyAcquisition(Action==MaskAction?TEXT("GAS MASK / EQUIP BEFORE ENTERING"):TEXT("EMERGENCY RATION"));
    return true;
}
void AMGGrayFoxMission::TickOpeningVentilation(float Dt,AMGPlayerCharacter* Player){
    if(!Player||Player->GetHealth()<=0)return;
    const auto At=Player->GetActorLocation();
    const bool Gas=Ventilation::InGas(At.X,At.Y)&&!Opening::Has(OpeningProgress,Opening::VentOff);
    const bool Protected=Player->GetEquipment()&&Player->GetEquipment()->IsGasMaskEquipped();
    const bool Exposed=Gas&&!Protected;
    if(Exposed&&!bGasWarning)Player->NotifyFeedback(TEXT("GAS EXPOSURE / EQUIP MASK OR RETURN TO AIRLOCK"),TEXT("denied"));
    bGasWarning=Exposed;
    const float Damage=Ventilation::Step(GasExposure,Dt,Exposed);
    if(Damage>0.f)UGameplayStatics::ApplyDamage(Player,Damage,nullptr,this,UDamageType::StaticClass());
}
