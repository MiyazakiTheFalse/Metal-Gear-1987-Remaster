// Optional argument writes the same six strikes used in the yard, mono PCM.
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightRules.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace Freight;
void Ring(Run& R){
    assert(R.Play(Station::Bell)==Sound::High);
    assert(R.Play(Station::Dispatch)==Sound::Low);
    assert(R.Play(Station::Return)==Sound::Middle);
    assert(R.Answered&&R.Stage==Phase::Drawn&&R.Witness);
}
void Depart(Run& R){
    R.Use(Station::Exit);assert(R.Stage==Phase::Released);
    R.Use(Station::Basket);R.Use(Station::Receipt);R.Use(Station::Exit);
    assert(R.Stage==Phase::Complete);
}
void SaveWav(const char* Name,const std::vector<std::int16_t>& Samples){
    auto* F=std::fopen(Name,"wb");assert(F);
    auto Write=[F](unsigned Value,int N=4){while(N--){std::fputc(Value&255,F);Value>>=8;}};
    const auto Size=unsigned(Samples.size()*2);
    std::fwrite("RIFF",1,4,F);Write(36+Size);std::fwrite("WAVEfmt ",1,8,F);
    Write(16);Write(1,2);Write(1,2);Write(Rate);Write(2*Rate);Write(2,2);Write(16,2);
    std::fwrite("data",1,4,F);Write(Size);
    for(auto S:Samples)Write(unsigned(S),2);
    assert(!std::ferror(F));std::fclose(F);
}
int main(int Argc,char** Argv){
    for(int First=0;First<3;++First)for(int Second=0;Second<3;++Second)for(int Third=0;Third<3;++Third){
        Run R;
        for(int V:{First,Second,Third})R.Play(static_cast<Station>(V));
        assert(R.Answered==(First==2&&Second==0&&Third==1));
        if(!R.Answered){assert(R.Stage==Phase::Waiting);Ring(R);}
    }
    for(int Hz:{30,60,120}){
        for(int SkipAt:{0,1,2,4,7}){
            Run R;Ring(R);
            ReplyShot Camera;
            assert(Camera.Begin());
            int Frames=0;
            while(Camera.Active){
                const double Prev=Camera.Push();
                Camera.Step(1./Hz,Frames==SkipAt*Hz);
                assert(Camera.Push()>=Prev && Camera.Push()<=1.000001);
                R.Step(1./Hz);
                ++Frames;assert(Frames<7*Hz);
            }
            assert(Frames<=SkipAt*Hz+1);
            assert(!Camera.Begin() && R.Answered && R.Stage==Phase::Drawn);
            R.Use(Station::Return);Depart(R);
        }
        for(int Path=0;Path<4;++Path){
            Run R;
            if(Path==1){R.Use(Station::Register);assert(R.Play(Station::Register)==Sound::Lesson);}
            if(Path>1)R.Use(Station::Dispatch);
            if(Path==3)R.Use(Station::Return);
            Ring(R);
            R.Use(Station::Bell);
            for(int I=0;I<Hz*15;++I)R.Step(1./Hz);
            assert(R.Stage==Phase::Drawn);
            Run Alternate=R;
            R.Use(Station::Dispatch);assert(!R.Amnesty);Depart(R);
            Alternate.Use(Station::Return);assert(Alternate.Amnesty);Depart(Alternate);
            assert(Alternate.Play(Station::Bell)==Sound::Silent);
        }
        Run Plain;Plain.Use(Station::Dispatch);Plain.Step(4.);Plain.Use(Station::Return);
        Plain.Use(Station::Bell);Plain.Step(3.);Plain.Use(Station::Dispatch);Depart(Plain);
        assert(!Plain.Answered&&!Plain.Amnesty);
    }
    Run Hint;
    Hint.Play(Station::Bell);
    const char* First=Hint.Goal();
    Hint.Step(8.);
    assert(Hint.Goal()!=First);
    Hint.Use(Station::Register);assert(Hint.Play(Station::Register)==Sound::Lesson && Hint.Notes==1);
    assert(Lights(Sound::Five,7.)==5 && Lights(Sound::Six,7.)==6);
    for(int J=0;J<2;++J){
        ReplyShot Camera;Camera.Begin();
        Camera.Step(Phrase[3+J].At-Phrase[2].At+.000001,false);
        assert(Camera.StrikeAt(J)>.999);
    }
    for(auto S:{Sound::Low,Sound::Middle,Sound::High,Sound::Lesson,Sound::Reply,Sound::Five,Sound::Six}){
        std::vector<std::int16_t> Samples(int(std::ceil(Length(S)*Rate)));
        Render(S,Samples.data(),int(Samples.size()));
        assert(Samples.back()==0 && Samples.front()==0);
        for(int I=0;I<Count(S);++I){
            const auto N=Note(S,I);
            assert(Lights(S,N.At)==I+1 && Lights(S,N.At-.001)==I);
            int Peak=0;
            for(int K=0;K<Rate/8;++K)Peak=std::max(Peak,std::abs(Samples[int(N.At*Rate)+K]));
            assert(Peak>4000&&Peak<25000);
        }
        if(S==Sound::Six&&Argc>=2)SaveWav(Argv[1],Samples);
    }
    if(Argc>=3){
        std::vector<std::int16_t> Mix(Rate*58/10),Voice(Mix.size());
        Render(Sound::Middle,Mix.data(),int(Mix.size()));
        Render(Sound::Reply,Voice.data(),int(Voice.size()));
        for(size_t I=0;I<Mix.size();++I){
            const int Sum=Mix[I]+Voice[I];
            assert(std::abs(Sum)<32768);
            Mix[I]=std::int16_t(Sum);
        }
        SaveWav(Argv[2],Mix);
    }
    puts("27 bell permutations, interruption, both departures, standard race and PCM checks passed.");
}
