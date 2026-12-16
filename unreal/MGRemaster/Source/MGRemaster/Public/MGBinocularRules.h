#pragma once
namespace Binoculars {
constexpr bool Eligible(bool equipped,bool alive,bool grounded,bool blocked,bool still){
    return equipped&&alive&&grounded&&!blocked&&still;
}
constexpr bool Continue(bool active,bool eligible,bool moving,bool interrupted){
    return active&&eligible&&!moving&&!interrupted;
}
constexpr float FieldOfView(float requested){
    return requested<25.f?25.f:requested>55.f?55.f:requested;
}
}
