"""Source-only checks: optional radio must preserve agency and prison progression."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "unreal/MGRemaster/Source/MGRemaster/Private"
PLAYER = (SOURCE / "MGPlayerCharacter.cpp").read_text(encoding="utf-8")
MISSION = (SOURCE / "MGGrayFoxMission.cpp").read_text(encoding="utf-8")
HUD = (SOURCE / "MGPrototypeHUD.cpp").read_text(encoding="utf-8")

class OptionalTransceiverContract(unittest.TestCase):
    def test_transceiver_not_confiscated_or_mission_gated(self):
        body = PLAYER.split("void AMGPlayerCharacter::ToggleCodec()", 1)[1].split(
            "void AMGPlayerCharacter::CycleGraphicsQuality()", 1)[0]
        self.assertNotIn("SetGamePaused", body)
        self.assertNotIn("MG_FOX_RESCUED", body)
        self.assertNotIn("IsConfiscated", body)
        self.assertIn("bCodecOpen = true;", body)

    def test_radio_contact_is_optional(self):
        body = MISSION.split("bool AMGGrayFoxMission::HasIncomingTransceiverPrompt()", 1)[1].split(
            "FString AMGGrayFoxMission::GetMissionLogText()", 1)[0] if (
                "FString AMGGrayFoxMission::GetMissionLogText()" in MISSION.split(
                "bool AMGGrayFoxMission::HasIncomingTransceiverPrompt()", 1)[1]) else MISSION.split(
                "bool AMGGrayFoxMission::HasIncomingTransceiverPrompt()", 1)[1]
        self.assertIn("GetHintLevel() >= 1", body)
        self.assertIn("bUnderAlert", body)
        self.assertIn("GetTransceiverDialogue", MISSION)

    def test_schneider_does_not_know_prison_plan(self):
        self.assertIn("I never saw", MISSION)
        self.assertIn("the prison plans", MISSION)
        self.assertIn("BIG BOSS:", MISSION)

    def test_hud_renders_transcript_not_a_control_lock(self):
        self.assertIn("Transcript.ParseIntoArrayLines", HUD)
        self.assertIn("MOVE: CONTINUE", HUD)
        self.assertIn("HasIncomingRadioOffer()", HUD)
        self.assertIn("Mission->HasIncomingTransceiverPrompt()", PLAYER)
        self.assertIn("ReadSecurityPresentation().Threat==0", PLAYER)
        self.assertIn("RadioOffer.Answer", PLAYER)

    def test_call_is_snapshotted_and_late_scope_is_local(self):
        self.assertIn("ReceiveCodecTranscript();", PLAYER)
        self.assertIn("CodecTranscript.Empty();", PLAYER)
        self.assertIn("Player->GetCodecTranscript()", HUD)
        self.assertNotIn("Mission->GetTransceiverDialogue(Channel)", HUD)
        for field, namespace in (("flooded","Flooded"),("duck","Duck"),("tx","TX55"),("escape","EscapeRehearsal")):
            self.assertIn("E."+field+"=LateFloor&&"+namespace+"::Local(P.X,P.Y,P.Z)", MISSION)
        self.assertIn("E.duckReleased=Duck::Has(DuckProgress,Duck::RescueA)&&Duck::Has(DuckProgress,Duck::RescueB)", MISSION)

    def test_optional_packing_aside_preserves_advice(self):
        body=MISSION.split("FString AMGGrayFoxMission::GetOptionalTransceiverAside",1)[1]
        for token in ("Channel==0&&Player->IsCodecOpen()", "bOpeningActive",
                      "PackingLocal(P.X,P.Y,P.Z)", "bCardboardOwned",
                      'IsItemEquipped(TEXT("CARDBOARD_BOX"))',
                      "ReadSecurityPresentation().Threat==0", "DialogueTimeRemaining<=0.f"):
            self.assertIn(token,body)
        for token in ("SaveProgress(", "SetGamePaused(", "RecordMissionEvent(", "NotifyFeedback("):
            self.assertNotIn(token,body)
        snapshot=PLAYER.split("void AMGPlayerCharacter::ReceiveCodecTranscript()",1)[1].split(
            "void AMGPlayerCharacter::CycleGraphicsQuality()",1)[0]
        self.assertLess(snapshot.index("GetTransceiverDialogue"),snapshot.index("GetOptionalTransceiverAside"))
        self.assertIn("AdviceLines.Num()+AsideLines.Num()<=8",snapshot)
        bell=(SOURCE/"MGBellHouse.cpp").read_text(encoding="utf-8")
        self.assertIn('TEXT("EMPTY BOXES ONLY")',bell)

    def test_early_objective_does_not_spoil_puzzle(self):
        self.assertIn("Search your cell for a way out.", MISSION)
        self.assertNotIn("Find a weakness in the cell wall.", MISSION)

if __name__ == "__main__":
    unittest.main()
