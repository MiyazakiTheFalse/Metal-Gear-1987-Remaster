#pragma once
namespace FrontEnd {
constexpr bool ShowTitle(bool title,bool fresh,bool resume,bool practice,bool capture,bool transfer,bool retry){
    return title||!(fresh||resume||practice||capture||transfer||retry);
}
enum class Slot {Empty,Readable,Unavailable};
enum class Item {Continue,NewGame,Practice,Briefing,Quit};
enum class Page {Menu,ConfirmNew,Briefing,ConfirmQuit};
enum class Action {None,Resume,StartNew,Practice,Quit};
struct Flow {
    Slot Save=Slot::Empty;
    Item Selected=Item::NewGame;
    Page At=Page::Menu;
    bool DeployFromBrief=false,Committed=false;
    void Initialize(Slot slot){
        Save=slot;Selected=slot==Slot::Readable?Item::Continue:Item::NewGame;
        At=Page::Menu;DeployFromBrief=Committed=false;
    }
    bool Enabled(Item item)const{return item!=Item::Continue||Save==Slot::Readable;}
    void Move(int delta){
        if(Committed||At!=Page::Menu||delta==0)return;
        int next=int(Selected);
        do{next=(next+(delta>0?1:4))%5;}while(!Enabled(Item(next)));
        Selected=Item(next);
    }
    void Back(){if(!Committed){At=Page::Menu;DeployFromBrief=false;}}
    Action Confirm(){
        if(Committed)return Action::None;
        if(At==Page::ConfirmQuit){Committed=true;return Action::Quit;}
        if(At==Page::ConfirmNew){At=Page::Briefing;DeployFromBrief=true;return Action::None;}
        if(At==Page::Briefing){
            if(!DeployFromBrief){Back();return Action::None;}
            Committed=true;return Action::StartNew;
        }
        if(!Enabled(Selected))return Action::None;
        switch(Selected){
        case Item::Continue:Committed=true;return Action::Resume;
        case Item::NewGame:
            if(Save!=Slot::Empty)At=Page::ConfirmNew;
            else{At=Page::Briefing;DeployFromBrief=true;}
            return Action::None;
        case Item::Practice:Committed=true;return Action::Practice;
        case Item::Briefing:At=Page::Briefing;DeployFromBrief=false;return Action::None;
        case Item::Quit:At=Page::ConfirmQuit;return Action::None;
        }
        return Action::None;
    }
};
}
