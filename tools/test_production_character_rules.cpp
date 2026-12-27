#include "MGProductionCharacterRules.h"
#include <cassert>
#include <set>
#include <string>

using namespace MGProduction;
int main(){
    std::set<std::string> player,guard;
    for(unsigned x=0;x<(1u<<15);++x){
        PlayerState s;
        bool* bits[]={&s.Down,&s.Hurt,&s.Evade,&s.Melee,&s.Recoil,&s.Knock,&s.Peek,&s.Prone,&s.Cover,&s.Crouch,&s.Aim,&s.Moving,&s.Running,&s.Radio,&s.Change};
        for(int i=0;i<15;++i)*bits[i]=(x>>i)&1;
        auto clip=PlayerClip(s);player.insert(clip);
        if(s.Down)assert(Is(clip,"Down")&&!Loop(clip));
        else if(s.Hurt)assert(Is(clip,"Hit"));
        else if(!s.Evade&&!s.Melee&&!s.Recoil&&!s.Knock&&!s.Peek&&!s.Prone&&!s.Cover&&s.Crouch&&s.Moving)
            assert(Is(clip,s.Aim?"CrouchAimWalk":"CrouchWalk")&&Locomotion(clip));
    }
    for(unsigned x=0;x<(1u<<11);++x){
        GuardState s;
        bool* bits[]={&s.Down,&s.Hurt,&s.Rest,&s.Windup,&s.Attack,&s.Radio,&s.Moving,&s.Running,&s.Recover,&s.Search,&s.Wary};
        for(int i=0;i<11;++i)*bits[i]=(x>>i)&1;
        auto clip=GuardClip(s);guard.insert(clip);
        if(s.Down)assert(Is(clip,"Down")&&!Loop(clip));
        if(!s.Down&&!s.Hurt&&!s.Rest&&s.Windup)assert(Is(clip,"AttackWindup")&&!Loop(clip));
    }
    assert(player==std::set<std::string>(std::begin(PlayerClips),std::end(PlayerClips)));
    assert(guard==std::set<std::string>(std::begin(GuardClips),std::end(GuardClips)));
    assert(Is(Variant(false,false,false),"Default"));
    assert(Is(Variant(false,false,true),"Seized"));
    assert(Is(Variant(true,false,true),"Maintenance"));
    assert(Is(Variant(false,true,false),"Enemy"));
    assert(Is(Variant(false,true,true),"EnemySeized"));
    assert(!Loop("Attack")&&!Loop("Down")&&Loop("CrouchAimWalk"));
}
