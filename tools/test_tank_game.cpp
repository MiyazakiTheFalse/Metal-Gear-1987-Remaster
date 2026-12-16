#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGTankRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace TankGame;
    for(unsigned raw=0;raw<8;++raw)for(unsigned mask=0;mask<4;++mask){
        assert(RestoreProgress(mask&1,mask&2,raw)==(mask==3?std::min(raw,Goals):0u));
        for(int n=-2;n<8;++n)assert(RestoreStock(mask&1,mask&2,n)==(mask==3?std::clamp(n,0,int(Capacity)):0));
    }
    for(int hz:{30,60,120}){
        Cycle c;unsigned progress=0;int stock=4;unsigned passes=0,warnings=0;
        for(int frame=0;frame<120*hz&&progress<Goals;++frame){
            const auto e=c.Step(1.f/hz,true,progress);
            warnings+=e.warning;passes+=e.pass;
            if(e.mid){
                const auto old=progress;const auto ammo=stock;
                assert(!Credit(progress,stock,true,[]{return false;}));
                assert(progress==old&&stock==ammo);
                assert(Credit(progress,stock,true,[]{return true;}));
            }
        }
        assert(progress==Goals&&stock==1&&passes==3&&warnings==3);
        assert(!Credit(progress,stock,true,[]{return true;}));
        Cycle retreat;
        while(retreat.At!=Phase::Pass)retreat.Step(1.f/hz,true,0);
        for(int i=0;i<hz;++i)retreat.Step(1.f/hz,true,0);
        const auto x=retreat.X,y=retreat.Y;
        retreat.Step(1.f/hz,false,0);
        assert(retreat.X==x&&retreat.Y==y&&retreat.At==Phase::Observe);
        assert(retreat.Step(1.f/hz,true,0).warning);
    }
    for(unsigned mask=0;mask<8;++mask)for(int n=0;n<2;++n)
        assert(CanArm(mask&1,mask&2,n,mask&4,Phase::Warn)==(mask==7&&n>0));
    assert(!CanArm(true,true,4,true,Phase::Pass));
    assert(Contact(true,true,Middle,LaneY(1),Middle-200,Middle+200,LaneY(1)));
    assert(!Contact(true,true,Middle,850,Near,Far,LaneY(1)));
    assert(!Contact(false,true,Middle,LaneY(1),Near,Far,LaneY(1)));
    assert(!Contact(true,false,Middle,LaneY(1),Near,Far,LaneY(1)));
}
