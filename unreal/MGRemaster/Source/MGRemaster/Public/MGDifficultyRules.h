#pragma once
namespace Difficulty {
enum class Mode : unsigned char {Easy,Normal,Hard};
constexpr Mode Decode(int value){return value==0?Mode::Easy:value==2?Mode::Hard:Mode::Normal;}
struct Profile {float Vision,Hearing;bool Radar;};
constexpr Profile Rules(Mode m){
    return m==Mode::Easy?Profile{.80f,.85f,true}:m==Mode::Hard?Profile{1.15f,1.10f,false}:Profile{1.f,1.f,true};
}
constexpr bool RadarAvailable(Mode m,bool assist){return assist||Rules(m).Radar;}
constexpr int Cycle(int value,int count,int delta){return (value+(delta<0?count-1:1))%count;}
// Discrete levels suit the existing keyboard/controller cycle. Invalid
// local configuration recovers to original gain, never an accidental mute.
constexpr int AudioLevel(int v){return v>=0&&v<=4?v:4;}
constexpr float AudioGain(int v){return float(AudioLevel(v))*.25f;}
inline constexpr int OptionCount=8;
struct Preferences{
    int Sensitivity=1;
    bool InvertY=false,AutomaticHints=true,RadarAssist=false;
    int ScoreVolume=4,RadioRingVolume=4,FeedbackVolume=4;
    bool ReducedPresentationMotion=false;
    void Normalize(){
        if(Sensitivity<0||Sensitivity>2)Sensitivity=1;
        ScoreVolume=AudioLevel(ScoreVolume);RadioRingVolume=AudioLevel(RadioRingVolume);
        FeedbackVolume=AudioLevel(FeedbackVolume);
    }
    float ScoreGain()const{return AudioGain(ScoreVolume);}
    float RingGain()const{return AudioGain(RadioRingVolume);}
    float FeedbackGain()const{return AudioGain(FeedbackVolume);}
    float LookScale()const{return Sensitivity==0?.65f:Sensitivity==2?1.4f:1.f;}
    float PitchScale()const{return LookScale()*(InvertY?-1.f:1.f);}
    void Change(int row){
        switch(row){
        case 0:Sensitivity=Cycle(Sensitivity,3,1);break;
        case 1:InvertY=!InvertY;break;
        case 2:AutomaticHints=!AutomaticHints;break;
        case 3:RadarAssist=!RadarAssist;break;
        case 4:ScoreVolume=Cycle(AudioLevel(ScoreVolume),5,1);break;
        case 5:RadioRingVolume=Cycle(AudioLevel(RadioRingVolume),5,1);break;
        case 6:FeedbackVolume=Cycle(AudioLevel(FeedbackVolume),5,1);break;
        case 7:ReducedPresentationMotion=!ReducedPresentationMotion;break;
        }
    }
};
}
