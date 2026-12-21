"""Source-level checks for the cinematic map, manual calls and works cue assets."""
import csv
import json
from pathlib import Path
import re
import unittest
from unittest.mock import patch

from generate_surveillance_audio import CUES
import validate_cutscene_register as register

ROOT = Path(__file__).resolve().parents[1]
MODULE = ROOT / "unreal/MGRemaster/Source/MGRemaster"


class CampaignPresentation(unittest.TestCase):
    def test_generated_map_and_dialogue_are_current(self):
        generated, _ = register.validate()
        for path, text in generated.items():
            with self.subTest(path=path):
                self.assertEqual(path.read_text(encoding="utf-8"), text)

    def test_marker_in_different_method_is_rejected(self):
        hook = dict(file="Example.cpp", symbol="Tick", marker="ShowCue()")
        with patch.object(register, "source", return_value=(
                "void A::Tick(){Move();}\nvoid A::Other(){ShowCue();}\n")):
            with self.assertRaisesRegex(ValueError, "missing"):
                register.hook_link(hook)

    def test_unplaced_scene_cannot_claim_an_event(self):
        read = register.load
        bindings = read("cutscene_bindings")
        unplaced = next(h for h in bindings.values() if h["evidence"] == "unbound")
        unplaced["hooks"] = [dict(file="Example.cpp", symbol="Tick", marker="Move()")]
        with patch.object(register, "load", side_effect=lambda name:
                          bindings if name == "cutscene_bindings" else read(name)):
            with self.assertRaises(ValueError):
                register.validate()

    def test_manual_calls_match_both_channels(self):
        path = MODULE / "Public/MGCodecExpansion.h"
        records = path.read_text(encoding="utf-8").split("Record Records[]={", 1)[1].split("};", 1)[0]
        expected = {}
        for row in re.findall(r'\{([^{}]+)\}', records):
            key, local, hq = json.loads("[" + row + "]")
            if key:
                expected[key + ".sch"] = ("Schneider", "120.79", local)
                silent=key in {"final.silent","final.escape"}
                if silent:
                    self.assertEqual(hq,"[No response from HQ.]")
                else:
                    self.assertTrue(hq.startswith("BIG BOSS:"),key)
                expected[key + ".hq"] = ("System (unvoiced)" if silent else "Big Boss", "120.85", hq)
        with (ROOT / "data/codec_expansion.csv").open(encoding="utf-8", newline="") as f:
            rows = list(csv.DictReader(f))
        self.assertEqual(len(rows), len(expected))
        self.assertEqual({row["ID"]: (row["Speaker"], row["Channel"], row["Dialogue"])
                          for row in rows}, expected)
        self.assertTrue(all(ROOT / row["Source"] == path for row in rows))

    def test_shared_callsign_does_not_spoil_the_fortress_identity(self):
        scenes={s["id"]:s for s in register.load("cutscene_register")["scenes"]}
        for key in ("cin.01.insertion","cin.14.false_order","cin.17.final_order","cin.17.confront"):
            scene=scenes[key]
            self.assertIn("CHAR-003" if key=="cin.17.confront" else "CHAR-002",scene["notes"])
            self.assertIn("Big Boss",[line["speaker"] for line in scene["dialogue"]])
        for text in [json.dumps(s["dialogue"]) for s in scenes.values()] + [
                (ROOT/"data/codec_expansion.csv").read_text(encoding="utf-8"),
                (MODULE/"Private/MGEscapeRehearsal.cpp").read_text(encoding="utf-8"),
                (MODULE/"Private/MGPrototypeHUD.cpp").read_text(encoding="utf-8")]:
            self.assertNotRegex(text,r"(?i)\b(?:venom|naked) snake\b")
        self.assertIn('TEXT("BIG BOSS")',(MODULE/"Private/MGPrototypeHUD.cpp").read_text(encoding="utf-8"))

    def test_campaign_separates_required_passages_from_practice(self):
        src=MODULE/"Private"
        for name,label in [("MGFloodedSector","DETENTION / EAST"),("MGTX55Survey","SERVICE PASSAGE / EAST"),
                           ("MGGrayFoxMission","BUILDING 3 / EAST SERVICE PASSAGE"),
                           ("MGGrayFoxMission","BUILDING 3 / DETENTION")]:
            self.assertIn('UsesAuthoredLateCards()?TEXT("'+label+'"):',(src/(name+".cpp")).read_text(encoding="utf-8"))
        hud=(src/"MGPrototypeHUD.cpp").read_text(encoding="utf-8")
        for label in ("BLOODY BRAD / ACCESS 07","COWARD DUCK / ACCESS 08","TX-55 / DEVELOPMENT GALLERY"):
            self.assertIn('Mission->IsFinalCampaignArea()?TEXT("'+label+'"):',hud)
        mission=(src/"MGGrayFoxMission.cpp").read_text(encoding="utf-8")
        self.assertIn("CodecExpansion::Reply(Context,Channel==0,E.txCampaign&&E.lateRequest)",mission)
        self.assertIn("E.scientistMet=UsesAuthoredLateCards()&&LateContact::Has(LateContacts,LateContact::Request)",mission)
        for card in (7,8):
            self.assertIn("const FString Hint=LateAccessHint("+str(card)+")",mission)

    def test_machine_audio_has_both_a_generator_and_a_package(self):
        source = (MODULE / "Private/MGB2Drainage.cpp").read_text(encoding="utf-8")
        used = set(re.findall(r'TEXT\("(works_\w+)"\)', source))
        manifest = json.loads((ROOT / "unreal/MGRemaster/Content/ContentManifest.json").read_text(encoding="utf-8"))
        packages = {r["package"] for r in manifest["required"]
                    if r["type"] == "SoundWave" and r["module"] == "mission_audio"}
        self.assertEqual(len(used), 4)
        self.assertTrue(used <= set(CUES))
        self.assertTrue({"/Game/Feedback/" + key for key in used} <= packages)

    def test_score_yields_to_existing_encounter_warnings(self):
        mission=(MODULE/"Private/MGGrayFoxMission.cpp").read_text(encoding="utf-8")
        priority=mission.split("bool AMGGrayFoxMission::HasEncounterPresentationPriority(",1)[1]
        for token in ("IsAnnexBossActive()", "IsTankEngaged()", "GetHind()->IsEngaged()",
                      "IsBradActive()", "ThermalCycle.Enabled&&FireSector::InApproach",
                      "DuckTrial.Active&&Duck::Local",
                      "EscapeRun.At==EscapeRehearsal::State::Running&&EscapeRehearsal::Local"):
            self.assertIn(token,priority)
        player=(MODULE/"Private/MGPlayerCharacter.cpp").read_text(encoding="utf-8")
        score=player.split("void AMGPlayerCharacter::TickAtmosphere(",1)[1].split(
            "bool AMGPlayerCharacter::IsCombatAlertActive()",1)[0]
        self.assertLess(score.index("HasEncounterPresentationPriority(GetActorLocation())"),
                        score.index("Atmosphere.Step"))
        self.assertIn("StopAtmosphere();return;",score)


    def test_coastal_lookdev_uses_existing_visual_batch_not_perception(self):
        foundry=(MODULE/"Private/MGFoundry.cpp").read_text(encoding="utf-8")
        exterior=(MODULE/"Private/MGOpeningExterior.cpp").read_text(encoding="utf-8")
        self.assertIn('Batch.bCoastalLookdev=true;',foundry)
        self.assertIn('M_CoastalSurface.M_CoastalSurface',foundry)
        self.assertIn('Group->SetCollisionEnabled(ECollisionEnabled::NoCollision)',foundry)
        self.assertIn('Group->SetCanEverAffectNavigation(false)',foundry)
        self.assertIn('CoastalLookdev::Lights',exterior)
        self.assertIn('SpawnActor<AMGGuardActor>(FVector(-10150,270,-11)',exterior)
        manifest=json.loads((ROOT/"unreal/MGRemaster/Content/ContentManifest.json").read_text())
        self.assertIn({"package":"/Game/Foundry/M_CoastalSurface","type":"MaterialInterface",
                       "extension":".uasset","module":"surface"},manifest["required"])
        material=(ROOT/"tools/build_field_material.py").read_text()
        for prop in ("MP_BASE_COLOR","MP_ROUGHNESS","MP_METALLIC","MP_EMISSIVE_COLOR"):
            self.assertIn(prop,material)
        self.assertIn("Preserving existing",material)

    def test_b1_visual_state_uses_existing_interlocks_and_commit(self):
        foundry=(MODULE/"Private/MGFoundry.cpp").read_text(encoding="utf-8")
        for tag in ("OpeningFloor","LiftPlatform","ServiceShutter"):
            block=foundry.split('}else if(Tag==TEXT("'+tag+'")){',1)[1]
            self.assertIn("Batch.bB1Lookdev=true;",block[:120])
        bell=(MODULE/"Private/MGBellHouse.cpp").read_text(encoding="utf-8")
        refresh=bell.split("void AMGGrayFoxMission::RefreshBellHouse()",1)[1].split("void AMGGrayFoxMission::TickServiceCar",1)[0]
        self.assertIn("B1Lookdev::ReadLanding(ServiceCar,Top,Ready)",refresh)
        self.assertIn("UpdateLanding(LowerLandingLamp,false);UpdateLanding(UpperLandingLamp,true)",refresh)
        vent=(MODULE/"Private/MGOpeningVentilation.cpp").read_text(encoding="utf-8")
        self.assertIn("B1Lookdev::GasColour(Has(OpeningProgress,VentOff))",vent)
        action=vent.split("bool AMGGrayFoxMission::InteractVentilation",1)[1]
        self.assertLess(action.index("Result!=InventoryRules::AwardResult::Committed"),action.index("RefreshOpeningVentilation()"))

    def test_first_act_lookdev_preserves_real_state_owners(self):
        foundry=(MODULE/"Private/MGFoundry.cpp").read_text(encoding="utf-8")
        for token in ("Sector::Prison","Sector::Tideworks","Sector::Security","FirstActLookdev::Tune"):
            self.assertIn(token,foundry)
        self.assertIn("Group->SetCollisionEnabled(ECollisionEnabled::NoCollision)",foundry)
        mission=(MODULE/"Private/MGGrayFoxMission.cpp").read_text(encoding="utf-8")
        self.assertIn("FirstActLookdev::CrewLight(bCrewLine)",mission)
        self.assertIn("FirstActLookdev::ExitLight((Flags&MG_FOX_RESCUED)!=0",mission)
        apply=mission.split("bool AMGGrayFoxMission::ApplyAction(",1)[1].split("bool AMGGrayFoxMission::CanReach",1)[0]
        self.assertLess(apply.index("Keycards::Commit"),apply.index("WeakWall->Destroy()"))
        self.assertLess(apply.index("Keycards::Commit"),apply.index("EscapeWall->Destroy()"))
        annex=(MODULE/"Private/MGAnnexCampaign.cpp").read_text(encoding="utf-8")
        self.assertIn("FirstActLookdev::SecurityLights",annex)
        self.assertIn("if(Has(AnnexProgress,Defeated))Remove(AnnexVictoryGate)",annex)
