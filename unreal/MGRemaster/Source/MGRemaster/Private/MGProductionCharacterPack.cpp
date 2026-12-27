#include "MGProductionCharacterPack.h"
#include "MGProductionCharacterRules.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
FName Key(const char* Name){return FName(ANSI_TO_TCHAR(Name));}
}
USkeletalMesh* UMGProductionCharacterPack::MeshFor(FName Variant) const
{
    const auto* Value=Meshes.Find(Variant);
    return Value?Value->Get():nullptr;
}

FString UMGProductionCharacterPack::GetValidationIssue() const
{
    if(SourceVersion.TrimStartAndEnd().IsEmpty() || RightsRecord.TrimStartAndEnd().IsEmpty())
        return TEXT("Missing source version or rights record");
    const bool bPlayer=Role==EMGProductionRole::Player;
    USkeletalMesh* Base=MeshFor(TEXT("Default"));
    if(!Base || !Base->GetSkeleton())return TEXT("Missing Default mesh/skeleton");
    const auto* Skeleton=Base->GetSkeleton();
    TSet<const USkeletalMesh*> Unique;
    const auto CheckMesh=[&](const char* Name)->FString{
        const auto* Mesh=MeshFor(Key(Name));
        if(!Mesh || Mesh->GetSkeleton()!=Skeleton || Unique.Contains(Mesh))
            return FString::Printf(TEXT("Missing, duplicate or incompatible mesh variant: %s"),ANSI_TO_TCHAR(Name));
        Unique.Add(Mesh);
        const auto Bounds=Mesh->GetImportedBounds();
        const double Height=2.*Bounds.BoxExtent.Z;
        const double Bottom=Bounds.Origin.Z-Bounds.BoxExtent.Z;
        if(!FMath::IsFinite(Height)||!FMath::IsFinite(Bottom)||Height<150.||Height>210.||FMath::Abs(Bottom)>12.)
            return FString::Printf(TEXT("Expected foot-origin centimetre-scale mesh: %s"),ANSI_TO_TCHAR(Name));
        if(Mesh->GetLODNum()<3 || Mesh->GetMaterials().IsEmpty())
            return FString::Printf(TEXT("Expected at least three LODs and material slots: %s"),ANSI_TO_TCHAR(Name));
        for(const auto& Slot:Mesh->GetMaterials())
            if(!Slot.MaterialInterface)return FString::Printf(TEXT("Unassigned material: %s"),ANSI_TO_TCHAR(Name));
        return {};
    };
    if(bPlayer){for(const auto* Name:MGProduction::PlayerMeshes){const auto Issue=CheckMesh(Name);if(!Issue.IsEmpty())return Issue;}}
    else{for(const auto* Name:MGProduction::GuardMeshes){const auto Issue=CheckMesh(Name);if(!Issue.IsEmpty())return Issue;}}
    const auto CheckClip=[&](const char* Name)->FString{
        const auto* Value=Clips.Find(Key(Name));
        const UAnimSequence* Sequence=Value?Value->Get():nullptr;
        if(!Sequence || Sequence->GetSkeleton()!=Skeleton || Sequence->GetPlayLength()<=0.f || Sequence->HasRootMotion())
            return FString::Printf(TEXT("Missing, empty, incompatible or root-motion clip: %s"),ANSI_TO_TCHAR(Name));
        if(MGProduction::Locomotion(Name)){
            const auto* Speed=ReferenceSpeeds.Find(Key(Name));
            if(!Speed || !FMath::IsFinite(*Speed) || *Speed<10.f || *Speed>800.f)
                return FString::Printf(TEXT("Missing/invalid authored cadence: %s"),ANSI_TO_TCHAR(Name));
        }
        return {};
    };
    if(bPlayer){for(const auto* Name:MGProduction::PlayerClips){const auto Issue=CheckClip(Name);if(!Issue.IsEmpty())return Issue;}}
    else{for(const auto* Name:MGProduction::GuardClips){const auto Issue=CheckClip(Name);if(!Issue.IsEmpty())return Issue;}}
    return {};
}

UMGProductionCharacterPack* UMGProductionCharacterPack::LoadFor(EMGProductionRole ExpectedRole)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("MGNoProductionCharacters")))return nullptr;
    const TCHAR* Path=ExpectedRole==EMGProductionRole::Player?
        TEXT("/Game/ProductionCharacters/Player/DA_Player.DA_Player"):
        TEXT("/Game/ProductionCharacters/Guard/DA_Guard.DA_Guard");
    auto* Pack=LoadObject<UMGProductionCharacterPack>(nullptr,Path,nullptr,LOAD_NoWarn);
    if(!Pack || Pack->Role!=ExpectedRole)return nullptr;
    const FString Issue=Pack->GetValidationIssue();
    if(!Issue.IsEmpty()){
        UE_LOG(LogTemp,Warning,TEXT("MG_CHARACTER_PACK rejected %s: %s"),Path,*Issue);return nullptr;
    }
    // Preview is explicit and never claims final visual sign-off.
    if(!(Pack->bApprovedForRuntime && !Pack->ReviewedBy.TrimStartAndEnd().IsEmpty()) &&
        !FParse::Param(FCommandLine::Get(),TEXT("MGPreviewProductionCharacters")))return nullptr;
    return Pack;
}

void UMGProductionCharacterPack::Play(USkeletalMeshComponent* Component,const char* State,float ActualSpeed) const
{
    if(!Component || !Component->GetSkeletalMeshAsset())return;
    const auto* Value=Clips.Find(Key(State));
    auto* Sequence=Value?Value->Get():nullptr;
    if(!Sequence || Sequence->GetSkeleton()!=Component->GetSkeletalMeshAsset()->GetSkeleton())return;
    auto* Instance=Component->GetSingleNodeInstance();
    const bool bMoving=MGProduction::Locomotion(State);
    if(!Instance || Instance->GetCurrentAsset()!=Sequence)
    {
        float Phase=.25f;
        const auto* Previous=Instance?Cast<UAnimSequence>(Instance->GetCurrentAsset()):nullptr;
        if(bMoving && Previous && Previous->GetPlayLength()>KINDA_SMALL_NUMBER)
            for(const auto& Pair:Clips)
                if(Pair.Value.Get()==Previous && MGProduction::Locomotion(TCHAR_TO_ANSI(*Pair.Key.ToString()))){
                    Phase=Instance->GetCurrentTime()/Previous->GetPlayLength();break;
                }
        Component->PlayAnimation(Sequence,MGProduction::Loop(State));
        Instance=Component->GetSingleNodeInstance();
        if(Instance && bMoving)Instance->SetPosition(FMath::Clamp(Phase,0.f,1.f)*Sequence->GetPlayLength(),false);
    }
    if(!Instance)return;
    float Rate=1.f;
    if(bMoving && ActualSpeed>0.f){
        const auto* Speed=ReferenceSpeeds.Find(Key(State));
        if(Speed && *Speed>0.f)Rate=FMath::Clamp(ActualSpeed/(*Speed),.15f,2.5f);
    }else if(MGProduction::Is(State,"AttackWindup"))Rate=Sequence->GetPlayLength()/.35f;
    else if(MGProduction::Is(State,"Attack"))Rate=Sequence->GetPlayLength()/.25f;
    Instance->SetPlayRate(Rate);
}
