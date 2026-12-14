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
    Move->GetNavAgentPropertiesRef().bCanCrouch=true;
    Move->CrouchedHalfHeight=70.f;
    Move->MaxWalkSpeedCrouched=112.f;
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
    LastPosition=GetActorLocation();
    Body->SetRelativeScale3D(FVector::OneVector);
    if(!MGFoundry::DressRunner(Body))Body->SetRelativeScale3D(FVector(.7,.7,1.78));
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
    if(PC->WasInputKeyJustPressed(EKeys::C)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)){
        if(bIsCrouched)UnCrouch();else Crouch();
    }
    const bool Slow=PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
    GetCharacterMovement()->MaxWalkSpeed=Slow?125.f:(Fast?535.f:315.f);
    AddMovementInput(FRotator(0,Look.Yaw,0).RotateVector(Input.GetSafeNormal()),Input.Size());
    const double Travel=FVector::Dist2D(LastPosition,GetActorLocation());
    LastPosition=GetActorLocation();
    Gait.Advance(Travel<=600.*Dt && GetCharacterMovement()->IsMovingOnGround()?Travel:0.,Dt,bIsCrouched);
    // The capsule centre changes immediately. Anchor feet to the floor while
    // the pelvis, eye line and arms blend towards the new posture.
    const double Correction=89.-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    Body->SetRelativeLocation(FVector(0,0,Correction));
    Arm->SetRelativeLocation(FVector(0,0,64.+Correction-42.*Gait.Low));
    MGFoundry::Stride(Body,Gait);
    MGFoundry::Pose(Body,Gait.Blend*(2+3*Gait.RunBlend)+22*Gait.Low,-9*Gait.Low);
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
    const bool YardOnly=UGameplayStatics::HasOption(OptionsString,TEXT("YardOnly"));
    Link.Entered=YardOnly;
    if(!YardOnly)BuildLink();
    const FVector StartAt=YardOnly?FVector(260,0,100):FVector(Freight::HallX+1610,Freight::HallY,100);
    if(YardOnly)
    {
        if(const auto* Save=Cast<UMGGrayFoxSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("GrayFoxSliceV1"),0)))
            Run.Arrive(Freight::HasManifest(Save->SchemaVersion,Save->MissionFlags,Save->ServiceFlags));
    }
    Box({1300,0,-50},{2600,2300,100});
    Box({1300,0,690},{2600,2300,40});
    for(int S:{-1,1}){
        Box({1300,1150.*S,330},{2600,40,680});
        if(S==1||YardOnly)Box({1300.+1300*S,0,330},{40,2300,680});
        if(!YardOnly)Box({0,655.*S,330},{40,990,680});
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
        Beacon=NewObject<UPointLightComponent>(Cab->GetOwner());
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
            if(auto* Runner=GetWorld()->SpawnActor<AFreightRunner>(StartAt,FRotator::ZeroRotator))
                PC->Possess(Runner);
        }
        if(auto* Pawn=PC->GetPawn())Pawn->SetActorLocation(StartAt);
        PC->SetControlRotation(FRotator(-8,0,0));
        PC->SetInputMode(FInputModeGameOnly());
    }
}

void AFreightMode::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC||!PC->GetPawn())return;
    // Returning to the hall never resets the opponent or pauses an active race.
    if(Link.Entered && Platform && PC->GetPawn()->GetActorLocation().X<-100.){
        Link.Entered=false;
        Focus=Freight::Station::None;
    }
    if(PC->WasInputKeyJustPressed(EKeys::Tab)||PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))
        MapOpen=!MapOpen;
    if(Platform)TickWatch(Dt,PC);
    if(!Link.Entered){
        if(Link.Seconds>=3.)Run.Step(Dt);
        TickLink(Dt,PC);
        return;
    }
    Run.Step(Dt);
    if(PC->WasInputKeyJustPressed(EKeys::F)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))
        Run.Signal();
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
        if(Beacon){
            const bool Answering=Run.Diversion>0 || Run.Stage==Freight::Phase::Drawn;
            Beacon->SetLightColor(Answering?FLinearColor(.12f,.82f,1):FLinearColor(1,.24f,.05f));
        }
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
    const auto& Link=Mode->Link;
    const float Scale=FMath::Clamp(Canvas->SizeX/1350.f,.8f,1.6f);
    const FLinearColor Amber(1,.66f,.22f);
    DrawRect(FLinearColor(.01f,.025f,.035f,.84f),0,0,Canvas->SizeX,88*Scale);
    DrawText(Link.Entered?TEXT("TIDEWORKS   /   THE FOREMAN"):TEXT("TIDEWORKS   /   PUMP HALL"),Amber,30,12*Scale,nullptr,1.25f*Scale);
    DrawText(UTF8_TO_TCHAR((Link.Entered?R.Goal():Link.Goal())),FLinearColor::White,30,43*Scale,nullptr,1.3f*Scale);
    const float Base=Canvas->SizeY-90*Scale;
    DrawRect(FLinearColor(.01f,.025f,.035f,.84f),0,Base,Canvas->SizeX,90*Scale);
    DrawText(UTF8_TO_TCHAR((Link.Entered?R.Line:Link.Line)),FLinearColor::White,30,Base+12*Scale,nullptr,1.2f*Scale);
    FString Hint=TEXT("WASD / LS   Move      Mouse / RS   Look      Shift / L3   Run      Q / R3   Shoulder");
    if(!Link.Entered)Hint=TEXT("C / B   Crouch     Ctrl / LB   Walk     Tab / D-up   Plan     E / X   Use");
    if(!Link.Entered && Mode->Shift.LastPanel>=0)
        Hint=TEXT("R / D-pad left   Ring last panel      Tab / D-pad up   Plan");
    if(!Link.Entered && Mode->PanelIndex!=INDEX_NONE)
        Hint=FString(TEXT("E  /  X     "))+UTF8_TO_TCHAR(Freight::Panel(Mode->PanelIndex).Label);
    if(Mode->Focus!=Freight::Station::None && R.Stage!=Freight::Phase::Complete)
        Hint=FString(TEXT("E  /  X     "))+UTF8_TO_TCHAR(Freight::Posts[int(Mode->Focus)].Name);
    if((Link.Flags&Tideworks::Tag) && !R.Open() && !Link.Called)
        Hint+=TEXT("     F / Y   Call centre return");
    if(Link.Entered && R.Caller && !R.Open())
        Hint+=R.Recognised?TEXT("     Caller recognised"):TEXT("     F / Y   Shift call");
    if(!Link.Entered && Mode->Shift.Challenged())
        Hint=(Link.Flags&Tideworks::Tag)&&Mode->Shift.CanVouch()?TEXT("E / X   Present shift tag"):
            TEXT("Watch   /   Hold on. Who signed you in?");
    if(R.Stage==Freight::Phase::Complete)Hint=TEXT("09:00 received     /     00:11 issued");
    DrawText(Hint,Amber,30,Base+46*Scale,nullptr,1.15f*Scale);
    if(R.Stage==Freight::Phase::Complete){
        if(Mode->Shift.Reports || Mode->Shift.Checks || Link.Called)
            DrawText(FString::Printf(TEXT("Watch reports  %d     Tags shown  %d     Crew signed out  %s"),
                Mode->Shift.Reports,Mode->Shift.Checks,Link.Crew?TEXT("YES"):TEXT("NO")),
                FLinearColor::White,30,Base-38*Scale,nullptr,Scale);
        return;
    }
    if(!Link.Entered){
        // Only active attention produces a bearing. The plan never plots unseen staff.
        int Level=0;
        for(const auto& G:Mode->Shift.Guards){
            using Freight::Mood;
            const int Rank=G.State==Mood::Challenge?4:G.State==Mood::Checking?3:G.State==Mood::Search?2:G.State==Mood::Caution?1:0;
            Level=FMath::Max(Level,Rank);
            if(Rank<3 || !PlayerOwner->GetPawn())continue;
            const FVector Delta=FVector(Freight::HallX+G.X,Freight::HallY+G.Y,89)-PlayerOwner->GetPawn()->GetActorLocation();
            const double Bearing=FMath::DegreesToRadians(Delta.Rotation().Yaw-PlayerOwner->GetControlRotation().Yaw);
            const float DX=FMath::Sin(Bearing),DY=-FMath::Cos(Bearing);
            const float CX=.5f*Canvas->SizeX+DX*125*Scale,CY=.5f*Canvas->SizeY+DY*125*Scale;
            const FLinearColor Colour=Rank==4?Amber:FLinearColor::White;
            for(float Sign:{-1.f,1.f})
                DrawLine(CX,CY,CX+(-DX*11+Sign*DY*10)*Scale,CY+(-DY*11-Sign*DX*10)*Scale,Colour,3*Scale);
            const float Fraction=Rank==4?G.Timer/3.5:G.Interest;
            DrawRect(FLinearColor(.01f,.025f,.035f,.88f),CX-22*Scale,CY+35*Scale,44*Scale,5*Scale);
            DrawRect(Colour,CX-22*Scale,CY+35*Scale,44*Scale*Fraction,5*Scale);
            DrawText(Rank==4?TEXT("!"):TEXT("?"),Colour,CX-6*Scale,CY+13*Scale,nullptr,1.5f*Scale);
        }
        const TCHAR* Labels[]={TEXT(""),TEXT("CAUTION"),TEXT("SEARCH"),TEXT("CHECKING"),TEXT("TAG CHECK")};
        if(Level)DrawText(Labels[Level],Amber,Canvas->SizeX-185*Scale,32*Scale,nullptr,1.25f*Scale);
        if(const auto* Runner=Cast<AFreightRunner>(PlayerOwner->GetPawn())){
            if(Runner->CrouchedForHUD())DrawText(TEXT("LOW"),Amber,30,Base-26*Scale,nullptr,Scale);
        }
        if(!Mode->MapOpen)return;
        const float X0=Canvas->SizeX-246*Scale,Y0=108*Scale;
        DrawRect(FLinearColor(.01f,.02f,.025f,.80f),X0,Y0,226*Scale,195*Scale);
        auto Dot=[&](double X,double Y,float Size,FLinearColor Tint){
            DrawRect(Tint,X0+(8+(X-1400)/20.-Size*.5)*Scale,Y0+(66+Y/20.-Size*.5)*Scale,Size*Scale,Size*Scale);
        };
        for(const auto& B:Tideworks::Blocks){
            if(Freight::Omit(B)||(B.Gate&Link.Flags))continue;
            DrawRect(B.Gate?Amber:FLinearColor(.15f,.23f,.25f),X0+(8+(B.X-1400-B.W*.5)/20)*Scale,
                Y0+(66+(B.Y-B.D*.5)/20)*Scale,B.W*Scale/20,B.D*Scale/20);
        }
        for(const auto& B:Freight::Addition){
            DrawRect(FLinearColor(.15f,.23f,.25f),X0+(8+(B.X-1400-B.W*.5)/20)*Scale,
                Y0+(66+(B.Y-B.D*.5)/20)*Scale,B.W*Scale/20,B.D*Scale/20);
        }
        DrawText(TEXT("TAB / D-UP    Close plan"),Amber,X0+8*Scale,Y0+167*Scale,nullptr,Scale);
        if(Mode->Shift.LastPanel>=0){
            const auto Last=Freight::Panel(Mode->Shift.LastPanel);
            Dot(Last.X,Last.Y,7,Amber);
        }
        for(int I=0;I<Freight::PanelCount;++I){
            const auto P=Freight::Panel(I);
            if(!Link.Used(I))Dot(P.X,P.Y,5,I==Mode->PanelIndex?Amber:FLinearColor::White);
        }
        if(auto* Pawn=PlayerOwner->GetPawn()){
            const FVector Pos=Pawn->GetActorLocation();
            Dot(Pos.X-Freight::HallX,Pos.Y-Freight::HallY,7,FLinearColor(.1f,1,.8f));
        }
        return;
    }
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
    if(!R.Open()){
        const bool Answering=R.Diversion>0 || R.Stage==Freight::Phase::Drawn;
        Pin(1350,R.Cab,10,Answering?FLinearColor(.12f,.82f,1):Amber);
        if(Answering)DrawText(TEXT("ANSWERING"),FLinearColor::White,Left+30*Scale,Top+124*Scale,nullptr,Scale);
    }
    if(auto* Pawn=PlayerOwner->GetPawn()){
        const FVector Pos=Pawn->GetActorLocation();
        Pin(Pos.X,Pos.Y,7,FLinearColor(.1f,1,.8f));
    }
}

void AFreightMode::BuildLink()
{
    using namespace Freight;
    const FVector Offset(HallX,HallY,100);
    // Build the authored instanced surfaces at their source origin, then move
    // the owning floor. Its local lights and instances follow the same offset.
    if(auto* Floor=Box({3500,0,-150},{4200,2400,100})){
        MGFoundry::DressBlock(Floor,TEXT("LinkFloor"));
        Floor->SetWorldLocation(FVector(3500,0,-150)+Offset);
    }
    for(const auto& B:Tideworks::Blocks){
        if(Omit(B))continue;
        auto* M=Box(FVector(B.X,B.Y,B.H*.5-100.)+Offset,FVector(B.W,B.D,B.H));
        if(!M)continue;
        if(B.Gate){
            Barriers.Add(B.Gate,M);
            MGFoundry::DressBlock(M,TEXT("Shutter"));
        }else MGFoundry::DressBlock(M,TEXT("AnnexBlock"));
    }
    for(const auto& B:Addition)
        Box(FVector(HallX+B.X,HallY+B.Y,B.H*.5),FVector(B.W,B.D,B.H));
    // Paired brass lintels repeat the two-bar motif of the vent line.
    for(int X:{2380,3460}){
        Box(FVector(HallX+X,HallY+1200,326),{225,37,104});
        for(int S:{-1,1})Box(FVector(HallX+X+S*20,HallY+1200,324),{12,47,67},false);
    }
    Box({HallX+2915.,HallY+1530.,-50},{1630,700,100});
    Box({HallX+2915.,HallY+1530.,390},{1630,700,20});
    auto* CrewLight=NewObject<UPointLightComponent>(this);
    CrewLight->SetWorldLocation(FVector(HallX+2915,HallY+1660,290));
    CrewLight->SetLightColor(FLinearColor(1,.6f,.3f));CrewLight->SetIntensity(22000);
    CrewLight->SetAttenuationRadius(1200);CrewLight->RegisterComponent();
    for(const auto& G:Shift.Guards){
        auto* M=Box(FVector(HallX+G.X,HallY+G.Y,89),FVector(100,100,100),false);
        if(M){
            if(!MGFoundry::DressRunner(M))M->SetWorldScale3D(FVector(.6,.6,1.78));
            // A small amber shoulder beacon separates watch staff from the runner.
            auto* Light=NewObject<UPointLightComponent>(M->GetOwner());
            Light->SetupAttachment(M);Light->SetRelativeLocation(FVector(0,-30,52));
            Light->SetLightColor(FLinearColor(1,.35f,.04f));Light->SetIntensity(180);
            Light->SetAttenuationRadius(115);Light->SetCastShadows(false);Light->RegisterComponent();
        }
        Staff.Add(M);
    }
    Box({HallX+1400,HallY,190},{40,1000,380});
    Box({Dock,-1080,190},{40,1840,380});
    Box({Dock,280,190},{40,240,380});
    for(int I=0;I<PanelCount;++I){
        const auto P=Panel(I);
        if(auto* M=Box(FVector(HallX+P.X,HallY+P.Y,62),{50,50,124}))
            MGFoundry::DressConsole(M,P.Marks,false);
    }
    Platform=Box({Dock*.5,0,-395},{-Dock,Width,50});
    DockGate=Box({Dock,0,190},{44,Width,380});
    for(int S:{-1,1})Box({Dock*.5,S*175.,200},{-Dock,30,600});
    Box({Dock*.5,0,400},{-Dock,380,40});
    auto* Lamp=NewObject<UPointLightComponent>(this);
    Lamp->SetWorldLocation(FVector(Dock*.5,0,325));Lamp->SetAttenuationRadius(700);
    Lamp->SetLightColor(FLinearColor(1,.55f,.23f));Lamp->SetIntensity(13500);Lamp->RegisterComponent();
}

void AFreightMode::TickLink(float Dt,APlayerController* PC)
{
    const FVector At=PC->GetPawn()->GetActorLocation();
    const bool Arrived=Link.Step(Dt,At.X);
    if(Platform)Platform->SetWorldLocation(FVector(Freight::Dock*.5,0,Link.Height()-25));
    if(DockGate)DockGate->SetWorldLocation(FVector(Freight::Dock,0,190+Link.Gate()));
    PanelIndex=INDEX_NONE;
    if(PC->WasInputKeyJustPressed(EKeys::F)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)){
        const bool FirstSignal=!(Link.Flags&Tideworks::Override);
        if(Link.Signal()){
            if(FirstSignal)Shift.LastPanel=4;
            if(auto* M=Barriers.Find(Tideworks::Override)){
                (*M)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                (*M)->SetVisibility(false,true);
            }
        }
    }
    if(Arrived){
        MapOpen=false;
        Run.Crew=Link.Crew;Run.Reports=Shift.Reports;
        Run.Caller=(Link.Flags&Tideworks::Tag)!=0;
        if(Run.Stage==Freight::Phase::Waiting && Run.Reports>0)
            Run.Line="Foreman   /   The watch already called. I'll be quicker this time.";
        if(!Run.Open())Run.Arrive((Link.Flags&Tideworks::Record)!=0);
        return;
    }
    const FVector View=PC->GetControlRotation().Vector().GetSafeNormal2D();
    for(int I=0;I<Freight::PanelCount;++I){
        const auto P=Freight::Panel(I);
        if(Link.Used(I))continue;
        const FVector Target(Freight::HallX+P.X,Freight::HallY+P.Y,At.Z);
        const FVector Delta=Target-At;
        if(Delta.Size2D()>175||FVector::DotProduct(View,Delta.GetSafeNormal2D())<=.25)continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(FreightPanel),false,PC->GetPawn());
        if(GetWorld()->LineTraceTestByChannel(At,Target-Delta.GetSafeNormal2D()*38,ECC_Visibility,Query))continue;
        PanelIndex=I;
        break;
    }
    if(PC->WasInputKeyJustPressed(EKeys::R)||PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left)){
        Link.Line=Shift.Ring()?"A return bell rings. Watch   /   I'll check it.":"No watch available for a return call.";
    }
    if(Shift.Challenged() && (PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left))){
        if(Shift.Present((Link.Flags&Tideworks::Tag)!=0)){
            Link.Line="Watch   /   Late shift? All right. Carry on.";
            return;
        }
    }
    if(PanelIndex!=INDEX_NONE && (PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left))){
        if(Link.Use(PanelIndex)){
            if(PanelIndex!=6)Shift.LastPanel=PanelIndex;
            const auto Bit=Freight::Panel(PanelIndex).Bit;
            if(auto* M=Barriers.Find(Bit)){
                (*M)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                (*M)->SetVisibility(false,true);
            }
        }
    }
}

void AFreightMode::TickWatch(float Dt,APlayerController* PC)
{
    using namespace Freight;
    const auto* Runner=PC->GetPawn();
    const FVector At=Runner->GetActorLocation();
    const auto* Worker=Cast<AFreightRunner>(Runner);
    const double Eye=Worker&&Worker->CrouchedForHUD()?22.:53.;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FreightWatch),false,Runner);
    for(int I=0;I<Staff.Num();++I){
        auto& G=Shift.Guards[I];
        const FVector Before(HallX+G.X,HallY+G.Y,89);
        const bool Visible=!Link.Entered && FVector::Dist2D(Before,At)<850 &&
            !GetWorld()->LineTraceTestByChannel(Before+FVector(0,0,57),At+FVector(0,0,Eye),ECC_Visibility,Query);
        if(G.Step(Dt,At.X-HallX,At.Y-HallY,Runner->GetVelocity().Size2D(),Visible)){
            Shift.Report(I);
            Link.Line="Watch   /   No tag. Let the foreman know. Keep the line moving.";
        }
        if(auto* M=Staff[I].Get()){
            const FVector Now(HallX+G.X,HallY+G.Y,89);
            M->SetWorldLocationAndRotation(Now,FRotator(0,FMath::RadiansToDegrees(G.Yaw),0));
            StaffGait[I].Advance(FVector::Dist2D(Now,Before),Dt);
            MGFoundry::Stride(M,StaffGait[I]);
        }
    }
}
