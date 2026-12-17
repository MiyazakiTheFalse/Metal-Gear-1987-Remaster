#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFrontEndRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFailureRules.h"
#include <cassert>
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGLocationIdentityRules.h"
#include <initializer_list>
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGVisualPresentationRules.h"
#include <limits>
int main(){
    using namespace FrontEnd;
    for(int hz:{30,60,120}){
        using namespace LocationIdentity;
        const float dt=1.f/hz;
        Arrival a;
        a.Step(dt,Id::None,false);assert(!a.Seeded);
        a.Step(dt,Id::Coast,true);assert(a.Seeded&&!a.Left);
        for(int i=0;i<hz/3;++i)a.Step(dt,Id::Perimeter,true);
        a.Step(dt,Id::Coast,true);assert(!a.Left&&!(a.Seen&Bit(Id::Perimeter)));
        for(int i=0;i<hz;++i)a.Step(dt,Id::Perimeter,true);
        assert(a.Shown==Id::Perimeter&&a.Left>0);
        a.Step(dt,Id::Perimeter,false);assert(!a.Left);
        for(int i=0;i<hz*5;++i)a.Step(dt,Id::Perimeter,true);
        assert(a.Shown==Id::None);
        for(int i=0;i<hz;++i)a.Step(dt,Id::Security,false);
        assert((a.Seen&Bit(Id::Security))&&!a.Left);
        for(int i=0;i<hz*3;++i)a.Step(dt,Id::Security,true);
        assert(!a.Left); // no deferred presentation after danger or dialogue
        for(int i=0;i<hz;++i)a.Step(dt,Id::Coast,true);
        assert(!a.Left); // revisit
        for(int i=0;i<hz;++i)a.Step(dt,Id::Roof,true);
        assert(a.Shown==Id::Roof);
        for(int i=0;i<hz*3;++i)a.Step(dt,Id::Roof,true);
        assert(!a.Left&&a.Shown==Id::None);
        a.Step(10.f,Id::Courtyard,true);assert(!a.Left); // no hitch-triggered arrival
        for(int i=0;i<hz;++i)a.Step(dt,Id::Courtyard,true);
        assert(a.Shown==Id::Courtyard);
        a.Step(dt,Id::None,true);assert(!a.Left);
        Arrival reload;reload.Step(dt,Id::Courtyard,true);assert(!reload.Left);
    }
    for(int h:{480,720,800,900,1080,2160}){
        using L=Failure::Layout;
        assert(h*(L::Record+L::RecordRows*L::RecordStep)<h*L::Menu);
        assert(h*(L::Menu+L::MenuStep+L::MenuHeight)<h*L::Controls);
    }
    for(int i=0;i<3;++i){
        PauseFlow p;
        assert(!p.Active()&&p.Confirm()==PauseAction::None&&p.Back()==PauseAction::None);
        assert(p.Open()&&!p.Open()&&p.Selected==0);
        assert(p.Confirm()==PauseAction::Resume);
        p.Close();assert(!p.Active());
        assert(p.Open()&&!p.ReleaseConfirm());
        p.PressConfirm();assert(p.ReleaseConfirm()&&!p.ReleaseConfirm());
        p.Move(1);assert(p.Selected==1);
        assert(p.Confirm()==PauseAction::None&&p.At==PausePage::Options);
        assert(p.OptionRow==0);p.Move(-1);assert(p.OptionRow==Difficulty::OptionCount-1);
        p.Move(1);assert(p.OptionRow==0);
        p.PressConfirm();assert(p.Back()==PauseAction::None&&!p.ReleaseConfirm());
        assert(p.At==PausePage::Menu&&p.Selected==1);
        p.Move(1);assert(p.Selected==2);
        assert(p.Confirm()==PauseAction::None&&p.At==PausePage::ConfirmExit);
        p.Move(-1);assert(p.At==PausePage::ConfirmExit);
        assert(p.Back()==PauseAction::None&&p.Selected==0&&p.At==PausePage::Menu);
        p.Move(-1);assert(p.Confirm()==PauseAction::None);
        assert(p.Confirm()==PauseAction::Exit&&p.At==PausePage::Leaving);
        assert(p.Confirm()==PauseAction::None&&p.Back()==PauseAction::None);
        p.Close();assert(!p.Active());
    }
    using Difficulty::Mode;
    static_assert(Difficulty::Rules(Mode::Easy).Vision<Difficulty::Rules(Mode::Normal).Vision);
    static_assert(Difficulty::Rules(Mode::Hard).Hearing>Difficulty::Rules(Mode::Normal).Hearing);
    static_assert(!Difficulty::RadarAvailable(Mode::Hard,false)&&Difficulty::RadarAvailable(Mode::Hard,true));
    static_assert(Difficulty::Decode(255)==Mode::Normal&&Difficulty::Decode(-1)==Mode::Normal);
    Difficulty::Preferences pref;pref.Sensitivity=99;pref.Normalize();assert(pref.LookScale()==1.f);
    pref.Change(0);assert(pref.LookScale()==1.4f);pref.Change(1);assert(pref.PitchScale()==-1.4f);
    pref.Change(2);assert(!pref.AutomaticHints);pref.Change(3);assert(pref.RadarAssist);
    static_assert(Difficulty::AudioGain(0)==0.f&&Difficulty::AudioGain(4)==1.f);
    static_assert(Difficulty::AudioGain(-1)==1.f&&Difficulty::AudioGain(99)==1.f);
    assert(pref.ScoreGain()==1.f&&pref.RingGain()==1.f&&pref.FeedbackGain()==1.f);
    for(int row=4;row<7;++row){
        for(int level=0;level<5;++level){
            pref.Change(row);
            const float wanted=level*.25f;
            assert(pref.ScoreGain()==(row==4?wanted:1.f));
            assert(pref.RingGain()==(row==5?wanted:1.f));
            assert(pref.FeedbackGain()==(row==6?wanted:1.f));
            assert(!pref.AutomaticHints&&pref.RadarAssist&&pref.PitchScale()==-1.4f);
        }
    }
    pref.ScoreVolume=-1;pref.RadioRingVolume=88;pref.FeedbackVolume=5;pref.Normalize();
    assert(pref.ScoreGain()==1.f&&pref.RingGain()==1.f&&pref.FeedbackGain()==1.f);
    assert(!pref.ReducedPresentationMotion);pref.Change(7);assert(pref.ReducedPresentationMotion);
    assert(pref.ScoreGain()==1.f&&pref.RingGain()==1.f&&pref.FeedbackGain()==1.f);
    pref.Change(7);assert(!pref.ReducedPresentationMotion);
    static_assert(.42f+Difficulty::OptionCount*.039f<.74f);
    using namespace VisualPresentation;
    assert(Wide(1280,720)&&Wide(1280,800)&&!Wide(600,480)&&!Wide(0,0));
    for(int i=0;i<1920;++i){
        double t=i/60.;const auto a=Sample(t,false),b=Sample(t+Loop,false),r=Sample(t,true);
        for(float x:{a.Haze,a.Drift,a.Sweep,a.Glow})assert(x>=0.f&&x<=1.f);
        assert(std::abs(a.Haze-b.Haze)<1e-5f&&std::abs(a.Sweep-b.Sweep)<1e-5f);
        assert(r.Haze==Sample(0,true).Haze&&r.Drift==Sample(0,true).Drift&&r.Sweep==Sample(0,true).Sweep);
        assert(ThreatAccent(3,t,false)>=.699f&&ThreatAccent(3,t,false)<=.901f);
        assert(ThreatAccent(3,t,true)==.9f&&ThreatAccent(0,t,false)==.55f);
    }
    assert(Sample(std::numeric_limits<double>::quiet_NaN(),false).Haze==Sample(0,false).Haze);
    assert(Sample(-5.,false).Sweep==Sample(0,false).Sweep);
    for(float aspect:{.4f,.75f,1.f,1.33f,2.5f,4.f})for(int i=0;i<=320;++i){
        const auto frame=Sample(i*.1,false);
        for(float depth:{-.012f,.006f,.038f}){
            const auto c=Crop(aspect,frame.Drift,depth,false),r=Crop(aspect,frame.Drift,depth,true);
            assert(c.U>=0&&c.V>=0&&c.W>0&&c.H>0&&c.U+c.W<=1.00001f&&c.V+c.H<=1.00001f);
            assert(std::abs(c.W/c.H-aspect)<1.e-5f);
            assert(r.U==Crop(aspect,0.,0.,true).U&&r.V==Crop(aspect,1.,0.,true).V);
            const auto repeat=Crop(aspect,Sample(i*.1+Loop,false).Drift,depth,false);
            assert(std::abs(repeat.U-c.U)<1.e-6f);
        }
    }
    assert(Crop(1.f,1.f,.038f,false).U>Crop(1.f,1.f,-.012f,false).U);
    assert(Crop(std::numeric_limits<float>::quiet_NaN(),.5f,0.f,false).W==.94f);
    assert(RowY(0)> .26f&&RowY(5)+RowHeight<.77f);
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
        f.Move(-1);assert(f.OptionRow==Difficulty::OptionCount-1);f.Move(1);assert(f.OptionRow==0);f.Back();assert(f.At==Page::Menu);
        f.Initialize(slot);f.Selected=Item::Quit;
        assert(f.Confirm()==Action::None&&f.At==Page::ConfirmQuit);f.Back();
        assert(f.At==Page::Menu&&f.Confirm()==Action::None&&f.Confirm()==Action::Quit);
    }
}
