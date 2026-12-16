#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFrontEndRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace FrontEnd;
    for(unsigned m=0;m<128;++m)
        assert(ShowTitle(m&1,m&2,m&4,m&8,m&16,m&32,m&64)==(m==0||(m&1)!=0));
    for(auto slot:{Slot::Empty,Slot::Readable,Slot::Unavailable}){
        Flow f;f.Initialize(slot);
        assert(f.Enabled(Item::Continue)==(slot==Slot::Readable));
        assert(f.Selected==(slot==Slot::Readable?Item::Continue:Item::NewGame));
        for(int i=0;i<20;++i){f.Move(1);assert(f.Enabled(f.Selected));}
        for(int i=0;i<20;++i){f.Move(-1);assert(f.Enabled(f.Selected));}
        f.Selected=Item::NewGame;
        assert(f.Confirm()==Action::None);
        assert(f.At==(slot==Slot::Empty?Page::Briefing:Page::ConfirmNew));
        f.Back();assert(f.At==Page::Menu&&!f.Committed);
        assert(f.Confirm()==Action::None);
        if(slot!=Slot::Empty)assert(f.Confirm()==Action::None);
        assert(f.At==Page::Briefing&&f.DeployFromBrief);
        assert(f.Confirm()==Action::StartNew&&f.Confirm()==Action::None);
        f.Initialize(slot);f.Selected=Item::Briefing;
        assert(f.Confirm()==Action::None&&f.At==Page::Briefing&&!f.DeployFromBrief);
        assert(f.Confirm()==Action::None&&f.At==Page::Menu&&!f.Committed);
        f.Selected=Item::Practice;assert(f.Confirm()==Action::Practice&&f.Confirm()==Action::None);
        f.Initialize(slot);f.Selected=Item::Continue;
        assert(f.Confirm()==(slot==Slot::Readable?Action::Resume:Action::None));
        f.Initialize(slot);f.Selected=Item::Quit;
        assert(f.Confirm()==Action::None&&f.At==Page::ConfirmQuit);f.Back();
        assert(f.At==Page::Menu&&f.Confirm()==Action::None&&f.Confirm()==Action::Quit);
    }
}
