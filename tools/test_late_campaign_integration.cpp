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
    constexpr Bounds view{0,100,-10,10};
    auto a=Clip({-50,150,-20,20},view);assert(a.Left==0&&a.Right==100&&a.Bottom==-10&&a.Top==10&&Visible(a));
    assert(!Visible(Clip({110,120,-5,5},view)));
    a=Clip({95,120,-4,4},view);assert(Visible(a)&&a.Left==95&&a.Right==100);
}
