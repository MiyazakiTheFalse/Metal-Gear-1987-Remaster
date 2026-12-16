#pragma once
#include <cmath>
#include <algorithm>
namespace SecurityResponse {
// Layer separation is a conservative prototype rule for stacked ordinary rooms.
constexpr bool SameFloor(double dz){return dz>-110.&&dz<110.;}
constexpr bool CanDistract(bool sameFloor,bool down,bool combatMemory,unsigned awareness){
    return sameFloor&&!down&&!combatMemory&&awareness<2;
}
// Authored fictional game stimuli, not physical acoustics. A tagged prop
// must be the first actual contact, not a floor, person or mission device.
constexpr bool PropTap(bool resonant,bool protectedProp,bool blocking,double distance,double normalZ){
    return resonant&&!protectedProp&&blocking&&distance>=0.&&distance<=165.&&normalZ>-.22&&normalZ<.22;
}
constexpr float PropRadius(bool metal){return metal?850.f:500.f;}
constexpr bool SoundReach(double distance,float radius,bool occluded){
    return distance>=0.&&radius>0.f&&distance<=radius*(occluded?.55f:1.f);
}
enum class Evidence{None,Sound,Radio,Body};
// Observed colleagues are stronger evidence than an unexplained sound. Neither
// a knock nor a radio cue can erase that evidence or confirmed combat memory.
constexpr bool CanInspectBody(bool enabled,bool fixedPost,bool resting,bool reserve,bool combat,unsigned awareness,Evidence active){
    return enabled&&!fixedPost&&!resting&&!reserve&&!combat&&awareness<2&&active!=Evidence::Body;
}
constexpr bool SoundMayRedirect(Evidence active,bool fixedPost){
    return !fixedPost&&(active==Evidence::None||active==Evidence::Sound);
}
constexpr float SearchDuration(Evidence evidence){return evidence==Evidence::Body?6.f:evidence==Evidence::Radio?5.f:4.5f;}
struct TravelClock{
    float Elapsed=0.f,Stalled=0.f;
    void Reset(){Elapsed=Stalled=0.f;}
    bool Step(float dt,double before,double after,float speed,float limit,float stallLimit){
        if(!std::isfinite(dt)||dt<=0.f||!std::isfinite(before)||!std::isfinite(after))return false;
        const float t=std::min(dt,.1f);
        Elapsed+=t;
        Stalled=before-after>=speed*t*.08?0.f:Stalled+t;
        return Elapsed>=limit||Stalled>=stallLimit;
    }
};
inline float SearchYaw(float anchor,float elapsed){
    return anchor+32.f*std::sin(std::max(0.f,elapsed)*2.2f);
}
enum class KnockAction{Ignore,Begin,Redirect,Renew};
constexpr KnockAction ChooseKnock(bool eligible,bool active,bool sameSource,bool searching,bool returning,unsigned renewals){
    if(!eligible)return KnockAction::Ignore;
    if(!active)return KnockAction::Begin;
    if(returning||renewals>=3)return KnockAction::Ignore;
    if(sameSource)return searching?KnockAction::Renew:KnockAction::Ignore;
    return KnockAction::Redirect;
}
constexpr float RenewSearch(float left){return left+.75f<4.5f?left+.75f:4.5f;}
constexpr bool BodyVisible(bool down,bool sameLevel,bool clear,double distance,double facing){
    return down&&sameLevel&&clear&&distance<=650.&&(distance<100.||facing>=.57);
}
constexpr bool Wake(bool credibleSound,bool contact,bool message){
    return credibleSound||contact||message;
}
// Dispatch only one authored mobile team member per completed report.
// The reserve is a real existing actor, not a new reinforcement spawn.
// A body inspection or earlier radio response cannot be overwritten.
constexpr int ResponseRank(bool local,bool mobile,bool down,bool combat,unsigned awareness,
                           Evidence active,bool reserve,bool returning){
    if(!CanDistract(local,down,combat,awareness)||!mobile||returning||
       active==Evidence::Body||active==Evidence::Radio)return 0;
    if(reserve&&active==Evidence::None)return 3;
    return active==Evidence::None?2:1;
}
constexpr bool BetterResponder(int rank,double distance,int index,int bestRank,double bestDistance,int bestIndex){
    return rank>0&&(rank>bestRank||(rank==bestRank&&
        (distance<bestDistance||(distance==bestDistance&&index<bestIndex))));
}
enum class Event{None,Start,Cancel,Sent};
struct Report {
    float Left=0.f,Cooldown=0.f;
    bool SentForContact=false;
    Event Step(float dt,bool confirmed,bool interrupted,bool contactActive){
        if(!std::isfinite(dt)||dt<=0.f)return Event::None;
        if(Cooldown>0.f)Cooldown=std::max(0.f,Cooldown-dt);
        // Reacquisition during the same alert/evasion episode must not
        // duplicate a completed dispatch. Only full recovery rearms it.
        if(!contactActive)SentForContact=false;
        if(!confirmed||interrupted||!contactActive){
            const bool was=Left>0.f;Left=0.f;
            if(was)Cooldown=1.f;
            return was?Event::Cancel:Event::None;
        }
        if(SentForContact||Cooldown>0.f)return Event::None;
        if(Left<=0.f){Left=1.25f;return Event::Start;}
        Left-=dt;
        if(Left>0.f)return Event::None;
        Left=0.f;Cooldown=5.f;SentForContact=true;return Event::Sent;
    }
};
}
