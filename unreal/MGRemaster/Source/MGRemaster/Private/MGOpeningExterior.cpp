#include "MGGrayFoxMission.h"
#include "MGExteriorRules.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGEquipmentPickup.h"
#include "MGKeycardRules.h"
#include "MGOpeningRules.h"
#include "MGGuardActor.h"
#include "MGFoundry.h"
#include "CoastalLookdev.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"

void AMGGrayFoxMission::CreateExterior(){
    using namespace Exterior;
    SpawnBlock(TEXT("ExteriorFloor"),FVector(-10850,0,-150),FVector(25,20,1),true);
    for(const auto& B:Blocks)
        SpawnBlock(TEXT("ExteriorStructure"),FVector(B.X,B.Y,B.H*.5-100),FVector(B.W,B.D,B.H)*.01,true);
    // Non-colliding water surface above the continuous ground, no invisible depth.
    SpawnBlock(TEXT("ExteriorWater"),FVector(-10350,-400,-97),FVector(13,10,.02),false);
    for(int X:{-11450,-10050}){
        // Roof is physically overhead, wheels and trim are presentation only.
        SpawnBlock(TEXT("TruckRoof"),FVector(X,650,142),FVector(6,3,.24),true);
        SpawnBlock(TEXT("TruckCab"),FVector(X-390,650,-5),FVector(1.8,2.6,1.9),true);
        for(int A:{-210,180})for(int Y:{485,815})
            SpawnBlock(TEXT("TruckWheel"),FVector(X+A,Y,-65),FVector(.85,.4,.7),false);
        for(int Y:{510,790})
            SpawnBlock(TEXT("TruckTrim"),FVector(X+280,Y,5),FVector(.12,.16,2.1),false);
    }
    auto Cache=[this](int X,int Y,int Marks){
        auto* A=SpawnBlock(TEXT("Station"),FVector(X,Y,-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),Marks,false);}
        return A;
    };
    ExteriorWaders=Cache(WadersX,WadersY,1);
    ExteriorManifest=Cache(ManifestX,ManifestY,2);
    // First truck's outer loading apron; separate from waders and truck opening.
    if(!bBinocularsOwned){
        if(auto* P=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(-11200,350,-38),FRotator::ZeroRotator)){
            P->EquipmentId=TEXT("BINOCULARS");P->Quantity=1;
            P->GetStaticMeshComponent()->SetWorldScale3D(FVector(.55,.55,1.24));
            MGFoundry::DressBlock(P->GetStaticMeshComponent(),TEXT("Station"));
            MGFoundry::DressConsole(P->GetStaticMeshComponent(),2,false);ExteriorBinoculars=P;
        }
    }
    // A low, non-colliding ground marking indicates the apron without changing routes.
    SpawnBlock(TEXT("Station"),FVector(-11200,235,-97),FVector(1.5,1.2,.04),false);
    auto Sign=[this](const FVector& At,float Yaw,const FString& Label){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(20.f);T->SetTextRenderColor(FColor::White);
        T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(-11146,650,117),0,TEXT("01 / WADERS"));
    Sign(FVector(-11200,350,62),-90,TEXT("OPTICS"));
    Sign(FVector(-9746,650,117),0,TEXT("02 / SUPPLIES"));
    Sign(FVector(-9605,390,160),180,TEXT("OUTER HEAVEN / B1"));
    Sign(FVector(-11010,-300,25),180,TEXT("SHALLOWS / WADERS ADVISED"));
    // Stable artistic lighting, not a moving enemy searchlight or an AI input.
    for(const auto S:CoastalLookdev::Lights){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetMobility(EComponentMobility::Movable);
        L->SetWorldLocation(FVector(S.X,S.Y,S.Z));L->SetIntensityUnits(ELightUnits::Lumens);
        L->SetIntensity(S.Lumens);L->SetAttenuationRadius(S.Radius);
        L->SetSourceRadius(S.SourceRadius);L->SetCastShadows(S.Shadow);
        L->SetLightColor(FLinearColor::FromSRGBColor(FColor((S.Color>>16)&255,(S.Color>>8)&255,S.Color&255)));
        AddInstanceComponent(L);L->RegisterComponent();
    }
    // Dry crossing watched by a single patrol; keep the insertion refuge distant.
    GetWorld()->SpawnActor<AMGGuardActor>(FVector(-10150,270,-11),FRotator(0,180,0));
    RefreshExterior();
}
void AMGGrayFoxMission::RefreshExterior(){
    if(bWadersOwned&&IsValid(ExteriorWaders)){ExteriorWaders->Destroy();ExteriorWaders=nullptr;}
    if(bBinocularsOwned&&IsValid(ExteriorBinoculars)){ExteriorBinoculars->Destroy();ExteriorBinoculars=nullptr;}
}
int32 AMGGrayFoxMission::FocusedExterior(const AMGPlayerCharacter* Player) const{
    if(CanReach(Player,ExteriorWaders,175.f))return 0;
    if(CanReach(Player,ExteriorManifest,175.f))return 1;
    if(!bBinocularsOwned&&CanReach(Player,ExteriorBinoculars,175.f))return 2;
    return INDEX_NONE;
}
FString AMGGrayFoxMission::ExteriorPrompt(int32 Action) const{
    return Action==0?TEXT("E / X   Take waders / equip for quiet shallows"):
        Action==1?TEXT("E / X   Read vehicle supply manifest"):
        Action==2?TEXT("E / X   Take binoculars (optional)"):FString();
}
bool AMGGrayFoxMission::InteractExterior(AMGPlayerCharacter* Player,int32 Action){
    if(!Player||!Player->GetEquipment()||!Opening::Has(OpeningProgress,Opening::Brief))return false;
    if(Action==0&&!bWadersOwned){
        bWadersOwned=true;
        Player->GetEquipment()->SetWadersOwned(true);
        if(!SaveOpening(Player)){
            bWadersOwned=false;Player->GetEquipment()->SetWadersOwned(false);
            Player->NotifyFeedback(TEXT("CHECKPOINT WRITE FAILED / RETRY"),TEXT("denied"));return true;
        }
        RefreshExterior();Player->NotifyAcquisition(TEXT("WADERS / EQUIP BEFORE CROSSING SHALLOWS"));return true;
    }
    if(Action==2&&!bBinocularsOwned){
        auto* P=Cast<AMGEquipmentPickup>(ExteriorBinoculars);
        if(!P||!CanReach(Player,P,175.f))return false;
        const auto Result=P->TryAwardDurably(Player->GetEquipment(),[&]{
            return Keycards::Commit(bBinocularsOwned,true,[&]{return SaveOpening(Player);});
        });
        if(Result!=InventoryRules::AwardResult::Committed){
            if(Result==InventoryRules::AwardResult::SaveFailed)Player->NotifyFeedback(TEXT("OPTICS NOT SAVED / TRY AGAIN"),TEXT("denied"));
            return true;
        }
        RefreshExterior();Player->NotifyAcquisition(TEXT("BINOCULARS / SELECT ITEM AND USE WHILE STILL"));return true;
    }
    if(Action==1){
        Dialogue=TEXT("SUPPLY MANIFEST: Pistol in the inner yard, access card in the north store. Keep to the shore or cross quietly with waders.");
        DialogueTimeRemaining=8.f;return true;
    }
    return false;
}
