#ifndef MEIHEWEITE_BAO_RUNTIME_H
#define MEIHEWEITE_BAO_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include <typeinfo>

#include <any>
#include <map>

#include <fsm/battleContext.h>

namespace meiheweite_bao {

 
 
constexpr int kMeiheweitePetId = 4853;

 
 
constexpr int kBaoMarkBase = 4697200;

 
constexpr int kBaoResistLowPenalty = 20;

inline int bao_key(int side, int slot) { return kBaoMarkBase + side * 6 + slot; }

inline bool has_bao(const BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return false;
    }
    const auto it = ctx->plugin_storage.find(bao_key(side, slot));
    return it != ctx->plugin_storage.end() && it->second.type() == typeid(int)
           && std::any_cast<int>(it->second) == 1;
}

 
inline bool attach_bao(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return false;
    }
    ctx->plugin_storage[bao_key(side, slot)] = 1;
     
    ctx->anomaly_resist_low_penalty[side][slot] = kBaoResistLowPenalty;
    return true;
}

 
inline void clear_bao(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return;
    }
    ctx->plugin_storage.erase(bao_key(side, slot));
    ctx->anomaly_resist_low_penalty[side][slot] = 0;
}

}   

#endif   
