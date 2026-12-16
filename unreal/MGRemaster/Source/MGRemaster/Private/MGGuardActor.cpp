#include "MGGuardActor.h"
#include "MGFoundry.h"
#include "MGMercenaryRules.h"
#include "MGSocialStealthRules.h"
#include "MGUtilityRules.h"
#include "EngineUtils.h"
#include "Sound/SoundBase.h"

#include "MGPlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "mg_legacy_core.h"
#include "RescueRounds.h"
#include "GuardPerception.h"
#include "FreightGait.h"
#include "CollisionShape.h"

AMGGuardActor::AMGGuardActor()
{
    PrimaryActorTick.bCanEverTick = true;
    CollisionCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCapsule"));
    CollisionCapsule->InitCapsuleSize(35.f, 89.f);
    CollisionCapsule->SetCollisionProfileName(TEXT("Pawn"));
    CollisionCapsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    RootComponent = CollisionCapsule;
    ProxyBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GuardBody"));
    ProxyBody->SetupAttachment(RootComponent);
    // Match the 176 cm player proxy; guard feet sit on the prototype floor.
    ProxyBody->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.76f));
    ProxyBody->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    ProxyBody->SetCollisionResponseToAllChannels(ECR_Ignore);
    ProxyBody->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (Cylinder.Succeeded()) ProxyBody->SetStaticMesh(Cylinder.Object);
}

void AMGGuardActor::BeginPlay()
{
    Super::BeginPlay();
    if(MGFoundry::DressRunner(ProxyBody)){
        Walking=MakeShared<Freight::Gait>();
        LastStridePosition=GetActorLocation();
    }
    PatrolOrigin = GetActorLocation();
}

void AMGGuardActor::PlaySecurityCue(const TCHAR* Cue,float Volume){
    const FString Ref=FString::Printf(TEXT("/Game/Feedback/%s.%s"),Cue,Cue);
    if(auto* Sound=LoadObject<USoundBase>(nullptr,*Ref))UGameplayStatics::PlaySoundAtLocation(this,Sound,GetActorLocation(),Volume);
}
void AMGGuardActor::ConfigureUtilityPatrol(){bUtilityPatrol=true;Tags.Add(TEXT("MG_UtilityPatrol"));}
void AMGGuardActor::ConfigureSocialSentry(){bSocialSentry=true;Tags.Add(TEXT("MG_SocialSentry"));}
void AMGGuardActor::ConfigureOpeningSecurity(bool Resting){
    bSecurityEnabled=true;bResting=Resting;
    if(Resting){Tags.Add(TEXT("MG_Resting"));ProxyBody->SetRelativeRotation(FRotator(0,0,18));}
}
void AMGGuardActor::WakeFromRest(){
    if(!bResting)return;
    bResting=false;WakeDelay=.65f;PlaySecurityCue(TEXT("guard_wake"),.6f);
}
void AMGGuardActor::DiscoverBody(){
    if(!SecurityResponse::CanInspectBody(bSecurityEnabled,bSocialSentry,bResting,bReserve,bCombatMemory,AwarenessState,InvestigationEvidence))return;
    const FVector Eye=GetActorLocation()+FVector(0,0,55);
    AMGGuardActor* Nearest=nullptr;
    double Best=651.;
    for(TActorIterator<AMGGuardActor> It(GetWorld());It;++It){
        auto* Body=*It;
        if(Body==this||!Body->IsIncapacitated()||Body->bBodyReported||!Body->bSecurityEnabled)continue;
        const FVector Delta=Body->GetActorLocation()-GetActorLocation();
        const double Distance=Delta.Size2D();
        const double Facing=FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(),Delta.GetSafeNormal2D());
        if(Distance>=Best||!SecurityResponse::BodyVisible(true,SecurityResponse::SameFloor(Delta.Z),true,Distance,Facing))continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(MGBodyDiscovery),false,this);
        Query.AddIgnoredActor(Body);
        if(GetWorld()->LineTraceTestByChannel(Eye,Body->GetActorLocation()-FVector(0,0,55),ECC_Visibility,Query))continue;
        Nearest=Body;Best=Distance;
    }
    if(!Nearest)return;
    // The body was actually seen, not inferred from damage or a global alarm.
    // One visible discovery per colleague for this session; preserve return anchor.
    Nearest->bBodyReported=true;
    if(DistractionPhase==EDistractionPhase::None)ReturnToPatrol=GetActorLocation();
    DistractionLocation=Nearest->GetActorLocation();
    InvestigationEvidence=SecurityResponse::Evidence::Body;
    bHasKnockSource=false;ConsecutiveKnocks=0;
    DistractionPhase=EDistractionPhase::React;DistractionTimer=.65f;InvestigationTravel.Reset();
    Suspicion=FMath::Max(Suspicion,.24f);AwarenessState=FMath::Max(AwarenessState,1u);
    PlaySecurityCue(TEXT("body_discovery"),.7f);
}
void AMGGuardActor::HearWallKnock(const FVector& SoundLocation, const FVector& WallNormal, float HearingRadius, AActor* SoundInstigator)
{
    const double SourceZ=IsValid(SoundInstigator)?SoundInstigator->GetActorLocation().Z:SoundLocation.Z;
    HearEnvironmentalSound(SoundLocation,WallNormal,HearingRadius,SourceZ,SoundInstigator);
}
void AMGGuardActor::HearEnvironmentalSound(const FVector& SoundLocation,const FVector& WallNormal,float HearingRadius,double SourceFloorZ,AActor* SoundInstigator)
{
    if(!SecurityResponse::SoundMayRedirect(InvestigationEvidence,bSocialSentry))return;
    // The producing prop/mechanism owns its layer, not an unrelated mission actor.
    if (!GetWorld() || !SecurityResponse::CanDistract(SecurityResponse::SameFloor(SourceFloorZ-GetActorLocation().Z),IsIncapacitated(),bCombatMemory,AwarenessState)) return;
    const float Distance = FVector::Dist2D(GetActorLocation(), SoundLocation);
    if (Distance > HearingRadius) return;
    const FVector GuardSide = (GetActorLocation() - SoundLocation).GetSafeNormal2D();

    // Concrete obstacles attenuate a knock. A guard hears a location, not a
    // magically transmitted player transform. The player isn't acoustic cover.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MGKnockOcclusion), false, this);
    if (IsValid(SoundInstigator)) Query.AddIgnoredActor(SoundInstigator);
    FHitResult Obstacle;
    const bool bBlocked = GetWorld()->LineTraceSingleByChannel(
        Obstacle, GetActorLocation() + FVector(0.f, 0.f, 55.f),
        SoundLocation + FVector(0.f, 0.f, 18.f), ECC_Visibility, Query);
    const bool bSourceWallOccludes = FVector::DotProduct(GuardSide, WallNormal) < -0.10f;
    const bool bOtherObstacle = bBlocked &&
        FVector::Dist(Obstacle.ImpactPoint, SoundLocation + FVector(0.f, 0.f, 18.f)) > 28.f;
    if (!SecurityResponse::SoundReach(Distance,HearingRadius,bSourceWallOccludes||bOtherObstacle)) return;

    const bool Active=DistractionPhase!=EDistractionPhase::None;
    const bool SameSource=Active&&bHasKnockSource&&FVector::Dist2D(LastKnockSource,SoundLocation)<180.;
    const auto Action=SecurityResponse::ChooseKnock(true,Active,SameSource,
        DistractionPhase==EDistractionPhase::Search,DistractionPhase==EDistractionPhase::Return,unsigned(ConsecutiveKnocks));
    if(Action==SecurityResponse::KnockAction::Ignore)return;
    WakeFromRest();
    bReserve=false;
    ConsecutiveKnocks=Active?ConsecutiveKnocks+1:0;
    if(Action==SecurityResponse::KnockAction::Renew){
        DistractionTimer=SecurityResponse::RenewSearch(DistractionTimer);
        return; // do not restart the turn, change the target or reset the return point.
    }
    LastKnockSource=SoundLocation;bHasKnockSource=true;
    InvestigationEvidence=SecurityResponse::Evidence::Sound;
    DistractionLocation = SoundLocation + GuardSide * 90.f;
    DistractionLocation.Z = GetActorLocation().Z;
    if(DistractionPhase==EDistractionPhase::None)ReturnToPatrol=GetActorLocation();
    DistractionPhase = EDistractionPhase::React;
    DistractionTimer = FMath::Max(0.31f, 0.52f - ConsecutiveKnocks * 0.07f);
    InvestigationTravel.Reset();
    Suspicion = FMath::Max(Suspicion, 0.24f);
    AwarenessState = FMath::Max(AwarenessState, 1u);
}

void AMGGuardActor::MoveToward(const FVector& Destination, float Speed, float DeltaSeconds)
{
    if(bSocialSentry)return; // fixed authored inspection post; no pursuit into mandatory route
    const FVector Goal=bUtilityPatrol?FVector(FMath::Clamp(Destination.X,12880.,14120.),FMath::Clamp(Destination.Y,-1820.,-1150.),GetActorLocation().Z):IsMercenary()?FVector(MercenaryStore::X(Destination.X),MercenaryStore::Y(Destination.Y),GetActorLocation().Z):Destination;
    const FVector Diff = (Goal - GetActorLocation()).GetSafeNormal2D();
    if (Diff.IsNearlyZero()) return;
    const FVector Step = Diff * FMath::Min(double(Speed) * double(DeltaSeconds), FVector::Dist2D(Goal, GetActorLocation()));
    SetActorLocation(GetActorLocation() + Step, true);
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), Diff.Rotation(), DeltaSeconds, 6.f));
}

void AMGGuardActor::EndInvestigation(){
    DistractionPhase=EDistractionPhase::None;InvestigationEvidence=SecurityResponse::Evidence::None;
    ConsecutiveKnocks=0;bHasKnockSource=false;InvestigationTravel.Reset();SearchElapsed=0.f;
}

bool AMGGuardActor::AdvanceNoiseInvestigation(float DeltaSeconds)
{
    if (DistractionPhase == EDistractionPhase::None) return false;
    // Real visual detection and combat stimuli supersede a mere sound cue.
    if (AwarenessState >= 2)
    {
        EndInvestigation();
        return false;
    }
    Suspicion = FMath::Max(Suspicion, 0.24f);
    AwarenessState = FMath::Max(AwarenessState, 1u);
    if (DistractionPhase == EDistractionPhase::React)
    {
        const FVector Direction = (DistractionLocation - GetActorLocation()).GetSafeNormal2D();
        if (!Direction.IsNearlyZero())
            SetActorRotation(FMath::RInterpTo(GetActorRotation(), Direction.Rotation(), DeltaSeconds, 2.8f));
        DistractionTimer -= DeltaSeconds;
        if (DistractionTimer <= 0.f)
        {
            DistractionPhase = EDistractionPhase::Approach;
            InvestigationTravel.Reset();
        }
    }
    else if (DistractionPhase == EDistractionPhase::Approach)
    {
        const float Before = FVector::Dist2D(DistractionLocation, GetActorLocation());
        MoveToward(DistractionLocation, 115.f, DeltaSeconds);
        const float After = FVector::Dist2D(DistractionLocation, GetActorLocation());
        const bool Exhausted=InvestigationTravel.Step(DeltaSeconds,Before,After,115.f,12.f,1.5f);
        if (After < 82.f || Exhausted)
        {
            DistractionPhase = EDistractionPhase::Search;
            DistractionTimer=SecurityResponse::SearchDuration(InvestigationEvidence);
            const FVector Facing=(DistractionLocation-GetActorLocation()).GetSafeNormal2D();
            SearchAnchorYaw=Facing.IsNearlyZero()?GetActorRotation().Yaw:Facing.Rotation().Yaw;
            SearchElapsed=0.f;InvestigationTravel.Reset();
        }
    }
    else if (DistractionPhase == EDistractionPhase::Search)
    {
        SearchElapsed+=DeltaSeconds;
        SetActorRotation(FRotator(0.f,SecurityResponse::SearchYaw(SearchAnchorYaw,SearchElapsed),0.f));
        DistractionTimer -= DeltaSeconds;
        if (DistractionTimer <= 0.f){DistractionPhase=EDistractionPhase::Return;InvestigationTravel.Reset();}
    }
    else if (DistractionPhase == EDistractionPhase::Return)
    {
        const float Before = FVector::Dist2D(ReturnToPatrol, GetActorLocation());
        MoveToward(ReturnToPatrol, 90.f, DeltaSeconds);
        const float After = FVector::Dist2D(ReturnToPatrol, GetActorLocation());
        // A blocked path cannot strand the actor indefinitely in Return.
        // Existing authored round rejoin owns subsequent navigation, not teleport.
        const bool Exhausted=InvestigationTravel.Step(DeltaSeconds,Before,After,90.f,15.f,2.f);
        if (After < 28.f || Exhausted)EndInvestigation();
    }
    return true;
}

float AMGGuardActor::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
                                AController* EventInstigator, AActor* DamageCauser)
{
    if(!FMath::IsFinite(DamageAmount)||DamageAmount<=0.f||IsIncapacitated())return 0.f;
    const float Accepted=Super::TakeDamage(DamageAmount,DamageEvent,EventInstigator,DamageCauser);
    ReactToContact(DamageCauser);
    Health=FMath::Max(0.f,Health-DamageAmount);
    if(Health<=0.f){
        if(auto* P=Cast<AMGPlayerCharacter>(DamageCauser))P->RecordMissionEvent(MissionRecord::Event::GuardDefeat);
        EnterDownPose();bIncapacitated=true;SetActorTickEnabled(false);
    }
    return Accepted;
}

void AMGGuardActor::ReactToContact(AActor* Causer){
    WakeFromRest();bReserve=false;
    RadioReport.Step(.01f,false,true,true);
    StaggerSeconds=.22f;AttackWindup=0.f;
    Suspicion=1.f;AwarenessState=3;bCombatMemory=true;LostSightSeconds=0.f;
    if(IsValid(Causer))LastKnownPlayerPosition=Causer->GetActorLocation();
    EndInvestigation();
}
void AMGGuardActor::EnterDownPose(){
    AwakeCapsuleCollision=CollisionCapsule->GetCollisionEnabled();
    RadioReport.Step(.01f,false,true,true);
    EndInvestigation();
    Suspicion=0.f;AwarenessState=0;bCombatMemory=false;RecoveryRemaining=LostSightSeconds=0.f;
    RecordSight.Observe(false,false);
    AttackWindup=AttackCooldown=StaggerSeconds=0.f;bResting=bReserve=false;
    ProxyBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CollisionCapsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ProxyBody->SetRelativeRotation(FRotator(0.f,0.f,80.f));
}
bool AMGGuardActor::ApplyUnarmedContact(float Credit,AActor* Causer){
    if(IsIncapacitated()||!FMath::IsFinite(Credit)||Credit<=0.f)return false;
    ReactToContact(Causer);
    if(RestraintState.Hit(Credit)==Restraint::Event::Knockout){EnterDownPose();return true;}
    return false;
}
void AMGGuardActor::SecureForEncounter(){
    // Only the mission calls this after the existing four-down checkpoint commits.
    if(bIncapacitated||!IsTemporarilyDown())return;
    EnterDownPose();bIncapacitated=true;SetActorTickEnabled(false);
}
void AMGGuardActor::TickRestraint(float Dt){
    bool Clear=false;
    if(RestraintState.At==Restraint::Phase::Down&&RestraintState.Left<=Dt){
        FCollisionQueryParams Query(SCENE_QUERY_STAT(MGGuardRecoveryClearance),false,this);
        const float Radius=CollisionCapsule->GetScaledCapsuleRadius();
        const float Half=CollisionCapsule->GetScaledCapsuleHalfHeight();
        // Slight sole clearance for the authored floor, without a teleport or nudge.
        Clear=!GetWorld()->OverlapBlockingTestByChannel(GetActorLocation(),GetActorQuat(),ECC_Pawn,
            FCollisionShape::MakeCapsule(Radius,FMath::Max(Radius,Half-2.f)),Query);
    }
    const auto Event=RestraintState.Step(Dt,Clear);
    if(Event==Restraint::Event::BeginRise){
        CollisionCapsule->SetCollisionEnabled(AwakeCapsuleCollision);
        ProxyBody->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        ProxyBody->SetRelativeRotation(FRotator(0.f,0.f,35.f));
        PlaySecurityCue(TEXT("guard_wake"),.6f);
    }else if(Event==Restraint::Event::Recovered){
        ProxyBody->SetRelativeRotation(FRotator::ZeroRotator);
        LastStridePosition=GetActorLocation();bBodyReported=false;
        RadioReport=SecurityResponse::Report{};
        // Recovery does not supply Snake's hidden location or instant attack.
        Suspicion=.25f;AwarenessState=1;AttackCooldown=1.f;
        LastKnownPlayerPosition=GetActorLocation();WakeDelay=.25f;
    }
}

void AMGGuardActor::ConfigureMercenary(int32 Index){
    MercenaryIndex=FMath::Clamp(Index,0,3);
    Tags.Add(TEXT("MG_Mercenary"));
    Tags.Add(FName(*FString::Printf(TEXT("Mercenary_%d"),MercenaryIndex+1)));
    bPatrolForward=(Index%2)==0;
    bSecurityEnabled=true;
    bReserve=Index==2; // existing actor; never spawn a wave.
    if(Index==3)ConfigureOpeningSecurity(true);
}

int AMGGuardActor::RadioResponseRank(const FVector& Evidence)const{
    return SecurityResponse::ResponseRank(SecurityResponse::SameFloor(Evidence.Z-GetActorLocation().Z),
        IsMercenary()&&!bSocialSentry,IsIncapacitated(),bCombatMemory,AwarenessState,
        InvestigationEvidence,bReserve,DistractionPhase==EDistractionPhase::Return);
}
void AMGGuardActor::ReceiveMercenaryCall(const FVector& Evidence){
    if(!RadioResponseRank(Evidence))return;
    if(DistractionPhase==EDistractionPhase::None)ReturnToPatrol=GetActorLocation();
    bHasKnockSource=false;ConsecutiveKnocks=0;
    InvestigationEvidence=SecurityResponse::Evidence::Radio;
    WakeFromRest();bReserve=false;
    DistractionLocation=FVector(MercenaryStore::X(Evidence.X),MercenaryStore::Y(Evidence.Y),GetActorLocation().Z);
    DistractionPhase=EDistractionPhase::React;
    DistractionTimer=.65f;
    InvestigationTravel.Reset();
    Suspicion=FMath::Max(Suspicion,.24f);
    AwarenessState=FMath::Max(AwarenessState,1u);
}

void AMGGuardActor::AssignRound(int32 Index)
{
    if(Index<0||Index>=RescueRounds::Count)return;
    RoundIndex=Index;
    NextStop=0;
    PauseLeft=RescueRounds::Rounds[Index].Stops[0].Pause;
}

void AMGGuardActor::WalkRound(float Dt)
{
    const auto& Route=RescueRounds::Rounds[RoundIndex];
    const auto& Stop=Route.Stops[NextStop];
    const FVector Goal(Stop.X,Stop.Y,GetActorLocation().Z);
    const double Before=FVector::Dist2D(GetActorLocation(),Goal);
    if(Before>4.){
        // Let the feet settle through tight turns instead of walking backwards.
        const FRotator Facing=(Goal-GetActorLocation()).Rotation();
        if(FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,Facing.Yaw))>38.){
            SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(),Facing,Dt,175.f));
            BlockedTime=0.f;
            return;
        }
        MoveToward(Goal,Route.Speed,Dt);
        const double Gain=Before-FVector::Dist2D(GetActorLocation(),Goal);
        BlockedTime=Gain<Route.Speed*Dt*.08?BlockedTime+Dt:0.f;
        if(BlockedTime<1.8f)return;
        // An interrupted walk may end on the wrong side of a bend.
        // Rejoin at a reachable authored stop without snapping position.
        double Best=1.e10;
        int32 Choice=NextStop;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ResumeRound),false,this);
        const auto Shape=FCollisionShape::MakeCapsule(35.f,85.f);
        for(int32 I=0;I<Route.Count;++I){
            const auto& S=Route.Stops[I];
            const FVector P(S.X,S.Y,Goal.Z);
            const double Dist=FVector::DistSquared2D(P,GetActorLocation());
            if(Dist>=Best || GetWorld()->SweepTestByChannel(GetActorLocation(),P,FQuat::Identity,ECC_Pawn,Shape,Query))continue;
            Choice=I;Best=Dist;
        }
        NextStop=Choice;PauseLeft=Route.Stops[Choice].Pause;BlockedTime=0.f;
        return;
    }
    BlockedTime=0.f;
    SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,Stop.Yaw,0),Dt,4.f));
    PauseLeft-=Dt;
    if(PauseLeft<=0){
        NextStop=(NextStop+1)%Route.Count;
        PauseLeft=Route.Stops[NextStop].Pause;
    }
}

void AMGGuardActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bIncapacitated || !GetWorld()) return;
    if(RestraintState.Incapacitated()){TickRestraint(DeltaSeconds);return;}
    RestraintState.Step(DeltaSeconds,false);
    if(Walking.IsValid()){
        const double Travel=FVector::Dist2D(LastStridePosition,GetActorLocation());
        Walking->Advance(Travel<400.*DeltaSeconds?Travel:0.,DeltaSeconds);
        LastStridePosition=GetActorLocation();
        MGFoundry::Stride(ProxyBody,*Walking);
    }
    WakeDelay=FMath::Max(0.f,WakeDelay-DeltaSeconds);
    BodyScanTimer=FMath::Max(0.f,BodyScanTimer-DeltaSeconds);
    StaggerSeconds = FMath::Max(0.f, StaggerSeconds - DeltaSeconds);
    AttackCooldown = FMath::Max(0.f, AttackCooldown - DeltaSeconds);
    FootstepInvestigationCooldown=FMath::Max(0.f,FootstepInvestigationCooldown-DeltaSeconds);
    ProxyBody->SetRelativeRotation(FMath::RInterpTo(ProxyBody->GetRelativeRotation(),
        StaggerSeconds > 0.f ? FRotator(0.f, 0.f, 12.f) : FRotator::ZeroRotator,
        DeltaSeconds, 9.f));
    AMGPlayerCharacter* Player = Cast<AMGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (!Player) return;

    const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
    const float Distance = ToPlayer.Size2D();
    const bool SameFloor=SecurityResponse::SameFloor(ToPlayer.Z)&&Player->GetHealth()>0.f;

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(MGGuardVisibility), false, this);
    const FVector Eye = GetActorLocation() + FVector(0.f, 0.f, 55.f);
    const FVector Target = Player->GetActorLocation() + FVector(0.f,0.f,
        Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.45f);
    const bool bTraceHit = GetWorld()->LineTraceSingleByChannel(Hit, Eye, Target, ECC_Visibility, Params);
    const bool bHasLineOfSight = SameFloor&&(!bTraceHit || Hit.GetActor() == Player);
    const FVector Forward = GetActorForwardVector();

    MgGuardFrame Frame = {};
    Frame.guard_pos = {GetActorLocation().X / 100.f, GetActorLocation().Y / 100.f};
    Frame.guard_forward = {Forward.X, Forward.Y};
    Frame.player_pos = {Player->GetActorLocation().X / 100.f, Player->GetActorLocation().Y / 100.f};
    const auto Profile=Difficulty::Rules(Player->GetCampaignDifficulty());
    Frame.vision_range_m = 12.f*Profile.Vision;
    Frame.vision_half_angle_deg = 55.f;
    // A separate trace ignores the sound source; ordinary footsteps cannot
    // magically pass a solid prison wall. Loud sound can reach the near face.
    FCollisionQueryParams AcousticQuery(SCENE_QUERY_STAT(MGFootstepOcclusion),false,this);
    AcousticQuery.AddIgnoredActor(Player);
    FHitResult AcousticHit;
    const bool bAcousticBlocked=GetWorld()->LineTraceSingleByChannel(AcousticHit,
        Eye,Player->GetActorLocation(),ECC_Visibility,AcousticQuery);
    const float Noise=SameFloor?Player->GetNoiseFactor():0.f;
    if(bResting){
        const bool NearContact=bHasLineOfSight&&Distance<105.f&&FMath::Abs(ToPlayer.Z)<110.f;
        const bool Sound=FMath::Abs(ToPlayer.Z)<110.f&&Distance<(bAcousticBlocked?220.f:520.f)&&Noise>=(bAcousticBlocked?.8f:.25f);
        if(SecurityResponse::Wake(Sound,NearContact,false)){
            WakeFromRest();
            DistractionLocation=NearContact?Player->GetActorLocation():(bAcousticBlocked?AcousticHit.ImpactPoint:
                FVector(FMath::GridSnap(Player->GetActorLocation().X,200.),FMath::GridSnap(Player->GetActorLocation().Y,200.),GetActorLocation().Z));
            ReturnToPatrol=PatrolOrigin;DistractionPhase=EDistractionPhase::React;DistractionTimer=.65f;
            bHasKnockSource=false;ConsecutiveKnocks=0;
            InvestigationEvidence=SecurityResponse::Evidence::Sound;InvestigationTravel.Reset();
        }else{
            ProxyBody->SetRelativeRotation(FRotator(0,0,18));
            RestCueTimer-=DeltaSeconds;
            if(RestCueTimer<=0.f&&Distance<800.f&&FMath::Abs(ToPlayer.Z)<110.f){PlaySecurityCue(TEXT("guard_rest"),.25f);RestCueTimer=4.f;}
            return;
        }
    }
    if(WakeDelay>0.f)return;
    Frame.hearing_range_m = GuardPerception::HearingRange(bAcousticBlocked,Noise)*Profile.Hearing;
    Frame.visibility = Player->GetDisguiseVisibility(Player->GetVisibilityFactor(),AwarenessState==0&&!bCombatMemory,Distance);
    if(bSocialSentry){
        const auto At=Player->GetActorLocation();
        const bool Local=SocialStealth::InPost(At.X,At.Y,At.Z);
        // Neither clothes nor civilian behaviour erase confirmed combat memory.
        Frame.visibility=SocialStealth::Recognition(Player->GetVisibilityFactor(),Local,Player->IsSociallyCompliant(),bCombatMemory||Suspicion>=.68f,Distance);
        if(!Local){Frame.visibility=0.f;Frame.noise=0.f;}
    }
    Frame.noise = GuardPerception::HearingNoise(bAcousticBlocked,Noise);
    if(bSocialSentry){const auto At=Player->GetActorLocation();if(!SocialStealth::InPost(At.X,At.Y,At.Z))Frame.noise=0.f;}
    if(bUtilityPatrol&&!Utility::Passage(Player->GetActorLocation().X,Player->GetActorLocation().Y,Player->GetActorLocation().Z)){Frame.visibility=0.f;Frame.noise=0.f;}
    // Both portable and Rust perception receive the same local evidence boundary.
    if(!SameFloor){Frame.visibility=0.f;Frame.noise=0.f;Frame.hearing_range_m=0.f;}
    Frame.suspicion = Suspicion;
    Frame.delta_seconds = DeltaSeconds;
    Frame.line_of_sight = bHasLineOfSight ? 1u : 0u;

    MgGuardResult Result = GuardPerception::Step(Frame);
#if MG_WITH_RUST
    MgGuardResult Native = {};
    if (mg_core_abi_version() == 1 && mg_step_guard(&Frame, &Native)) Result=Native;
#endif
    const uint32 PreviousAwareness=AwarenessState;
    Suspicion=Result.suspicion;
    AwarenessState=Result.state;
    if(Result.sees_player) LastKnownPlayerPosition=Player->GetActorLocation();

    // A heard sound supplies a coarse region, never an exact hidden transform.
    // Existing wall-knock investigations have priority.
    if(!bSocialSentry && Result.hears_player && !Result.sees_player && Suspicion>=.22f &&
        !bCombatMemory && DistractionPhase==EDistractionPhase::None &&
        FootstepInvestigationCooldown<=0.f){
        const FVector Source=bAcousticBlocked?AcousticHit.ImpactPoint:Player->GetActorLocation();
        const FVector Near=(GetActorLocation()-Source).GetSafeNormal2D();
        DistractionLocation=bAcousticBlocked?Source+Near*95.f:
            FVector(FMath::GridSnap(Source.X,200.),FMath::GridSnap(Source.Y,200.),Source.Z);
        DistractionLocation.Z=GetActorLocation().Z;
        ReturnToPatrol=GetActorLocation();
        DistractionPhase=EDistractionPhase::React;
        DistractionTimer=.52f;
        InvestigationTravel.Reset();
        ConsecutiveKnocks=0;
        bHasKnockSource=false;
        InvestigationEvidence=SecurityResponse::Evidence::Sound;
        FootstepInvestigationCooldown=3.f;
    }

    // MGS-style escalation and recovery. A confirmed alert is not cleared by
    // turning a corner; genuine lost contact leads to evasion, then caution.
    AwarenessState=GuardPerception::AdvanceAlert(Result,DeltaSeconds,
        bCombatMemory,LostSightSeconds,RecoveryRemaining);
    if(RecordSight.Observe(bCombatMemory,Result.sees_player&&AwarenessState==3))
        Player->RecordMissionEvent(MissionRecord::Event::GuardSight);
    // Reports require uninterrupted actual sight; one completed dispatch per
    // alert/evasion episode. Existing responders are selected, never spawned.
    if(IsMercenary()){
        const bool Confirmed=Result.sees_player&&AwarenessState==3;
        if(Confirmed)bReserve=false;
        const auto Radio=RadioReport.Step(DeltaSeconds,Confirmed,StaggerSeconds>0.f,bCombatMemory);
        if(Radio==SecurityResponse::Event::Start)PlaySecurityCue(TEXT("radio_prepare"),.7f);
        if(Radio==SecurityResponse::Event::Sent){
            Player->RecordMissionEvent(MissionRecord::Event::Report);
            const FVector Evidence(FMath::GridSnap(LastKnownPlayerPosition.X,200.),FMath::GridSnap(LastKnownPlayerPosition.Y,200.),GetActorLocation().Z);
            AMGGuardActor* Responder=nullptr;
            int BestRank=0,BestIndex=MAX_int32;double BestDistance=1400.;
            for(TActorIterator<AMGGuardActor> It(GetWorld());It;++It){
                auto* Candidate=*It;
                if(Candidate==this||!SecurityResponse::SameFloor(Candidate->GetActorLocation().Z-GetActorLocation().Z))continue;
                const double Distance=FVector::Dist2D(GetActorLocation(),Candidate->GetActorLocation());
                if(Distance>=1400.)continue;
                const int Rank=Candidate->RadioResponseRank(Evidence);
                if(SecurityResponse::BetterResponder(Rank,Distance,Candidate->MercenaryIndex,BestRank,BestDistance,BestIndex)){
                    Responder=Candidate;BestRank=Rank;BestDistance=Distance;BestIndex=Candidate->MercenaryIndex;
                }
            }
            if(Responder)Responder->ReceiveMercenaryCall(Evidence);
            PlaySecurityCue(TEXT("mercenary_signal"),.7f);
        }
    }
    if(BodyScanTimer<=0.f){BodyScanTimer=.35f;DiscoverBody();}
    // Strong visual evidence supersedes a footstep/knock distraction.
    if((AwarenessState==3 && PreviousAwareness!=3) ||
       (Result.sees_player && Result.state>=2)){
        EndInvestigation();
    }

    // Strike only with actual facing and torso contact. A readable wind-up
    // is cancelled by retreat, loss of sight, cover or stagger.
    FHitResult StrikeHit;
    const bool bClearStrike=!GetWorld()->LineTraceSingleByChannel(StrikeHit,
        GetActorLocation(),Player->GetActorLocation(),ECC_Visibility,Params) ||
        StrikeHit.GetActor()==Player;
    const bool bFacingStrike=FVector::DotProduct(Forward.GetSafeNormal2D(),ToPlayer.GetSafeNormal2D())>.57f;
    bool bTeamTurn=true;
    if(IsMercenary()){
        for(TActorIterator<AMGGuardActor> It(GetWorld());It;++It)
            if(*It!=this&&It->IsMercenary()&&!It->IsIncapacitated()&&SecurityResponse::SameFloor(It->GetActorLocation().Z-GetActorLocation().Z)&&It->IsWindingUpAttack()){bTeamTurn=false;break;}
    }
    const auto PlayerAt=Player->GetActorLocation();
    const bool bLocalStrike=(!bSocialSentry||SocialStealth::InPost(PlayerAt.X,PlayerAt.Y,PlayerAt.Z))&&(!bUtilityPatrol||Utility::Passage(PlayerAt.X,PlayerAt.Y,PlayerAt.Z));
    const bool bCanStrike=SameFloor&&bLocalStrike&&bTeamTurn&&!IsReporting()&&AwarenessState==3 && StaggerSeconds<=0.f &&
        AttackCooldown<=0.f && GuardPerception::CanStrike(bHasLineOfSight&&bClearStrike,bFacingStrike,Distance);
    if(!bCanStrike) AttackWindup=0.f;
    else if(AttackWindup<=0.f) AttackWindup=.35f;
    else{
        AttackWindup-=DeltaSeconds;
        if(AttackWindup<=0.f){
            UGameplayStatics::ApplyDamage(const_cast<AMGPlayerCharacter*>(Player),
                12.f,nullptr,this,UDamageType::StaticClass());
            AttackCooldown=1.2f;
            AttackWindup=0.f;
        }
    }

    if (StaggerSeconds > 0.f || IsReporting()) return;
    if(bSocialSentry){
        // Return to the posted west-facing orientation when calm. Never move into the utility corridor.
        const FRotator Goal=AwarenessState>=2?(LastKnownPlayerPosition-GetActorLocation()).Rotation():FRotator(0,180,0);
        SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,Goal.Yaw,0),DeltaSeconds,4.f));return;
    }
    // Noise investigations are interruptible by real detection/alert.
    if (AdvanceNoiseInvestigation(DeltaSeconds))
    {
        // Noise behaviour already selected movement/turning for this frame.
    }
    else if (AwarenessState == 3)
    {
        const FVector Direction = (LastKnownPlayerPosition - GetActorLocation()).GetSafeNormal2D();
        if (!Direction.IsNearlyZero())
        {
            if(IsMercenary()||bUtilityPatrol)MoveToward(LastKnownPlayerPosition,185.f,DeltaSeconds);
            else{
                SetActorLocation(GetActorLocation() + Direction * 185.f * DeltaSeconds, true);
                SetActorRotation(Direction.Rotation());
            }
        }
    }
    else if (AwarenessState > 0)
    {
        const FVector ToSearch = (LastKnownPlayerPosition - GetActorLocation()).GetSafeNormal2D();
        if(bCombatMemory && AwarenessState==2){
            if(FVector::Dist2D(LastKnownPlayerPosition,GetActorLocation())>100.f && LostSightSeconds<3.8f)
                MoveToward(LastKnownPlayerPosition,115.f,DeltaSeconds);
            else{
                const float Base=ToSearch.IsNearlyZero()?GetActorRotation().Yaw:ToSearch.Rotation().Yaw;
                SetActorRotation(FRotator(0.f,Base+38.f*FMath::Sin(LostSightSeconds*2.6f),0.f));
            }
        }else if(bCombatMemory && AwarenessState==1 && !Result.sees_player && RoundIndex!=INDEX_NONE)
            WalkRound(DeltaSeconds);
        else if(Result.sees_player && !ToSearch.IsNearlyZero())
            SetActorRotation(FMath::RInterpTo(GetActorRotation(), ToSearch.Rotation(), DeltaSeconds, 3.f));
        else if(RoundIndex!=INDEX_NONE)WalkRound(DeltaSeconds);
    }
    else if(RoundIndex!=INDEX_NONE)WalkRound(DeltaSeconds);
    else if(bReserve)return;
    else
    {
        const FVector Point = PatrolOrigin + FVector(bPatrolForward ? 180.f : -180.f, 0.f, 0.f);
        const FVector Diff = Point - GetActorLocation();
        if (Diff.Size2D() < 20.f) bPatrolForward = !bPatrolForward;
        else
        {
            const FVector Step = Diff.GetSafeNormal2D();
            if(IsMercenary()||bUtilityPatrol)MoveToward(Point,90.f,DeltaSeconds);
            else{
                SetActorLocation(GetActorLocation() + Step * 90.f * DeltaSeconds, true);
                SetActorRotation(Step.Rotation());
            }
        }
    }

#if !UE_BUILD_SHIPPING
    if(!bShowPatrolDebug)return;
    const FColor DebugColor = AwarenessState == 3 ? FColor::Red :
        (AwarenessState == 2 ? FColor::Orange : (AwarenessState == 1 ? FColor::Yellow : FColor::Green));
    DrawDebugSphere(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 180.f),
        22.f, 12, DebugColor, false, 0.f, 0, 2.f);
    DrawDebugLine(GetWorld(), Eye, Eye + GetActorForwardVector() * 300.f,
        DebugColor, false, 0.f, 0, 2.f);
#endif
}
