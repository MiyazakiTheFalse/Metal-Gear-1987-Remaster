"""Check the Unreal bindings of the portable pose and foot contact tests."""
from pathlib import Path
import unittest

SRC = Path(__file__).resolve().parents[1]/"unreal/MGRemaster/Source/MGRemaster/Private"
PLAYER = (SRC/"MGPlayerCharacter.cpp").read_text()
BODY = (SRC/"MGFoundry.cpp").read_text()
FIELD = PLAYER.split("void AMGPlayerCharacter::RefreshFieldOutfit()",1)[1].split("void AMGPlayerCharacter::Tick(",1)[0]


class FieldPerformance(unittest.TestCase):
    def test_player_only_and_wardrobe(self):
        self.assertIn("!bHasRig && (bVisualSeized!=bSeized || VisualUniform!=GetWornUniform())",FIELD)
        self.assertEqual(PLAYER.count("MGFoundry::DressPlayer("),1)
        self.assertIn("Uniforms.Worn==Wardrobe::Maintenance,bSeized",FIELD)
        dress=BODY.split("bool DressPlayer(",1)[1].split("void PosePlayer(",1)[0]
        self.assertLess(dress.index("FVector::OneVector"),dress.index("FBodyBuilder().Build"))
        self.assertIn("bMaintenance||bSeized,true,Foundry::Workwear::Standard,true",dress)
        self.assertIn("Player?Foundry::RegionCount:Foundry::ForearmL",BODY)
        self.assertIn("Player || Cloth!=Foundry::Petrol",BODY)

    def test_movement_is_read_only_and_camera_independent(self):
        self.assertEqual(PLAYER.count("FieldMotion.Advance("),1)
        self.assertIn("Local=GetPerformanceLocalVelocity()",FIELD)
        self.assertIn("89.-HalfHeight",FIELD)
        self.assertIn("bHasRig || bStowed",FIELD)
        self.assertIn("IsBoxActive() || IsBinocularActive()",FIELD)
        for name in ("SetActorLocation", "SetCapsule", "AddMovementInput", "CameraBoom",
                     "ApplyDamage", "ConsumeSmgRound", "ConsumeHandgunRound", "ReportNoiseEvent"):
            self.assertNotIn(name,FIELD)

    def test_contact_source_and_suppression(self):
        self.assertIn("bUsePlant=bArticulated && !bIsProne",FIELD)
        self.assertIn("bActive && !bUsePlant,bIsProne",FIELD)
        self.assertIn("Health>0.f && !bOpeningCinematic && !bCodecOpen",FIELD)
        self.assertIn("!Plant || !bActive || bWading || !bGrounded",FIELD)
        self.assertIn("FieldMotion.Sample(Plant).AnkleAt",FIELD)
        self.assertIn("GetActorTransform().TransformPosition(Sole)",FIELD)
        self.assertEqual(PLAYER.count('TEXT("step_metal")'),1)

    def test_role_heads_are_separate_and_optional(self):
        build=BODY.split("bool TryRoleHead(",1)[1].split("bool Build(FBatch&",1)[0]
        self.assertIn('Role::FieldLead?TEXT("/Game/Foundry/Heads/SM_FieldLeadV1")',build)
        self.assertIn('Role::RescueLead?TEXT("/Game/Foundry/Heads/SM_RescueLeadV1")',build)
        self.assertIn("Foundry::Portrait::Fits",build)
        self.assertIn("NoCollision",build)
        self.assertIn('ComponentTags.Add(TEXT("FoundryHead"))',build)
        self.assertIn("Cloth==Foundry::Petrol || !TryRoleHead",BODY)
        fox=BODY.split('Tag==TEXT("GrayFoxProxy")',1)[1].split('Pose(Mesh,16.f',1)[0]
        contact=BODY.split('Tag==TEXT("ProtectedContact")',1)[1].split('Pose(Mesh,15.f',1)[0]
        self.assertIn("Role::RescueLead",fox)
        self.assertNotIn("Role::RescueLead",contact)
        self.assertIn("Role::FieldLead",BODY.split("bool DressPlayer(",1)[1].split("void PosePlayer(",1)[0])

    def test_surface_is_bound_in_rest_space(self):
        block=BODY.split("struct FBodyBuilder",1)[1].split("bool DressSuit(",1)[0]
        self.assertIn("Foundry::Portrait::UseStudy(Identity,Cloth)",block)
        self.assertLess(block.index("Foundry::Portrait::Surface("),block.index("Position-=Pivot"))
        self.assertIn("Part.Normals,UV,Paint",block)
        self.assertIn("Layer?Layer:Painted",block)
        self.assertIn("M_FieldPortraitV1.M_FieldPortraitV1",block)
        self.assertIn("M_FieldTextileV1.M_FieldTextileV1",block)
