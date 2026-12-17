#pragma once
#include "MGDifficultyRules.h"
namespace FrontEnd {
constexpr bool ShowTitle(bool title,bool fresh,bool resume,bool practice,bool capture,bool transfer,bool retry){
    return title||!(fresh||resume||practice||capture||transfer||retry);
}
// Normal pause is separate from slow equipment selection, the radio and
// the terminal failure flow. The adapter owns the actual engine pause.
enum class PausePage {Closed,Menu,Options,ConfirmExit,Leaving};
enum class PauseAction {None,Resume,Exit};
struct PauseFlow{
    PausePage At=PausePage::Closed;
    int Selected=0,OptionRow=0;
    bool ConfirmHeld=false;
    bool Active()const{return At!=PausePage::Closed;}
    bool Open(){if(Active())return false;*this=PauseFlow{};At=PausePage::Menu;return true;}
    void Move(int delta){
        if(!delta)return;
        if(At==PausePage::Menu)Selected=Difficulty::Cycle(Selected,3,delta);
        else if(At==PausePage::Options)OptionRow=Difficulty::Cycle(OptionRow,Difficulty::OptionCount,delta);
    }
    void PressConfirm(){ConfirmHeld=Active()&&At!=PausePage::Leaving;}
    bool ReleaseConfirm(){const bool Held=ConfirmHeld;ConfirmHeld=false;return Held;}
    PauseAction Back(){
        ConfirmHeld=false;
        if(At==PausePage::Options){At=PausePage::Menu;Selected=1;return PauseAction::None;}
        if(At==PausePage::ConfirmExit){At=PausePage::Menu;Selected=0;return PauseAction::None;}
        return At==PausePage::Menu?PauseAction::Resume:PauseAction::None;
    }
    PauseAction Confirm(){
        if(At==PausePage::ConfirmExit){At=PausePage::Leaving;return PauseAction::Exit;}
        if(At!=PausePage::Menu)return PauseAction::None;
        if(Selected==0)return PauseAction::Resume;
        if(Selected==1){At=PausePage::Options;OptionRow=0;return PauseAction::None;}
        At=PausePage::ConfirmExit;return PauseAction::None;
    }
    void Close(){*this=PauseFlow{};}
};
enum class Slot {Empty,Readable,Unavailable};
enum class Item {Continue,NewGame,Practice,Briefing,Options,Quit};
enum class Page {Menu,ConfirmNew,Difficulty,Briefing,Options,ConfirmQuit};
enum class Action {None,Resume,StartNew,Practice,Quit};
struct Flow {
    Slot Save=Slot::Empty;
    Item Selected=Item::NewGame;
    Page At=Page::Menu;
    bool DeployFromBrief=false,Committed=false;
    Difficulty::Mode SelectedDifficulty=Difficulty::Mode::Normal;
    int OptionRow=0;
    void Initialize(Slot slot){
        Save=slot;Selected=slot==Slot::Readable?Item::Continue:Item::NewGame;
        At=Page::Menu;DeployFromBrief=Committed=false;SelectedDifficulty=Difficulty::Mode::Normal;OptionRow=0;
    }
    bool Enabled(Item item)const{return item!=Item::Continue||Save==Slot::Readable;}
    void Move(int delta){
        if(Committed||delta==0)return;
        if(At==Page::Difficulty){SelectedDifficulty=Difficulty::Decode(Difficulty::Cycle(int(SelectedDifficulty),3,delta));return;}
        if(At==Page::Options){OptionRow=Difficulty::Cycle(OptionRow,Difficulty::OptionCount,delta);return;}
        if(At!=Page::Menu)return;
        int next=int(Selected);
        do{next=Difficulty::Cycle(next,6,delta);}while(!Enabled(Item(next)));
        Selected=Item(next);
    }
    void Back(){if(!Committed){At=Page::Menu;DeployFromBrief=false;}}
    Action Confirm(){
        if(Committed)return Action::None;
        if(At==Page::ConfirmQuit){Committed=true;return Action::Quit;}
        if(At==Page::ConfirmNew){At=Page::Difficulty;return Action::None;}
        if(At==Page::Difficulty){At=Page::Briefing;DeployFromBrief=true;return Action::None;}
        if(At==Page::Options)return Action::None;
        if(At==Page::Briefing){
            if(!DeployFromBrief){Back();return Action::None;}
            Committed=true;return Action::StartNew;
        }
        if(!Enabled(Selected))return Action::None;
        switch(Selected){
        case Item::Continue:Committed=true;return Action::Resume;
        case Item::NewGame:
            if(Save!=Slot::Empty)At=Page::ConfirmNew;
            else At=Page::Difficulty;
            return Action::None;
        case Item::Practice:Committed=true;return Action::Practice;
        case Item::Briefing:At=Page::Briefing;DeployFromBrief=false;return Action::None;
        case Item::Options:At=Page::Options;OptionRow=0;return Action::None;
        case Item::Quit:At=Page::ConfirmQuit;return Action::None;
        }
        return Action::None;
    }
};
}
