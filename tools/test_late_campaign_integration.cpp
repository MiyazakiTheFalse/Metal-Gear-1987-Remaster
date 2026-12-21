#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGLateCampaignIntegration.h"
#include <cassert>
#include <initializer_list>
#include <limits>
int main(){
    using namespace LateCampaign;
    constexpr unsigned works=B2Drain::Card|B2Drain::Six|B2Drain::OnSecond;
    constexpr Notes all{31,8,15,7,15,15,3};
    auto equal=[](Point a,Point b){return a.X==b.X&&a.Y==b.Y;};
    for(int x=B2Drain::SecondStart+1;x<B2Drain::SecondEnd;++x){
        assert(At(x,0,289)!=Sector::Outside&&At(x,0,-11)==Sector::Outside);
        int count=FireSector::InApproach(x,0,289)+Brad::Local(x,0,289)+DesertTwo::Local(x,0,289)+Flooded::Local(x,0,289)+Duck::Local(x,0,289)+TX55::Local(x,0,289)+EscapeRehearsal::Local(x,0,289);
        assert(count<=1&&(count==0)==(At(x,0,289)==Sector::Lobby));
        double left=RadarLeft(x);assert(left>=B2Drain::SecondStart&&left+RadarSpan<=B2Drain::SecondEnd&&x>=left&&x<=left+RadarSpan);
    }
    for(auto p:{Point{50700,460},Point{54500,680},Point{65200,0},Point{71000,0},Point{78200,0}}){
        assert(equal(Resume({},true,true,works,true,p.X,p.Y,289),B2Drain::SecondArrival));
        assert(equal(Resume(all,false,true,works,true,p.X,p.Y,289),B2Drain::SecondArrival));
        assert(equal(Resume(all,true,false,works,true,p.X,p.Y,289),B2Drain::SecondArrival));
        assert(equal(Resume(all,true,true,works|B2Drain::Below,true,p.X,p.Y,289),B2Drain::SecondArrival));
        assert(equal(Resume(all,true,true,works,true,p.X,p.Y,-11),B2Drain::SecondArrival));
    }
    auto pad=[&](int x,int y){return Resume(all,true,true,works,true,x,y,289);};
    assert(equal(pad(45400,680),B2Drain::SecondLookout));
    assert(equal(pad(50700,460),BradPad)&&equal(pad(54500,680),SurveyPad));
    assert(equal(pad(59200,-650),AirKitPad));
    assert(equal(pad(60400,0),RefugePad)&&equal(pad(63400,0),ExitPad));
    assert(equal(pad(61700,0),B2Drain::SecondArrival)); // no wet respawn
    assert(equal(pad(66800,280),Duck::Anchor)&&equal(pad(71000,0),TX55::Anchor)&&equal(pad(78200,0),EscapeRehearsal::Anchor));
    assert(equal(Resume(all,true,true,works,false,50700,0,289),B2Drain::SecondArrival));
    assert(equal(Resume(all,true,true,works,true,std::numeric_limits<double>::quiet_NaN(),0,289),B2Drain::SecondArrival));
    // Actual authored dependency chain, including rollback before each permission.
    const unsigned seven=Keycards::Bit(7),eight=Keycards::Bit(8);
    // Releasing contacts, making a card available and actually taking it
    // are three different events. Neither practice nor malformed data grants access.
    for(unsigned side:{0u,1u}){
        unsigned cards=0;
        unsigned room=Duck::Ready;
        auto cue=[&](int n){return Guidance(n,true,true,cards,Brad::Complete,room);};
        assert(Guidance(7,true,true,cards,0,room)==GateCue::Pair);
        assert(cue(7)==GateCue::Collect&&cue(8)==GateCue::Off);
        assert(!Keycards::Commit(cards,seven,[]{return false;}));
        assert(cue(7)==GateCue::Collect);
        assert(Keycards::Commit(cards,seven,[]{return true;}));
        assert(cue(7)==GateCue::Open&&cue(8)==GateCue::Protect);
        room|=Duck::Victory;
        assert(cue(8)==GateCue::Both);
        room=Duck::Rescue(room,side);
        assert(cue(8)==(side==0?GateCue::Second:GateCue::First));
        const auto last=Duck::Rescue(room,1-side);
        assert(!Keycards::Commit(room,last,[]{return false;}));
        assert(cue(8)==(side==0?GateCue::Second:GateCue::First));
        assert(Keycards::Commit(room,last,[]{return true;}));
        assert(cue(8)==GateCue::Collect);
        assert(!Keycards::Commit(cards,seven|eight,[]{return false;}));
        assert(cue(8)==GateCue::Collect);
        assert(Keycards::Commit(cards,seven|eight,[]{return true;}));
        assert(cue(8)==GateCue::Open&&cue(7)==GateCue::Open);
        for(int n:{7,8}){
            assert(Guidance(n,false,true,cards,Brad::Complete,room)==GateCue::Off);
            assert(Guidance(n,true,false,cards,Brad::Complete,room)==GateCue::Off);
            assert(Guidance(n,true,true,eight,Brad::Complete,room)==GateCue::Off);
        }
    }
    for(unsigned mask:{0u,seven,seven|eight})for(int x:{51500,52000,53000,60000,65200,68599,68600,69500,73400,78200}){
        const auto p=ResumeAuthored({},true,true,works,true,mask,x,0,289);
        assert(p.X<B2Drain::DoorSevenX||Keycards::Owns(mask,7));
        assert(p.X<B2Drain::DoorEightX||Keycards::Owns(mask,8));
        assert(!Flooded::Wet(p.X,p.Y,289));
        assert(equal(ResumeAuthored(all,true,true,works,true,mask,x,0,-11),B2Drain::SecondArrival));
        assert(equal(ResumeAuthored(all,true,true,works,true,mask,x,1200,289),B2Drain::SecondArrival));
    }
    assert(equal(ResumeAuthored({},true,true,works,true,seven|eight,69500,760,289),TX55::Anchor));
    assert(equal(ResumeAuthored({},true,true,works,true,seven|eight,78200,0,289),EscapeRehearsal::Anchor));
    assert(equal(ResumeAuthored({},true,true,works,true,seven|eight,61700,0,289),AirKitPad));
    assert(equal(ResumeAuthored(all,true,true,works,true,0,78200,0,289),BradPad));
    assert(equal(ResumeAuthored(all,true,true,works,true,seven,78200,0,289),Duck::Anchor));
    for(unsigned side=0;side<2;++side){
        unsigned pair=0,cards=0,contacts=0,detention=0,survey=0,final=0,clear=0;bool disabled=false;
        auto commit=[](auto& value,auto next){
            const auto old=value;
            assert(!Keycards::Commit(value,next,[]{return false;})&&value==old);
            assert(Keycards::Commit(value,next,[]{return true;})&&value==next);
        };
        assert(Keycards::CollectLate(cards,7,true,true,Brad::Done(pair),false)==0);
        for(unsigned unit:{side,1u-side})for(unsigned hit=0;hit<2;++hit)commit(pair,Brad::Award(pair,unit));
        commit(cards,Keycards::CollectLate(cards,7,true,true,Brad::Done(pair),false));
        assert(cards==seven);
        for(auto action:{LateContact::Action::Speak,LateContact::Action::Release,LateContact::Action::Speak})
            commit(contacts,LateContact::Next(contacts,action,true,works,true,true));
        assert(LateContact::SurveyBriefing(true,contacts,true,works,false)==LateContact::Briefing::CardEight);
        commit(detention,unsigned(Duck::Ready));commit(detention,detention|Duck::Victory);
        commit(detention,Duck::Rescue(detention,side));
        assert(Keycards::CollectLate(cards,8,true,true,true,false)==cards);
        commit(detention,Duck::Rescue(detention,1u-side));
        commit(cards,Keycards::CollectLate(cards,8,true,true,true,Duck::Has(detention,Duck::RescueA)&&Duck::Has(detention,Duck::RescueB)));
        assert(cards==(seven|eight));
        const bool brief=LateContact::SurveyBriefing(true,contacts,true,works,Keycards::Owns(cards,8))==LateContact::Briefing::Ready;
        assert(brief&&!TX55::CanDisable(disabled,true,brief,survey,true,true,true));
        commit(survey,TX55::ReadChart(survey,true,true));
        for(unsigned station:{side,1u-side,2u}){
            unsigned phase=0;while(TX55::Display(phase,station)!=TX55::Required[station])++phase;
            commit(survey,TX55::Record(survey,station,phase,true,true,true));
        }
        assert(TX55::CanDisable(disabled,true,brief,survey,true,true,true));commit(disabled,true);
        assert(!EscapeRehearsal::RestoreFinal(4,false,disabled));
        for(unsigned value=1;value<=4;++value)commit(final,value);
        EscapeRehearsal::Run run;
        assert(run.Begin(true,EscapeRehearsal::FinalWon(final)));
        assert(!EscapeRehearsal::CheckpointAllowed(run.At,false,false));
        assert(!run.PrepareClear(true,final,true));
        assert(run.Mark(side,true));run.Step(40.,true,false);
        const auto result=run.PrepareClear(true,final,true);assert(result);
        assert(EscapeRehearsal::CheckpointAllowed(run.At,true,false));commit(clear,result);
        assert(run.CommitFinish()&&EscapeRehearsal::RestoreClear(clear,true,final)==clear);
        assert(!EscapeRehearsal::RestoreClear(clear,false,final));
        assert(!EscapeRehearsal::CheckpointAllowed(run.At,true,true));
    }
    constexpr Bounds view{0,100,-10,10};
    auto a=Clip({-50,150,-20,20},view);assert(a.Left==0&&a.Right==100&&a.Bottom==-10&&a.Top==10&&Visible(a));
    assert(!Visible(Clip({110,120,-5,5},view)));
    a=Clip({95,120,-4,4},view);assert(Visible(a)&&a.Left==95&&a.Right==100);
}
