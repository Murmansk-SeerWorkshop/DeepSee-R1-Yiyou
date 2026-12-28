#pragma once
#include <fsm/battleContext.h>
#include <any>

 
namespace round_start_order {
inline constexpr int key = 4816190;
inline int priority(const BattleContext& c,int side) {
    const auto it=c.plugin_storage.find(key+side);
    if(it==c.plugin_storage.end())return 0;
    const auto* value=std::any_cast<int>(&it->second);
    return value?*value:0;
}
}

