"""Check integration paths; not a native save I/O test."""
from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/"unreal/MGRemaster/Source/MGRemaster"
def read(name): return (SRC/"Private"/name).read_text(encoding="utf-8")
class FrontEndContract(unittest.TestCase):
    def test_title_has_no_field_spawn_or_bindings(self):
        mode=read("MGRemasterGameMode.cpp")
        self.assertLess(mode.index("CheckpointSlots::TitleWorld"),mode.index("SpawnActor<AMGGrayFoxMission>"))
        player=read("MGPlayerCharacter.cpp")
        binding=player.split("void AMGPlayerCharacter::SetupPlayerInputComponent",1)[1].split("bool AMGPlayerCharacter::CanUseRoofTransfer",1)[0]
        self.assertIn("TitleConfirm",binding.split("Input->BindAxis",1)[0])
        self.assertIn("return;",binding.split("Input->BindAxis",1)[0])
    def test_backup_and_invalid_load_protect_checkpoint(self):
        mission=read("MGGrayFoxMission.cpp")
        begin=mission.split("void AMGGrayFoxMission::BeginPlay()",1)[1].split("void AMGGrayFoxMission::RestoreVisualState()",1)[0]
        self.assertIn("ReadBack!=Original",begin)
        self.assertLess(begin.index("Title?BackupFailed"),begin.index("CreateOpening()"))
        self.assertLess(begin.index("Title?CheckpointUnavailable"),begin.index("CreateOpening()"))
        self.assertNotIn("DeleteGameInSlot",mission)
    def test_practice_slot_through_transfer(self):
        slots=(SRC/"Public/MGCheckpointSlots.h").read_text(encoding="utf-8")
        self.assertIn("GrayFoxPracticeV1",slots)
        self.assertIn("GrayFoxSliceV1",slots)
        mission=read("MGGrayFoxMission.cpp")
        self.assertIn("SaveSlot=CheckpointSlots::Name(Practice)",mission)
        self.assertIn("YardOnly?FromRescue?RescuePractice",mission)
        freight=read("FreightMode.cpp")
        self.assertIn("ReturnFrom047?RescuePractice",freight)
        self.assertNotIn('TEXT("GrayFoxSliceV1")',freight)
        self.assertIn("SaveGameToSlot(Save,SaveSlot,0)",read("MGOpeningCampaign.cpp"))
    def test_game_over_routes(self):
        confirm=read("MGPlayerCharacter.cpp").split("void AMGPlayerCharacter::ConfirmGameOver()",1)[1].split("bool AMGPlayerCharacter::IsCombatAlertActive",1)[0]
        self.assertIn('Failure::Choice::Exit?TEXT("Title")',confirm)
        self.assertIn('TEXT("CampaignRetry")',confirm)
        self.assertNotIn("DeleteGameInSlot",confirm)
if __name__=="__main__":unittest.main()
