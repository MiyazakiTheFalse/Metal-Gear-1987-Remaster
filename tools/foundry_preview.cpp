#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundrySurface.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/SortingFloor.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/TideworksArt.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundryFieldPose.h"
#include <cstdio>
#include <string>
#include <vector>
using namespace Foundry;
struct Draw {
    double X,Y,Z;
    bool Cross=false;
    void operator()(Finish F,double x,double y,double z,double a,double b,double c,double p=0,double r=0,double h=0) const {
        std::printf("B %06x %g %g %g %g %g %g %g %g %g\n",Palette[F],
                    X+(Cross?-y:x),Y+(Cross?x:y),Z+z,a,b,c,p,r,h+(Cross?90:0));
    }
    void operator()(const Industrial::Body& body) const {
        const char* asset=nullptr;
        switch(body.Role){
            case Industrial::WorksLeaf:asset="works_shutter_v1";break;
            case Industrial::CrewCabinet:asset="crew_cabinet_v1";break;
            case Industrial::StoresBin:asset="stores_bin_v1";break;
            case Industrial::ShiftLocker:asset="shift_locker_v1";break;
            default:body.Fallback(*this);return;
        }
        const auto fit=body.Fit();
        std::printf("G %06x %g %g %g %g %g %g %g %s\n",
                    Palette[Industrial::Models[body.Role].Tint],
                    X+(Cross?-body.Y:body.X),Y+(Cross?body.X:body.Y),Z+body.Z,
                    fit.XScale,fit.YScale,fit.ZScale,fit.Yaw+(Cross?90:0),asset);
    }
};
struct Model {
    double Y=0, Lean=0, Bow=0;
    bool Hanging=false;
    const FieldGait::Pose* Field=nullptr;
    double Placement=0.,Angle=0.;
    BodyRegion Part=BaseBody;
    void Region(BodyRegion Value){Part=Value;}
    std::vector<Swatch> Colors;
    Finish Material=Black;
    void Start(Finish F){Material=F;std::printf("M %06x",Palette[F]);}
    void Add(Point P){
        Colors.push_back(Paint(Material,P));
        auto Bend=[&](double Degrees,double X,double Z){
            const double A=Degrees*.01745329252, DX=P.X-X, DZ=P.Z-Z;
            P.X=X+DX*std::cos(A)+DZ*std::sin(A);
            P.Z=Z+DZ*std::cos(A)-DX*std::sin(A);
        };
        if(Field){
            const auto Q=Field->Vertex(Part,{P.X,P.Y,P.Z});
            P={Placement+Q.X*std::cos(Angle)-Q.Y*std::sin(Angle),
               Q.X*std::sin(Angle)+Q.Y*std::cos(Angle),Q.Z};
        }
        if(Part==Head) Bend(Bow,5,53);
        if(Part!=BaseBody) Bend(Lean,0,0);
        // The body preview normally subtracts (950,0,11). Mount the
        // jacket in the same position and orientation as the live hanger.
        if(Hanging){
            const auto& H=Sorting::Posts[Sorting::Peg];
            P={H.X+950.-P.Y,H.Y+5.+P.X,122.+P.Z};
        }
        std::printf(" %.4f %.4f %.4f",P.X,P.Y+Y,P.Z);
    }
    bool writingFaces=false;
    void BeginIndexed(Finish F){Material=F;writingFaces=false;std::printf("I %06x",Palette[F]);}
    void Triangle(int a,int b,int c){
        if(!writingFaces){std::printf(" |");writingFaces=true;}
        std::printf(" %d %d %d",a,b,c);
    }
    void EndIndexed(){End();}
    void End(){
        std::printf("\nC");
        for(auto S:Colors) std::printf(" %.5f %.5f %.5f %.4f",S.R,S.G,S.B,S.Roughness);
        std::puts("");
        Colors.clear();
    }
};
int main(int argc,char** argv) {
    const std::string Mode=argc>1 ? argv[1] : "";
    if(Mode=="field"){
        // Same rest geometry, paint and articulated transforms as the player.
        // Four independent velocity samples, each on the same flat reference.
        auto sample=[](double x,double degrees,Finish cloth,bool seized,double speed,
                       double direction,double phase,bool low,bool aim){
            const double rad=FieldGait::Pi/180.;
            FieldGait::Motion motion;
            for(int i=0;i<120;++i)motion.Advance(1./60.,speed*std::cos(direction*rad),
                speed*std::sin(direction*rad),true,low,aim,false,false);
            motion.Cycle=phase;
            const FieldGait::Pose frame(motion,speed>400?14.:6.,low?-5.:-3.,0.,0.,0.,0.,false);
            Model suit;
            suit.Field=&frame;
            suit.Placement=x;
            suit.Angle=degrees*rad;
            Suit(suit,cloth,seized,true,Workwear::Standard,true);
        };
        sample(-178.,36.,Moss,false,600.,0.,.02,false,false);
        sample(-58.,48.,Navy,true,170.,0.,.46,true,false);
        sample(48.,132.,Moss,true,350.,0.,.50,false,false);
        sample(157.,48.,Petrol,false,210.,90.,.19,false,true);
        return 0;
    }
    Draw world{};
    Draw exitPanel{470,0,0};
    if(Mode=="sorting" || Mode=="issue"){
        Sorting::Art(world,[](int x,int y,int z,unsigned col,int power,int radius,bool shadow){
            std::printf("L %06x %d %d %d %d %d %d\n",col,x,y,z,power,radius,int(shadow));
        });
        Model Vest;
        Vest.Hanging=true;
        Suit(Vest,Petrol,false,false,Workwear::Hanger);
        for(auto D:Sorting::Grilles){
            Draw grille{double(D.X),double(D.Y),Mode=="issue"?485.:165.};
            Sorting::GrilleArt(grille);
        }
        if(Mode=="issue")return 0;
        Draw b{-1700,0,190};
        WorksArt::Shutter(b,Sorting::Gate.W,Sorting::Gate.D,Sorting::Gate.H);
        return 0;
    }
    if(Mode=="annex" || Mode=="gallery" || Mode=="lanes"){
        Annex(world,[](int x,int y,int z,unsigned col,int power,int radius,bool shadow){
            std::printf("L %06x %d %d %d %d %d %d\n",col,x,y,z,power,radius,int(shadow));
        });
        for(const auto& C:Tideworks::Controls){
            Draw console{double(C.X),double(C.Y),-38};
            Console(console,C.Marks,false);
        }
        for(const auto& R:Tideworks::Blocks) if(R.Gate){
            Draw b{double(R.X),double(R.Y),90};
            WorksArt::Shutter(b,R.W,R.D,R.H);
        }
        // Inspection state with the west entrance open, east leaf closed.
        const auto door=Gallery::Doors[1];
        Draw east{double(door.X),double(door.Y),90,true};
        WorksArt::Shutter(east,door.D,door.W,door.H);
        const auto locker=Gallery::IssueCabinet;
        Draw cabinet{double(locker.X),double(locker.Y),locker.H*.5-100};
        WorksArt::Cabinet(cabinet);
        Draw kit{double(locker.X),locker.Y+96.,59};
        WorksArt::Bundle(kit);
        return 0;
    }
    if(Mode=="records" || Mode=="threshold"){
        auto Lights=[](int x,int y,int z,unsigned col,int power,int radius,bool shadow){
            std::printf("L %06x %d %d %d %d %d %d\n",col,x,y,z,power,radius,int(shadow));
        };
        Hall(world,Lights);
        RescueFixtures(world,Lights);
        const auto rack=Tideworks::TagLocker;
        Draw tag{double(rack.X),double(rack.Y),rack.H*.5-100};
        WorksArt::SpareTag(tag);
        Panel(exitPanel,2);
        Draw bunk{110,240,-62};
        Bunk(bunk);
        return 0;
    }
    Model body;
    if(Mode=="foreman"){Suit(body,Petrol);return 0;}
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
    Hall(world,[](int x,int y,int z,unsigned col,int power,int radius,bool shadow){
        std::printf("L %06x %d %d %d %d %d %d\n",col,x,y,z,power,radius,int(shadow));
    });
    Draw entryPanel{-300,0,0};
    if(Mode!="open") Panel(entryPanel,1);
    Panel(exitPanel,2);
    for(int x : {-900,110}){
        Draw bunk{double(x),240,-62};
        Bunk(bunk);
    }
}
