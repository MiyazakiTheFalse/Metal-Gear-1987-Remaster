#include "MGGrayFoxMission.h"
#include "MGFoundry.h"
#include "B1Lookdev.h"
#include "MGGuardActor.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGEquipmentPickup.h"
#include "MGSecurityDoor.h"
#include "MGKeycardRules.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace {
void SetBellDoor(AStaticMeshActor* Door,bool Open){
    if(!IsValid(Door))return;
    Door->SetActorEnableCollision(!Open);
    Door->SetActorHiddenInGame(Open);
}

// Reuse the existing metal clank at the mechanism. Report its location once,
// never the player's location or the contents of the opening inventory.
void RingMechanism(AMGGrayFoxMission* Mission,const FVector& At,float Radius,double SourceFloorZ){
    if(auto* Sound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Feedback/knock_metal.knock_metal")))
        UGameplayStatics::PlaySoundAtLocation(Mission,Sound,At,.8f);
    for(TActorIterator<AMGGuardActor> It(Mission->GetWorld());It;++It){
        if(FVector::DistSquared2D(It->GetActorLocation(),At)<=FMath::Square(double(Radius)))
            It->HearEnvironmentalSound(At,FVector::ZeroVector,Radius,SourceFloorZ,Mission);
    }
}
}

void AMGGrayFoxMission::CreateBellHouse(){
    using namespace BellHouse;
    auto Solid=[this](const Block& B,int Bottom,const TCHAR* Tag){
        return SpawnBlock(FName(Tag),FVector(B.X,B.Y,Bottom+.5*B.H),
                          FVector(B.W,B.D,B.H)*.01,true);
    };
    auto Door=[&](const Block& B,int Bottom){
        auto* A=Solid(B,Bottom,TEXT("ServiceShutter"));
        if(A)A->Tags.Add(TEXT("MG_Breachable")); // Never stick to a moving door.
        return A;
    };
    Solid(GroundSlab,GroundZ-GroundSlab.H,TEXT("ReturnFloor"));
    for(const auto& B:Decks)Solid(B,LoftZ-B.H,TEXT("LoftFloor"));
    for(const auto& B:GroundWalls)Solid(B,GroundZ,TEXT("ServiceWall"));
    for(const auto& B:LoftWalls)Solid(B,LoftZ,TEXT("LoftWall"));
    for(int X:{SecurityX,TransferX}){
        for(int I=0;I<StairCount;++I){
            const int Y=StairStart+I*Tread+Tread/2;
            auto* Step=Solid({X,Y,StairWidth,Tread,(I+1)*Riser},GroundZ,TEXT("ServiceTread"));
            if(Step)Step->Tags.Add(TEXT("MG_Breachable"));
        }
    }
    CarBase=Solid({Car.X,Car.Y,CarSize,CarSize,40},GroundZ-40,TEXT("LiftPlatform"));
    CarBottomDoor=Door(LowerGate,GroundZ);
    CarTopDoor=Door(UpperGate,LoftZ);
    LoftCardDoor=CreateNumberedDoor(FVector(CardGate.X,CardGate.Y,LoftZ+CardGate.H*.5),FVector(CardGate.W,CardGate.D,CardGate.H)*.01,2,false);
    YardShutter=Door(YardGate,GroundZ);
    ReturnDesk=Solid({Desk.X,Desk.Y,88,74,124},LoftZ,TEXT("Station"));
    if(ReturnDesk){
        ReturnDesk->Tags.Add(TEXT("MG_Breachable"));
        MGFoundry::DressConsole(ReturnDesk->GetStaticMeshComponent(),1,false);
    }

    if(!bCardboardOwned){
        if(auto* P=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(-7890,2660,LoftZ+62),FRotator::ZeroRotator)){
            P->EquipmentId=TEXT("CARDBOARD_BOX");P->Quantity=1;
            P->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
            MGFoundry::DressBlock(P->GetStaticMeshComponent(),TEXT("Station"));
            MGFoundry::DressConsole(P->GetStaticMeshComponent(),1,false);LoftBoxCache=P;
        }
    }
    // A solid backing, readable lettering and repeated numbers remain when
    // power state changes. Signs are separate from the moving door meshes.
    auto Sign=[this](FVector At,float Yaw,const TCHAR* Label){
        auto* Board=SpawnBlock(TEXT("LoftPlaque"),At,FVector(.04,2.9,.48),false);
        if(!Board)return;
        const FRotator Face(0,Yaw,0);
        Board->SetActorRotation(Face);
        auto* Letters=NewObject<UTextRenderComponent>(Board);
        Letters->SetWorldLocation(At+Face.Vector()*4.);
        Letters->SetWorldRotation(Face);
        Letters->SetHorizontalAlignment(EHTA_Center);
        Letters->SetVerticalAlignment(EVRTA_TextCenter);
        Letters->SetWorldSize(21.f);
        Letters->SetTextRenderColor(FColor(18,28,34));
        Letters->SetText(FText::FromString(FString(Label)));
        Letters->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Board->AddInstanceComponent(Letters);
        Letters->RegisterComponent();
    };
    Sign(FVector(-8500,976,202),-90,TEXT("YARD RETURN"));
    Sign(FVector(Car.X,976,202),-90,TEXT("LIFT / 2F OFFICE"));
    Sign(FVector(SecurityX,976,202),-90,TEXT("2F / OFFICE"));
    Sign(FVector(TransferX,976,202),-90,TEXT("2F / LINK 02"));
    Sign(FVector(Car.X,1770,202),-90,TEXT("UP / 2F"));
    Sign(FVector(Car.X,2430,LoftZ+282),90,TEXT("DOWN / 1F"));
    Sign(FVector(Car.X,2388,GroundZ+160),-90,TEXT("1F / SECURITY"));
    Sign(FVector(Car.X,1812,LoftZ+160),90,TEXT("2F / BELL HOUSE"));
    Sign(FVector(SecurityX,2030,LoftZ+282),90,TEXT("1F / SECURITY"));
    Sign(FVector(TransferX,2030,LoftZ+282),90,TEXT("1F / TRANSFER"));
    Sign(FVector(-7220,2910,LoftZ+282),0,TEXT("RETURN OFFICE"));
    Sign(FVector(-8118,2780,LoftZ+175),0,TEXT("PACKING / BOXES"));
    // Read-only original inventory humour; existing packing plaque and box
    // are the discoverable setup. No collision, interaction or progression.
    Sign(FVector(-8118,2780,LoftZ+121),0,TEXT("EMPTY BOXES ONLY"));
    Sign(FVector(Desk.X,Desk.Y,LoftZ+175),-90,TEXT("YARD RELEASE"));
    for(int Side:{-1,1}){
        const float Yaw=Side<0?180.f:0.f;
        Sign(FVector(YardGate.X+Side*32,YardGate.Y,GroundZ+282),Yaw,TEXT("RELEASE / 2F"));
        Sign(FVector(CardGate.X+Side*32,CardGate.Y,LoftZ+282),Yaw,TEXT("CARD 02"));
    }
    auto Lamp=[this](const FVector& At,FLinearColor Colour,float Power=3900.f,float Radius=730.f,bool Shadow=false){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetMobility(EComponentMobility::Movable);L->SetWorldLocation(At);
        L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(Power);
        L->SetAttenuationRadius(Radius);L->SetSourceRadius(35.f);
        L->SetCastShadows(Shadow);L->SetLightColor(Colour);
        AddInstanceComponent(L);L->RegisterComponent();
        return L;
    };
    const FLinearColor Cool(.68f,.86f,1.f),Warm(1.f,.76f,.42f);
    Lamp(FVector(-8410,1490,212),Warm);Lamp(FVector(-6960,1410,212),Warm);
    Lamp(FVector(Car.X,Car.Y,725),Cool,4700.f,650.f,true);
    Lamp(FVector(-6710,3100,710),Cool,4100.f,760.f);
    Lamp(FVector(-5690,2490,710),Warm);Lamp(FVector(-4620,3040,710),Cool);
    for(int X:{SecurityX,TransferX})Lamp(FVector(X,1520,485),Cool,3600.f,650.f);
    ReturnLamp=Lamp(FVector(Desk.X,Desk.Y-200,684),Warm,3000.f,550.f);
    // Small steady landing pools; never blink. Existing door/prompt remains
    // the non-colour equivalent, and actual interlocks own every transition.
    LowerLandingLamp=Lamp(FVector(Car.X,LowerLip-55,GroundZ+260),Cool,650.f,230.f);
    UpperLandingLamp=Lamp(FVector(Car.X,UpperLip+55,LoftZ+260),Cool,650.f,230.f);
    RefreshBellHouse();
}

void AMGGrayFoxMission::RefreshBellHouse(){
    using namespace BellHouse;
    const bool Ready=IsValid(CarBase)&&IsValid(CarBottomDoor)&&IsValid(CarTopDoor);
    SetBellDoor(CarBottomDoor,Ready&&ServiceCar.Open(false));
    SetBellDoor(CarTopDoor,Ready&&ServiceCar.Open(true));
    auto UpdateLanding=[&](UPointLightComponent* L,bool Top){
        if(!IsValid(L))return;
        const unsigned C=B1Lookdev::LandingColour(B1Lookdev::ReadLanding(ServiceCar,Top,Ready));
        L->SetLightColor(FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)));
    };
    UpdateLanding(LowerLandingLamp,false);UpdateLanding(UpperLandingLamp,true);
    if(auto* D=Cast<AMGSecurityDoor>(LoftCardDoor))D->ApplyCardState(Keycards::Existing(Opening::Has(OpeningProgress,Opening::Card1),Opening::Has(OpeningProgress,Opening::Card2),false),EastOpen(OpeningProgress));
    SetBellDoor(YardShutter,YardOpen(OpeningProgress));
    if(IsValid(ReturnLamp))ReturnLamp->SetLightColor(YardOpen(OpeningProgress)?
        FLinearColor(.65f,1.f,.86f):FLinearColor(1.f,.76f,.42f));
}

void AMGGrayFoxMission::TickServiceCar(float Dt,AMGPlayerCharacter* Player){
    if(!ServiceCar.Moving||!IsValid(CarBase))return;
    const bool Arrived=ServiceCar.Step(Dt);
    const auto C=BellHouse::Car;
    // UE character movement follows the movable base. Do not attach the
    // capsule, teleport the player, force a posture or discard input.
    CarBase->SetActorLocation(FVector(C.X,C.Y,ServiceCar.Height()-20.));
    if(!Arrived)return;
    RefreshBellHouse();
    const FVector P=Player->GetActorLocation();
    if(BellHouse::InShaft(P.X,P.Y)||BellHouse::OnLanding(P.X,P.Y,ServiceCar.AtTop))
        Player->NotifyFeedback(ServiceCar.AtTop?TEXT("2F / OFFICE WEST / STAIRS EAST"):
            TEXT("1F / SECURITY / YARD RETURN WEST"),TEXT("select"));
}

AMGGrayFoxMission::EBellUse AMGGrayFoxMission::FocusedBellHouse(const AMGPlayerCharacter* Player) const{
    using namespace BellHouse;
    if(!Player)return EBellUse::None;
    const FVector P=Player->GetActorLocation();
    if(P.Y<900)return EBellUse::None;
    const bool Top=Upstairs(P.Z);
    if(!Top&&!YardOpen(OpeningProgress)&&CanReach(Player,YardShutter,185.f))return EBellUse::Yard;
    if(!Opening::Gate1(OpeningProgress))return EBellUse::None;
    if(Top&&!EastOpen(OpeningProgress)&&CanReach(Player,LoftCardDoor,185.f))return EBellUse::Card;
    if(Top&&!bCardboardOwned&&CanReach(Player,LoftBoxCache,180.f))return EBellUse::Box;
    if(Top&&CanReach(Player,ReturnDesk,180.f))
        return YardOpen(OpeningProgress)?EBellUse::Released:EBellUse::Release;
    if(!IsValid(CarBase)||!IsValid(CarBottomDoor)||!IsValid(CarTopDoor))return EBellUse::None;
    const bool In=InShaft(P.X,P.Y), Near=OnLanding(P.X,P.Y,Top);
    const auto Request=ServiceCar.Request(Top,InsideCar(P.X,P.Y),Near);
    if(ServiceCar.Moving&&(In||Near))return EBellUse::Busy;
    const double Feet=P.Z-Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(!LevelFeet(Feet,Top))return EBellUse::None;
    if(Request==Action::Ride && Player->GetMovementBase()==CarBase->GetStaticMeshComponent())
        return EBellUse::Ride;
    if(Request==Action::Call&&CanReach(Player,Top?CarTopDoor:CarBottomDoor,330.f))return EBellUse::Call;
    if((In||Near)&&ServiceCar.Open(Top))return EBellUse::Board;
    return EBellUse::None;
}

FString AMGGrayFoxMission::BellPrompt(EBellUse Use) const{
    switch(Use){
    case EBellUse::Box:return TEXT("E / X   Take cardboard box (optional)");
    case EBellUse::Ride:return ServiceCar.AtTop?TEXT("E / X   Descend to Security / noisy brake"):TEXT("E / X   Ascend to Bell House / noisy brake");
    case EBellUse::Call:return TEXT("E / X   Call lift / noisy brake");
    case EBellUse::Board:return TEXT("Step into the middle of the lift to ride");
    case EBellUse::Busy:return ServiceCar.AtTop?TEXT("Lift descending / 1F"):TEXT("Lift rising / 2F");
    case EBellUse::Yard:return TEXT("Yard return locked / release in 2F office");
    case EBellUse::Card:return TEXT("Card 2 required / centre stairs to Security");
    case EBellUse::Release:return TEXT("E / X   Open yard return / noisy shutter");
    case EBellUse::Released:return TEXT("Yard return open / west of the lift on 1F");
    default:return FString();
    }
}

bool AMGGrayFoxMission::InteractBellHouse(AMGPlayerCharacter* Player,EBellUse Use){
    using namespace BellHouse;
    if(Use==EBellUse::Box){
        auto* P=Cast<AMGEquipmentPickup>(LoftBoxCache);
        if(!P||bCardboardOwned||!Player||!Player->GetEquipment()||!CanReach(Player,P,180.f))return false;
        const auto Result=P->TryAwardDurably(Player->GetEquipment(),[&]{
            return Keycards::Commit(bCardboardOwned,true,[&]{return SaveOpening(Player);});
        });
        if(Result!=InventoryRules::AwardResult::Committed){
            if(Result==InventoryRules::AwardResult::SaveFailed)Player->NotifyFeedback(TEXT("BOX NOT SAVED / TRY AGAIN"),TEXT("denied"));
            return true;
        }
        P->Destroy();LoftBoxCache=nullptr;
        Player->NotifyAcquisition(TEXT("BOX / SELECT ITEM, CROUCH, Y TO HIDE"));return true;
    }
    if(Use==EBellUse::Release){
        const unsigned Before=OpeningProgress;
        OpeningProgress=Release(Before);
        if(OpeningProgress==Before)return true;
        // The one-shot clank and geometry only change on durable success.
        if(!SaveOpening(Player)){
            OpeningProgress=Before;
            Player->NotifyFeedback(TEXT("RELEASE NOT SAVED / TRY AGAIN"),TEXT("denied"));
            return true;
        }
        RefreshBellHouse();
        RingMechanism(this,FVector(YardGate.X,YardGate.Y,GroundZ+130),float(ShutterRange),GroundZ+89);
        Player->NotifyFeedback(TEXT("SHUTTER CLANG / 1F YARD RETURN OPEN"),TEXT("select"));
        return true;
    }
    const bool Riding=Use==EBellUse::Ride;
    if(!Riding&&Use!=EBellUse::Call)return Use!=EBellUse::None;
    // Guards use planar routes, so never carry one or seal a door on one.
    bool Clear=true;
    for(TActorIterator<AMGGuardActor> It(GetWorld());It;++It){
        const FVector P=It->GetActorLocation();
        if(FMath::Abs(P.X-Car.X)<360.&&FMath::Abs(P.Y-Car.Y)<365.){
            Clear=false;break;
        }
    }
    if(!ServiceCar.Begin(Riding?Action::Ride:Action::Call,Clear)){
        Player->NotifyFeedback(TEXT("LIFT OCCUPIED / USE THE CENTRE STAIRS"),TEXT("denied"));
        return true;
    }
    if(Player->IsInCover())Player->LeaveCover();
    RefreshBellHouse();
    const bool Top=ServiceCar.AtTop;
    const double BrakeFloor=Top?LoftZ:GroundZ;
    RingMechanism(this,FVector(Car.X,Top?UpperLip+30:LowerLip-30,BrakeFloor+135),float(BrakeRange),BrakeFloor+89);
    Player->NotifyFeedback(Riding?TEXT("LIFT BRAKE / DOORS CLOSED"):TEXT("LIFT CALLED / BRAKE RELEASED"),TEXT("select"));
    return true;
}

FString AMGGrayFoxMission::BellPhase() const{
    using namespace BellHouse;
    const auto& P=CurrentLocation;
    if(InShaft(P.X,P.Y))return ServiceCar.Moving?TEXT("SERVICE LIFT / IN TRANSIT"):
        ServiceCar.AtTop?TEXT("2F / SERVICE LIFT"):TEXT("1F / SERVICE LIFT");
    if(OnStair(P.X,P.Y,SecurityX))return TEXT("SECURITY STAIRS / 1F - 2F");
    if(OnStair(P.X,P.Y,TransferX))return TEXT("TRANSFER STAIRS / 1F - 2F");
    if(!Upstairs(P.Z))return P.X<-7200?TEXT("1F / YARD RETURN"):TEXT("1F / LIFT LOBBY");
    if(P.X<-7250)return TEXT("2F / RETURN OFFICE");
    return P.X<CardGate.X?TEXT("2F / BELL HOUSE"):TEXT("2F / EAST LANDING");
}

FString AMGGrayFoxMission::BellHint() const{
    if(!Opening::Gate1(OpeningProgress))return TEXT("This shutter opens from the office. Enter Security through gate 1.");
    if(!BellHouse::YardOpen(OpeningProgress))return TEXT("The office west of the lift releases a noisy return shutter below.");
    if(!BellHouse::EastOpen(OpeningProgress))return TEXT("Centre stairs lead to Security. Card 2 is near the gas store.");
    return TEXT("East stairs lead to Transfer. The 1F passage west of the lift leads to supplies.");
}
