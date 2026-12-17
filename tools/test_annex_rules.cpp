#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGAnnexRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGWardrobeRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FirstActLookdev.h"
#include <cassert>
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBossTactics.h"
#include <initializer_list>
int main(){
    using namespace Annex3;
    using namespace FirstActLookdev;
    for(auto sector:{Sector::Prison,Sector::Tideworks,Sector::Security}){
        for(int i=0;i<Foundry::Count;++i){
            const auto P=Material(sector,static_cast<Foundry::Finish>(i));
            assert(P.Flow==0.f&&P.Roughness>=.1f&&P.Roughness<=1.f&&P.Metallic>=0.f&&P.Metallic<=1.f);
            assert(P.Variation>=0.f&&P.Variation<=.2f);
            assert((P.Emission>0.f)==(i==Foundry::Lamp));
        }
        const auto T=Tune(sector,4000,600,true);
        assert(T.Power>0&&T.Radius==600&&T.Shadow);
    }
    static_assert(SecurityShadows()==2);
    static_assert(Material(Sector::Prison,Foundry::Stone).Roughness>Material(Sector::Security,Foundry::Stone).Roughness);
    static_assert(Material(Sector::Tideworks,Foundry::Iron).Metallic>Material(Sector::Prison,Foundry::Iron).Metallic);
    for(auto L:SecurityLights)assert(L.X>=5600&&L.X<=11400&&std::abs(L.Y)<=1000&&L.Lumens>0&&L.Radius>0);
    for(int i=0;i<=100;++i){
        const float fade=i*.01f;
        assert(ExitLight(false,false,fade)==0.f);
        assert(ExitLight(true,true,fade)==180.f);
        assert(ExitLight(true,false,fade)>=0.f&&ExitLight(true,false,fade)<=1250.f);
    }
    static_assert(CrewLight(false)==0.f&&CrewLight(true)==1600.f);
    for(float hz:{30.f,60.f,120.f}){
        BossTactics::Recognition r;const float dt=1/hz;
        assert(!r.Step(dt,false,true,true)&&!r.Active());
        assert(!r.Step(dt,true,false,true)&&!r.Active());
        assert(r.Step(dt,true,true,true)&&r.Active());
        for(int i=0;i<int(hz*3);++i)assert(!r.Step(dt,true,true,true));
        assert(!r.Active()&&!r.Step(dt,true,true,true));
        BossTactics::Recognition retreatIntro;assert(retreatIntro.Step(dt,true,true,true));
        assert(!retreatIntro.Step(dt,false,true,true)&&!retreatIntro.Active());
        assert(!retreatIntro.Step(dt,true,true,true));
        BossTactics::Recognition dead;assert(!dead.Step(dt,true,true,false));
        assert(dead.Step(dt,true,true,true));dead.Finish();assert(!dead.Active());
    }
    unsigned s=0;
    for(auto bit:{Gear,Defeated,Card,Charge,Breach,Uniform}){
        for(auto other:{Gear,Defeated,Card,Charge,Breach,Uniform})
            assert((Next(s,other)!=s)==(other==bit));
        s=Next(s,bit);assert(Valid(s));assert(Next(s,bit)==s);
    }
    assert(s==63&&!Valid(2)&&!Valid(5)&&!Valid(64));
    for(float hz:{30.f,60.f,120.f}){
        Encounter e;const float dt=1/hz;
        assert(!e.Hit());
        for(unsigned hit=0;hit<3;++hit){
            while(e.State!=Phase::Ready)e.Step(dt,true,true);
            assert(e.Step(dt,true,false)==Event::None);
            assert(e.Step(dt,true,true)==Event::Aim);
            assert(!e.Hit());
            float t=0;Event event=Event::None;
            while(event!=Event::Strike&&t<2){event=e.Step(dt,true,false);t+=dt;}
            assert(event==Event::Strike&&t>=TelegraphFor(hit)-.001f&&t<TelegraphFor(hit)+dt+.001f);
            assert(e.Left==RecoveryFor(hit)&&e.Left>=1.9f);
            assert(TelegraphFor(hit)>=Telegraph);
            assert(!CanStrike(false,0)&&!CanStrike(true,111)&&CanStrike(true,110));
            assert(e.Hit()&&!e.Hit());
        }
        assert(e.Won()&&e.Hits==3);
        assert(e.Step(dt,true,true)==Event::None);
    }
    // All three authored positions lie inside the arena's open centre.
    assert(RepositionY(0)==0 && RepositionY(1)==-180 && RepositionY(2)==180);
    assert(RepositionSpeed*CooldownFor(1)>=180 && RepositionSpeed*CooldownFor(2)>=360);
    Encounter retreat;
    assert(retreat.Step(.01f,true,true)==Event::Aim);
    retreat.Step(.1f,false,false);
    assert(retreat.State==Phase::Ready && retreat.Hits==0);
    Wardrobe::State w;
    assert(!w.Start(Wardrobe::Enemy,true));
    w.Restore(false,Wardrobe::Enemy,false);assert(w.Worn==Wardrobe::Field);
    assert(w.AcquireEnemy()&&!w.AcquireEnemy());
    assert(w.Start(Wardrobe::Enemy,true));assert(w.Tick(3,true)==1);
    w.Restore(false,Wardrobe::Enemy,true);assert(w.Worn==Wardrobe::Enemy);
}
