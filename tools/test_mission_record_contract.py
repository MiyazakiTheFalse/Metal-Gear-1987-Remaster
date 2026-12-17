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
    def test_rehearsal_results_are_not_campaign_completion(self):
        practice=private("MGEscapeRehearsal.cpp")
        finish=practice.rsplit("if(A!=Use::EscapeFinish)",1)[1]
        self.assertLess(finish.index("if(!Saved)"),finish.index("EscapeRun.CommitFinish()"))
        self.assertNotIn("WriteMissionRecord",finish)
        self.assertNotIn("OpenLevel",finish)
        hud=private("MGPrototypeHUD.cpp")
        self.assertIn("Run.ReadResult()",hud)
        self.assertIn("NO CAMPAIGN CLEAR",hud)
        self.assertIn("CLOCK PAUSED",hud)
    def test_campaign_clear_owns_committed_extraction_only(self):
        escape=private("MGEscapeRehearsal.cpp")
        actual=escape.split("const unsigned Next=CampaignEscapeRun.PrepareClear",1)[1].split("if(A!=Use::EscapeStart)",1)[0]
        self.assertLess(actual.index("Keycards::Commit(CampaignClear"),actual.index("CampaignEscapeRun.CommitFinish()"))
        self.assertLess(actual.index("CampaignEscapeRun.CommitFinish()"),actual.index("Player->BeginCampaignClear()"))
        self.assertIn("BeginGameOver(Failure::Reason::EscapeExpired)",escape)
        self.assertIn("if(!SaveProgress(Player)||!CampaignEscapeRun.Begin",escape)
        mission=private("MGGrayFoxMission.cpp")
        self.assertIn("RestoreClear(Save->CampaignClear",mission)
        self.assertIn("if(CampaignClear)Player->BeginCampaignClear()",mission)
        self.assertIn("FINAL CHECKPOINT PRESERVED",private("MGPrototypeHUD.cpp"))
    def test_authored_recovery_and_live_checkpoint_ownership(self):
        mission=private("MGGrayFoxMission.cpp")
        self.assertIn("LateCampaign::ResumeAuthored(Notes",mission)
        save=mission.split("bool AMGGrayFoxMission::SaveProgress(",1)[1]
        self.assertLess(save.index("CheckpointAllowed("),save.index("CreateSaveGameObject"))
        self.assertIn("CampaignEscapeRun.At!=EscapeRehearsal::State::Running&&!FinalFight.Active",mission)
    def test_rescue_failure_consumes_interaction_not_damage(self):
        rescue=private("MGRescueCampaign.cpp")
        self.assertIn("return RescueRank::Outcome(false,Harm).Handled",rescue)
        self.assertLess(rescue.index("if(!Saved)"),rescue.index("Player->SetRescueClass(Rescue.Class());"))
        self.assertLess(rescue.index("if(!Saved)"),rescue.index("P->Destroy()"))
        self.assertIn("ReadSecurityPresentation().Threat>=3",rescue)
        self.assertIn("AMMO CAP",rescue)
        mission=private("MGGrayFoxMission.cpp")
        self.assertIn("ResolvePrisoner(Prisoner,Player,false);return true;",mission)
        prisoner=private("MGRescuePrisoner.cpp")
        self.assertIn("ResolvePrisoner(this,Player,true))return Amount",prisoner)

if __name__=="__main__":unittest.main()
