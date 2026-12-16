"""Check source wiring, not actual save I/O or player-observed behaviour."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]/"unreal/MGRemaster/Source/MGRemaster"
def private(name):return (ROOT/"Private"/name).read_text(encoding="utf-8")
class MissionRecordContract(unittest.TestCase):
    def test_snapshot_writers_and_restore(self):
        for file in ("MGGrayFoxMission.cpp","MGOpeningCampaign.cpp"):
            self.assertIn("Save->WriteMissionRecord(Record)",private(file))
        mission=private("MGGrayFoxMission.cpp")
        self.assertIn("!ForceOpening&&Existing&&(bHasLoadedSave||bOpeningRestored)",mission)
        self.assertIn("Existing->ReadMissionRecord()",mission)
        self.assertIn("Record.FromDeployment=!Practice",mission)
        self.assertIn("RecordPlayer->IsGameOver())return",mission)
        freight=private("FreightMode.cpp")
        self.assertIn("LoadGameFromSlot",freight)
        self.assertNotIn("WriteMissionRecord",freight)
    def test_committed_event_wiring(self):
        player=private("MGPlayerCharacter.cpp")
        self.assertLess(player.index("FireInputState.RecordShot(bSmg)"),player.index("RecordMissionEvent(MissionRecord::Event::SmallArmsShot)"))
        self.assertIn("if(Down)RecordMissionEvent(MissionRecord::Event::Knockout)",player)
        guard=private("MGGuardActor.cpp")
        self.assertIn("RecordSight.Observe(bCombatMemory,Result.sees_player&&AwarenessState==3)",guard)
        self.assertIn("Cast<AMGPlayerCharacter>(DamageCauser)",guard)
        self.assertIn("MissionRecord::Event::GuardDefeat",guard)
        self.assertIn("MissionRecord::Event::Report",guard)
        self.assertIn("if(Raised)Player->RecordMissionEvent(MissionRecord::Event::CameraAlarm)",private("MGSecurityCamera.cpp"))
        self.assertNotIn("MissionRecord::Event::GuardDefeat",guard.split("void AMGGuardActor::SecureForEncounter()",1)[1].split("void AMGGuardActor::TickRestraint",1)[0])
    def test_failure_and_journal_are_not_completion(self):
        hud=private("MGPrototypeHUD.cpp")
        self.assertIn("TRANSMISSION LOST / ATTEMPT RECORD",hud)
        self.assertIn("MissionRecord::JournalSlice",hud)
        self.assertIn("MissionRecord::JournalNext",private("MGPlayerCharacter.cpp"))
        self.assertIn("Equip->IsItemWindowOpen()||Equip->IsWeaponWindowOpen()",hud)
        self.assertIn("J / D-PAD UP: CLOSE",hud)
        self.assertNotIn("RescueIntel.Append(Mission->GetMissionRecordLines())",hud)
        mission=private("MGGrayFoxMission.cpp")
        self.assertIn('TEXT("PARTIAL HISTORY")',mission)
        self.assertIn('TEXT("PRACTICE")',mission)
if __name__=="__main__":unittest.main()
