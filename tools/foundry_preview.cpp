#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundrySuit.h"
#include <cstdio>
#include <string>
using namespace Foundry;
struct Draw {
    double X,Y,Z;
    void operator()(Finish F,double x,double y,double z,double a,double b,double c,double p=0,double r=0,double h=0) const {
        std::printf("B %06x %g %g %g %g %g %g %g %g %g\n",Palette[F],X+x,Y+y,Z+z,a,b,c,p,r,h);
    }
};
struct Model {
    double Y=0, Lean=0, Bow=0;
    BodyRegion Part=BaseBody;
    void Region(BodyRegion Value){Part=Value;}
    void Start(Finish F){std::printf("M %06x",Palette[F]);}
    void Add(Point P){
        auto Bend=[&](double Degrees,double X,double Z){
            const double A=Degrees*.01745329252, DX=P.X-X, DZ=P.Z-Z;
            P.X=X+DX*std::cos(A)+DZ*std::sin(A);
            P.Z=Z+DZ*std::cos(A)-DX*std::sin(A);
        };
        if(Part==Head) Bend(Bow,5,53);
        if(Part!=BaseBody) Bend(Lean,0,0);
        std::printf(" %.4f %.4f %.4f",P.X,P.Y+Y,P.Z);
    }
    void End(){std::puts("");}
};
int main(int argc,char** argv) {
    const std::string Mode=argc>1 ? argv[1] : "";
    Model body;
    if(Mode=="pair" || Mode=="prisoner" || Mode=="alert" || Mode=="look"){
        if(Mode=="pair"){
            body.Y=-50;
            Suit(body,Moss,true);
            body.Y=50;
        }
        const auto Pose=Recovery(Mode=="alert" ? 1.35 : Mode=="look" ? .2 : 0.);
        body.Lean=Pose.Lean;
        body.Bow=Pose.Bow;
        Suit(body,Denim);
    } else Suit(body,Mode=="patrol" ? Petrol : Moss,Mode=="seized");
    Hall(Draw{},[](int x,int y,int z,unsigned col,int power,int radius,bool shadow){
        std::printf("L %06x %d %d %d %d %d %d\n",col,x,y,z,power,radius,int(shadow));
    });
    if(Mode!="open") Panel(Draw{-300,0,0},1);
    Panel(Draw{470,0,0},2);
    for(int x : {-900,110}) Bunk(Draw{double(x),240,-62});
}
