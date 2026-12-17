#pragma once
namespace Keycards {
constexpr unsigned Bit(int card){return card>=1&&card<=8?1u<<(card-1):0u;}
constexpr bool Owns(unsigned mask,int card){return (mask&Bit(card))!=0;}
constexpr bool Opens(unsigned mask,int card,bool prerequisite){return prerequisite&&Owns(mask,card);}
constexpr unsigned Existing(bool one,bool two,bool three){
    return (one?Bit(1):0u)|(two?Bit(2):0u)|(three?Bit(3):0u);
}
// Reconstruct exactly the cards earned by validated mission milestones.
constexpr unsigned FieldMask(bool recovered,bool campaign,bool one,bool two,bool three,
                             bool four,bool five,bool six){
    if(!recovered)return 0u;
    return Existing(campaign&&one,campaign&&two,three)
        |(four?Bit(4):0u)|(five?Bit(5):0u)|(six?Bit(6):0u);
}
// A mission computes the next legal milestone. Do not change physical access
// or equipment until the checkpoint acknowledges that milestone.
template<class State,class Save> bool Commit(State& state,State next,Save save){
    if(state==next)return false;
    const State old=state;state=next;
    if(save())return true;
    state=old;return false;
}
}
