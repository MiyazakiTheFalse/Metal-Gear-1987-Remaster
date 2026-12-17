#pragma once
namespace Binoculars {
constexpr bool Eligible(bool equipped,bool alive,bool grounded,bool blocked,bool still){
    return equipped&&alive&&grounded&&!blocked&&still;
}
constexpr bool Continue(bool active,bool eligible,bool moving,bool interrupted){
    return active&&eligible&&!moving&&!interrupted;
}
constexpr float FieldOfView(float requested){
    return !(requested>=25.f)?25.f:requested>55.f?55.f:requested;
}
// Reuse the inventory selection controls only while the optical view is active.
constexpr float Zoom(float current,bool closer){return FieldOfView(FieldOfView(current)+(closer?-10.f:10.f));}
constexpr float LookScale(bool active,float fov){return active?FieldOfView(fov)/55.f:1.f;}
}
