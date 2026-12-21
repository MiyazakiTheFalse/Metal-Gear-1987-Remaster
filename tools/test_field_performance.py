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
