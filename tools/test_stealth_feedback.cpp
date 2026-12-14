#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGStealthFeedbackRules.h"
#include <cassert>
int main(){
    using namespace StealthFeedback;
    static_assert(QuietShot(true,true));
    static_assert(!QuietShot(false,true)&&!QuietShot(true,false));
    static_assert(Noise(0,false,false,true)>0);
    static_assert(Noise(.1f,false,false,true)<Noise(.1f,false,true,false));
    static_assert(Noise(.95f,false,false,true)==.95f);
    static_assert(Noise(0,true,false,true)==.95f);
    static_assert(Noise(0,false,true,true)==.95f);
    static_assert(Noise(.1f,false,false,false)==.1f);
}
