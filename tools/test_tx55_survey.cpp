#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGTX55SurveyRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <algorithm>
#include <initializer_list>
#include <limits>
int main(){
    using namespace TX55;
    constexpr unsigned cards=B2Drain::Card|B2Drain::Six;
    for(unsigned s=0;s<32;++s){
        auto r=Restore(s,true,cards);assert(Restore(r,true,cards)==r);
        assert(!Restore(s,false,cards)&&!Restore(s,true,B2Drain::Card));
        if(!Has(r,Brief))assert(!r);
        for(unsigned i=0;i<4;++i)for(unsigned p=0;p<4;++p){
            assert(Record(r,i,p,false,true,true)==r);
            assert(Record(r,i,p,true,false,true)==r);
            assert(Record(r,i,p,true,true,false)==r);
            const auto n=Record(r,i,p,true,true,true);
            if(i>=3||p>=3||!Has(r,Brief)||Display(p,i)!=Required[i])assert(n==r);
        }
    }
    unsigned order[]={0,1,2};
    do{
        unsigned s=ReadChart(0,true,true);assert(s==Brief);
        for(auto i:order){
            unsigned p=0;while(Display(p,i)!=Required[i])++p;
            auto n=Record(s,i,p,true,true,true);auto before=s;
            assert(!Keycards::Commit(s,n,[]{return false;})&&s==before);
            assert(Keycards::Commit(s,n,[]{return true;}));
            assert(Record(s,i,p,true,true,true)==s);
        }
        assert(Complete(s)&&Restore(s,true,cards)==s);
    }while(std::next_permutation(order,order+3));
    for(int hz:{30,60,120}){
        Cycle c;for(int i=0;i<hz*3;++i)c.Step(1./hz,true);assert(c.Phase==1);
        c.Step(std::numeric_limits<double>::quiet_NaN(),true);assert(c.Phase==1);
        c.Step(1.,false);assert(c.Phase==0&&c.Left==3.);
    }
    static_assert(Local(69000,0,289)&&!Local(69000,0,-11)&&!Local(68599,0,289));
}
