#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundrySuit.h"
#include <cstdio>
using namespace Foundry;
struct Draw {
    double X,Y,Z;
    void operator()(Finish F,double x,double y,double z,double a,double b,double c,double p=0,double r=0,double h=0) const {
        std::printf("B %06x %g %g %g %g %g %g %g %g %g\n",Palette[F],X+x,Y+y,Z+z,a,b,c,p,r,h);
    }
};
struct Model {
    void Start(Finish F){std::printf("M %06x",Palette[F]);}
    void Add(Point P){std::printf(" %.4f %.4f %.4f",P.X,P.Y,P.Z);}
    void End(){std::puts("");}
};
int main(int argc,char**) {
    Model body; Suit(body,Moss);
    Hall(Draw{},[](int x,int y,int z,unsigned col,int power,int radius,bool shadow){
        std::printf("L %06x %d %d %d %d %d %d\n",col,x,y,z,power,radius,int(shadow));
    });
    if(argc==1) Panel(Draw{-300,0,0},1);
    Panel(Draw{470,0,0},2);
    for(int x : {-900,110}) Bunk(Draw{double(x),240,-62});
}
