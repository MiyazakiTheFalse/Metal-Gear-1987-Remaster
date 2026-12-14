#include "FreightMode.h"
#include "MaintenanceGallery.h"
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
    const auto* Mode=GetWorld()->GetAuthGameMode<AFreightMode>();
    if(Mode && Mode->Shot.Active)return;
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
    Link.Entered=Run.YardOnly=YardOnly;
    if(!YardOnly)BuildLink();
    FVector StartAt=YardOnly?FVector(260,0,100):FVector(Freight::HallX+1610,Freight::HallY,100);
    if(YardOnly)
    {
        if(const auto* Save=Cast<UMGGrayFoxSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("GrayFoxSliceV1"),0)))
        {
            if(Freight::CompletedRescue(Save->SchemaVersion,Save->MissionFlags,Save->ServiceFlags)){
                SourceService=Save->ServiceFlags;
                FromRescue=UGameplayStatics::HasOption(OptionsString,TEXT("FromRescue"));
                Run.Crew=Save->bCrewLine && Gallery::ValidLine(SourceService);
                Run.Caller=(SourceService&Tideworks::Tag)!=0;
                Run.Arrive(Freight::HasManifest(Save->SchemaVersion,Save->MissionFlags,SourceService),Save->bCopiedSeal);
            }
        }
    }
    if(FromRescue){
        BuildSorting();
        StartAt=FVector(-3100,0,100);
        InSorting=true;
    }
    Box({1300,0,-50},{2600,2300,100});
    Box({1300,0,690},{2600,2300,40});
    for(int S:{-1,1}){
        Box({1300,1150.*S,330},{2600,40,680});
        if(S==1||(YardOnly&&!FromRescue))Box({1300.+1300*S,0,330},{40,2300,680});
        if(!YardOnly||FromRescue)Box({0,655.*S,330},{40,990,680});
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
        // Dispatch desk, clipped waybill and slotted intercom grille.
        Part({-104,0,78},{27,116,52});
        Part({-118,0,84},{3,72,39});
        if(auto* Sheet=Part({-120.4,0,84},{1.8,65,34.5})){
            if(auto* Tint=Sheet->CreateDynamicMaterialInstance(0))
                Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor(.82,.76,.52));
        }
        for(int Side:{-1,1})for(int I=0;I<7;++I)
            Part({-118,47.*Side,68.+3.8*I},{2,13,1.8});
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
    const auto& Tape=Freight::Posts[int(Freight::Station::Basket)];
    const auto& Ticket=Freight::Posts[int(Freight::Station::Receipt)];
    Basket.Add(Box(FVector(Tape.X,Tape.Y,122),{76,52,4},false));
    for(int S:{-1,1}){
        for(int Z:{130,142,155}){
            Basket.Add(Box(FVector(Tape.X,Tape.Y+S*25,Z),{76,2,3},false));
            Basket.Add(Box(FVector(Tape.X+S*37,Tape.Y,Z),{2,52,3},false));
        }
        for(int J:{-1,1})Basket.Add(Box(FVector(Tape.X+S*37,Tape.Y+J*25,139),{3,3,36},false));
    }
    // Headband and ear cups make the optional recording identifiable.
    for(int Side:{-1,1}){
        Basket.Add(Box(FVector(Tape.X+Side*17,Tape.Y,149),{9,19,20},false));
        Basket.Add(Box(FVector(Tape.X+Side*19,Tape.Y,166),{4,6,22},false));
    }
    Basket.Add(Box(FVector(Tape.X,Tape.Y,177),{42,6,4},false));
    Receipt=Box(FVector(Ticket.X,Ticket.Y,127),{33,22,2},false);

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

bool AFreightMode::FileOutcome()
{
    if(!FromRescue || !Run.Outcome())return false;
    // Re-read the existing slot. Never construct a new prison checkpoint
    // or import results from either of the standalone practice launches.
    auto* Save=Cast<UMGGrayFoxSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("GrayFoxSliceV1"),0));
    if(!Save || Save->ServiceFlags!=SourceService ||
        !Freight::CompletedRescue(Save->SchemaVersion,Save->MissionFlags,SourceService))return false;
    Save->TransferOutcome=Run.Outcome();
    Save->bHeardTape=Run.Bag;
    return UGameplayStatics::SaveGameToSlot(Save,TEXT("GrayFoxSliceV1"),0);
}

void AFreightMode::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC||!PC->GetPawn())return;
    UpdateAudio(Dt);
    if(FromRescue && Run.Stage!=Freight::Phase::Complete){
        const double X=PC->GetPawn()->GetActorLocation().X;
        if(InSorting ? X>=100 : X< -60){
            InSorting=!InSorting;
            MapOpen=false;
            Focus=Freight::Station::None;
        }
        if(InSorting){
            // Retreat never freezes a live crossing or renews a spent bluff.
            if(Shot.Seen)Run.Step(Dt);
            TickSorting(Dt,PC);
            return;
        }
    }
    if(Link.Entered && !Shot.Seen)BeginManifest(PC);
    if(Shot.Active){
        FrameManifest(PC,Dt);
        return;
    }
    if(Run.Stage==Freight::Phase::Complete){
        const auto Before=Run.Outbound;
        Run.Step(Dt);
        if((Before<3.6 && Run.Outbound>=3.6)||(Before<7. && Run.Outbound>=7.))
            PlayCue(Freight::Foley::Radio);
        if(FromRescue && (PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left))){
            if(!Filed){Filed=FileOutcome();FileError=!Filed;}
            if(Filed)UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true);
        }
        return;
    }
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
        if(!Run.Visible(static_cast<Freight::Station>(I)))continue;
        const FVector Delta=FVector(P.X,P.Y,Origin.Z)-Origin;
        if(Delta.Size2D()<=175 && FVector::DotProduct(View,Delta.GetSafeNormal2D())>.25){
            FCollisionQueryParams Query(SCENE_QUERY_STAT(FreightFocus),false,PC->GetPawn());
            if(GetWorld()->LineTraceTestByChannel(Origin,Origin+Delta-Delta.GetSafeNormal2D()*50,ECC_Visibility,Query))continue;
            Focus=static_cast<Freight::Station>(I);
            break;
        }
    }
    if(PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)){
        if(Run.Actionable(Focus)){
            const auto Previous=Run.Stage;
            const bool HadCopy=Run.Copy;
            Run.Use(Focus);
            if(FromRescue && Run.Stage==Freight::Phase::Complete){
                Filed=FileOutcome();FileError=!Filed;
            }
            if(Focus==Freight::Station::Basket)PlayCue(Freight::Foley::Radio);
            if((Focus==Freight::Station::Register && !Run.Open())||(!HadCopy && Run.Copy))
                PlayCue(Freight::Foley::Paper);
            if(Previous!=Run.Stage && (Run.Stage==Freight::Phase::Complete||Focus==Freight::Station::Intercom))
                PlayCue(Freight::Foley::Radio);
        }
    }else if(Focus==Freight::Station::Intercom && Run.CanBluff() &&
        (PC->WasInputKeyJustPressed(EKeys::R)||PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left))){
        Run.Bluff();
        PlayCue(Freight::Foley::Radio);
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
    if(Mode->InSorting){
        const auto& Pass=Mode->Sort;
        const float Bottom=Canvas->SizeY-96*Scale;
        DrawRect(FLinearColor(.01f,.025f,.035f,.83f),0,0,Canvas->SizeX,82*Scale);
        DrawText(TEXT("TRANSFER 047    /    VALE    /    SORTING FLOOR"),Amber,30,12*Scale,nullptr,1.2f*Scale);
        DrawText(Pass.Rise>=360?TEXT("III open. Follow the rails to the yard.   I   Scales      II   Dispatch"):
            TEXT("Both aisles reach the yard.   I   Scales open III      II   Dispatch"),FLinearColor::White,30,44*Scale,nullptr,1.18f*Scale);
        DrawRect(FLinearColor(.01f,.025f,.035f,.83f),0,Bottom,Canvas->SizeX,96*Scale);
        const bool Timed=R.Stage==Freight::Phase::Racing||R.BluffLive;
        const char* Caption=Timed?R.Goal():Pass.Caption>0?Pass.Line:Mode->Shot.Seen?"Vale   /   Back through the rails to the yard.":
            Pass.Weighed&&Pass.Heard?"Vale   /   Compare the seal or impersonate Dispatch.":Pass.Line;
        DrawText(UTF8_TO_TCHAR(Caption),FLinearColor::White,30,Bottom+12*Scale,nullptr,1.14f*Scale);
        if(Pass.Focus>=0)DrawText(Pass.Focus==0?TEXT("E / X   Recover the weigh ticket for 047"):TEXT("E / X   Listen to Dispatch"),Amber,30,Bottom+51*Scale,nullptr,1.15f*Scale);
        else DrawText(TEXT("I   North scales     II   South phone     III   Through freight"),Amber,30,Bottom+51*Scale,nullptr,Scale);
        return;
    }
    if(Mode->Shot.Active){
        const float Letter=Canvas->SizeY*.095f;
        DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Letter);
        DrawRect(FLinearColor::Black,0,Canvas->SizeY-Letter,Canvas->SizeX,Letter);
        if(Mode->Shot.Cut()==1){
            const float X=Canvas->SizeX*.5f-220*Scale,Y=Canvas->SizeY*.5f-85*Scale;
            DrawRect(FLinearColor(.78f,.72f,.53f),X,Y,440*Scale,170*Scale);
            DrawText(TEXT("DISPATCH     /     TRANSFER   047"),FLinearColor::Black,X+24*Scale,Y+18*Scale,nullptr,1.4f*Scale);
            DrawRect(FLinearColor::Black,X+24*Scale,Y+51*Scale,392*Scale,2*Scale);
            DrawText(TEXT("FILED      13 NOV     23:40"),FLinearColor::Black,X+24*Scale,Y+62*Scale,nullptr,1.45f*Scale);
            DrawText(TEXT("PASSENGER       VALE"),FLinearColor(.32f,.018f,.008f),X+24*Scale,Y+96*Scale,nullptr,1.75f*Scale);
            DrawText(TEXT("TRANSFER     14 NOV     04:00"),FLinearColor::Black,X+24*Scale,Y+137*Scale,nullptr,Scale);
        }
        if(Mode->FromRescue)
            DrawText(TEXT("TRANSFER 047    /    VALE    /    FREIGHT YARD"),Amber,Canvas->SizeX*.42f,Letter*.42f,nullptr,Scale);
        DrawText(TEXT("Space / A    Skip"),FLinearColor::White,35,Letter*.42f,nullptr,Scale);
        DrawText(UTF8_TO_TCHAR(Mode->Shot.Caption()),FLinearColor::White,35,Canvas->SizeY-Letter*.65f,nullptr,1.32f*Scale);
        return;
    }
    if(R.Stage==Freight::Phase::Complete){
        const float Y=Canvas->SizeY-114*Scale;
        DrawRect(FLinearColor(.01f,.025f,.035f,.9f),0,Y,Canvas->SizeX,114*Scale);
        DrawText(R.Amnesty?TEXT("OUTBOUND    /    VALE + LEN"):TEXT("OUTBOUND    /    VALE ALONE"),Amber,30,Y+10*Scale,nullptr,1.18f*Scale);
        DrawText(UTF8_TO_TCHAR(R.Radio()),FLinearColor::White,30,Y+43*Scale,nullptr,1.26f*Scale);
        if(Mode->FromRescue)
            DrawText(Mode->FileError?TEXT("Save failed. E / X   Retry"):TEXT("Lead filed   /   E / X   Return to rescue checkpoint"),
                Amber,30,Y+78*Scale,nullptr,Scale);
        else if(R.Outbound>=10.5)
            DrawText(FString::Printf(TEXT("047   /   RECEIPT RETAINED      Reports   %d     Tags shown   %d     Crew   %s"),
                Mode->Shift.Reports,Mode->Shift.Checks,R.Crew?TEXT("SIGNED OUT"):TEXT("ON SHIFT")),Amber,30,Y+78*Scale,nullptr,Scale);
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
    if(R.Actionable(Mode->Focus))
        Hint=FString(TEXT("E  /  X     "))+UTF8_TO_TCHAR(Freight::Posts[int(Mode->Focus)].Name);
    if(Link.Entered && R.Open() && Mode->Focus==Freight::Station::Exit)
        Hint=R.Copy?TEXT("E / X   Board outbound car"):TEXT("Outbound needs receipt 047 from the adjacent desk");
    if(Link.Entered && !R.Open()){
        if(Mode->Focus==Freight::Station::Register && R.Actionable(Mode->Focus))Hint=TEXT("E / X   Read transfer 047");
        if(Mode->Focus==Freight::Station::Intercom){
            Hint=R.CanChallenge()?TEXT("E / X   Show conflicting records"):
                R.Stage==Freight::Phase::Holding?TEXT("E / X   Call Len away from Dispatch"):TEXT("Intercom");
            if(R.CanBluff())Hint+=TEXT("     R / D-left   Bluff as Dispatch   (one attempt, 10s)");
        }
        if(Mode->Focus==Freight::Station::Dispatch){
            if(R.Stage==Freight::Phase::Waiting)Hint=R.Cab>=820?TEXT("E / X   Start freight race"):TEXT("Waiting for the cab to reset");
            if(R.Stage==Freight::Phase::Drawn)Hint=R.Cab>-380?TEXT("E / X   Depart without Len"):TEXT("Wait for the cab to clear Dispatch");
        }
        if(Mode->Focus==Freight::Station::Return && R.Stage==Freight::Phase::Racing)
            Hint=TEXT("E / X   Stop the crossing");
        if(Mode->Focus==Freight::Station::Return && R.CanCheckSeal())
            Hint=TEXT("E / X   Compare seal 047 with register");
        if(Mode->Focus==Freight::Station::Return && R.Witness && R.Stage==Freight::Phase::Drawn)
            Hint=TEXT("E / X   Bring Len down");
        if(R.Caller && !R.Recognised && R.Stage==Freight::Phase::Racing && R.Diversion<=0.)
            Hint+=TEXT("     F / Y   Delay cab 3s (uses call)");
        if(R.Caller && !R.Recognised && R.Stage==Freight::Phase::Holding)
            Hint+=TEXT("     F / Y   Call Len away (uses call)");
    }
    if(!Link.Entered && (Link.Flags&Tideworks::Tag) && !Link.Called)Hint+=TEXT("     F / Y   Call centre return");
    if(!Link.Entered && Mode->Shift.Challenged())
        Hint=(Link.Flags&Tideworks::Tag)&&Mode->Shift.CanVouch()?TEXT("E / X   Present shift tag"):
            TEXT("Watch   /   Hold on. Who signed you in?");
    DrawText(Hint,Amber,30,Base+46*Scale,nullptr,1.15f*Scale);
    if(Link.Entered){
        if(R.Stage==Freight::Phase::Racing){
            const double LeftSeconds=R.RaceLeft();
            const float Width=300*Scale;
            DrawRect(FLinearColor(.01f,.025f,.035f,.84f),30,142*Scale,Width,7*Scale);
            DrawRect(Amber,30,142*Scale,Width*float((R.Cab+820.)/1640.),7*Scale);
            DrawText(FString::Printf(TEXT("%s    /    %.1f s to Dispatch"),
                R.Diversion>0?TEXT("CAB DELAYED"):TEXT("REACH RETURN"),LeftSeconds),Amber,30,105*Scale,nullptr,1.2f*Scale);
        }else if(R.Stage==Freight::Phase::Drawn && !R.Witness){
            const FString Timer=R.BluffLive||R.Cab>=670.
                ?FString::Printf(TEXT("DISPATCH    /    %.1f s remaining"),R.Window())
                :FString(R.Cab>-380?TEXT("DISPATCH    /    Clear now"):TEXT("DISPATCH    /    Wait for cab clearance"));
            DrawText(Timer,Amber,30,105*Scale,nullptr,1.28f*Scale);
        }else if(Mode->MapOpen){
            DrawRect(FLinearColor(.01f,.025f,.035f,.94f),20,98*Scale,900*Scale,136*Scale);
            DrawText(TEXT("TRANSFER 047     /     VALE     /     TAB or D-up to close"),Amber,30,110*Scale,nullptr,1.15f*Scale);
            DrawText(TEXT("13 NOV    23:40   Filed        14 NOV    03:10   Rescue briefing        04:00   Transfer"),FLinearColor::White,30,150*Scale,nullptr,Scale);
            DrawText(UTF8_TO_TCHAR(R.File()),FLinearColor::White,30,187*Scale,nullptr,1.12f*Scale);
        }else if(!R.Open() && R.Stage==Freight::Phase::Waiting){
            DrawText(TEXT("047    /    Your name was filed before the briefing.     Tab / D-up   Review file"),Amber,30,105*Scale,nullptr,1.06f*Scale);
        }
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
    if(R.Read||R.Bag||R.Crew||R.Copy||R.Caller){
        const FString Items=FString(R.Archive?TEXT("QUAY LOG    "):TEXT(""))+
            (R.DeskCopy?TEXT("DESK COPY    "):TEXT(""))+(R.Log&&!R.Archive&&!R.DeskCopy?TEXT("SEAL    "):TEXT(""))+
            (R.Crew?TEXT("CREW LINE    "):TEXT(""))+(R.Register?TEXT("REGISTER    "):TEXT(""))+
            (R.Bag?TEXT("HEADPHONES    "):TEXT(""))+(R.Copy?TEXT("RECEIPT"):TEXT(""));
        const FString Status=Items+((R.Caller&&!R.Open())?(R.Recognised?TEXT("CALL USED"):TEXT("1 SHIFT CALL")):TEXT(""));
        DrawText(Status,Amber,30,Base-35*Scale,nullptr,Scale);
    }
    const float Left=Canvas->SizeX-181*Scale,Top=105*Scale;
    DrawRect(FLinearColor(.01f,.02f,.025f,.78f),Left,Top,160*Scale,150*Scale);
    const auto Pin=[&](double X,double Y,float Size,FLinearColor Color){
        DrawRect(Color,Left+(12+X*.052-Size/2)*Scale,Top+(75+Y*.052-Size/2)*Scale,Size*Scale,Size*Scale);
    };
    for(int I=0;I<int(UE_ARRAY_COUNT(Freight::Posts));++I){
        const auto& P=Freight::Posts[I];
        if(!R.Visible(static_cast<Freight::Station>(I)))continue;
        Pin(P.X,P.Y,5,FLinearColor::White);
        FVector2D Screen;
        if(PlayerOwner->ProjectWorldLocationToScreen(FVector(P.X,P.Y,175),Screen,true)
            && Screen.Y>92*Scale && Screen.Y<Base-30 && Screen.X>12 && Screen.X<Left-80)
            DrawText(FString(UTF8_TO_TCHAR(P.Name)),Amber,Screen.X-25,Screen.Y,nullptr,Scale);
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

void AFreightMode::BuildSorting()
{
    if(auto* Floor=Box({-1700,0,-50},{3400,2200,100}))
        MGFoundry::DressBlock(Floor,TEXT("SortFloor"));
    auto Solid=[this](const Tideworks::Rect& B){
        return Box(FVector(B.X,B.Y,B.H*.5),FVector(B.W,B.D,B.H));
    };
    for(const auto& B:Sorting::Walls)if(auto* M=Solid(B))M->SetVisibility(false);
    for(const auto& B:Sorting::Posts)if(auto* M=Solid(B))M->SetVisibility(false);
    SortGate=Solid(Sorting::Gate);
    if(SortGate)MGFoundry::DressBlock(SortGate,TEXT("Shutter"));
    if(Run.Caller)Sort.Line="Tag III   /   Through freight cleared. The shift call is still available.";
}

void AFreightMode::TickSorting(float Dt,APlayerController* PC)
{
    const FVector At=PC->GetPawn()->GetActorLocation();
    const FVector View=PC->GetControlRotation().Vector().GetSafeNormal2D();
    Sort.Focus=INDEX_NONE;
    for(int I=0;I<int(UE_ARRAY_COUNT(Sorting::Posts));++I){
        const auto& B=Sorting::Posts[I];
        const FVector D=FVector(B.X,B.Y,At.Z)-At;
        if(Sort.Used(I)||D.Size2D()>185||FVector::DotProduct(D.GetSafeNormal2D(),View)<.3)continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(SortFocus),false,PC->GetPawn());
        if(GetWorld()->LineTraceTestByChannel(At,At+D-D.GetSafeNormal2D()*70,ECC_Visibility,Query))continue;
        Sort.Focus=I;
        break;
    }
    if((PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)) && Sort.Use(Sort.Focus)){
        if(Sort.Focus==0){
            Run.Arrive(false,true);
            PlayCue(Freight::Foley::Paper);
        }else{
            Run.HeardDispatch=true;
            PlayCue(Freight::Foley::Radio);
        }
        Sort.Focus=INDEX_NONE;
    }
    if(Sort.Rise==0 && (Run.Caller||Sort.Weighed))PlayCue(Freight::Foley::Brake);
    Sort.Step(Dt,Run.Caller);
    if(SortGate)SortGate->SetWorldLocation(FVector(Sorting::Gate.X,0,190+Sort.Rise));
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
        if(!Shot.Seen)BeginManifest(PC);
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
            if(PanelIndex==Freight::ClockIndex||PanelIndex==5)PlayCue(Freight::Foley::Paper);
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

void AFreightMode::PlayCue(Freight::Foley Id)
{
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->NumChannels=1;
    Wave->SetSampleRate(Freight::Rate);
    Wave->Duration=float(Freight::Frames(Id))/Freight::Rate;
    Wave->bLooping=false;
    TArray<int16> PCM;
    PCM.SetNumUninitialized(Freight::Frames(Id));
    Freight::Render(Id,PCM.GetData());
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    if(auto* Audio=UGameplayStatics::SpawnSound2D(this,Wave,.78f)){
        Voices.Add(Audio);Lifetimes.Add(Wave->Duration+.1);
    }
}

void AFreightMode::UpdateAudio(float Dt)
{
    for(int I=Voices.Num()-1;I>=0;--I){
        Lifetimes[I]-=Dt;
        if(Lifetimes[I]>0)continue;
        if(IsValid(Voices[I].Get()))Voices[I]->Stop();
        Voices.RemoveAtSwap(I);Lifetimes.RemoveAtSwap(I);
    }
}

void AFreightMode::BeginManifest(APlayerController* PC)
{
    if(!Shot.Begin())return;
    if(!Cab){Shot.Active=false;return;}
    Insert=GetWorld()->SpawnActor<ACameraActor>(Cab->GetComponentLocation(),FRotator::ZeroRotator);
    if(!Insert){Shot.Active=false;return;}
    if(auto* Runner=Cast<AFreightRunner>(PC->GetPawn())){
        Runner->ConsumeMovementInputVector();
        Runner->GetCharacterMovement()->StopMovementImmediately();
    }
    PlayCue(Freight::Foley::Brake);
    FrameManifest(PC,0);
    if(Shot.Active)PC->SetViewTarget(Insert);
}

void AFreightMode::FrameManifest(APlayerController* PC,float Dt)
{
    bool Moving=false;
    for(const FKey& K:{EKeys::W,EKeys::A,EKeys::S,EKeys::D})Moving|=PC->IsInputKeyDown(K);
    for(const FKey& K:{EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY})
        Moving|=FMath::Abs(PC->GetInputAnalogKeyState(K))>.21f;
    const bool Skip=!IsValid(Insert.Get())||!IsValid(Cab.Get())||
        PC->WasInputKeyJustPressed(EKeys::SpaceBar)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom);
    const double Previous=Shot.Time;
    Shot.Step(Dt,Moving,Skip);
    if(!Shot.Active){
        PC->SetViewTarget(PC->GetPawn());
        if(IsValid(Insert.Get()))Insert->Destroy();
        Insert=nullptr;
        if(Foreman)MGFoundry::Pose(Foreman,0,0);
        if(KeyLight)KeyLight->SetIntensity(900);
        return;
    }
    if(Previous<4 && Shot.Time>=4)PlayCue(Freight::Foley::Paper);
    else if((Previous<1 && Shot.Time>=1)||(Previous<6.5 && Shot.Time>=6.5))PlayCue(Freight::Foley::Radio);
    const double U=Shot.Progress();
    const FVector Origin=Cab->GetComponentLocation();
    FVector Eye,Target;
    double Fov,Tilt;
    if(Shot.Cut()==0){
        Eye=FVector(-450+155*U,86-42*U,104+23*U);
        Target=FVector(-48,0,113+19*U);Fov=52-6*U;Tilt=3+8*U;
    }else if(Shot.Cut()==1){
        Eye=FVector(-213+11*U,8-12*U,91);
        Target=FVector(-121,0,84);Fov=53;Tilt=11;
    }else{
        Eye=FVector(-225+34*U,-36+22*U,155);
        Target=FVector(-2,0,154+2*U);Fov=44-4*U;Tilt=11-10*FMath::Min(1.,2*U);
    }
    Insert->SetActorLocationAndRotation(Origin+Eye,(Target-Eye).Rotation());
    Insert->GetCameraComponent()->SetFieldOfView(float(Fov));
    if(Foreman)MGFoundry::Pose(Foreman,float(Tilt),0);
    if(KeyLight)KeyLight->SetIntensity(float(1350+550*FMath::Min(1.,Shot.Time)));
}
