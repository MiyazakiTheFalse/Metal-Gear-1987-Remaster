#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightRules.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace Freight;
static bool Has(const char* Text,const char* Needle){return std::strstr(Text,Needle)!=nullptr;}
static void Advance(Run& R,int Hz,int Seconds){
    for(int I=0;I<Hz*Seconds;++I)R.Step(1./Hz);
}
static void Out(Run R,bool Take,int Hz){
    if(!R.Open()||R.Amnesty!=Take)std::fprintf(stderr,"stage=%d take=%d cab=%f witness=%d bluff=%d log=%d reg=%d hz=%d line=%s\n",int(R.Stage),Take,R.Cab,R.Witness,R.BluffUsed,R.Log,R.Register,Hz,R.Line);
    assert(R.Open()&&R.Amnesty==Take);
    assert(!R.Actionable(Station::Exit)&&!R.Visible(Station::Register));
    Run Quick=R;
    Quick.Use(Station::Receipt);
    assert(Quick.Copy&&Quick.Actionable(Station::Exit)&&!Quick.Visible(Station::Receipt));
    Quick.Use(Station::Exit);
    assert(Quick.Stage==Phase::Complete&&!Quick.Bag&&!Has(Quick.Radio(),"Nine minutes"));
    R.Use(Station::Basket);R.Use(Station::Exit);
    assert(R.Bag&&R.Stage==Phase::Released);
    R.Use(Station::Receipt);R.Use(Station::Exit);
    assert(R.Outcome()==(Take?(R.Challenged?3u:2u):1u));
    assert(Has(Lead(R.Outcome()),"Annex 3"));
    assert(R.Stage==Phase::Complete && Has(R.Radio(),"Nine minutes"));
    Advance(R,Hz,4);assert(Has(R.Radio(),"Destroy"));
    Advance(R,Hz,4);
    assert(Has(R.Radio(),Take?"Len   /":"Vale   /"));
    if(R.BluffWorked)assert(Has(R.Radio(),"fell for"));
    if(R.BluffUsed&&!R.BluffWorked)assert(!Has(R.Radio(),"fell for"));
    if(R.Challenged)assert(Has(R.Radio(),Take?"East intake":"changed"));
    const auto Last=R.Radio();
    for(int I=0;I<7;++I)R.Use(static_cast<Station>(I));
    R.Signal();R.Bluff();Advance(R,Hz,12);
    assert(R.Radio()==Last && R.Amnesty==Take && R.Copy);
}
static void Outcomes(Run R,int Hz){
    Advance(R,Hz,30);
    assert(R.Stage==Phase::Drawn && R.Witness);
    Run Other=R;
    R.Use(Station::Return);Other.Use(Station::Dispatch);
    Out(R,true,Hz);Out(Other,false,Hz);
}
static void Routes(int Hz){
    for(int Mask=0;Mask<16;++Mask){
        Run R;
        R.Crew=Mask&1;
        if(Mask&2)R.Arrive(true);
        if(Mask&4)R.Use(Station::Register);
        R.Caller=Mask&8;
        bool Proof=(Mask&4)&&(Mask&3);
        assert(R.CanChallenge()==Proof);
        Run D=R;
        D.Use(Station::Intercom);
        assert(D.Challenged==Proof);
        if(Proof)Outcomes(D,Hz);
        else assert(D.Stage==Phase::Waiting);
        Run B=R;B.Bluff();
        assert(B.BluffLive==bool(Mask&4));
        if(B.BluffLive){
            B.Signal();Advance(B,Hz,3);B.Bluff();
            assert(std::abs(B.Window()-7)<.001);
            Run Leave=B;Leave.Use(Station::Dispatch);assert(Leave.BluffWorked);
            Out(Leave,false,Hz);
            if(Proof){
                Run Change=B;
                Change.Use(Station::Intercom);
                assert(!Change.BluffLive&&Change.Challenged);
                Outcomes(Change,Hz);
            }
            Advance(B,Hz,8);B.Bluff();
            assert(!B.BluffLive&&!B.CanBluff()&&B.Stage==Phase::Waiting);
            B.Arrive(true);B.Use(Station::Intercom);
            Outcomes(B,Hz);
        }
        R.Use(Station::Dispatch);R.Bluff();R.Use(Station::Intercom);
        assert(R.Stage==Phase::Racing);
        Advance(R,Hz,16);assert(R.Resets==1);
        R.Use(Station::Dispatch);Advance(R,Hz,4);R.Use(Station::Return);
        Advance(R,Hz,5);R.Use(Station::Intercom);
        if(R.Read)Outcomes(R,Hz);
        else{
            Advance(R,Hz,6);R.Use(Station::Dispatch);Out(R,false,Hz);
        }
    }
    Run Both;
    Both.Arrive(true,true);
    assert(Both.Proof()&&!Both.Register&&Both.Actionable(Station::Intercom));
    Both.Use(Station::Intercom);Outcomes(Both,Hz);
    for(bool HaveTag:{false,true})for(bool Help:{false,true}){
        Run Check;
        Check.Caller=HaveTag;Check.Crew=Help;
        Check.Use(Station::Dispatch);
        assert(std::abs(Check.RaceLeft()-1640./212.-(Help?3.:0.))<.0001);
        if(Help){Check.Signal();assert(!Check.Recognised);Advance(Check,Hz,4);}
        else Advance(Check,Hz,1);
        Check.Signal();
        assert(Check.Recognised==HaveTag);
        const double Before=Check.RaceLeft();
        Advance(Check,Hz,1);
        assert(std::abs(Check.RaceLeft()-Before+1)<.0001);
        Check.Signal();assert(std::abs(Check.RaceLeft()-Before+1)<.0001);
    }
    Run Yard;Yard.YardOnly=true;assert(!Yard.CanCheckSeal());
    Yard.Use(Station::Register);assert(Yard.CanCheckSeal());
    Yard.Use(Station::Return);assert(Yard.CanChallenge()&&!Yard.CanCheckSeal());
    Yard.Use(Station::Intercom);Outcomes(Yard,Hz);
    Run Late;
    Late.Use(Station::Register);Late.Bluff();Advance(Late,Hz,11);
    Late.Use(Station::Dispatch);Advance(Late,Hz,5);Late.Use(Station::Return);
    Late.Use(Station::Intercom);Outcomes(Late,Hz);
}
static void Camera(int Hz){
    for(int Skip:{0,1,4,5,7,9,11}){
        ManifestShot C;assert(C.Begin());
        int FramesPlayed=0;
        while(C.Active){
            assert(C.Progress()>=0&&C.Progress()<=1);
            C.Step(1./Hz,true,FramesPlayed==Skip*Hz);
            ++FramesPlayed;assert(FramesPlayed<=10*Hz+2);
        }
        assert(FramesPlayed==Skip*Hz+1||(Skip==11&&FramesPlayed>=Hz*10));
        assert(!C.Begin());
    }
    ManifestShot C;C.Begin();C.Step(1,true,false);
    assert(C.Active&&Has(C.Caption(),"rescue"));
    C.Step(3,true,false);assert(C.Cut()==1&&Has(C.Caption(),"VALE"));
    C.Step(2.5,false,false);assert(C.Cut()==2&&Has(C.Caption(),"yesterday"));
    C.Step(.1,true,false);assert(!C.Active);
}
static void Track(const char* Path){
    std::vector<std::int16_t> Mix(Rate*10);
    auto Put=[&](Foley Id,int At){
        std::vector<std::int16_t> V(Frames(Id));
        Render(Id,V.data());
        assert(V.front()==0 && V.back()==0);
        int Peak=0;
        for(int I=0;I<Frames(Id);++I){
            Peak=std::max(Peak,std::abs(int(V[I])));
            Mix.at(At+I)=V[I];
        }
        assert(Peak>2000&&Peak<28000);
    };
    Put(Foley::Brake,0);Put(Foley::Radio,Rate);
    Put(Foley::Paper,Rate*4);Put(Foley::Radio,Rate*13/2);
    // Validate the in-game cues without including them in the cab insert.
    auto Edit=Mix;
    Put(Foley::Bell,0);Put(Foley::Cloth,Rate);
    Mix.swap(Edit);
    if(Path){
        auto* F=std::fopen(Path,"wb");assert(F);
        for(auto S:Mix){std::fputc(unsigned(S)&255,F);std::fputc((unsigned(S)>>8)&255,F);}
        assert(!std::ferror(F));std::fclose(F);
    }
}
int main(int Argc,char** Argv){
    for(int Hz:{30,60,120}){Camera(Hz);Routes(Hz);}
    for(unsigned S=0;S<512;++S){
        assert(CompletedRescue(2,63,S)==bool(Tideworks::Valid(S)&&(S&Tideworks::Quay)));
        assert(!CompletedRescue(1,63,S)&&!CompletedRescue(2,31,S));
    }
    assert(!*Lead(0)&&!*Lead(4)&&!Run().Outcome());
    Track(Argc>1?Argv[1]:nullptr);
    puts("Manifest routes, skip and hold inputs, radio endings and Foley checks passed");
}
