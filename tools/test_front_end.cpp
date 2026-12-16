#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFrontEndRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFailureRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace FrontEnd;
    for(int h:{480,720,800,900,1080,2160}){
        using L=Failure::Layout;
        assert(h*(L::Record+L::RecordRows*L::RecordStep)<h*L::Menu);
        assert(h*(L::Menu+L::MenuStep+L::MenuHeight)<h*L::Controls);
    }
    using Difficulty::Mode;
    static_assert(Difficulty::Rules(Mode::Easy).Vision<Difficulty::Rules(Mode::Normal).Vision);
    static_assert(Difficulty::Rules(Mode::Hard).Hearing>Difficulty::Rules(Mode::Normal).Hearing);
    static_assert(!Difficulty::RadarAvailable(Mode::Hard,false)&&Difficulty::RadarAvailable(Mode::Hard,true));
    static_assert(Difficulty::Decode(255)==Mode::Normal&&Difficulty::Decode(-1)==Mode::Normal);
    Difficulty::Preferences pref;pref.Sensitivity=99;pref.Normalize();assert(pref.LookScale()==1.f);
    pref.Change(0);assert(pref.LookScale()==1.4f);pref.Change(1);assert(pref.PitchScale()==-1.4f);
    pref.Change(2);assert(!pref.AutomaticHints);pref.Change(3);assert(pref.RadarAssist);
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
        assert(f.At==(slot==Slot::Empty?Page::Difficulty:Page::ConfirmNew));
        f.Back();assert(f.At==Page::Menu&&!f.Committed);
        assert(f.Confirm()==Action::None);
        if(slot!=Slot::Empty)assert(f.Confirm()==Action::None);
        assert(f.At==Page::Difficulty&&f.SelectedDifficulty==Difficulty::Mode::Normal);
        f.Move(1);assert(f.SelectedDifficulty==Difficulty::Mode::Hard);
        assert(f.Confirm()==Action::None);
        assert(f.At==Page::Briefing&&f.DeployFromBrief);
        assert(f.Confirm()==Action::StartNew&&f.Confirm()==Action::None);
        f.Initialize(slot);f.Selected=Item::Briefing;
        assert(f.Confirm()==Action::None&&f.At==Page::Briefing&&!f.DeployFromBrief);
        assert(f.Confirm()==Action::None&&f.At==Page::Menu&&!f.Committed);
        f.Selected=Item::Practice;assert(f.Confirm()==Action::Practice&&f.Confirm()==Action::None);
        f.Initialize(slot);f.Selected=Item::Continue;
        assert(f.Confirm()==(slot==Slot::Readable?Action::Resume:Action::None));
        f.Initialize(slot);f.Selected=Item::Options;assert(f.Confirm()==Action::None&&f.At==Page::Options);
        f.Move(-1);assert(f.OptionRow==3);f.Back();assert(f.At==Page::Menu);
        f.Initialize(slot);f.Selected=Item::Quit;
        assert(f.Confirm()==Action::None&&f.At==Page::ConfirmQuit);f.Back();
        assert(f.At==Page::Menu&&f.Confirm()==Action::None&&f.Confirm()==Action::Quit);
    }
}
