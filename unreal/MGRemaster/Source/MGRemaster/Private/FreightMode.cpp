#include "FreightMode.h"
#include "MGFoundry.h"
#include "MGGrayFoxSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Materials/MaterialInstanceDynamic.h"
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
    // Build the tiny mono bank once, outside the input and camera loops.
    Chimes.SetNum(int(Freight::Sound::Six)+1);
    for(int I=1;I<Chimes.Num();++I){
        auto& Samples=Chimes[I];
        const auto SoundId=static_cast<Freight::Sound>(I);
        Samples.SetNumUninitialized(FMath::CeilToInt(Freight::Length(SoundId)*Freight::Rate));
        Freight::Render(SoundId,Samples.GetData(),Samples.Num());
    }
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
            Foreman=OperatorMesh;
            OperatorMesh->SetWorldRotation(FRotator(0,180,0));
            if(MGFoundry::DressSuit(OperatorMesh,true))OperatorMesh->SetVisibility(false,false);
        }
        // A pair of brass tongues below the driver's window. Their motion
        // follows the two notes rather than a delayed animation callback.
        for(int I=0;I<2;++I){
            const double Y=I?42.:-42.;
            Part({-105,Y,32},{24,40,44});
            auto* Tongue=Part({-119,Y,44},{6,22,34});
            Hammers.Add(Tongue);
            if(Tongue){
                if(auto* Tint=Tongue->CreateDynamicMaterialInstance(0))
                    Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor(.85f,.48f,.13f));
            }
        }
        KeyLight=NewObject<UPointLightComponent>(Cab->GetOwner());
        KeyLight->SetupAttachment(Cab);
        KeyLight->SetRelativeLocation(FVector(-.34,-.23,4.5));
        KeyLight->SetLightColor(FLinearColor(1,.68f,.38f));
        KeyLight->SetAttenuationRadius(320);KeyLight->SetIntensity(900);
        KeyLight->SetCastShadows(false);KeyLight->RegisterComponent();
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
    BuildBoard();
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
    UpdateBoard(Dt);
    const bool WasWatching=Shot.Active;
    if(WasWatching)FrameReply(PC,Dt);
    if(Run.Learned && !Run.Answered && !Run.Open() &&
        (PC->WasInputKeyJustPressed(EKeys::T)||PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)))
        PlayCue(Freight::Sound::Lesson);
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
    if(!WasWatching && (PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left))){
        if(Focus!=Freight::Station::None){
            const auto Previous=Run.Stage;
            Run.Use(Focus);
            if(Focus==Freight::Station::Register && !Run.Open())PlayCue(Freight::Sound::Lesson);
            if(Previous!=Run.Stage && Run.Stage==Freight::Phase::Complete){
                PlayCue(Run.Amnesty?Freight::Sound::Six:Freight::Sound::Five);
            }
        }
    }else if(!WasWatching && (PC->WasInputKeyJustPressed(EKeys::R)||PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left))){
        const auto Tone=Run.Play(Focus);
        if(Tone!=Freight::Sound::Silent){
            PlayCue(Tone);
            if(Run.Answered){PlayCue(Freight::Sound::Reply);BeginReply(PC);}
        }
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
    if(Mode->Shot.Active){
        const float Letter=Canvas->SizeY*.095f;
        DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Letter);
        DrawRect(FLinearColor::Black,0,Canvas->SizeY-Letter,Canvas->SizeX,Letter);
        DrawText(TEXT("Move or press Space / A to return"),FLinearColor::White,35,Letter*.42f,nullptr,Scale);
        DrawText(UTF8_TO_TCHAR(Mode->Shot.Caption()),FLinearColor::White,35,Canvas->SizeY-Letter*.65f,nullptr,1.32f*Scale);
        return;
    }
    if(R.Stage==Freight::Phase::Complete){
        // Keep the scene live. Let the physical rack and the missing note
        // resolve before showing any results, even if the player turns away.
        const float Y=Canvas->SizeY-110*Scale;
        DrawRect(FLinearColor(.01f,.025f,.035f,.85f),0,Y,Canvas->SizeX,110*Scale);
        for(int K=0;K<6;++K){
            const bool Up=K<Mode->Lit;
            DrawRect(Up?Amber:FLinearColor(.21f,.24f,.24f),30+K*22*Scale,Y+(Up?12:22)*Scale,15*Scale,20*Scale);
        }
        const bool Resolved=Mode->CueTime>=Freight::Phrase[5].At;
        DrawText(Resolved?FString(UTF8_TO_TCHAR(R.Line)):FString(TEXT("OUTBOUND    /    Roll call")),
            FLinearColor::White,30,Y+49*Scale,nullptr,1.28f*Scale);
        if(Mode->CueTime>7.)
            DrawText(FString::Printf(TEXT("%d / 6 signed out     Watch reports  %d     Tags shown  %d     09:00 received   /   00:11 issued"),
                Mode->Lit,Mode->Shift.Reports,Mode->Shift.Checks),Amber,30,Y+79*Scale,nullptr,Scale);
        return;
    }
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
    if(Link.Entered && R.Stage==Freight::Phase::Drawn && R.Witness){
        if(Mode->Focus==Freight::Station::Return)Hint=TEXT("E / X   Bring Len down");
        if(Mode->Focus==Freight::Station::Dispatch)
            Hint=R.Cab>-380?TEXT("E / X   Leave Len behind"):TEXT("Wait for the cab to clear Dispatch");
    }
    if((Link.Flags&Tideworks::Tag) && !R.Open() && !Link.Called)
        Hint+=TEXT("     F / Y   Call centre return");
    if(Link.Entered && R.Caller && !R.Open() && !R.Answered)
        Hint+=R.Recognised?TEXT("     Caller recognised"):TEXT("     F / Y   Shift call");
    if(!Link.Entered && Mode->Shift.Challenged())
        Hint=(Link.Flags&Tideworks::Tag)&&Mode->Shift.CanVouch()?TEXT("E / X   Present shift tag"):
            TEXT("Watch   /   Hold on. Who signed you in?");
    if(Link.Entered && !R.Open() && !R.Answered){
        if(Mode->Focus==Freight::Station::Register && R.Read)Hint+=TEXT("     R / D-left  Replay call");
        else if(Mode->Focus==Freight::Station::Bell)Hint+=TEXT("     R / D-left  III high");
        else if(Mode->Focus==Freight::Station::Dispatch)Hint+=TEXT("     R / D-left  I low");
        else if(Mode->Focus==Freight::Station::Return)Hint+=TEXT("     R / D-left  II middle");
    }
    DrawText(Hint,Amber,30,Base+46*Scale,nullptr,1.15f*Scale);
    if(Mode->Cue==Freight::Sound::Lesson && Mode->CueTime<5.){
        const int Beat=Freight::Lights(Mode->Cue,Mode->CueTime);
        const TCHAR* Demonstration[]={TEXT(""),TEXT("III   HIGH     Shift bell"),TEXT("I   LOW     Dispatch"),TEXT("II   MIDDLE     Return")};
        DrawText(TEXT("Crew   /   This is how we call him home."),Amber,30,100*Scale,nullptr,1.18f*Scale);
        DrawText(Demonstration[Beat],FLinearColor::White,30,125*Scale,nullptr,1.22f*Scale);
    }else if(Link.Entered && R.Answered && !R.Open()){
        DrawText(TEXT("III    I    II      /      Two bells answer from the cab."),Amber,30,100*Scale,nullptr,1.2f*Scale);
    }else if(Link.Entered && !R.Open() && (R.Notes || R.Learned)){
        const FString Caption=FString(R.Learned?TEXT("Home call   III   I   II     T / D-down replay     "):TEXT(""))+
            (R.Notes==2?TEXT("Played   III   I"):R.Notes==1?TEXT("Played   III"):TEXT("R / D-left   Ring a console"));
        DrawText(Caption,Amber,30,100*Scale,nullptr,1.2f*Scale);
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
            DrawText(I==0?FString(TEXT("I   DISPATCH")):I==1?FString(TEXT("II   RETURN")):
                I==2?FString(TEXT("III   SHIFT BELL")):FString(UTF8_TO_TCHAR(P.Name)),Amber,Screen.X-25,Screen.Y,nullptr,Scale);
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
        if(Run.Learned&&!Run.Answered&&!Run.Open())PlayCue(Freight::Sound::Lesson);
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
            if(PanelIndex==Freight::ClockIndex||PanelIndex==5){
                Run.Learned=true;
                PlayCue(Freight::Sound::Lesson);
            }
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

void AFreightMode::BuildBoard()
{
    auto Finish=[this](FVector At,FVector Size,FLinearColor Colour){
        auto* M=Box(At,Size,false);
        if(M&&M->GetMaterial(0)){
            if(auto* Paint=M->CreateDynamicMaterialInstance(0))
                Paint->SetVectorParameterValue(TEXT("Color"),Colour);
        }
        return M;
    };
    const FLinearColor Slate(.025f,.046f,.056f),Brass(.57f,.32f,.11f);
    Finish({2558,0,205},{10,288,172},Slate);
    for(double Z:{128.,275.})Finish({2551,0,Z},{6,284,5},Brass);
    for(int I=0;I<6;++I){
        const double Y=(I-2.5)*46.;
        Finish({2549,Y,199},{5,37,124},FLinearColor(.006f,.011f,.012f));
        Finish({2543,Y,247},{9,6,6},Brass);
        Tickets.Add(Finish({2540,Y,163},{4,27,42},I==5?Brass:FLinearColor(.66f,.58f,.42f)));
        auto* Lamp=NewObject<UPointLightComponent>(this);
        Lamp->SetWorldLocation(FVector(2518,Y,230));Lamp->SetAttenuationRadius(61);
        Lamp->SetLightColor(I==5?FLinearColor(1,.48f,.14f):FLinearColor(.5f,.92f,.86f));
        Lamp->SetIntensity(0);Lamp->SetCastShadows(false);Lamp->RegisterComponent();
        Lamps.Add(Lamp);
    }
}

void AFreightMode::PlayCue(Freight::Sound NewCue)
{
    Cue=NewCue;CueTime=0;
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->NumChannels=1;
    Wave->SetSampleRate(Freight::Rate);
    Wave->Duration=float(Freight::Length(Cue));
    Wave->bLooping=false;
    const auto& PCM=Chimes[int(Cue)];
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    if(auto* Audio=UGameplayStatics::SpawnSound2D(this,Wave,.78f)){
        Voices.Add(Audio);Lifetimes.Add(Wave->Duration+.1);
    }
}

void AFreightMode::UpdateBoard(float Dt)
{
    for(int I=Voices.Num()-1;I>=0;--I){
        Lifetimes[I]-=Dt;
        if(Lifetimes[I]>0)continue;
        if(IsValid(Voices[I].Get()))Voices[I]->Stop();
        Voices.RemoveAtSwap(I);Lifetimes.RemoveAtSwap(I);
    }
    CueTime+=Dt;
    if(Run.Stage!=Freight::Phase::Complete)return;
    Lit=Freight::Lights(Cue,CueTime);
    for(int I=0;I<Lit && I<Tickets.Num();++I){
        const double T=FMath::Clamp((CueTime-Freight::Phrase[I].At)*3.8,0.,1.);
        if(Tickets[I])Tickets[I]->SetWorldLocation(FVector(2540,(I-2.5)*46.,163+67*T*T*(3.-2.*T)));
        Lamps[I]->SetIntensity(float(95+460*(1.-T)));
    }
}

void AFreightMode::BeginReply(APlayerController* PC)
{
    if(!Cab||Shot.Seen)return;
    Insert=GetWorld()->SpawnActor<ACameraActor>(Cab->GetComponentLocation(),FRotator::ZeroRotator);
    if(!Insert)return;
    Shot.Begin();
    FrameReply(PC,0);
    if(Shot.Active)PC->SetViewTarget(Insert);
}

void AFreightMode::FrameReply(APlayerController* PC,float Dt)
{
    float MX=0,MY=0;
    PC->GetInputMouseDelta(MX,MY);
    bool Skip=!IsValid(Insert.Get())||!IsValid(Cab.Get())||FMath::Abs(MX)+FMath::Abs(MY)>3;
    for(const FKey& K:{EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::SpaceBar,EKeys::E,
        EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Left})
        Skip|=PC->IsInputKeyDown(K);
    for(const FKey& K:{EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY})
        Skip|=FMath::Abs(PC->GetInputAnalogKeyState(K))>.21f;
    Shot.Step(Dt,Skip);
    if(!Shot.Active){
        PC->SetViewTarget(PC->GetPawn());
        if(IsValid(Insert.Get()))Insert->Destroy();
        Insert=nullptr;
        if(Foreman)MGFoundry::Pose(Foreman,0,0);
        if(KeyLight)KeyLight->SetIntensity(900);
        for(auto& Hammer:Hammers)if(Hammer)Hammer->SetRelativeRotation(FRotator::ZeroRotator);
        return;
    }
    const auto Origin=Cab->GetComponentLocation();
    const double T=Shot.Push();
    const FVector Eye=Origin+FVector(-394.+175*T,-81.+75*T,90.+69*T);
    const FVector Look=Origin+FVector(-58.+48*T,0,91.+60*T);
    Insert->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
    Insert->GetCameraComponent()->SetFieldOfView(float(60.-20*T));
    const double Hit=Shot.StrikeAt(0)+Shot.StrikeAt(1);
    if(Foreman)MGFoundry::Pose(Foreman,5.+6*Hit-5*T,0);
    if(KeyLight)KeyLight->SetIntensity(float(1600.+2800*Hit));
    for(int I=0;I<Hammers.Num();++I)
        if(Hammers[I])Hammers[I]->SetRelativeRotation(FRotator(-38.*Shot.StrikeAt(I),0,0));
}
