#pragma once
#include "FoundrySuit.h"

namespace Foundry
{
// Linear RGB and perceptual roughness, evaluated once per rest vertex.
struct Swatch { double R,G,B,Roughness; };
inline Swatch Paint(Finish F, Point P)
{
    const unsigned Hex=Palette[F];
    auto Linear=[](unsigned C){return std::pow((C&255)/255.,2.2);};
    Swatch S{Linear(Hex>>16),Linear(Hex>>8),Linear(Hex),.48};
    const double X=P.X,Y=std::abs(P.Y),Z=P.Z;
    auto Bell=[](double D){return std::exp(-D*D);};
    const double Grain=std::sin(X*2.63+Y*4.11+Z*.79)*std::sin(Y*1.74-Z*3.83);
    double Value=1.;
    if(F==Skin || F==Umber)
    {
        // Local contrast across the eye sockets, jaw, cheek and temples.
        const double Face=Bell((X-16.)/5.);
        const double Orbit=Face*Bell((Z-70.2)/1.7)*Bell((Y-3.3)/2.23);
        const double Cheek=Face*Bell((Z-67.2)/1.95)*Bell((Y-4.95)/2.1);
        const double Beard=Bell((Z-60.)/4.15)*Bell((X-14.)/7.);
        const double Temple=Bell((X-9.)/3.7)*Bell((Z-74.)/3.4);
        const double Stubble=Beard*(F==Umber ? .48 : .28);
        Value=1.-.43*Orbit-.15*Temple-.34*Bell((Z-55.)/3.)-.14*Bell((Z-69.)/1.1)*Face;
        S.R*=1.+Cheek*.10-Stubble;
        S.G*=1.-Cheek*.17-Stubble*.72;
        S.B*=1.-Cheek*.15-Stubble*.5;
        Value+=Grain*(.035+Stubble*.24);
        S.Roughness=.60-.16*Face*Bell((Z-69.)/4.)+.035*Grain;
    }
    else if(F==Hair)
    {
        Value=.71+.28*Grain+.23*std::sin(Y*4.+Z*.79+X*.72);
        S.Roughness=.67+.06*Grain;
    }
    else if(F==Moss || F==Olive || F==Denim || F==Navy || F==Petrol)
    {
        Value=.83+.09*Grain+.095*std::sin(.33*X+.42*Y+.56*Z);
        Value-=.18*Bell((Z+62.)/6.)+.13*Bell((Z-4.)/2.);
        S.Roughness=.81+.04*Grain;
    }
    else if(F==Linen || F==Iris || F==Visor) S.Roughness=.23;
    else if(F==Black || F==Iron) S.Roughness=.55+.06*Grain;
    else if(F==Zinc) S.Roughness=.35;
    return {S.R*Value,S.G*Value,S.B*Value,S.Roughness};
}
}
