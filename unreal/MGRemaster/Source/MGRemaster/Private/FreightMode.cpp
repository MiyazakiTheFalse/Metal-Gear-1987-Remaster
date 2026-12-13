#include "FreightMode.h"
#include "MGFoundry.h"
#include "MGGrayFoxSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"

AFreightRunner::AFreightRunner()
{
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(35,89);
    bUseControllerRotationYaw=false;
    auto* Move=GetCharacterMovement();
    Move->bOrientRotationToMovement=true;
    Move->RotationRate=FRotator(0,630,0);
    Move->MaxAcceleration=1650;
    Move->BrakingDecelerationWalking=1900;
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Worker"));
    Body->SetupAttachment(GetCapsuleComponent());
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Body->SetStaticMesh(Shape.Object);
    Body->SetRelativeScale3D(FVector(.7,.7,1.78));
    Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
    Arm->SetupAttachment(GetCapsuleComponent());
    Arm->bUsePawnControlRotation=true;
    Arm->SetRelativeLocation(FVector(0,0,64));
    Arm->TargetArmLength=345;
    Arm->bDoCollisionTest=true;
    Arm->ProbeSize=12;
    auto* View=CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
    View->SetupAttachment(Arm,USpringArmComponent::SocketName);
    View->FieldOfView=82;
}
void AFreightRunner::BeginPlay()
{
    Super::BeginPlay();
    if(MGFoundry::DressSuit(Body,true))Body->SetVisibility(false,false);
}
void AFreightRunner::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC||!PC->IsLocalPlayer())return;
    auto Stick=[PC](FKey K){
        const float V=PC->GetInputAnalogKeyState(K);
        return float(Freight::Axis(V));
    };
    float MX=0,MY=0;
    PC->GetInputMouseDelta(MX,MY);
    FRotator Look=PC->GetControlRotation().GetNormalized();
    Look.Yaw+=MX*.13+Stick(EKeys::Gamepad_RightX)*155*Dt;
    Look.Pitch=FMath::Clamp(Look.Pitch+MY*.13+Stick(EKeys::Gamepad_RightY)*105*Dt,-65.,55.);
    PC->SetControlRotation(Look);
    if(PC->WasInputKeyJustPressed(EKeys::Q)||PC->WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick))Side*=-1;
    Arm->SocketOffset.Y=FMath::FInterpTo(Arm->SocketOffset.Y,Side*54.,Dt,12.);
    FVector Input(PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S)+Stick(EKeys::Gamepad_LeftY),
        PC->IsInputKeyDown(EKeys::D)-PC->IsInputKeyDown(EKeys::A)+Stick(EKeys::Gamepad_LeftX),0);
    Input=Input.GetClampedToMaxSize(1.);
    const bool Fast=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);
    GetCharacterMovement()->MaxWalkSpeed=Fast?535.f:315.f;
    AddMovementInput(FRotator(0,Look.Yaw,0).RotateVector(Input.GetSafeNormal()),Input.Size());
    MGFoundry::Pose(Body,GetVelocity().Size2D()*.016f,0);
}

AFreightMode::AFreightMode()
{
    PrimaryActorTick.bCanEverTick=true;
    DefaultPawnClass=AFreightRunner::StaticClass();
    HUDClass=AFreightHUD::StaticClass();
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Cube=Block.Object;
}
UStaticMeshComponent* AFreightMode::Box(FVector At,FVector Size,bool Solid)
{
    auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator);
    if(!A)return nullptr;
    auto* M=A->GetStaticMeshComponent();
    M->SetMobility(EComponentMobility::Movable);
    M->SetStaticMesh(Cube);
    M->SetWorldScale3D(Size*.01);
    M->SetCollisionProfileName(Solid?FName(TEXT("BlockAll")):FName(TEXT("NoCollision")));
    return M;
}
void AFreightMode::StartPlay()
{
    Super::StartPlay();
    // Read only. The standalone trial never changes the source save.
    if(const auto* Save=Cast<UMGGrayFoxSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("GrayFoxSliceV1"),0)))
        Run.Arrive(Freight::HasManifest(Save->SchemaVersion,Save->MissionFlags,Save->ServiceFlags));
    Box({1300,0,-50},{2600,2300,100});
    Box({1300,0,690},{2600,2300,40});
    for(int S:{-1,1}){
        Box({1300,1150.*S,330},{2600,40,680});
        Box({1300.+1300*S,0,330},{40,2300,680});
        Box({2010,670.*S,330},{60,980,680});
        Box({1350.+145*S,0,565},{28,2230,34},false);
        Box({840,410.*S,85},{300,160,170});
        Box({1350,410.*S,2},{26,740,4},false);
    }
    for(int Y=-1000;Y<=1000;Y+=200)Box({1350.,double(Y),590},{355,16,20},false);
    Door=Box({2010,0,300},{60,360,600});
    Cab=Box({1350,820,327},{310,265,36},false);
    if(Cab){
        auto Part=[this](FVector Offset,FVector Size){
            auto* Piece=Box(Cab->GetComponentLocation()+Offset,Size,false);
            if(Piece)Piece->AttachToComponent(Cab,FAttachmentTransformRules::KeepWorldTransform);
            return Piece;
        };
        for(int I:{-1,1})for(int J:{-1,1})Part({135.*I,110.*J,112},{14,14,215});
        Part({0,0,215},{318,270,19});
        if(auto* OperatorMesh=Part({0,0,107},{70,70,178})){
            OperatorMesh->SetWorldRotation(FRotator(0,180,0));
            if(MGFoundry::DressSuit(OperatorMesh,true))OperatorMesh->SetVisibility(false,false);
        }
        auto* Beacon=NewObject<UPointLightComponent>(Cab->GetOwner());
        Beacon->SetupAttachment(Cab);Beacon->SetRelativeLocation({0,0,-1});
        Beacon->SetLightColor(FLinearColor(1,.24f,.05f));Beacon->SetIntensity(18000);
        Beacon->SetAttenuationRadius(690);Beacon->RegisterComponent();
    }
    int Index=0;
    for(const auto& P:Freight::Posts){
        auto* M=Box(FVector(P.X,P.Y,55),{65,65,110});
        if(M)MGFoundry::DressConsole(M,Index%3+1,false);
        ++Index;
    }
    Basket.Add(Box({2260,-680,122},{76,52,4},false));
    for(int S:{-1,1}){
        for(int Z:{130,142,155}){
            Basket.Add(Box(FVector(2260,-680+S*25,Z),{76,2,3},false));
            Basket.Add(Box(FVector(2260+S*37,-680,Z),{2,52,3},false));
        }
        for(int J:{-1,1})Basket.Add(Box(FVector(2260+S*37,-680+J*25,139),{3,3,36},false));
    }
    Receipt=Box({2260,680,122},{33,22,2},false);
    for(int X:{360,1250,2250})for(int Y:{-735,0,735}){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetWorldLocation(FVector(X,Y,450));L->SetAttenuationRadius(1150);
        L->SetLightColor(X==2250?FLinearColor(1,.62f,.28f):FLinearColor(.56f,.82f,1));
        L->SetIntensity(26000);L->SetCastShadows(false);L->RegisterComponent();
    }
    if(auto* PC=GetWorld()->GetFirstPlayerController()){
        if(!PC->GetPawn()){
            if(auto* Runner=GetWorld()->SpawnActor<AFreightRunner>(FVector(260,0,100),FRotator::ZeroRotator))
                PC->Possess(Runner);
        }
        if(auto* Pawn=PC->GetPawn())Pawn->SetActorLocation(FVector(260,0,100));
        PC->SetControlRotation(FRotator(-8,0,0));
        PC->SetInputMode(FInputModeGameOnly());
    }
}

void AFreightMode::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC||!PC->GetPawn())return;
    Run.Step(Dt);
    Focus=Freight::Station::None;
    const FVector Origin=PC->GetPawn()->GetActorLocation();
    const FVector View=PC->GetControlRotation().Vector().GetSafeNormal2D();
    for(int I=0;I<int(UE_ARRAY_COUNT(Freight::Posts));++I){
        const auto& P=Freight::Posts[I];
        const FVector Delta=FVector(P.X,P.Y,Origin.Z)-Origin;
        if(Delta.Size2D()<=175 && FVector::DotProduct(View,Delta.GetSafeNormal2D())>.25){
            Focus=static_cast<Freight::Station>(I);
            break;
        }
    }
    if(PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)){
        if(Focus!=Freight::Station::None)Run.Use(Focus);
    }
    if(Cab){
        // Park beside the lane before lowering. Keep the runner's path clear.
        const double X=Run.Amnesty?FMath::Min(1720.,Cab->GetComponentLocation().X+220.*Dt):1350.;
        const double Z=Run.Amnesty && X>=1720. ? FMath::Max(19.,Cab->GetComponentLocation().Z-110.*Dt) : 327.;
        Cab->SetWorldLocation(FVector(X,Run.Cab,Z));
    }
    if(Door && Run.Open()){
        const double Z=FMath::Min(935.,Door->GetComponentLocation().Z+250.*Dt);
        Door->SetWorldLocation(FVector(2010,0,Z));
    }
    if(Run.Bag)for(auto& Part:Basket)if(Part)Part->SetVisibility(false);
    if(Run.Copy&&Receipt)Receipt->SetVisibility(false);
}

void AFreightHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Mode=GetWorld()->GetAuthGameMode<AFreightMode>();
    if(!Mode||!Canvas||!PlayerOwner)return;
    const auto& R=Mode->Run;
    const float Scale=FMath::Clamp(Canvas->SizeX/1350.f,.8f,1.6f);
    const FLinearColor Amber(1,.66f,.22f);
    DrawRect(FLinearColor(.01f,.025f,.035f,.84f),0,0,Canvas->SizeX,88*Scale);
    DrawText(TEXT("TIDEWORKS   /   THE FOREMAN"),Amber,30,12*Scale,nullptr,1.25f*Scale);
    DrawText(UTF8_TO_TCHAR(R.Goal()),FLinearColor::White,30,43*Scale,nullptr,1.3f*Scale);
    const float Base=Canvas->SizeY-90*Scale;
    DrawRect(FLinearColor(.01f,.025f,.035f,.84f),0,Base,Canvas->SizeX,90*Scale);
    DrawText(UTF8_TO_TCHAR(R.Line),FLinearColor::White,30,Base+12*Scale,nullptr,1.2f*Scale);
    FString Hint=TEXT("WASD / LS   Move      Mouse / RS   Look      Shift / L3   Run      Q / R3   Shoulder");
    if(Mode->Focus!=Freight::Station::None && R.Stage!=Freight::Phase::Complete)
        Hint=FString(TEXT("E  /  X     "))+UTF8_TO_TCHAR(Freight::Posts[int(Mode->Focus)].Name);
    if(R.Stage==Freight::Phase::Complete)Hint=TEXT("09:00 received     /     00:11 issued");
    DrawText(Hint,Amber,30,Base+46*Scale,nullptr,1.15f*Scale);
    if(R.Stage==Freight::Phase::Complete)return;
    if(R.Read||R.Bag){
        const FString Items=FString(R.Read?TEXT("SHIFT RECORD    "):TEXT(""))+
            (R.Bag?TEXT("HEADPHONES    "):TEXT(""))+(R.Copy?TEXT("RECEIPT"):TEXT(""));
        DrawText(Items,Amber,30,Base-35*Scale,nullptr,Scale);
    }
    const float Left=Canvas->SizeX-181*Scale,Top=105*Scale;
    DrawRect(FLinearColor(.01f,.02f,.025f,.78f),Left,Top,160*Scale,150*Scale);
    const auto Pin=[&](double X,double Y,float Size,FLinearColor Color){
        DrawRect(Color,Left+(12+X*.052-Size/2)*Scale,Top+(75+Y*.052-Size/2)*Scale,Size*Scale,Size*Scale);
    };
    for(int I=0;I<int(UE_ARRAY_COUNT(Freight::Posts));++I){
        const auto& P=Freight::Posts[I];
        if((I>=4 && !R.Open()) || (I<4 && R.Open()) || (I==4 && R.Bag) || (I==5 && R.Copy))continue;
        Pin(P.X,P.Y,5,FLinearColor::White);
        FVector2D Screen;
        if(PlayerOwner->ProjectWorldLocationToScreen(FVector(P.X,P.Y,175),Screen,true)
            && Screen.Y>92*Scale && Screen.Y<Base-30 && Screen.X>12 && Screen.X<Left-80)
            DrawText(UTF8_TO_TCHAR(P.Name),Amber,Screen.X-25,Screen.Y,nullptr,Scale);
    }
    if(!R.Open())Pin(1350,R.Cab,10,Amber);
    if(auto* Pawn=PlayerOwner->GetPawn()){
        const FVector Pos=Pawn->GetActorLocation();
        Pin(Pos.X,Pos.Y,7,FLinearColor(.1f,1,.8f));
    }
}
