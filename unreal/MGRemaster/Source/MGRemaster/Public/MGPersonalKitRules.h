#pragma once
namespace PersonalKit {
// This item is part of the campaign's initial kit, not loot or a consumable.
// Standalone rescue practice must not invent an insertion inventory.
constexpr bool OwnsPack(bool campaign){return campaign;}
constexpr bool CanInspect(bool available,bool alive,bool grounded,bool busy,bool calm,bool still){
    return available&&alive&&grounded&&!busy&&calm&&still;
}
}
