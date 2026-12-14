#include "MGGrayFoxMission.h"
#include "MGExteriorRules.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGOpeningRules.h"
#include "MGGuardActor.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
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
    for(int X:{-11800,-11000,-10200,-9700}){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetWorldLocation(FVector(X,0,260));L->SetIntensityUnits(ELightUnits::Lumens);
        L->SetIntensity(6500);L->SetAttenuationRadius(1100);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(.62f,.78f,1.f));L->RegisterComponent();
    }
    // Dry crossing watched by a single patrol; keep the insertion refuge distant.
    GetWorld()->SpawnActor<AMGGuardActor>(FVector(-10150,270,-11),FRotator(0,180,0));
    RefreshExterior();
}
void AMGGrayFoxMission::RefreshExterior(){
    if(bWadersOwned&&IsValid(ExteriorWaders)){ExteriorWaders->Destroy();ExteriorWaders=nullptr;}
}
int32 AMGGrayFoxMission::FocusedExterior(const AMGPlayerCharacter* Player) const{
    if(CanReach(Player,ExteriorWaders,175.f))return 0;
    if(CanReach(Player,ExteriorManifest,175.f))return 1;
    return INDEX_NONE;
}
FString AMGGrayFoxMission::ExteriorPrompt(int32 Action) const{
    return Action==0?TEXT("E / X   Take waders / equip for quiet shallows"):
        Action==1?TEXT("E / X   Read vehicle supply manifest"):FString();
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
        RefreshExterior();Player->NotifyFeedback(TEXT("WADERS / EQUIP BEFORE CROSSING SHALLOWS"),TEXT("select"));return true;
    }
    if(Action==1){
        Dialogue=TEXT("SUPPLY MANIFEST: Pistol in the inner yard, access card in the north store. Keep to the shore or cross quietly with waders.");
        DialogueTimeRemaining=8.f;return true;
    }
    return false;
}
