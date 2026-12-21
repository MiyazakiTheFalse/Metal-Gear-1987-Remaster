#include "MGPrototypeHUD.h"
#include "Tideworks.h"
#include "MaintenanceGallery.h"

#include "MGEquipmentComponent.h"
#include "MGGrayFoxMission.h"
#include "MGGuardActor.h"
#include "MGGuardDog.h"
#include "MGShotmaker.h"
#include "MGSecurityCamera.h"
#include "MGCameraPresentation.h"
#include "MGAnnexRules.h"
#include "MGOpeningRules.h"
#include "MGExteriorRules.h"
#include "MGVentilationRules.h"
#include "MGUpperWingRules.h"
#include "MGRoofRules.h"
#include "MGRoofJourneyRules.h"
#include "MGDesertRules.h"
#include "MGTank.h"
#include "MGMachinegunKid.h"
#include "MGHindD.h"
#include "MGFireTrooper.h"
#include "MGPlayerCharacter.h"
#include "MGLateCampaignIntegration.h"
#include "MGVisualPresentationRules.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    const FLinearColor HudGreen(0.60f, 0.89f, 0.68f, 1.f);
    const FLinearColor HudMuted(0.48f, 0.66f, 0.57f, 1.f);
    const FLinearColor HudAmber(0.95f, 0.77f, 0.41f, 1.f);
    const FLinearColor HudRed(0.94f, 0.28f, 0.29f, 1.f);
    const FLinearColor HudPanel(0.018f, 0.060f, 0.061f, 0.90f);

    void DrawBar(AHUD* HUD, float X, float Y, float W, float H, float Pct,
                 const FLinearColor& Foreground)
    {
        HUD->DrawRect(FLinearColor(0.12f, 0.18f, 0.16f, 0.95f), X, Y, W, H);
        HUD->DrawRect(Foreground, X, Y, W * FMath::Clamp(Pct, 0.f, 1.f), H);
    }

    // Original graphic key-art foundation: isolated HUD only, bounded
    // procedural layers, no world actors, texture or mission dependencies.
    void DrawTitleArt(AHUD* HUD,float W,float H,const VisualPresentation::TitleFrame& F)
    {
        const float X=W*.53f,Y=H*.09f,AW=W*.43f,AH=H*.80f;
        auto Rect=[&](FLinearColor C,float A,float B,float RW,float RH){
            HUD->DrawRect(C,X+A*AW,Y+B*AH,RW*AW,RH*AH);
        };
        auto Line=[&](FLinearColor C,float A,float B,float D,float E,float Thick){
            HUD->DrawLine(X+A*AW,Y+B*AH,X+D*AW,Y+E*AH,C,Thick);
        };
        const FLinearColor Ink(.012f,.027f,.026f,1.f),Hill(.036f,.073f,.071f,1.f),Steel(.055f,.098f,.094f,1.f);
        // Restrained sky bands and atmospheric parallax. No time-dependent
        // labels or gameplay information are authored by these layers.
        for(int I=0;I<24;++I){
            const float T=float(I)/23.f;
            Rect(FLinearColor(.022f+.075f*T,.049f+.105f*T,.065f+.091f*T,1.f),0,float(I)/24.f,1,1.f/24.f+.0001f);
        }
        for(int I=0;I<32;++I){
            const float A=float(I)/32.f;
            const float Ridge=.48f+.065f*FMath::Sin(A*13.f+F.Drift*.25f)+.035f*FMath::Cos(A*31.f);
            Rect(Hill,A,Ridge,1.f/32.f+.0001f,1.f-Ridge);
            const float Front=.67f+.045f*FMath::Sin(A*17.f-F.Drift*.35f)+.024f*FMath::Cos(A*45.f);
            Rect(Ink,A,Front,1.f/32.f+.0001f,1.f-Front);
        }
        // Industrial skyline: stepped fortress silhouette, watchtower,
        // antenna and restrained window lights. Artistic, not a map.
        Rect(Steel,.31f,.51f,.53f,.22f);Rect(Ink,.34f,.48f,.19f,.25f);
        Rect(Steel,.55f,.42f,.22f,.31f);Rect(Ink,.59f,.37f,.14f,.36f);
        Rect(Ink,.78f,.46f,.12f,.27f);Rect(Ink,.16f,.55f,.15f,.18f);
        Rect(Ink,.64f,.27f,.045f,.10f);
        Line(Ink,.662f,.27f,.662f,.15f,2.f);
        Line(Ink,.61f,.19f,.71f,.19f,1.5f);
        const FLinearColor Window(.44f,.31f,.14f,1.f);
        for(int I=0;I<7;++I)Rect(Window,.35f+I*.07f,.58f,.012f,.009f);
        // Soft, narrow sweep represented by graduated lines, not a bright
        // flash. Entirely inside the decorative art region.
        for(int I=0;I<9;++I){
            const float Target=.09f+.76f*F.Sweep+(I-4)*.009f;
            Line(FLinearColor(.36f,.43f,.29f,.018f+.007f*(4-FMath::Abs(I-4))),.662f,.31f,Target,.76f,2.f);
        }
        for(int I=0;I<5;++I){
            const float B=.57f+I*.052f+F.Haze*.012f;
            Rect(FLinearColor(.23f,.29f,.23f,.045f+F.Glow*.025f),.03f,B,.94f,.023f);
        }
        // Foreground coastal rail and framing: stronger near silhouette.
        Rect(Ink,0,.81f,1,.19f);
        Line(Steel,0,.82f,1,.74f,3.f);
        for(int I=0;I<6;++I){const float A=.05f+I*.18f;Line(Ink,A,.79f-A*.065f,A,.94f,4.f);}
        const FLinearColor Rule(.25f,.35f,.30f,.75f);
        Line(Rule,0,0,.17f,0,1.f);Line(Rule,0,0,0,.10f,1.f);
        Line(Rule,1,1,.83f,1,1.f);Line(Rule,1,1,1,.90f,1.f);
    }

    FString SlotLabel(const TArray<FMGEquipmentEntry>& Entries, int32 Index)
    {
        if (!Entries.IsValidIndex(Index)) return TEXT("NONE");
        return Entries[Index].Label;
    }
}

void AMGPrototypeHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    const AMGPlayerCharacter* Player = Cast<AMGPlayerCharacter>(GetOwningPawn());
    if (!Player) return;

    const AMGGrayFoxMission* Mission = Cast<AMGGrayFoxMission>(
        UGameplayStatics::GetActorOfClass(this, AMGGrayFoxMission::StaticClass()));
    const float Width = Canvas->ClipX;
    const float Height = Canvas->ClipY;
    const float Margin = FMath::Clamp(Width * 0.018f, 12.f, 28.f);
    const float UiScale = FMath::Clamp(Height / 900.f, 0.76f, 1.20f);
    const UMGEquipmentComponent* Equip = Player->GetEquipment();

    // One preference panel and one configuration model for title and pause.
    auto DrawPreferences=[&](float Left,float PanelWidth,float Top,int SelectedRow){
        const float X=Left+18.f*UiScale;
        const auto& P=Player->GetPreferences();
        const TCHAR* Sens[]={TEXT("LOW"),TEXT("NORMAL"),TEXT("HIGH")};
        const TCHAR* Vol[]={TEXT("MUTE"),TEXT("25%"),TEXT("50%"),TEXT("75%"),TEXT("100%")};
        const TCHAR* Names[]={TEXT("CAMERA SENSITIVITY"),TEXT("INVERT VERTICAL LOOK"),TEXT("INCOMING HINT PROMPTS"),TEXT("RADAR ASSIST"),TEXT("MUSIC / SCORE"),TEXT("INCOMING RADIO RING"),TEXT("INTERFACE / ACTION CUES"),TEXT("PRESENTATION MOTION")};
        const TCHAR* Values[]={Sens[P.Sensitivity],P.InvertY?TEXT("ON"):TEXT("OFF"),P.AutomaticHints?TEXT("ON"):TEXT("OFF"),P.RadarAssist?TEXT("ON"):TEXT("OFF"),Vol[Difficulty::AudioLevel(P.ScoreVolume)],Vol[Difficulty::AudioLevel(P.RadioRingVolume)],Vol[Difficulty::AudioLevel(P.FeedbackVolume)],P.ReducedPresentationMotion?TEXT("REDUCED"):TEXT("FULL")};
        static_assert(UE_ARRAY_COUNT(Names)==Difficulty::OptionCount&&UE_ARRAY_COUNT(Values)==Difficulty::OptionCount);
        DrawText(TEXT("OPERATOR PREFERENCES"),HudGreen,X,Height*(Top-.055f),nullptr,.95f*UiScale,false);
        const float Row=Height*.039f,Inner=PanelWidth-36.f*UiScale;
        auto Fit=[&](const FString& Text,const FLinearColor& Color,float AtX,float AtY,float MaxWidth){
            float Scale=.86f*UiScale,TW=0.f,TH=0.f;
            GetTextSize(Text,TW,TH,nullptr,Scale);
            if(TW>MaxWidth&&TW>0.f)Scale*=MaxWidth/TW;
            if(TH>Row*.65f&&TH>0.f)Scale=FMath::Min(Scale,.86f*UiScale*Row*.65f/TH);
            DrawText(Text,Color,AtX,AtY,nullptr,Scale,false);
        };
        for(int I=0;I<Difficulty::OptionCount;++I){
            const float Y=Height*Top+I*Row;
            if(I==SelectedRow)DrawRect(FLinearColor(.12f,.21f,.17f,1.f),X-6*UiScale,Y,PanelWidth-24*UiScale,Row*.92f);
            Fit(Names[I],I==SelectedRow?HudGreen:HudMuted,X,Y+Row*.13f,Inner*.65f);
            Fit(Values[I],FLinearColor::White,X+Inner*.72f,Y+Row*.13f,Inner*.28f);
        }
    };
    if(Player->IsTitleScreen()){
        const auto& S=Player->GetTitleFlow();
        const bool Hero=S.At==FrontEnd::Page::Menu&&VisualPresentation::Wide(Width,Height);
        const float PanelW=FMath::Min(Hero?Width*.44f:Width-2*Margin,690.f*UiScale);
        const float Left=Hero?Width*.055f:(Width-PanelW)*.5f;
        DrawRect(FLinearColor(.012f,.024f,.025f,1.f),0,0,Width,Height);
        if(!bTitleTexturesChecked){
            bTitleTexturesChecked=true;
            TitleHero=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Title/outer_heaven_hero.outer_heaven_hero"));
            TitleWordmark=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Title/intrude_wordmark.intrude_wordmark"));
            TitleDepthFar=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Title/coast_far_v1.coast_far_v1")); TitleDepthNear=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Title/coast_near_v1.coast_near_v1"));
            if(!TitleDepthFar||!TitleDepthNear){ TitleDepthFar=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Title/outer_heaven_depth_far.outer_heaven_depth_far")); TitleDepthNear=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Title/outer_heaven_depth_near.outer_heaven_depth_near")); }
        }
        const bool Reduced=Player->GetPreferences().ReducedPresentationMotion;
        const auto Frame=VisualPresentation::Sample(GetWorld()?GetWorld()->GetRealTimeSeconds():0.,Reduced);
        if(Hero){
            if(TitleHero||(TitleDepthFar&&TitleDepthNear)){
                const float X=Width*.53f,Y=Height*.09f,W=Width*.43f,H=Height*.80f;
                // Preserve artwork proportions, crop centre instead of stretch.
                const float Aspect=W/H, U=FMath::Min(1.f,Aspect),V=FMath::Min(1.f,1.f/Aspect);
                const bool Depth=TitleDepthFar&&TitleDepthNear;
                if(Depth){
                    const auto Far=VisualPresentation::DepthCrop(Aspect,Frame,false,Reduced);
                    DrawTexture(TitleDepthFar,X,Y,W,H,Far.U,Far.V,Far.W,Far.H,FLinearColor::White,BLEND_Opaque);
                }else DrawTexture(TitleHero,X,Y,W,H,(1.f-U)*.5f,(1.f-V)*.5f,U,V,FLinearColor::White,BLEND_Opaque);
                // Live atmospheric layer above the baked illustration; quiet,
                // local light sweep, no actual patrol or objective information.
                for(int I=0;I<7;++I)
                    DrawLine(X+W*.69f,Y+H*.30f,X+W*(.12f+.73f*Frame.Sweep+(I-3)*.008f),Y+H*.67f,
                        FLinearColor(.41f,.48f,.35f,.018f+.005f*(3-FMath::Abs(I-3))),1.5f*UiScale);
                DrawRect(FLinearColor(.24f,.32f,.27f,.026f+.018f*Frame.Haze),X+W*.04f,Y+H*(.62f+Frame.Drift*.012f),W*.92f,H*.024f);
                if(Depth){
                    const auto Near=VisualPresentation::DepthCrop(Aspect,Frame,true,Reduced);
                    DrawTexture(TitleDepthNear,X,Y,W,H,Near.U,Near.V,Near.W,Near.H,FLinearColor::White,BLEND_Translucent);
                }
                DrawRect(FLinearColor(.29f,.39f,.31f,.75f),X,Y,W*.17f,1.f*UiScale);
                DrawRect(FLinearColor(.29f,.39f,.31f,.75f),X+W*.83f,Y+H,W*.17f,1.f*UiScale);
            }else DrawTitleArt(this,Width,Height,Frame);
        }
        auto TitleLine=[&](const FString& Text,FLinearColor Color,float Y,float Scale){
            Scale*=UiScale;float TW=0.f,TH=0.f;GetTextSize(Text,TW,TH,nullptr,Scale);
            if(TW>PanelW&&TW>0.f)Scale*=PanelW/TW;
            DrawText(Text,Color,Left,Height*Y,nullptr,Scale,false);
        };
        DrawRect(HudAmber,Left,Height*.12f,PanelW*.19f,3.f*UiScale);
        DrawRect(FLinearColor(.19f,.30f,.26f,1.f),Left+PanelW*.20f,Height*.12f,PanelW*.80f,1.f*UiScale);
        TitleLine(TEXT("FOXHOUND  /  1995  /  CLASSIFIED"),HudMuted,.078f,.83f);
        if(TitleWordmark){
            const float WordW=FMath::Min(PanelW,Height*.52f);
            DrawTexture(TitleWordmark,Left,Height*.135f,WordW,WordW*.20f,0.f,0.f,1.f,1.f,FLinearColor::White,BLEND_Translucent);
        }else TitleLine(TEXT("METAL GEAR"),FLinearColor(.89f,.89f,.81f,1.f),.15f,3.25f);
        TitleLine(TEXT("OUTER HEAVEN  /  OPERATION INTRUDE N313"),HudGreen,.26f,.95f);
        if(S.At==FrontEnd::Page::Menu){
            const TCHAR* Labels[]={TEXT("CONTINUE"),TEXT("NEW GAME"),TEXT("RESCUE PRACTICE"),TEXT("MISSION BRIEFING"),TEXT("OPTIONS"),TEXT("EXIT GAME")};
            for(int I=0;I<6;++I){
                const auto Item=FrontEnd::Item(I);const bool Selected=S.Selected==Item,Enabled=S.Enabled(Item);
                const float Y=Height*VisualPresentation::RowY(I),RH=Height*VisualPresentation::RowHeight;
                DrawRect(Selected?FLinearColor(.12f,.21f,.17f,1.f):HudPanel,Left,Y,PanelW,RH);
                if(Selected)DrawRect(HudAmber,Left,Y,3.f*UiScale,RH);
                const float LabelW=PanelW*(Enabled?.90f:.62f);
                float TW=0.f,TH=0.f,Scale=.98f*UiScale;GetTextSize(Labels[I],TW,TH,nullptr,Scale);
                if(TW>LabelW-14.f*UiScale&&TW>0.f)Scale*=FMath::Max(1.f,LabelW-14.f*UiScale)/TW;
                DrawText(Labels[I],!Enabled?FLinearColor(.38f,.44f,.41f,1.f):Selected?FLinearColor::White:HudMuted,Left+12.f*UiScale,Y+RH*.17f,nullptr,Scale,false);
                if(!Enabled){
                    float SW=0.f,SH=0.f,SS=.72f*UiScale;GetTextSize(TEXT("UNAVAILABLE"),SW,SH,nullptr,SS);
                    if(SW>PanelW*.30f&&SW>0.f)SS*=PanelW*.30f/SW;
                    DrawText(TEXT("UNAVAILABLE"),HudAmber,Left+PanelW*.67f,Y+RH*.22f,nullptr,SS,false);
                }
            }
            const TCHAR* Status=S.Save==FrontEnd::Slot::Empty?TEXT("NO CAMPAIGN CHECKPOINT"):S.Save==FrontEnd::Slot::Readable?TEXT("CHECKPOINT FOUND / VALIDATED ON LOAD"):TEXT("CHECKPOINT UNREADABLE / PROTECTED");
            TitleLine(Status,HudMuted,.77f,.82f);
            if(GetWorld()->URL.HasOption(TEXT("BackupFailed")))TitleLine(TEXT("BACKUP FAILED / EXISTING SAVE PRESERVED"),HudAmber,.82f,.85f);
            else if(GetWorld()->URL.HasOption(TEXT("CheckpointUnavailable")))TitleLine(TEXT("CHECKPOINT COULD NOT BE LOADED / NO WRITE"),HudAmber,.82f,.85f);
            TitleLine(TEXT("UP / DOWN OR D-PAD    ENTER / A: SELECT"),HudMuted,.91f,.84f);
        }else{
            DrawRect(HudPanel,Left,Height*.35f,PanelW,Height*.39f);
            const float X=Left+18.f*UiScale;
            if(S.At==FrontEnd::Page::Difficulty){
                DrawText(TEXT("SELECT DIFFICULTY"),HudGreen,X,Height*.38f,nullptr,1.15f*UiScale,false);
                const TCHAR* Names[]={TEXT("EASY"),TEXT("NORMAL"),TEXT("HARD")};
                const TCHAR* Details[]={TEXT("More forgiving patrol perception"),TEXT("Original remake balance"),TEXT("Sharper patrols / radar contacts offline")};
                for(int I=0;I<3;++I){
                    const float Y=Height*.45f+I*54.f*UiScale;
                    const bool Selected=I==int(S.SelectedDifficulty);
                    if(Selected)DrawRect(FLinearColor(.12f,.21f,.17f,1.f),X-6*UiScale,Y-4*UiScale,PanelW-24*UiScale,46*UiScale);
                    DrawText(Names[I],Selected?HudGreen:HudMuted,X,Y,nullptr,1.f*UiScale,false);
                    DrawText(Details[I],FLinearColor::White,X+132*UiScale,Y,nullptr,.86f*UiScale,false);
                }
                DrawText(TEXT("UP / DOWN: SELECT   ENTER / A: CONFIRM"),HudGreen,Left,Height*.81f,nullptr,.9f*UiScale,false);
            }else if(S.At==FrontEnd::Page::Options){
                DrawPreferences(Left,PanelW,.42f,S.OptionRow);
                // World-space warnings and guard audio are deliberately outside these controls.
                DrawText(TEXT("UP / DOWN: SELECT   ENTER / A: CHANGE"),HudGreen,Left,Height*.81f,nullptr,.9f*UiScale,false);
            }else if(S.At==FrontEnd::Page::Briefing){
                DrawText(TEXT("MISSION BRIEFING / INTRUDE N313"),HudGreen,X,Height*.38f,nullptr,1.15f*UiScale,false);
                DrawText(TEXT("OPERATIVE: SOLID SNAKE"),FLinearColor::White,X,Height*.46f,nullptr,1.f*UiScale,false);
                DrawText(TEXT("Infiltrate Outer Heaven. Find the missing operative."),FLinearColor::White,X,Height*.53f,nullptr,.95f*UiScale,false);
                DrawText(TEXT("Observe patrols. Avoid unnecessary contact."),HudMuted,X,Height*.59f,nullptr,.95f*UiScale,false);
                DrawText(TEXT("Recover information and equipment as you advance."),HudMuted,X,Height*.65f,nullptr,.95f*UiScale,false);
                DrawText(S.DeployFromBrief?TEXT("ENTER / A: DEPLOY"):TEXT("ENTER / A: BACK"),HudGreen,Left,Height*.81f,nullptr,1.f*UiScale,false);
            }else{
                DrawText(S.At==FrontEnd::Page::ConfirmNew?TEXT("START A NEW CAMPAIGN?"):TEXT("EXIT GAME?"),HudAmber,X,Height*.41f,nullptr,1.3f*UiScale,false);
                DrawText(S.At==FrontEnd::Page::ConfirmNew?TEXT("Existing checkpoint must be backed up first."):TEXT("Your checkpoint will be preserved."),FLinearColor::White,X,Height*.51f,nullptr,.95f*UiScale,false);
                DrawText(TEXT("ENTER / A: CONFIRM"),HudGreen,Left,Height*.81f,nullptr,1.f*UiScale,false);
            }
            DrawText(TEXT("ESC / B: CANCEL"),HudMuted,Left,Height*.89f,nullptr,.9f*UiScale,false);
        }
        return;
    }
    if(Player->IsCampaignClearScreen()&&Mission&&Mission->IsCampaignCleared()){
        const float W=FMath::Min(Width-2*Margin,760.f*UiScale),X=(Width-W)*.5f;
        DrawRect(FLinearColor(.012f,.023f,.023f,1.f),0,0,Width,Height);
        auto Fit=[&](const FString& Line,const FLinearColor& Color,float Y,float Size){
            float TW=0,TH=0,S=Size*UiScale;GetTextSize(Line,TW,TH,nullptr,S);if(TW>W&&TW>0)S*=W/TW;
            DrawText(Line,Color,X,Height*Y,nullptr,S,false);
        };
        Fit(TEXT("OPERATION INTRUDE N313 / FINAL REPORT"),HudMuted,.07f,.9f);
        DrawRect(HudGreen,X,Height*.125f,W,2.f*UiScale);
        Fit(TEXT("MISSION COMPLETE"),HudGreen,.17f,2.5f);
        Fit(TEXT("TX-55 OFFLINE / OUTER HEAVEN ESCAPED"),FLinearColor::White,.31f,1.f);
        Fit(TEXT("SNAKE: The mission is over. The questions aren't."),HudMuted,.36f,.9f);
        const unsigned Clear=Mission->GetCampaignClear(),Routes=Clear&3u;
        Fit(FString::Printf(TEXT("EXTRACTION / %s / %.1f ACTIVE SECONDS"),Routes==3?TEXT("BOTH ROUTES"):Routes==1?TEXT("NORTH ROUTE"):TEXT("SOUTH ROUTE"),double(Clear>>2)/1000.),HudGreen,.43f,1.f);
        const auto Lines=Mission->GetMissionRecordLines();
        for(int32 I=0;I<FMath::Min(4,Lines.Num());++I)Fit(Lines[I],FLinearColor::White,.50f+.045f*I,.86f);
        Fit(TEXT("CHECKPOINT RECORD / DISCARDED ATTEMPTS EXCLUDED"),HudMuted,.70f,.8f);
        DrawRect(HudPanel,X,Height*.78f,W,Height*.075f);
        Fit(TEXT("ENTER / A   RETURN TO TITLE"),HudGreen,.80f,1.f);
        Fit(TEXT("FINAL CHECKPOINT PRESERVED"),HudMuted,.90f,.8f);
        return;
    }
    if(Player->IsGameOver()){
        const auto& FailureState=Player->GetFailureFlow();
        const float PanelW=FMath::Min(Width-2*Margin,660.f*UiScale);
        const float Left=(Width-PanelW)*.5f;
        DrawRect(FLinearColor(.012f,.016f,.017f,1.f),0,0,Width,Height);
        using L=Failure::Layout;
        auto Line=[&](const FString& Text,const FLinearColor& Color,float X,float Y,float Scale,float MaxWidth,float MaxHeight){
            float W=0.f,H=0.f;GetTextSize(Text,W,H,nullptr,Scale);
            if(W>MaxWidth&&W>0.f)Scale*=MaxWidth/W;
            if(H>MaxHeight&&H>0.f){float TW=0.f,TH=0.f;GetTextSize(Text,TW,TH,nullptr,Scale);if(TH>MaxHeight)Scale*=MaxHeight/TH;}
            DrawText(Text,Color,X,Y,nullptr,Scale,false);
        };
        Line(TEXT("OPERATION INTRUDE N313 / FOXHOUND"),HudMuted,Left,Height*.07f,.95f*UiScale,PanelW,Height*.05f);
        DrawRect(FLinearColor(.17f,.035f,.04f,1.f),Left,Height*.125f,PanelW,3.f*UiScale);
        Line(TEXT("GAME OVER"),HudRed,Left,Height*L::Title,3.2f*UiScale,PanelW,Height*.12f);
        const TCHAR* Cause=FailureState.Cause==Failure::Reason::Life?TEXT("SNAKE DOWN"):
            FailureState.Cause==Failure::Reason::RequiredHostage?TEXT("REQUIRED HOSTAGE LOST"):TEXT("ESCAPE WINDOW CLOSED");
        Line(Cause,FLinearColor::White,Left,Height*L::Cause,1.15f*UiScale,PanelW,Height*.045f);
        // Original caption; no recorded voice or forced wait.
        Line(Mission&&Mission->IsTX55Disabled()?TEXT("SCHNEIDER: Snake? Come in."):FailureState.Cause==Failure::Reason::Life?TEXT("BIG BOSS: Come in, Snake. I've lost your signal."):TEXT("HQ / OPERATION CONTACT LOST"),
             HudGreen,Left,Height*L::Radio,.95f*UiScale,PanelW,Height*.05f);
        if(Mission){
            Line(TEXT("TRANSMISSION LOST / ATTEMPT RECORD"),HudMuted,Left,Height*.395f,.72f*UiScale,PanelW,Height*.027f);
            const auto Lines=Mission->GetMissionRecordLines();
            for(int32 I=0;I<FMath::Min(Lines.Num(),int32(L::RecordRows));++I)
                Line(Lines[I],HudMuted,Left,Height*(L::Record+I*L::RecordStep),.82f*UiScale,PanelW,Height*L::RecordStep*.88f);
        }
        for(int I=0;I<2;++I){
            const bool Selected=(I==0)==(FailureState.Selected==Failure::Choice::Continue);
            const float Y=Height*(L::Menu+I*L::MenuStep),H=Height*L::MenuHeight;
            DrawRect(Selected?FLinearColor(.12f,.18f,.15f,1.f):HudPanel,Left,Y,PanelW,H);
            Line(I==0?TEXT("CONTINUE  /  LAST CHECKPOINT"):TEXT("EXIT  /  RETURN TO TITLE"),Selected?FLinearColor::White:HudMuted,
                Left+12.f*UiScale,Y+H*.16f,1.f*UiScale,FMath::Max(1.f,PanelW-24.f*UiScale),H*.65f);
            if(Selected)DrawRect(HudGreen,Left,Y,4.f*UiScale,H);
        }
        Line(TEXT("UP / DOWN OR D-PAD     ENTER / A: CONFIRM"),HudMuted,Left,Height*L::Controls,.85f*UiScale,PanelW,Height*.05f);
        Line(TEXT("Checkpoint data is preserved."),HudMuted,Left,Height*L::Preserved,.8f*UiScale,PanelW,Height*.05f);
        return;
    }
    if(Player->GetPauseFlow().Active()){
        const auto& Pause=Player->GetPauseFlow();
        const float W=FMath::Min(Width-2*Margin,620.f*UiScale),X=(Width-W)*.5f;
        DrawRect(FLinearColor(.012f,.024f,.025f,.94f),0,0,Width,Height);
        auto Fit=[&](const FString& Text,const FLinearColor& Color,float Y,float Scale){
            Scale*=UiScale;float TW=0.f,TH=0.f;GetTextSize(Text,TW,TH,nullptr,Scale);
            if(TW>W-24.f*UiScale&&TW>0.f)Scale*=(W-24.f*UiScale)/TW;
            DrawText(Text,Color,X+12.f*UiScale,Height*Y,nullptr,Scale,false);
        };
        DrawRect(HudGreen,X,Height*.24f,W,2.f*UiScale);
        Fit(TEXT("OPERATION INTRUDE N313"),HudMuted,.17f,.9f);
        Fit(TEXT("PAUSED"),HudGreen,.28f,2.4f);
        if(Pause.At==FrontEnd::PausePage::Options){
            DrawPreferences(X,W,.42f,Pause.OptionRow);
            Fit(TEXT("UP / DOWN: SELECT   ENTER / A: CHANGE"),HudMuted,.76f,.85f);
        }else if(Pause.At==FrontEnd::PausePage::ConfirmExit){
            Fit(TEXT("RETURN TO TITLE?"),HudAmber,.46f,1.2f);
            Fit(TEXT("Unsaved progress will be lost."),FLinearColor::White,.54f,.95f);
            Fit(TEXT("Your existing checkpoint will be preserved."),HudMuted,.61f,.85f);
            Fit(TEXT("ENTER / A: CONFIRM"),HudGreen,.76f,.9f);
        }else{
            for(int I=0;I<3;++I){
                const float Y=.46f+I*.095f;
                const bool Selected=Pause.Selected==I;
                DrawRect(Selected?FLinearColor(.12f,.21f,.17f,1.f):HudPanel,X,Height*Y,W,Height*.085f);
                if(Selected)DrawRect(HudGreen,X,Height*Y,4.f*UiScale,Height*.085f);
                Fit(I==0?TEXT("RESUME"):I==1?TEXT("OPTIONS"):TEXT("RETURN TO TITLE"),Selected?FLinearColor::White:HudMuted,Y+.018f,1.05f);
            }
            Fit(TEXT("UP / DOWN OR D-PAD  ENTER / A: SELECT"),HudMuted,.76f,.85f);
        }
        Fit(Pause.At==FrontEnd::PausePage::Options?TEXT("ESC / MENU: BACK"):Pause.At==FrontEnd::PausePage::ConfirmExit?TEXT("ESC / MENU: CANCEL"):TEXT("ESC / MENU: RESUME"),HudGreen,.86f,.85f);
        return;
    }
    if(Mission&&Mission->IsOpeningIntro()){
        DrawRect(FLinearColor::Black,0,0,Width,Height*.13f);
        DrawRect(FLinearColor::Black,0,Height*.77f,Width,Height*.23f);
        DrawText(TEXT("OPERATION INTRUDE N313"),HudGreen,Margin,Height*.035f,nullptr,1.35f*UiScale,false);
        DrawText(Mission->GetOpeningIntroText(),FLinearColor::White,Margin,Height*.80f,nullptr,1.05f*UiScale,false);
        DrawText(TEXT("E / X   SKIP"),HudMuted,Margin,Height*.94f,nullptr,.85f*UiScale,false);
        return;
    }
    if(Player->IsBinocularActive()){
        // Optical frame only: no radar contacts, through-wall labels or target marking.
        const float Edge=Height*.12f,Side=Width*.13f;
        DrawRect(FLinearColor::Black,0,0,Width,Edge);
        DrawRect(FLinearColor::Black,0,Height-Edge,Width,Edge);
        DrawRect(FLinearColor::Black,0,Edge,Side,Height-2*Edge);
        DrawRect(FLinearColor::Black,Width-Side,Edge,Side,Height-2*Edge);
        const float X=Width*.5f,Y=Height*.5f;
        DrawLine(X-18*UiScale,Y,X-5*UiScale,Y,FLinearColor::White,1.f);
        DrawLine(X+5*UiScale,Y,X+18*UiScale,Y,FLinearColor::White,1.f);
        DrawText(FString::Printf(TEXT("OPTICAL VIEW / %.0f DEG"),Player->GetOpticalFOV()),HudGreen,Margin,Margin,nullptr,.95f*UiScale,false);
        DrawText(FString::Printf(TEXT("LIFE %.0f / %.0f"),Player->GetHealth(),Player->GetMaxHealth()),FLinearColor::White,Margin,Margin+25*UiScale,nullptr,.8f*UiScale,false);
        DrawText(TEXT("SCROLL / D-PAD L-R: ZOOM   Y: STOW   MOVE: EXIT"),FLinearColor::White,Side,Height-Edge+12*UiScale,nullptr,.8f*UiScale,false);
        return;
    }
    // Safe margins and relative placement matter on 720p and widescreen.
    DrawRect(HudPanel, Margin, Margin, 310.f * UiScale, 98.f * UiScale);
    DrawText(FString::Printf(TEXT("SOLID SNAKE / CLASS %u"),Mission?Mission->GetRescueClass():1u), HudGreen,
             Margin + 12.f * UiScale, Margin + 8.f * UiScale,
             nullptr, 0.91f * UiScale, false);
    DrawText(TEXT("LIFE"), FLinearColor::White,
             Margin + 12.f * UiScale, Margin + 37.f * UiScale,
             nullptr, 0.84f * UiScale, false);
    DrawBar(this, Margin + 65.f * UiScale, Margin + 39.f * UiScale,
            224.f * UiScale, 10.f * UiScale,
            Player->GetHealth() / Player->GetMaxHealth(),
            Player->GetHealth() <= 28.f ? HudRed : HudGreen);
    DrawText(FString::Printf(TEXT("%3.0f / %.0f    %s"),
             Player->GetHealth(),Player->GetMaxHealth(), *(Player->GetPostureText()+(Player->GetVelocity().Size2D()>25.f&&Player->GetFootstepSurface()==StealthFeedback::Surface::Metal?TEXT(" / METAL"):TEXT("")))), HudMuted,
             Margin + 12.f * UiScale, Margin + 62.f * UiScale,
             nullptr, 0.78f * UiScale, false);

    // One presentation read for radar and adaptive audio; no extra knowledge.
    const auto Security=Player->ReadSecurityPresentation();
    const int32 MaxThreat=int32(Security.Threat);
    const float MaxSuspicion=Security.Suspicion,Recovery=Security.Recovery;
    const bool bAttackWarning=Security.Attack;
    const float RadarSize = 170.f * UiScale;
    const float RadarX = Width - Margin - RadarSize;
    const float RadarY = Margin;
    DrawRect(HudPanel, RadarX, RadarY, RadarSize, RadarSize * 0.79f);
    // A small decorative accent follows actual threat, never hides text.
    FLinearColor Accent=MaxThreat>=3?HudRed:MaxThreat>0?HudAmber:HudGreen;
    Accent.A=VisualPresentation::ThreatAccent(unsigned(MaxThreat),GetWorld()?GetWorld()->GetTimeSeconds():0.,Player->GetPreferences().ReducedPresentationMotion);
    DrawRect(Accent,RadarX,RadarY,RadarSize,2.f*UiScale);
    if (MaxThreat >= 2)
    {
        const FLinearColor ThreatColor = MaxThreat >= 3 ? HudRed : HudAmber;
        DrawText(MaxThreat >= 3 ? TEXT("! ALERT") : TEXT("EVASION"), ThreatColor,
                 RadarX + 22.f * UiScale, RadarY + 14.f * UiScale,
                 nullptr, 1.12f * UiScale, false);
        const FString ThreatDetail=bAttackWarning?FString(TEXT("! STRIKE / EVADE")):
            MaxThreat==2&&Recovery>5.f?FString::Printf(TEXT("SEARCH  %02d"),FMath::CeilToInt(Recovery-5.f)):
            FString(MaxThreat==3?TEXT("BREAK CONTACT"):TEXT("RADAR OFFLINE"));
        DrawText(ThreatDetail, bAttackWarning?HudRed:HudMuted,
                 RadarX + 15.f * UiScale, RadarY + 55.f * UiScale,
                 nullptr, 0.74f * UiScale, false);
        DrawBar(this, RadarX + 12.f * UiScale, RadarY + 99.f * UiScale,
                RadarSize - 24.f * UiScale, 8.f * UiScale,
                MaxSuspicion, ThreatColor);
    }
    else if(Player->GetChaffRadarSeconds()>0.f){
        DrawText(TEXT("CHAFF / JAMMED"),HudAmber,RadarX+9*UiScale,RadarY+16*UiScale,nullptr,.85f*UiScale,false);
        DrawText(FString::Printf(TEXT("SIGNAL IN %02d"),FMath::CeilToInt(Player->GetChaffRadarSeconds())),HudMuted,RadarX+9*UiScale,RadarY+55*UiScale,nullptr,.76f*UiScale,false);
        DrawBar(this,RadarX+12*UiScale,RadarY+99*UiScale,RadarSize-24*UiScale,8*UiScale,Player->GetChaffRadarSeconds()/Surveillance::JamTime,HudAmber);
    }
    else if(!Difficulty::RadarAvailable(Player->GetCampaignDifficulty(),Player->GetPreferences().RadarAssist)){
        DrawText(TEXT("RADAR / OFFLINE"),HudMuted,RadarX+8*UiScale,RadarY+14*UiScale,nullptr,.86f*UiScale,false);
        DrawText(MaxThreat==1?TEXT("? CAUTION"):TEXT("OBSERVE DIRECTLY"),MaxThreat==1?HudAmber:HudMuted,RadarX+8*UiScale,RadarY+55*UiScale,nullptr,.73f*UiScale,false);
    }
    else
    {
        const FString RadarLabel=MaxThreat==1?
            (Recovery>0.f?FString::Printf(TEXT("CAUTION  %02d"),FMath::CeilToInt(Recovery)):FString(TEXT("? INVESTIGATING"))):FString(TEXT("RADAR / NORMAL"));
        DrawText(RadarLabel,
                 MaxThreat == 1 ? HudAmber : HudGreen,
                 RadarX + 8.f * UiScale, RadarY + 8.f * UiScale,
                 nullptr, 0.75f * UiScale, false);

        const float X0 = RadarX + 13.f * UiScale;
        const float Y0 = RadarY + 29.f * UiScale;
        const float RW = RadarSize - 26.f * UiScale;
        const float RH = 91.f * UiScale;
        DrawRect(FLinearColor(0.05f, 0.13f, 0.13f, 1.f), X0, Y0, RW, RH);
        // The inset follows the current district. Omit contacts beyond its
        // bounds rather than pinning every distant actor to the right edge.
        const bool OpeningZone=Mission&&Mission->IsOpening();
        const bool Loft=OpeningZone&&BellHouse::Upstairs(Player->GetActorLocation().Z);
        const bool UpperZone=!OpeningZone&&Player->GetActorLocation().X>11420.;
        const bool CourtZone=Mission&&RoofJourney::Has(Mission->GetRoofJourney(),RoofJourney::AtCourt);
        const FVector SurveyAt=Player->GetActorLocation();
        const bool WorksZone=CourtZone&&B2Drain::District(SurveyAt.X,SurveyAt.Y,SurveyAt.Z);
        const bool WorksRoof=WorksZone&&B2Drain::Upstairs(SurveyAt.X,SurveyAt.Y,SurveyAt.Z);
        const bool WorksBelow=WorksZone&&B2Drain::Basement(SurveyAt.X,SurveyAt.Y,SurveyAt.Z);
        const bool WorksSecond=WorksZone&&B2Drain::Second(SurveyAt.X,SurveyAt.Y,SurveyAt.Z);
        const auto WorksFloor=WorksSecond?B2Drain::SecondFloor:WorksBelow?B2Drain::BasementFloor:WorksRoof?B2Drain::RoofFloor:B2Drain::GroundFloor;
        const bool B2Zone=CourtZone&&B2Entry::InArea(SurveyAt.X,SurveyAt.Y,SurveyAt.Z);
        const bool TankZone=CourtZone&&TankGame::InArena(SurveyAt.X,SurveyAt.Y,SurveyAt.Z);
        const bool DesertZone=CourtZone&&Desert::InSector(SurveyAt.X,SurveyAt.Y,SurveyAt.Z);
        const bool RoofZone=UpperZone&&!CourtZone&&Player->GetActorLocation().X>=17750.;
        const bool Security=!OpeningZone&&!UpperZone&&Player->GetActorLocation().X>=5600.;
        const bool Annex=!UpperZone&&!OpeningZone&&Player->GetActorLocation().X>1400.&&!Security;
        const float Left=WorksSecond?float(LateCampaign::RadarLeft(SurveyAt.X)):WorksZone?float(WorksFloor.X-WorksFloor.W/2):B2Zone?float(B2Entry::Start):TankZone?float(TankGame::Start):DesertZone?float(Desert::Start):CourtZone?23000.f:Loft?-8300.f:RoofZone?17750.f:UpperZone?float(UpperWing::MinX):OpeningZone?float(Exterior::MinX):Security?5600.f:Annex?1400.f:-1250.f;
        const bool Landing=Player->GetActorLocation().X>10020.f||(Mission&&Annex3::LandingOpen(Mission->GetAnnexProgress()));
        const float Span=WorksSecond?float(LateCampaign::RadarSpan):WorksZone?float(WorksFloor.W):B2Zone?float(B2Entry::End-B2Entry::Start):TankZone?float(TankGame::End-TankGame::Start):DesertZone?float(Desert::End-Desert::Start):CourtZone?2800.f:Loft?4550.f:RoofZone?float(Roof::End-17750):UpperZone?float(UpperWing::MaxX-UpperWing::MinX):OpeningZone?float(Opening::MaxX-Exterior::MinX):Security?(Landing?5800.f:4400.f):Annex?4200.f:2650.f;
        const float Half=RoofZone?1400.f:Loft?1420.f:UpperZone?1000.f:OpeningZone?float(Opening::Half):Security?1000.f:Annex?1600.f:500.f;
        const float CentreY=RoofZone?400.f:Loft?2300.f:OpeningZone?float(Opening::CentreY):Annex?-360.f:0.f;
        auto Plot=[&](float X,float Y,float W,float D,FLinearColor Color)
        {
            if(WorksSecond){
                const auto Clip=LateCampaign::Clip({X-W*.5,X+W*.5,Y-D*.5,Y+D*.5},
                    {Left,Left+Span,CentreY-Half,CentreY+Half});
                if(!LateCampaign::Visible(Clip))return;
                const float A=float((Clip.Right-Clip.Left)*RW/Span),B=float((Clip.Top-Clip.Bottom)*RH/(2*Half));
                const float PX=float(X0+(Clip.Left-Left)*RW/Span),PY=float(Y0+(Clip.Bottom-CentreY+Half)*RH/(2*Half));
                DrawRect(Color,PX,PY,FMath::Min(FMath::Max(1.f,A),X0+RW-PX),FMath::Min(FMath::Max(1.f,B),Y0+RH-PY));
                return;
            }
            if (X<Left || X>Left+Span || FMath::Abs(Y-CentreY)>Half) return;
            const float A=FMath::Max(1.f,W*RW/Span);
            const float B=FMath::Max(1.f,D*RH/(2*Half));
            DrawRect(Color,X0+(X-Left)*RW/Span-A*.5f,Y0+(Y-CentreY+Half)*RH/(2*Half)-B*.5f,A,B);
        };
        const uint32 State=Mission ? Mission->GetServiceFlags() : 0;
        const uint32 Progress=Mission?Mission->GetAnnexProgress():0;
        if(WorksZone){
            const unsigned Flags=Mission->GetWorksProgress();
            Plot(WorksFloor.X,0,WorksFloor.W,WorksFloor.D,FLinearColor(.15f,.25f,.28f,1.f));
            auto WorksRect=[&](B2Drain::Rect R){Plot(R.X,R.Y,R.W,R.D,HudMuted);};
            if(WorksSecond){
                for(auto R:B2Drain::SecondWalls)WorksRect(R);
                for(auto R:{FireSector::North,FireSector::South})Plot(R.X,R.Y,R.W,R.D,HudMuted);
                if(FireSector::InApproach(SurveyAt.X,SurveyAt.Y,SurveyAt.Z))Plot(FireSector::Vent.X,FireSector::Vent.Y,90,90,HudGreen);
                for(auto R:Flooded::WetZones)Plot(R.X,R.Y,R.W,R.D,FLinearColor(.18f,.38f,.50f,1.f));
            }
            else if(WorksBelow){
                for(auto R:B2Drain::BasementWalls)WorksRect(R);
                if(!B2Drain::Has(Flags,B2Drain::Six)&&SurveyAt.X<36500)
                    Plot(B2Drain::CardSixBox.X,B2Drain::CardSixBox.Y,90,90,HudGreen);
            }else if(WorksRoof){
                for(auto R:B2Drain::RoofWalls)WorksRect(R);
                if(!B2Drain::Has(Flags,B2Drain::Card)&&SurveyAt.X>40600)
                    Plot(B2Drain::Locker.X,B2Drain::Locker.Y,90,90,HudGreen);
            }else{
                for(auto R:B2Drain::GroundWalls)WorksRect(R);
                if(!B2Drain::Has(Flags,B2Drain::Antenna)&&SurveyAt.Y<-260)
                    Plot(B2Drain::RadioBox.X,B2Drain::RadioBox.Y,90,90,HudGreen);
                if(B2Drain::Has(Flags,B2Drain::Card))Plot(B2Drain::ToBasement.X,B2Drain::ToBasement.Y,110,110,HudGreen);
                if(B2Drain::Has(Flags,B2Drain::Six))Plot(B2Drain::ToSecond.X,B2Drain::ToSecond.Y,110,110,HudGreen);
                if(!B2Drain::Has(Flags,B2Drain::Card))WorksRect(B2Drain::Shutter);
                if(Mission->HasWorksMachine()){
                    Plot(float(Mission->GetWorksCycle().X),0,400,340,HudAmber);
                    Plot(B2Drain::Desk.X,B2Drain::Desk.Y,90,90,HudGreen);
                }
            }
            const auto LiftControl=WorksSecond?B2Drain::SecondReturn:WorksBelow?B2Drain::ToFirst:B2Drain::Departure(WorksRoof);
            Plot(LiftControl.X,LiftControl.Y,110,110,HudGreen);
        }else if(B2Zone){
            Plot((B2Entry::Start+B2Entry::End)*.5f,0,B2Entry::End-B2Entry::Start,2000,FLinearColor(.15f,.25f,.28f,1.f));
            Plot(32980,-360,360,35,HudMuted);
            Plot(B2Entry::Gate,-600,48,800,HudMuted);Plot(B2Entry::Gate,600,48,800,HudMuted);
            if(!Mission->IsB2GateOpen())Plot(B2Entry::Gate,0,48,400,HudAmber);
        }else if(TankZone){
            Plot((TankGame::Start+TankGame::End)*.5f,0,TankGame::End-TankGame::Start,2000,FLinearColor(.18f,.19f,.13f,1.f));
            if(const auto* T=Mission->GetTank())if(Mission->GetTankProgress()<TankGame::Goals){
                const auto P=T->GetActorLocation();Plot(P.X,P.Y,350,240,HudAmber);
                if(Equip&&Equip->IsGameMineEquipped())for(unsigned I=0;I<3;++I)
                    Plot(TankGame::Middle,TankGame::LaneY(I),100,100,Mission->GetTankToken()==int32(I)?HudGreen:HudMuted);
            }
        }else if(DesertZone){
            Plot(Desert::Floor.X,0,Desert::Floor.W,Desert::Floor.D,FLinearColor(.18f,.19f,.13f,1.f));
            Plot(27700,-740,3600,440,HudMuted);Plot(27700,740,3600,440,HudMuted);
            Plot(Desert::Lorry.X,-615,90,90,HudGreen);
            if(Equip&&Equip->IsItemEquipped(TEXT("MINE_DETECTOR")))for(unsigned I=0;I<4;++I)
                if(Desert::Visible(I,Mission->GetDesertSpent(),true,SurveyAt.X,SurveyAt.Y,SurveyAt.Z))
                    Plot(Desert::Tiles[I].X,Desert::Tiles[I].Y,130,130,HudAmber);
        }else if(CourtZone){
            for(auto R:RoofJourney::CourtFloors)Plot(R.X,R.Y,R.W,R.D,FLinearColor(.15f,.25f,.28f,1.f));
            Plot(RoofJourney::ReturnPost.X,RoofJourney::ReturnPost.Y,70,70,HudMuted);
            if(!RoofJourney::Has(Mission->GetRoofJourney(),RoofJourney::Card4))Plot(RoofJourney::CardBox.X,RoofJourney::CardBox.Y,70,70,HudGreen);
        }else if(RoofZone){
            const auto S=Mission?Mission->GetUpperProgress():0;
            const auto J=Mission?Mission->GetRoofJourney():0;
            const auto R=RoofJourney::DetectorFloor;Plot(R.X,R.Y,R.W,R.D,FLinearColor(.15f,.25f,.28f,1.f));
            if(!RoofJourney::Has(J,RoofJourney::Detector))Plot(RoofJourney::DetectorBox.X,RoofJourney::DetectorBox.Y,70,70,HudGreen);
            Plot(RoofJourney::Departure.X,RoofJourney::Departure.Y,70,70,HudMuted);
            for(auto R:Roof::Floors)Plot(R.X,R.Y,R.W,R.D,FLinearColor(.15f,.25f,.28f,1.f));
            for(auto R:Roof::Parapets)Plot(R.X,R.Y,R.W,R.D,HudMuted);
            Plot(18400,0,960,680,HudAmber);
            if(!UpperWing::RoofReady(S)){Plot(Roof::BridgeStart,0,48,400,HudAmber);Plot(Roof::BridgeStart,650,48,400,HudAmber);}
            Plot(20050,-700,70,70,HudGreen);
        }else if(UpperZone){
            const auto S=Mission?Mission->GetUpperProgress():0;
            for(const auto& B:UpperWing::Blocks)Plot(B.X,B.Y,B.W,B.D,HudMuted);
            if(!UpperWing::Prepared(S))Plot(14400,0,48,400,HudAmber);
            if(!UpperWing::Has(S,UpperWing::KidDefeated))Plot(16700,0,48,400,HudAmber);
            if(!UpperWing::Has(S,UpperWing::PowerOff))Plot(13400,0,600,680,HudAmber);
            if(!UpperWing::Has(S,UpperWing::Blast))Plot(UpperWing::BlastBox.X,UpperWing::BlastBox.Y,70,70,HudGreen);
            if(!UpperWing::Has(S,UpperWing::Infrared))Plot(UpperWing::IRBox.X,UpperWing::IRBox.Y,70,70,HudGreen);
            if(!UpperWing::Has(S,UpperWing::Parachute)&&UpperWing::Has(S,UpperWing::KidDefeated))Plot(UpperWing::ChuteBox.X,UpperWing::ChuteBox.Y,70,70,HudGreen);
        }else if(OpeningZone){
            const auto S=Mission->GetOpeningProgress();
            auto Structure=[&](const BellHouse::Block& B){Plot(B.X,B.Y,B.W,B.D,HudMuted);};
            auto Closed=[&](const BellHouse::Block& B){Plot(B.X,B.Y,B.W,B.D,HudAmber);};
            for(int X:{BellHouse::SecurityX,BellHouse::TransferX}){
                for(int I=0;I<5;++I)
                    Plot(X,BellHouse::StairStart+100+I*200,340,52,HudMuted);
            }
            const auto Lift=BellHouse::Car;
            Plot(Lift.X,Lift.Y,510,510,FLinearColor(.23f,.36f,.42f,1.f));
            if(!Mission->IsCarOpen(Loft))Closed(Loft?BellHouse::UpperGate:BellHouse::LowerGate);
            if(Loft){
                for(const auto& B:BellHouse::LoftWalls)Structure(B);
                for(const auto& B:BellHouse::GroundWalls)if(B.H>BellHouse::Rise)Structure(B);
                if(!BellHouse::EastOpen(S))Closed(BellHouse::CardGate);
                Plot(BellHouse::Desk.X,BellHouse::Desk.Y,145,145,BellHouse::YardOpen(S)?HudMuted:HudGreen);
            }else{
                for(const auto& B:BellHouse::GroundWalls)Structure(B);
                if(!BellHouse::YardOpen(S))Closed(BellHouse::YardGate);
                for(const auto& B:Opening::Blocks)Structure(B);
                Plot(-10350,-400,1300,1000,FLinearColor(.18f,.38f,.50f,1.f));
                for(const auto& B:Exterior::Blocks)Plot(B.X,B.Y,B.W,B.D,HudMuted);
                for(const auto& B:Ventilation::Blocks)Plot(B.X,B.Y,B.W,B.D,HudMuted);
                if(!Opening::Has(S,Opening::VentOff))Plot(-6200,-1770,1760,860,HudAmber);
                if(!Opening::Has(S,Opening::GasMask))Plot(Ventilation::Mask.X,Ventilation::Mask.Y,80,80,HudGreen);
                if(!Opening::Has(S,Opening::GasRation))Plot(Ventilation::Ration.X,Ventilation::Ration.Y,70,70,HudGreen);
                if(!Opening::Gate1(S))Plot(-7200,0,48,400,HudAmber);
                if(!Opening::Gate2(S))Plot(-5200,0,48,400,HudAmber);
            }
        }else if(Security){
            for(const auto& B:Annex3::Blocks)Plot(B.X,B.Y,B.W,B.D,HudMuted);
            if(!Annex3::Has(Progress,Annex3::Gear))Plot(6800,0,48,400,HudAmber);
            if(!Annex3::Has(Progress,Annex3::Defeated))Plot(8500,0,48,400,HudAmber);
            if(!Annex3::Has(Progress,Annex3::Card))Plot(8950,0,48,400,HudAmber);
            if(!Annex3::Has(Progress,Annex3::Breach))Plot(9400,-600,40,200,HudAmber);
            if(!Annex3::LandingOpen(Progress))Plot(10000,-560,48,400,HudAmber);
            else{
                for(const auto& B:Annex3::LandingBlocks)Plot(B.X,B.Y,B.W,B.D,HudMuted);
                Plot(Annex3::LandingReserve.X,Annex3::LandingReserve.Y,70,70,HudGreen);
                Plot(Annex3::LandingBrief.X,Annex3::LandingBrief.Y,70,70,HudAmber);
            }
        }else{
            for(const auto& R:Tideworks::Blocks)
                if(R.X!=5600&&!Gallery::Replaced(R)&&!(State&R.Gate))Plot(R.X,R.Y,R.W,R.D,R.Gate?HudAmber:HudMuted);
            if(Annex){
                Plot(5600,-700,40,1000,HudMuted);Plot(5600,700,40,1000,HudMuted);
                if(!Mission||!(Mission->GetMissionFlags()&32u))Plot(5600,0,48,400,HudAmber);
            }
        }
        if(Annex){
            for(const auto& B:Gallery::Walls)Plot(B.X,B.Y,B.W,B.D,HudMuted);
            if(!Gallery::West(State))Plot(2680,-1200,280,40,HudAmber);
            if(!Gallery::East(State,Mission&&Mission->HasCrewLine()))Plot(4180,-1200,280,40,HudAmber);
            if(Gallery::West(State)&&Mission&&!Mission->HasCrewLine())
                Plot(Gallery::Desk.X,Gallery::Desk.Y,115,115,HudAmber);
        }
        if (!UpperZone&&!OpeningZone&&!Annex&&!Security)
            for (int X : {-300,470,1400})
                for (int S : {-1,1}) Plot(X,S*322,40,355,HudMuted);
        for (const auto& C : Tideworks::Controls)
            if (!(State&C.Bit)) Plot(C.X,C.Y,95,95,C.Bit?HudAmber:FLinearColor::White);
        auto MarkPoint=[&](const FVector& P,FLinearColor Tint,float Size)
        {
            Plot(P.X,P.Y,Size*UiScale*Span/RW,Size*UiScale*2*Half/RH,Tint);
        };
        for(TActorIterator<AMGSecurityCamera> It(GetWorld());It;++It){
            if(!It->IsLocalTo(Player))continue;
            const FVector P=It->GetActorLocation();
            if(P.X<Left||P.X>Left+Span)continue;
            const FLinearColor Tint=It->IsDisabled()?HudMuted:HudAmber;
            MarkPoint(P,Tint,5.f);
            if(It->IsDisabled())continue;
            const FVector D=It->Direction().GetSafeNormal2D();
            for(int Side:{-1,1}){
                const FVector Ray=D.RotateAngleAxis(Side*Surveillance::HalfCone,FVector::UpVector);
                const double Reach=Surveillance::FieldReach(Surveillance::Cameras[It->Index()],Ray.X,Ray.Y,Progress);
                for(int S=1;S<=6;++S){
                    const double Distance=S*(Surveillance::Range/6.);
                    if(Distance>Reach)break;
                    MarkPoint(P+Ray*Distance,Tint,1.6f);
                }
            }
        }
        MarkPoint(Player->GetActorLocation(), HudGreen, 7.f);
        if(UpperZone&&Mission){const auto* K=Mission->GetMachinegunKid();if(K&&!K->IsDefeated())MarkPoint(K->GetActorLocation(),HudRed,6.f);}
        if(Security&&Mission){const auto* Boss=Mission->GetAnnexBoss();if(Boss&&!Boss->IsDefeated())MarkPoint(Boss->GetActorLocation(),HudRed,6.f);}
        for (TActorIterator<AMGGuardActor> Guard(GetWorld()); Guard; ++Guard)
            if (!Guard->IsIncapacitated())
            {
                if(!SecurityResponse::SameFloor(Guard->GetActorLocation().Z-Player->GetActorLocation().Z))continue;
                if(OpeningZone&&BellHouse::Upstairs(Guard->GetActorLocation().Z)!=Loft)continue;
                const auto StateHere=Guard->GetAwarenessState();
                const FLinearColor Colour=StateHere>=2?HudRed:(StateHere==1?HudAmber:FLinearColor::White);
                MarkPoint(Guard->GetActorLocation(),Colour,5.f);
                MarkPoint(Guard->GetActorLocation()+Guard->GetActorForwardVector()*125.,Colour,2.f);
            }
    }

    // Familiar MGS punctuation, but never an X-ray through solid geometry.
    if(APlayerController* PC=GetOwningPlayerController()){
        FVector View; FRotator Rotation; PC->GetPlayerViewPoint(View,Rotation);
        for(TActorIterator<AMGGuardActor> Guard(GetWorld());Guard;++Guard){
            if(!SecurityResponse::SameFloor(Guard->GetActorLocation().Z-Player->GetActorLocation().Z))continue;
            const auto State=Guard->GetAwarenessState();
            const bool Temporary=Guard->IsTemporarilyDown();
            if((!State&&!Guard->IsResting()&&!Guard->IsReporting()&&!Guard->IsSocialSentry()&&!Temporary)||(Guard->IsIncapacitated()&&!Temporary)||FVector::Dist2D(Guard->GetActorLocation(),Player->GetActorLocation())>1500.f)continue;
            const FVector Head=Guard->GetActorLocation()+FVector(0,0,Temporary?(Guard->IsRising()?40.f:-35.f):100.f);
            FCollisionQueryParams Query(SCENE_QUERY_STAT(MGGuardCue),false,Player);
            Query.AddIgnoredActor(*Guard);
            if(GetWorld()->LineTraceTestByChannel(View,Head,ECC_Visibility,Query))continue;
            FVector2D Screen;
            if(!PC->ProjectWorldLocationToScreen(Head,Screen) ||
                Screen.X<Margin||Screen.X>Width-Margin||Screen.Y<Margin||Screen.Y>Height-Margin)continue;
            const bool Danger=State>=3||Guard->IsWindingUpAttack();
            DrawText(Temporary?(Guard->IsRising()?TEXT("RISING"):TEXT("DOWN")):Guard->IsReporting()?TEXT("CALL"):Guard->IsResting()?TEXT("Zz"):Danger?TEXT("!"):Guard->IsRespondingToCall()?TEXT("CHECK"):State?TEXT("?"):TEXT("CHECK"),Danger?HudRed:HudAmber,
                Screen.X-7.f*UiScale,Screen.Y-22.f*UiScale,nullptr,1.5f*UiScale,false);
        }
    }

    if(APlayerController* PC=GetOwningPlayerController()){
        FVector Eye;FRotator Rot;PC->GetPlayerViewPoint(Eye,Rot);
        for(TActorIterator<AMGGuardDog> It(GetWorld());It;++It){
            if(It->IsDown()||FVector::Dist2D(It->GetActorLocation(),Player->GetActorLocation())>1200.)continue;
            const FVector Head=It->GetActorLocation()+FVector(0,0,65);
            FCollisionQueryParams Q(SCENE_QUERY_STAT(MGDogHUD),false,Player);Q.AddIgnoredActor(*It);
            FVector2D Screen;
            if(GetWorld()->LineTraceTestByChannel(Eye,Head,ECC_Visibility,Q)||!PC->ProjectWorldLocationToScreen(Head,Screen)||Screen.X<Margin||Screen.X>Width-Margin||Screen.Y<Margin||Screen.Y>Height-Margin)continue;
            DrawText(It->IsWarning()?TEXT("! DOG"):TEXT("DOG"),It->IsWarning()?HudRed:HudMuted,Screen.X,Screen.Y,nullptr,.8f*UiScale,false);
        }
    }
    if (Mission)
    {
        const float MissionW=FMath::Min(540.f * UiScale, Width - 2.f * Margin);
        DrawRect(HudPanel,Margin,Margin+113.f*UiScale,MissionW,112.f*UiScale);
        // An arrival accent replaces only the existing heading, never objectives,
        // interaction prompts, boss warnings or the player's view.
        const FString Arrival=Mission->GetArrivalTitle();
        const bool ArrivalVisible=!Arrival.IsEmpty()&&!Player->IsCodecOpen()&&!Player->IsMissionLogVisible()&&
            !Player->IsBinocularActive()&&!Player->HasIncomingRadioOffer()&&
            !(Equip&&(Equip->IsItemWindowOpen()||Equip->IsWeaponWindowOpen()))&&MaxThreat==0;
        const FString Heading=ArrivalVisible?FString(TEXT("AREA / "))+Arrival:
            FString::Printf(TEXT("MISSION / %s"),*Mission->GetPhaseText());
        float HeadW=0.f,HeadH=0.f,HeadScale=(ArrivalVisible?.85f:.75f)*UiScale;
        GetTextSize(Heading,HeadW,HeadH,nullptr,HeadScale);
        if(HeadW>MissionW-24.f*UiScale&&HeadW>0.f)HeadScale*=(MissionW-24.f*UiScale)/HeadW;
        if(ArrivalVisible)DrawRect(HudGreen,Margin,Margin+113.f*UiScale,3.f*UiScale,24.f*UiScale);
        DrawText(Heading,ArrivalVisible?FLinearColor::White:HudGreen,Margin+12.f*UiScale,
            Margin+120.f*UiScale,nullptr,HeadScale,false);
        const FString Order=Mission->GetCommandOrderText();
        // Orders share a stable channel label from the beginning. Local facts
        // retain a separate line and cannot be rewritten by the command voice.
        if(!Order.IsEmpty())
            DrawText(FString(TEXT("HQ / "))+Order,HudMuted,Margin+12.f*UiScale,Margin+140.f*UiScale,nullptr,.76f*UiScale,false);
        DrawText(Mission->GetObjectiveText(), FLinearColor::White,
                 Margin + 12.f * UiScale, Margin + (Order.IsEmpty()?149.f:160.f) * UiScale,
                 nullptr, 0.84f * UiScale, false);
        const FString Action = Player->IsCodecOpen() ? FString() : Mission->InteractionPrompt(Player);
        const FString Hint = Action.IsEmpty() ? Mission->GetPacingHint() : Action;
        if (!Hint.IsEmpty())
            DrawText(Hint, HudAmber, Margin + 12.f * UiScale,
                     Margin + 187.f * UiScale, nullptr, 0.78f * UiScale, false);
        // Never seize the player's camera just to deliver an optional clue.
        if (Player->HasIncomingRadioOffer())
            DrawText(TEXT("INCOMING / SCHNEIDER 120.79   C / START"), HudGreen,
                Margin + 12.f * UiScale, Margin + 210.f * UiScale,
                nullptr, 0.70f * UiScale, false);
        const uint32 Service=Mission->GetServiceFlags();
        if((Service&Tideworks::Intake) && !(Mission->GetMissionFlags()&32u)){
            const FString Routes=FString(Service&Tideworks::Relay?TEXT("I  OPEN"):TEXT("I  Relay"))+
                (Service&Tideworks::Wheel?TEXT("    II  OPEN"):Service&Tideworks::Vent?TEXT("    II  Wheel"):TEXT("    II  Vent"))+
                (Service&Tideworks::Override?TEXT("    III  OPEN"):Service&Tideworks::Tag?TEXT("    III  Tag ready"):TEXT("    III  No tag"));
            DrawRect(HudPanel,Margin,Margin+228.f*UiScale,340.f*UiScale,26.f*UiScale);
            DrawText(Routes,HudGreen,Margin+12.f*UiScale,Margin+233.f*UiScale,nullptr,.76f*UiScale,false);
        }
        if (Player->IsMissionLogVisible() && !Player->IsCodecOpen()
            && !(Equip&&(Equip->IsItemWindowOpen()||Equip->IsWeaponWindowOpen())))
        {
            TArray<FString> IntelLines;
            const FString Intel=Mission->GetMissionLogText();
            if(!Intel.IsEmpty())IntelLines.Add(Intel);
            IntelLines.Append(Mission->GetRescueIntelLines());
            IntelLines.Append(Mission->GetLateContactIntelLines());
            const auto RecordLines=Mission->GetMissionRecordLines();
            const auto Page=MissionRecord::JournalSlice(Player->GetMissionLogPage(),unsigned(IntelLines.Num()),unsigned(RecordLines.Num()));
            const auto& Lines=Page.Record?RecordLines:IntelLines;
            const float Row=19.f*UiScale;
            const float PanelHeight=(float(Page.Count)+3.f)*Row+12.f*UiScale;
            const float Top=Height-126.f*UiScale-PanelHeight;
            const float TextX=Margin+12.f*UiScale,TextWidth=Width-2.f*Margin-24.f*UiScale;
            DrawRect(HudPanel,Margin,Top,Width-2.f*Margin,PanelHeight);
            auto JournalLine=[&](const FString& Line,const FLinearColor& Color,float Y){
                float W=0.f,H=0.f,Scale=.78f*UiScale;
                GetTextSize(Line,W,H,nullptr,Scale);
                if(W>TextWidth&&TextWidth>0.f)Scale*=TextWidth/W;
                DrawText(Line,Color,TextX,Y,nullptr,Scale,false);
            };
            JournalLine(FString::Printf(TEXT("FIELD JOURNAL / %s  %u/%u"),Page.Record?TEXT("RECORD"):TEXT("INTEL"),Page.Number,Page.Total),HudGreen,Top+6.f*UiScale);
            JournalLine(Mission->GetRescueStatusText(),HudMuted,Top+6.f*UiScale+Row);
            for(unsigned I=0;I<Page.Count;++I)
                JournalLine(Lines[int32(Page.Start+I)],FLinearColor::White,Top+6.f*UiScale+(float(I)+2.f)*Row);
            JournalLine(Page.Number==Page.Total?TEXT("J / D-PAD UP: CLOSE"):TEXT("J / D-PAD UP: NEXT PAGE"),HudGreen,Top+6.f*UiScale+(float(Page.Count)+2.f)*Row);
        }
        const FString Cue = Mission->GetRecentDialogue();
        if (!Cue.IsEmpty())
        {
            const float SubtitleY = Height - 104.f * UiScale;
            DrawRect(HudPanel, Margin, SubtitleY - 6.f * UiScale,
                     Width - 2.f * Margin, 44.f * UiScale);
            DrawText(Cue, FLinearColor::White, Margin + 15.f * UiScale,
                     SubtitleY, nullptr, 0.92f * UiScale, false);
        }
    }

    if(Mission){
        const FVector Here=Player->GetActorLocation();
        if(B2Drain::Ground(Here.X,Here.Y,Here.Z)&&Here.X<38000&&Mission->HasWorksMachine()){
            const FString Status=Mission->WorksStatus();
            if(!Status.IsEmpty()){
                const float X=Width*.33f,Y=Height*.035f;
                DrawRect(HudPanel,X,Y,Width*.34f,34.f*UiScale);
                DrawText(Status,HudAmber,X+8*UiScale,Y+7*UiScale,nullptr,.79f*UiScale,false);
            }
        }
        if(FireSector::InApproach(Here.X,Here.Y,Here.Z)){
            const auto* Fire=Mission->GetFireTrooper();
            const FString Status=Mission->ThermalStatus();
            if(!Status.IsEmpty()){
                const float X=Width*.33f,Y=Height*.035f;
                DrawRect(HudPanel,X,Y,Width*.34f,34.f*UiScale);
                DrawText(Status,HudAmber,X+8*UiScale,Y+7*UiScale,nullptr,.79f*UiScale,false);
                if(Fire&&Fire->IsEngaged()){
                    DrawRect(HudPanel,X,Y+34.f*UiScale,Width*.34f,60.f*UiScale);
                    DrawText(TEXT("FIRE TROOPER / OPTIONAL TRIAL"),HudAmber,X+8*UiScale,Y+38*UiScale,nullptr,.75f*UiScale,false);
                    DrawBar(this,X+8*UiScale,Y+56*UiScale,Width*.34f-16*UiScale,8*UiScale,Fire->LifeFraction(),HudRed);
                    DrawText(Fire->PhaseText(),FLinearColor::White,X+8*UiScale,Y+70*UiScale,nullptr,.72f*UiScale,false);
                }
            }
        }
        if(Brad::Local(Here.X,Here.Y,Here.Z)&&Mission->IsBradActive()){
            const float X=Width*.27f,Y=Height*.035f;
            DrawRect(HudPanel,X,Y,Width*.46f,68.f*UiScale);
            DrawText(Mission->IsFinalCampaignArea()?TEXT("BLOODY BRAD / ACCESS 07"):TEXT("BLOODY BRAD / OPTIONAL PAIR"),HudAmber,X+8*UiScale,Y+5*UiScale,nullptr,.8f*UiScale,false);
            const unsigned S=Mission->GetBradProgress();
            DrawText(FString::Printf(TEXT("N %u/2     S %u/2"),Brad::Credits(S,0),Brad::Credits(S,1)),FLinearColor::White,X+8*UiScale,Y+23*UiScale,nullptr,.76f*UiScale,false);
            DrawText(Mission->BradStatus(),FLinearColor::White,X+8*UiScale,Y+42*UiScale,nullptr,.72f*UiScale,false);
        }
        if(DesertTwo::Local(Here.X,Here.Y,Here.Z)&&Equip&&Equip->IsItemEquipped(TEXT("COMPASS"))){
            const int Bearing=DesertTwo::Bearing(Player->GetActorRotation().Yaw);
            static const TCHAR* Directions[]={TEXT("E"),TEXT("NE"),TEXT("N"),TEXT("NW"),TEXT("W"),TEXT("SW"),TEXT("S"),TEXT("SE")};
            if(Bearing>=0){
                const float X=Width*.37f,Y=Height*.035f;
                DrawRect(HudPanel,X,Y,Width*.26f,34.f*UiScale);
                DrawText(FString::Printf(TEXT("COMPASS / %s"),Directions[Bearing]),HudGreen,X+8*UiScale,Y+7*UiScale,nullptr,.82f*UiScale,false);
            }
        }
        if(Flooded::Local(Here.X,Here.Y,Here.Z)){
            const float X=Width*.32f,Y=Height*.035f,W=Width*.36f;
            const bool Wet=Mission->IsFloodedWet();
            const float Air=Mission->GetFloodedAir();
            DrawRect(HudPanel,X,Y,W,64.f*UiScale);
            DrawText(Wet?TEXT("FLOODED CROSSING / AIR"):TEXT("DRY REFUGE / AIR FULL"),HudGreen,X+8*UiScale,Y+5*UiScale,nullptr,.8f*UiScale,false);
            DrawBar(this,X+8*UiScale,Y+26*UiScale,W-16*UiScale,8*UiScale,Air,Air<.25f?HudRed:HudGreen);
            DrawText(Wet&&Air<.25f?TEXT("LOW AIR / REACH DRY EDGE"):
                Equip&&Equip->IsItemEquipped(TEXT("OXYGEN"))?TEXT("DIVING AIR EQUIPPED"):TEXT("STANDARD AIR / DRY EDGES OPEN"),
                FLinearColor::White,X+8*UiScale,Y+42*UiScale,nullptr,.72f*UiScale,false);
        }
        if(Duck::Local(Here.X,Here.Y,Here.Z)){
            const float X=Width*.26f,Y=Height*.035f;
            DrawRect(HudPanel,X,Y,Width*.48f,44.f*UiScale);
            DrawText(Mission->IsFinalCampaignArea()?TEXT("COWARD DUCK / ACCESS 08"):TEXT("COWARD DUCK / OPTIONAL RESCUE TRIAL"),HudAmber,X+8*UiScale,Y+4*UiScale,nullptr,.76f*UiScale,false);
            DrawText(Mission->DuckStatus(),FLinearColor::White,X+8*UiScale,Y+23*UiScale,nullptr,.72f*UiScale,false);
        }
        if(TX55::Local(Here.X,Here.Y,Here.Z)){
            const float X=Width*.25f,Y=Height*.035f;
            DrawRect(HudPanel,X,Y,Width*.50f,44.f*UiScale);
            DrawText(Mission->IsFinalCampaignArea()?TEXT("TX-55 / DEVELOPMENT GALLERY"):TEXT("TX-55 / OBSERVATION ONLY"),HudAmber,X+8*UiScale,Y+4*UiScale,nullptr,.8f*UiScale,false);
            DrawText(Mission->TX55Status(),FLinearColor::White,X+8*UiScale,Y+23*UiScale,nullptr,.72f*UiScale,false);
        }
        if(EscapeRehearsal::Local(Here.X,Here.Y,Here.Z)&&Mission->IsFinalCampaignArea()){
            const float X=Width*.24f,Y=Height*.035f,W=Width*.52f;
            const auto& Run=Mission->GetCampaignEscapeRun();const bool Active=Run.At==EscapeRehearsal::State::Running;
            DrawRect(HudPanel,X,Y,W,(Active?64.f:44.f)*UiScale);
            DrawText(Active?TEXT("ESCAPE / EXTRACTION"):Mission->IsFinalConfrontationActive()?TEXT("BIG BOSS"):TEXT("EAST SERVICE PASSAGE"),HudAmber,X+8*UiScale,Y+4*UiScale,nullptr,.8f*UiScale,false);
            const FString Line=Mission->FinalStatus();float TW=0,TH=0,S=.72f*UiScale;GetTextSize(Line,TW,TH,nullptr,S);if(TW>W-16*UiScale&&TW>0)S*= (W-16*UiScale)/TW;
            DrawText(Line,FLinearColor::White,X+8*UiScale,Y+23*UiScale,nullptr,S,false);
            if(Active){const auto P=Run.ReadPressure();const auto Tint=P==EscapeRehearsal::Pressure::Critical?HudRed:P==EscapeRehearsal::Pressure::Urgent?HudAmber:HudGreen;
                DrawBar(this,X+8*UiScale,Y+43*UiScale,W-16*UiScale,4*UiScale,float(Run.Left/EscapeRehearsal::Budget),Tint);
                DrawText(Run.Paused?TEXT("CLOCK PAUSED"):P==EscapeRehearsal::Pressure::Critical?TEXT("CRITICAL TIME"):P==EscapeRehearsal::Pressure::Urgent?TEXT("TIME LOW"):TEXT("CLOCK RUNNING"),Tint,X+8*UiScale,Y+49*UiScale,nullptr,.64f*UiScale,false);}
        }else if(EscapeRehearsal::Local(Here.X,Here.Y,Here.Z)){
            using namespace EscapeRehearsal;
            const auto& Run=Mission->GetEscapePracticeRun();
            const auto Result=Run.ReadResult();
            const bool Active=Run.At==State::Running;
            const float X=Width*.24f,Y=Height*.035f,W=Width*.52f;
            // Reuse the current encounter panel, no modal, new controls or
            // fake mission-clear state. Text and bar derive from the same clock.
            DrawRect(HudPanel,X,Y,W,(Result.Available?86.f:Active?64.f:44.f)*UiScale);
            auto Fit=[&](const FString& Line,const FLinearColor& Color,float Offset,float Scale){
                float TW=0.f,TH=0.f;Scale*=UiScale;GetTextSize(Line,TW,TH,nullptr,Scale);
                if(TW>W-16.f*UiScale&&TW>0.f)Scale*=(W-16.f*UiScale)/TW;
                DrawText(Line,Color,X+8*UiScale,Y+Offset*UiScale,nullptr,Scale,false);
            };
            const auto Urgency=Run.ReadPressure();
            const auto Tint=Urgency==Pressure::Critical?HudRed:Urgency==Pressure::Urgent?HudAmber:HudGreen;
            Fit(Result.Available?TEXT("ESCAPE DRILL / RESULT SAVED"):TEXT("ESCAPE / OPTIONAL PRACTICE"),
                Result.Available?HudGreen:HudAmber,4,.8f);
            if(Result.Available){
                const TCHAR* Route=Result.Routes==3?TEXT("BOTH MARKERS"):Result.Routes==1?TEXT("NORTH MARKER"):TEXT("SOUTH MARKER");
                Fit(FString::Printf(TEXT("%s / %.1f S ACTIVE"),Route,Result.Elapsed),FLinearColor::White,24,.78f);
                Fit(FString::Printf(TEXT("%.1f S REMAINING / NO CAMPAIGN CLEAR"),Result.Remaining),HudMuted,43,.72f);
                Fit(TEXT("RETURN WEST / OPTIONAL RETRY"),HudGreen,63,.72f);
            }else{
                Fit(Mission->EscapeRehearsalStatus(),FLinearColor::White,23,.72f);
                if(Active){
                    DrawBar(this,X+8*UiScale,Y+43*UiScale,W-16*UiScale,4*UiScale,float(Run.Left/Budget),Tint);
                    Fit(Run.Paused?TEXT("CLOCK PAUSED"):Urgency==Pressure::Critical?TEXT("CRITICAL TIME"):Urgency==Pressure::Urgent?TEXT("TIME LOW"):TEXT("CLOCK RUNNING"),Tint,49,.64f);
                }
            }
        }
        if(Mission->IsTankEngaged()){
            const float X=Width*.38f,Y=Height*.035f,W=Width*.24f;
            DrawRect(HudPanel,X,Y,W,44.f*UiScale);
            DrawText(TEXT("TANK / VEHICLE POST"),HudAmber,X+8*UiScale,Y+4*UiScale,nullptr,.8f*UiScale,false);
            for(unsigned I=0;I<TankGame::Goals;++I)DrawRect(I<Mission->GetTankProgress()?HudGreen:HudMuted,X+(8+21*I)*UiScale,Y+25*UiScale,15*UiScale,6*UiScale);
        }
        if(const auto* H=Mission->GetHind();H&&H->IsEngaged()){
            const float X=Width*.32f,Y=Height*.035f,W=Width*.36f;
            DrawRect(HudPanel,X,Y,W,68.f*UiScale);
            DrawText(TEXT("HIND D"),HudAmber,X+10*UiScale,Y+5*UiScale,nullptr,.85f*UiScale,false);
            DrawBar(this,X+10*UiScale,Y+24*UiScale,W-20*UiScale,8*UiScale,H->LifeFraction(),HudRed);
            DrawText(H->PhaseText(),FLinearColor::White,X+10*UiScale,Y+39*UiScale,nullptr,.82f*UiScale,false);
            if(H->IsWarning()&&GetOwningPlayerController()){
                for(int I=0;I<24;++I){
                    const float A=2.f*PI*I/24.f,B=2.f*PI*(I+1)/24.f;
                    FVector2D P,Q;const FVector G=H->Ground();
                    if(GetOwningPlayerController()->ProjectWorldLocationToScreen(G+FVector(FMath::Cos(A)*HindRules::Radius,FMath::Sin(A)*HindRules::Radius,0),P)&&
                       GetOwningPlayerController()->ProjectWorldLocationToScreen(G+FVector(FMath::Cos(B)*HindRules::Radius,FMath::Sin(B)*HindRules::Radius,0),Q))
                        DrawLine(P.X,P.Y,Q.X,Q.Y,HudRed,1.5f);
                }
            }
        }
        if(const auto* K=Mission->GetMachinegunKid();K&&K->IsEngaged()){
            const float X=Width*.32f,Y=Height*.035f,W=Width*.36f;
            const bool Intro=K->ShowRecognition();
            DrawRect(HudPanel,X,Y,W,(Intro?104.f:80.f)*UiScale);
            DrawText(TEXT("MACHINEGUN KID"),HudAmber,X+10*UiScale,Y+5*UiScale,nullptr,.85f*UiScale,false);
            DrawText(FString::Printf(TEXT("COUNTERS %u / 4"),K->CounterCredits()),HudMuted,X+10*UiScale,Y+24*UiScale,nullptr,.72f*UiScale,false);
            DrawText(K->PhaseText(),FLinearColor::White,X+10*UiScale,Y+41*UiScale,nullptr,.76f*UiScale,false);
            if(K->IsSuppressing()){
                // Actual remaining pulse count, not a fake health bar.
                const float Step=(W-20*UiScale)/float(K->BurstTotal());
                for(unsigned I=0;I<K->BurstTotal();++I)
                    DrawRect(I<K->BurstRemaining()?HudRed:HudMuted,X+10*UiScale+I*Step,Y+64*UiScale,Step-3*UiScale,5*UiScale);
            }else if(K->IsPreparing()||K->IsReloading())
                DrawBar(this,X+10*UiScale,Y+64*UiScale,W-20*UiScale,4*UiScale,K->PhaseFraction(),K->IsPreparing()?HudRed:HudGreen);
            if(Intro)DrawText(TEXT("You picked the wrong room."),FLinearColor::White,X+10*UiScale,Y+81*UiScale,nullptr,.76f*UiScale,false);
        }
        if(const auto* Boss=Mission->GetAnnexBoss(); Boss&&Boss->IsEngaged()){
            const float W=FMath::Min(410.f*UiScale,Width-2*Margin), X=(Width-W)*.5f, Y=Margin+10.f*UiScale;
            const bool Intro=Boss->ShowRecognition();
            DrawRect(HudPanel,X,Y,W,(Intro?100.f:74.f)*UiScale);
            DrawText(TEXT("SHOOT GUNNER"),HudAmber,X+10*UiScale,Y+6*UiScale,nullptr,.9f*UiScale,false);
            DrawText(FString::Printf(TEXT("COUNTERS %u / 3"),Boss->CounterCredits()),HudMuted,X+10*UiScale,Y+25*UiScale,nullptr,.76f*UiScale,false);
            DrawText(Boss->PhaseText(),FLinearColor::White,X+10*UiScale,Y+45*UiScale,nullptr,.8f*UiScale,false);
            if(Boss->IsTelegraphing()||Boss->IsRecovering())
                DrawBar(this,X+10*UiScale,Y+65*UiScale,W-20*UiScale,3*UiScale,Boss->PhaseFraction(),Boss->IsTelegraphing()?HudRed:HudGreen);
            if(Intro)DrawText(TEXT("You made it out of the cells."),FLinearColor::White,X+10*UiScale,Y+77*UiScale,nullptr,.76f*UiScale,false);
            if(Boss->IsTelegraphing()){
                // Project the actual locked game-space radius, not a decorative reticle.
                for(int32 I=0;I<24;++I){
                    const float A=2.f*PI*I/24.f,B=2.f*PI*(I+1)/24.f;
                    FVector2D P,Q;
                    const FVector Ground=Boss->GetAimGround();
                    if(GetOwningPlayerController()->ProjectWorldLocationToScreen(Ground+FVector(FMath::Cos(A)*Boss->AttackRadius(),FMath::Sin(A)*Boss->AttackRadius(),0),P)&&
                       GetOwningPlayerController()->ProjectWorldLocationToScreen(Ground+FVector(FMath::Cos(B)*Boss->AttackRadius(),FMath::Sin(B)*Boss->AttackRadius(),0),Q))
                        DrawLine(P.X,P.Y,Q.X,Q.Y,HudRed,1.5f);
                }
                FVector2D Aim;
                if(GetOwningPlayerController()->ProjectWorldLocationToScreen(Boss->GetAimPoint(),Aim))
                    DrawText(TEXT("!"),HudRed,Aim.X-5.f*UiScale,Aim.Y-15.f*UiScale,nullptr,1.5f*UiScale,false);
            }
        }
    }

    // Show actual selected equipment. The inventory lives in the component,
    // and unavailable slots cannot become equipped just because selected.
    if (Equip)
    {
        const float BoxWidth = 230.f * UiScale;
        const float BoxY = Height - 215.f * UiScale;
        DrawRect(HudPanel, Margin, BoxY, BoxWidth, 52.f * UiScale);
        DrawText(TEXT("LB / ITEMS"), HudMuted, Margin + 8.f * UiScale,
                 BoxY + 5.f * UiScale, nullptr, 0.70f * UiScale, false);
        if(!Equip->IsItemWindowOpen() && !Equip->IsWeaponWindowOpen())
            DrawText(Player->GetWornUniform()==2?TEXT("UNIFORM / ENEMY"):Player->GetWornUniform()==1?TEXT("UNIFORM / MAINT. COVERALLS"):TEXT("UNIFORM / FIELD FATIGUES"),
                HudMuted,Margin+8.f*UiScale,BoxY-21.f*UiScale,nullptr,.69f*UiScale,false);
        DrawText(SlotLabel(Equip->GetItems(), Equip->GetEquippedItemIndex()), HudGreen,
                 Margin + 8.f * UiScale, BoxY + 27.f * UiScale,
                 nullptr, 0.82f * UiScale, false);

        const float WeaponX = Width - Margin - BoxWidth;
        DrawRect(HudPanel, WeaponX, BoxY, BoxWidth, 52.f * UiScale);
        DrawText(TEXT("RB / WEAPONS"), HudMuted, WeaponX + 8.f * UiScale,
                 BoxY + 5.f * UiScale, nullptr, 0.70f * UiScale, false);
        DrawText(SlotLabel(Equip->GetWeapons(), Equip->GetEquippedWeaponIndex()), HudGreen,
                 WeaponX + 8.f * UiScale, BoxY + 27.f * UiScale,
                 nullptr, 0.82f * UiScale, false);

        if (Equip->IsItemWindowOpen() || Equip->IsWeaponWindowOpen())
        {
            const bool bWeapon = Equip->IsWeaponWindowOpen();
            const TArray<FMGEquipmentEntry>& Entries =
                bWeapon ? Equip->GetWeapons() : Equip->GetItems();
            const int32 Selection = bWeapon ?
                Equip->GetWeaponSelection() : Equip->GetItemSelection();
            const float X = bWeapon ? WeaponX : Margin;
            TArray<int32> VisibleSlots;
            for(int32 Index=0;Index<Entries.Num();++Index)
                if(Equip->IsAvailable(Entries[Index])||Index==Selection)VisibleSlots.Add(Index);
            const float Top=Margin+110.f*UiScale;
            const float RowHeight=31.f*UiScale;
            const int32 MaxRows=FMath::Max(1,FMath::FloorToInt((BoxY-Top-66.f*UiScale)/RowHeight));
            const int32 RowCount=FMath::Min(MaxRows,VisibleSlots.Num());
            const int32 SelectedRow=VisibleSlots.IndexOfByKey(Selection);
            const int32 First=FMath::Clamp(SelectedRow-RowCount/2,0,FMath::Max(0,VisibleSlots.Num()-RowCount));
            const float Y=FMath::Max(Top,BoxY-(60.f+31.f*RowCount)*UiScale);
            DrawRect(HudPanel, X, Y, BoxWidth, (47.f + 31.f * RowCount) * UiScale);
            DrawText(bWeapon ? TEXT("HOLD RB / SELECT WEAPON")
                             : TEXT("HOLD LB / SELECT ITEM"), HudGreen,
                     X + 8.f * UiScale, Y + 8.f * UiScale,
                     nullptr, 0.72f * UiScale, false);
            for (int32 Row = 0; Row < RowCount; ++Row)
            {
                const int32 Index=VisibleSlots[First+Row];
                const FMGEquipmentEntry& Entry = Entries[Index];
                const bool bAvailable=Equip->IsAvailable(Entry);
                const FString Quantity=(bWeapon||Entry.bConsumable)&&Entry.bOwned&&Entry.Id!=FName(TEXT("NONE"))?FString::Printf(TEXT(" x%d"),Entry.Quantity):FString();
                const FString Text = FString::Printf(TEXT("%s %s%s%s"),
                    Index == Selection ? TEXT(">") : TEXT(" "),
                    *Entry.Label,*Quantity,
                    bAvailable ? ((Entry.Id==FName(TEXT("UNIFORM_FIELD")) && Player->GetWornUniform()==0) ||
                                  (Entry.Id==FName(TEXT("UNIFORM_MAINT")) && Player->GetWornUniform()==1) ||
                                  (Entry.Id==FName(TEXT("UNIFORM_ENEMY")) && Player->GetWornUniform()==2)
                                  ? TEXT(" *") : TEXT("")) : TEXT(" [LOCKED]"));
                DrawText(Text, !bAvailable ? HudRed :
                         (Index == Selection ? HudAmber : FLinearColor::White),
                         X + 8.f * UiScale,
                         Y + (40.f + Row * 31.f) * UiScale, nullptr, 0.75f * UiScale, false);
            }
            if(VisibleSlots.Num()>RowCount)
                DrawText(FString::Printf(TEXT("%d / %d"),SelectedRow+1,VisibleSlots.Num()),HudMuted,
                    X+BoxWidth-62.f*UiScale,Y+8.f*UiScale,nullptr,.65f*UiScale,false);
            if(!bWeapon && Entries.IsValidIndex(Selection)){
                const auto Id=Entries[Selection].Id;
                if(Id==FName(TEXT("CIGARETTES"))){
                    const float InfoX=X+BoxWidth+8.f*UiScale;
                    const float InfoW=FMath::Min(310.f*UiScale,Width-InfoX-Margin);
                    if(InfoW>220.f*UiScale){
                        DrawRect(HudPanel,InfoX,Y,InfoW,95.f*UiScale);
                        DrawText(TEXT("PERSONAL EFFECTS"),HudGreen,InfoX+9*UiScale,Y+8*UiScale,nullptr,.86f*UiScale,false);
                        DrawText(TEXT("No tactical or health benefit"),FLinearColor::White,InfoX+9*UiScale,Y+35*UiScale,nullptr,.72f*UiScale,false);
                        DrawText(TEXT("Release LB / TAB; Y to inspect"),HudMuted,InfoX+9*UiScale,Y+61*UiScale,nullptr,.72f*UiScale,false);
                    }
                }
                if(Id==FName(TEXT("UNIFORM_FIELD")) || Id==FName(TEXT("UNIFORM_MAINT")) || Id==FName(TEXT("UNIFORM_ENEMY"))){
                    const bool Maintenance=Id==FName(TEXT("UNIFORM_MAINT"));
                    const bool Enemy=Id==FName(TEXT("UNIFORM_ENEMY"));
                    const float InfoX=X+BoxWidth+8.f*UiScale;
                    const float InfoW=FMath::Min(310.f*UiScale,Width-InfoX-Margin);
                    if(InfoW>140.f*UiScale){
                        DrawRect(HudPanel,InfoX,Y,InfoW,112.f*UiScale);
                        DrawText(TEXT("UNIFORM"),HudGreen,InfoX+9*UiScale,Y+8*UiScale,nullptr,.86f*UiScale,false);
                        DrawText(Enemy?TEXT("Security uniform / future access"):Maintenance?TEXT("Industrial cover / walk normally"):TEXT("Standard infiltration fatigues"),
                            FLinearColor::White,InfoX+9*UiScale,Y+35*UiScale,nullptr,.72f*UiScale,false);
                        DrawText(Enemy?TEXT("No universal recognition immunity"):Maintenance?TEXT("Close inspection exposes you"):TEXT("No social disguise"),
                            HudAmber,InfoX+9*UiScale,Y+58*UiScale,nullptr,.72f*UiScale,false);
                        DrawText(TEXT("Release LB / TAB; Y to change"),HudMuted,InfoX+9*UiScale,Y+82*UiScale,nullptr,.72f*UiScale,false);
                    }
                }
            }
        }
        if(Player->GetUniformChangeRemaining()>0.f){
            const float W=240.f*UiScale, X=(Width-W)*.5f,Y=Height*.68f;
            DrawRect(HudPanel,X,Y,W,48.f*UiScale);
            DrawText(TEXT("CHANGING UNIFORM"),HudGreen,X+8*UiScale,Y+6*UiScale,nullptr,.8f*UiScale,false);
            DrawBar(this,X+8*UiScale,Y+30*UiScale,W-16*UiScale,8*UiScale,
                1.f-Player->GetUniformChangeRemaining()/Wardrobe::ChangeSeconds,HudGreen);
        }

        const FString Feedback = Equip->GetEquipmentFeedback();
        const bool Acquired=Feedback.StartsWith(TEXT("ACQUIRED / "));
        if (!Feedback.IsEmpty()&&(!Acquired||(!Player->IsCodecOpen()&&!Equip->IsItemWindowOpen()&&!Equip->IsWeaponWindowOpen()))){
            const float PanelW=FMath::Min(Width-2*Margin,620.f*UiScale);
            const float X=(Width-PanelW)*.5f,Y=Height-145.f*UiScale;
            const float Pad=10.f*UiScale;
            const FString Body=Acquired?Feedback.RightChop(11):Feedback;
            auto Fit=[&](const FString& Text,float Scale,float AtY,const FLinearColor& Color){
                float TW=0.f,TH=0.f;GetTextSize(Text,TW,TH,nullptr,Scale);
                if(TW>PanelW-2*Pad&&TW>0.f)Scale*=(PanelW-2*Pad)/TW;
                DrawText(Text,Color,X+Pad,AtY,nullptr,Scale,false);
            };
            DrawRect(HudPanel,X,Y,PanelW,(Acquired?48.f:28.f)*UiScale);
            if(Acquired){
                DrawRect(HudGreen,X,Y,3.f*UiScale,48.f*UiScale);
                Fit(TEXT("ITEM ACQUIRED"),.72f*UiScale,Y+4*UiScale,HudGreen);
                Fit(Body,.85f*UiScale,Y+22*UiScale,FLinearColor::White);
            }else Fit(Body,.83f*UiScale,Y+5*UiScale,HudAmber);
        }
    }

    if (Player->IsCodecOpen())
    {
        // Non-pausing 1995 transceiver: readable at 720p, no camera seizure,
        // player can keep walking; real VO/spectrum treatment is still missing.
        const int32 Channel = Player->GetTransceiverChannel();
        // One received call, not a live objective feed. Retune/reopen to receive fresh advice.
        const FString& Transcript = Player->GetCodecTranscript();
        TArray<FString> Lines;
        Transcript.ParseIntoArrayLines(Lines, true);
        const float PanelWidth = FMath::Min(580.f * UiScale, Width - 2.f * Margin);
        const float PanelX = Width - Margin - PanelWidth;
        const float PanelY = Height * 0.31f;
        const int32 VisibleLines = FMath::Min(Lines.Num(), 8);
        const float PanelHeight = (71.f + 23.f * VisibleLines) * UiScale;
        DrawRect(HudPanel, PanelX, PanelY, PanelWidth, PanelHeight);
        DrawText(Channel == 0 ? TEXT("TRANSCEIVER / 120.79 / KYLE SCHNEIDER")
                              : TEXT("TRANSCEIVER / 120.85 / BIG BOSS"),
                 HudGreen, PanelX + 12.f * UiScale, PanelY + 8.f * UiScale,
                 nullptr, 0.82f * UiScale, false);
        for (int32 Index = 0; Index < VisibleLines; ++Index){
            float W=0.f,H=0.f,Scale=.74f*UiScale;
            GetTextSize(Lines[Index],W,H,nullptr,Scale);
            const float Available=PanelWidth-24.f*UiScale;
            if(W>Available&&Available>0.f)Scale*=Available/W;
            DrawText(Lines[Index], FLinearColor::White,
                     PanelX + 12.f * UiScale,
                     PanelY + (34.f + 23.f * Index) * UiScale,
                     nullptr, Scale, false);
        }
        DrawText(TEXT("Q / RS: TUNE     C / START: CLOSE     MOVE: CONTINUE"),
                 HudMuted, PanelX + 12.f * UiScale,
                 PanelY + (49.f + 23.f * VisibleLines) * UiScale,
                 nullptr, 0.66f * UiScale, false);
    }

    if (Player->IsAiming()&&!Player->IsEvading())
    {
        const bool Blocked=Player->IsAimObstructed();
        const FLinearColor Reticle=Blocked?HudAmber:FLinearColor::White;
        const float X = Width * 0.5f;
        const float Y = Height * 0.5f;
        DrawLine(X - 11.f, Y, X - 3.f, Y, Reticle, 1.f);
        DrawLine(X + 3.f, Y, X + 11.f, Y, Reticle, 1.f);
        DrawLine(X, Y - 11.f, X, Y - 3.f, Reticle, 1.f);
        DrawLine(X, Y + 3.f, X, Y + 11.f, Reticle, 1.f);
        if(Blocked)DrawText(TEXT("MUZZLE BLOCKED"),HudAmber,X+15.f,Y+12.f,nullptr,.74f*UiScale,false);
        else {const FString Hint=Player->GetDuckAimHint();if(!Hint.IsEmpty())DrawText(Hint,HudAmber,X+15.f,Y+12.f,nullptr,.74f*UiScale,false);}
    }
    if(Player->IsEvading()||Player->GetEvadeCooldown()>0.f)
        DrawText(Player->IsEvading()?TEXT("EVASION"):TEXT("RECOVERING FOOTING"),HudMuted,Width*.5f-65*UiScale,Height-66*UiScale,nullptr,.74f*UiScale,false);

    const FString CoverHelp = Player->IsInCover() ?
        TEXT("WALL: F / A KNOCK   AIM + SLIDE: CORNER PEEK   MOVE AWAY: RELEASE") :
        TEXT("E / X: INTERACT   F / A: MELEE   SPACE / AIM+B: EVADE");
    DrawText(CoverHelp,
             HudMuted, Margin, Height - 27.f * UiScale, nullptr, 0.69f * UiScale, false);
}
