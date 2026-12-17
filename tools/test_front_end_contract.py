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
    def test_title_depth_is_cosmetic_atomic_and_layered(self):
        hud=read("MGPrototypeHUD.cpp")
        block=hud.split("if(Player->IsTitleScreen())",1)[1].split("if(Player->IsCampaignClearScreen()",1)[0]
        self.assertIn("TitleCoastDepth&&TitleFortressDepth&&TitleSnakeDepth",block)
        self.assertIn("if(Layered||TitleHero)",block)
        self.assertLess(block.index("Plate(TitleCoastDepth"),block.index("Plate(TitleFortressDepth"))
        self.assertLess(block.index("Plate(TitleFortressDepth"),block.index("Plate(TitleSnakeDepth"))
        self.assertIn("ReducedPresentationMotion",block)
        for forbidden in ("SpawnActor","SaveProgress","OpenLevel","SetGamePaused"):
            self.assertNotIn(forbidden,block)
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
        self.assertIn('Failure::Choice::Exit?FString(TEXT("Title"))',confirm)
        self.assertIn('TEXT("CampaignRetry?Difficulty=%d")',confirm)
        self.assertNotIn("DeleteGameInSlot",confirm)
    def test_game_over_reaction_and_record_do_not_delay_recovery(self):
        hud=read("MGPrototypeHUD.cpp").split("if(Player->IsGameOver())",1)[1].split("if(Mission&&Mission->IsOpeningIntro())",1)[0]
        self.assertIn("Failure::Layout",hud)
        self.assertIn("BIG BOSS: Come in, Snake.",hud)
        self.assertIn("TRANSMISSION LOST / ATTEMPT RECORD",hud)
        self.assertIn("L::RecordRows",hud)
        self.assertIn("L::Menu",hud)
        self.assertIn("CONTINUE  /  LAST CHECKPOINT",hud)
        self.assertNotIn("DialogueTimeRemaining",hud)

    def test_equipment_interruptions_never_confirm(self):
        player=read("MGPlayerCharacter.cpp")
        equip=read("MGEquipmentComponent.cpp")
        for kind in ("Weapon","Item"):
            release=player.split("void AMGPlayerCharacter::"+kind+"WindowStop()",1)[1].split("\n}",1)[0]
            self.assertLess(release.index("Result==R::Ignored"),release.index("NotifyFeedback"))
            self.assertIn("Result==R::Confirmed",release)
            opener=equip.split("void UMGEquipmentComponent::Open"+kind+"Window()",1)[1].split("\n}",1)[0]
            self.assertIn("CancelEquipmentWindows()",opener)
        close=player.split("void AMGPlayerCharacter::CloseEquipmentWindows()",1)[1].split("\n}",1)[0]
        self.assertIn("CancelEquipmentWindows()",close)
        self.assertNotIn("CloseItemWindow()",close)
        for name in ("BeginGameOver","ToggleCodec","SetOpeningCinematic"):
            self.assertIn("CloseEquipmentWindows()",player.split("void AMGPlayerCharacter::"+name+"(",1)[1].split("\n}",1)[0])
        finish=equip.split("UMGEquipmentComponent::FinishSelection(",1)[1].split("\n}",1)[0]
        self.assertIn("if(Result==InventoryRules::WindowResult::Confirmed)Equipped=Selection",finish)
    def test_audio_preferences_do_not_change_gameplay_or_visual_offer(self):
        player=read("MGPlayerCharacter.cpp")
        for key in ("ScoreVolume","RadioRingVolume","FeedbackVolume"):
            self.assertIn('GetInt(Section,TEXT("'+key+'")',player)
            self.assertIn('SetInt(Section,TEXT("'+key+'")',player)
        ring=player.split("void AMGPlayerCharacter::TickIncomingRadio(",1)[1].split("void AMGPlayerCharacter::ReceiveCodecTranscript",1)[0]
        self.assertLess(ring.index("RadioOffer.Step"),ring.index("Preferences.RingGain()<=0.f"))
        self.assertIn(".32f*Preferences.RingGain()",ring)
        self.assertIn(".16f*Preferences.ScoreGain()",player)
        feedback=player.split("void AMGPlayerCharacter::NotifyFeedback(",1)[1].split("void AMGPlayerCharacter::NotifyAcquisition",1)[0]
        self.assertLess(feedback.index("SetFeedback"),feedback.index("Preferences.FeedbackGain()<=0.f"))
        self.assertIn("0.65f*Preferences.FeedbackGain()",feedback)
        self.assertIn("HasIncomingRadioOffer()",read("MGPrototypeHUD.cpp"))
    def test_normal_pause_is_separate_from_failure_and_radio(self):
        player=read("MGPlayerCharacter.cpp")
        pause=player.split("void AMGPlayerCharacter::TogglePauseMenu()",1)[1].split("void AMGPlayerCharacter::PauseUp()",1)[0]
        self.assertLess(pause.index("SetGamePaused(this,true)"),pause.index("PauseMenu.Open()"))
        self.assertIn("IsGameOver()||bTitleScreen",pause)
        self.assertIn("bOpeningCinematic||UGameplayStatics::IsGamePaused",pause)
        self.assertIn("CloseEquipmentWindows()",pause)
        self.assertIn("FireInputState.Release()",pause)
        binding=player.split("void AMGPlayerCharacter::SetupPlayerInputComponent",1)[1].split("bool AMGPlayerCharacter::CanUseRoofTransfer",1)[0]
        self.assertIn('BindAction("TitleConfirm",IE_Released,this,&AMGPlayerCharacter::PauseConfirm)',binding)
        self.assertIn("PauseConfirmBinding.bExecuteWhenPaused=true",binding)
        apply=player.split("void AMGPlayerCharacter::ApplyPauseAction(",1)[1]
        self.assertLess(apply.index("SetGamePaused(this,false)"),apply.index("PauseMenu.Close()"))
        self.assertIn('TEXT("Title")',apply)
        for forbidden in ("SaveProgress(", "SaveGameToSlot(", "DeleteGameInSlot("):
            self.assertNotIn(forbidden,apply)
        codec=player.split("void AMGPlayerCharacter::ToggleCodec()",1)[1].split("\n}",1)[0]
        self.assertIn("PauseMenu.Active()",codec)
        hud=read("MGPrototypeHUD.cpp")
        self.assertLess(hud.index("if(Player->IsGameOver())"),hud.index("if(Player->GetPauseFlow().Active())"))
        self.assertIn("Unsaved progress will be lost.",hud)
    def test_paused_preferences_use_shared_model_and_never_resume(self):
        player=read("MGPlayerCharacter.cpp")
        confirm=player.split("void AMGPlayerCharacter::PauseConfirm()",1)[1].split("void AMGPlayerCharacter::ApplyPauseAction",1)[0]
        self.assertIn("!PauseMenu.ReleaseConfirm()",confirm)
        self.assertIn("Preferences.Change(PauseMenu.OptionRow);SavePreferences();return;",confirm)
        self.assertNotIn("SetGamePaused",confirm)
        hud=read("MGPrototypeHUD.cpp")
        self.assertIn("DrawPreferences(Left,PanelW,.42f,S.OptionRow)",hud)
        self.assertIn("DrawPreferences(X,W,.42f,Pause.OptionRow)",hud)
        self.assertEqual(hud.count('TEXT("MUSIC / SCORE")'),1)
    def test_title_score_uses_shared_gain_and_never_blocks_deployment(self):
        player=read("MGPlayerCharacter.cpp")
        title=player.split("void AMGPlayerCharacter::TickTitleTheme()",1)[1]
        self.assertIn("TitleFlow.Committed",title)
        self.assertIn("Preferences.ScoreGain()<=0.f",title)
        self.assertIn("SetVolumeMultiplier(.20f*Preferences.ScoreGain())",title)
        self.assertIn("title_theme.title_theme",title)
        self.assertIn("bTitleThemeUnavailable",title)
        self.assertIn("nullptr,false,true",title)
        confirm=player.split("void AMGPlayerCharacter::TitleConfirm()",1)[1].split("void AMGPlayerCharacter::BeginGameOver",1)[0]
        self.assertLess(confirm.index("StopTitleTheme()"),confirm.index("OpenLevel"))
        end=player.split("void AMGPlayerCharacter::EndPlay(",1)[1].split("void AMGPlayerCharacter::Tick(",1)[0]
        self.assertIn("StopTitleTheme()",end)
    def test_dynamic_title_is_presentation_only_and_motion_is_optional(self):
        player=read("MGPlayerCharacter.cpp")
        self.assertIn('GetBool(Section,TEXT("ReducedPresentationMotion")',player)
        self.assertIn('SetBool(Section,TEXT("ReducedPresentationMotion")',player)
        hud=read("MGPrototypeHUD.cpp")
        title=hud.split("if(Player->IsTitleScreen())",1)[1].split("if(Player->IsGameOver())",1)[0]
        self.assertIn("S.At==FrontEnd::Page::Menu&&VisualPresentation::Wide",title)
        self.assertIn("DrawTitleArt(this",title)
        self.assertIn('outer_heaven_hero.outer_heaven_hero',title)
        self.assertIn('intrude_wordmark.intrude_wordmark',title)
        self.assertIn('bTitleTexturesChecked',title)
        self.assertIn('DrawTexture(TitleHero',title)
        self.assertIn('DrawTexture(TitleWordmark',title)
        self.assertIn("ReducedPresentationMotion",title)
        self.assertIn("VisualPresentation::RowY(I)",title)
        for forbidden in ("SpawnActor(", "SetGamePaused(", "SaveGameToSlot(", "OpenLevel("):
            self.assertNotIn(forbidden,title)
        self.assertIn("VisualPresentation::ThreatAccent(unsigned(MaxThreat)",hud)
        self.assertEqual(hud.count('TEXT("PRESENTATION MOTION")'),1)
    def test_difficulty_persists_and_preferences_are_independent(self):
        player=read("MGPlayerCharacter.cpp")
        mission=read("MGGrayFoxMission.cpp")
        opening=read("MGOpeningCampaign.cpp")
        self.assertIn("NewCampaign?Difficulty=%d",player)
        self.assertIn("Decode(Save->CampaignDifficulty)",mission)
        self.assertIn("CampaignRetry?Difficulty=%d",mission.split("void AMGGrayFoxMission::RestartMission()",1)[1])
        self.assertIn("SetCampaignDifficulty(CampaignDifficulty)",mission)
        for source in (mission,opening):
            self.assertIn("Save->CampaignDifficulty=uint8(CampaignDifficulty)",source)
        self.assertIn("Preferences.PitchScale()",player)
        self.assertIn("GGameUserSettingsIni",player)
        self.assertIn("Profile.Vision",read("MGGuardActor.cpp"))
        self.assertIn("Profile.Hearing",read("MGGuardActor.cpp"))
        self.assertIn("Difficulty::RadarAvailable",read("MGPrototypeHUD.cpp"))
        self.assertIn("GetPreferences().AutomaticHints",mission)
if __name__=="__main__":unittest.main()
