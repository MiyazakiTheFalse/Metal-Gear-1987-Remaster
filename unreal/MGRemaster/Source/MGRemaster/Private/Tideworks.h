#pragma once

// Original service annex. All distances are centimetres. +Y is screen down
// on the plan. Keep route state independent from the six mission bits.
namespace Tideworks
{
enum Bits : unsigned { Tag=1, Intake=2, Relay=4, Vent=8, Wheel=16, Override=32, Record=64, Quay=128 };
constexpr unsigned Open=Relay|Wheel|Override;
struct Rect { int X,Y,W,D,H; unsigned Gate=0; };
inline constexpr Rect DocketDesk{32,-407,196,86,100};
inline constexpr Rect TagLocker{950,215,180,70,120};
inline constexpr Rect Screen{-68,81,46,204,214};
inline constexpr Rect Blocks[]={
    // Original rooms. A low shelf invites inspection, then a tall screen
    // interrupts the straight reveal without obstructing the aperture.
    {-725, -315, 175,62,104},{-550,135,72,240,158},
    Screen,DocketDesk,{-181,-414,112,94,251},{271,-321,64,190,139},
    {705,-65,56,272,173},TagLocker,{1200,-200,180,70,120},
    // Intake. West returns fit against the two halves of the east portal.
    {1400,-850,40,700,380},{1400,850,40,700,380},
    {3500,-1200,4240,40,380},{3500,1200,4240,40,380},{5600,0,40,2400,380},
    {1960,0,214,520,248},{1810,-870,272,153,154},{1710,837,115,360,228},
    // One bar, two bars, three bars. Crossovers at x=2140 and x=3100.
    {2560,-384,612,64,380},{3575,-384,650,64,380},
    {2560,384,612,64,380},{3575,384,650,64,380},
    {2630,-586,240,112,120},{3400,-1030,145,210,167},
    {2620,628,125,434,284},{3230,948,140,479,238},
    {2620,12,128,330,196},{3340,-198,103,260,140},
    // Continuous bulkhead. Three clear widths of 280 cm.
    {3920,-1070,48,260,380},{3920,-400,48,520,380},
    {3920,400,48,520,380},{3920,1070,48,260,380},
    {3920,-800,48,280,380,Relay},{3920,800,48,280,380,Wheel},{3920,0,48,280,380,Override},
    // Quay. A baffle forces the final turn. The archive is a return loop.
    {4590,-380,208,865,257},{4830,388,823,92,214},
    {5180,-736,310,118,114},{5460,800,94,418,380}
};
struct Station
{
    int X,Y,Marks;
    unsigned Bit,Needs;
    const char *Label,*Result,*Denied;
};
inline constexpr Station Controls[]={
    {-720,-202,3,Tag,0,"Read service tag","Tag III   /   North gallery, centre override and one shift call.",""},
    {2290,-1110,1,Relay,Intake,"Pull relay I","North shutter I is open. Follow the single bars.","Enter the pump hall first."},
    {2180,1090,2,Vent,Intake,"Vent line II","Line vented. Turn the twin wheel beyond the baffles.","Enter the pump hall first."},
    {3560,536,2,Wheel,Vent,"Turn wheel II","South shutter II is open. Follow the paired bars.","Vent line II at the start of the south aisle."},
    {3570,235,3,Override,Tag|Intake,"Use override III","Centre shutter III is open.","Tag III required. Try the corridor locker or either side route."},
    {4780,-1080,4,Record,Quay,"Recover shift record","047   /   Control added passenger VALE at 23:40. Original seal logged at 22:50.","Reach the quay first."},
    {5360,800,5,0,Quay,"Call freight lift","Lift called.","Reach the quay first."}
};
constexpr bool Valid(unsigned R)
{
    return R<256 && (!(R&~Tag) || (R&Intake)) && (!(R&Wheel) || (R&Vent))
        && (!(R&Override) || (R&Tag)) && (!(R&Quay) || (R&Open))
        && (!(R&Record) || (R&Quay));
}
constexpr bool CanUse(unsigned R,const Station& S)
{
    return Valid(R) && (R&S.Needs)==S.Needs && !(R&S.Bit);
}
constexpr unsigned Enter(unsigned R,double X)
{
    if(X>=1530) R|=Intake;
    if(X>=4060 && (R&Open)) R|=Quay;
    return R;
}
struct Point { int X,Y; };
constexpr Point Anchor(unsigned R,unsigned Mission)
{
    if(Mission&32) return {5180,800};
    if(R&Record) return {4850,-940};
    if(R&Quay) return {4200,0};
    if(R&Override) return {3640,0};
    if(R&Wheel) return {3590,740};
    if(R&Relay) return {2160,-966};
    if(R&Vent) return {2140,933};
    if(R&Intake) return {1610,0};
    if(Mission&16) return {372,0};
    if(Mission&8) return {122,-120};
    if(Mission&4) return {-400,0};
    return {-950,0};
}
}
