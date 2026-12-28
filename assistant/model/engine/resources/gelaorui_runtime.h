#ifndef GELAORUI_RUNTIME_H
#define GELAORUI_RUNTIME_H

 
 
 
 
 
 
 
 
 

#include <any>
#include <fsm/battleContext.h>
#include <plugin/core_api.h>

constexpr int kGlaPubTing = 4692000;    
 
 
 
 
 
 
constexpr int kGlaMarkId = 2532;

inline int gla_cai_get(const CoreApi* core, BattleContext* ctx, int side) {
    if (ctx && core && core->get_anomaly_view_layers) {
        return core->get_anomaly_view_layers(ctx, kGlaMarkId, side);
    }
    return 0;
}

inline void gla_cai_set(const CoreApi* core, BattleContext* ctx, int side, int layers) {
    if (ctx && core && core->set_anomaly_view_layers) {
        core->set_anomaly_view_layers(ctx, kGlaMarkId, side, layers);
    }
}

 
 
constexpr int kGlaPubTrapAttack = 4692100;   
constexpr int kGlaPubTrapAttr = 4692200;     
constexpr int kGlaPubTrapIdle = 4692300;     
constexpr int kGlaPubIdleUntil = 4692400;    
constexpr int kGlaPubBlind = 4692500;        
constexpr int kGlaPubBlindTing = 4692600;    
constexpr int kGlaPubMarkBase = 4692700;     

inline int gla_pub_get(const std::map<int, std::any>& store, int key) {
    auto it = store.find(key);
    if (it == store.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}

inline void gla_pub_set(std::map<int, std::any>& store, int key, int value) {
    store[key] = value;
}

#endif  
