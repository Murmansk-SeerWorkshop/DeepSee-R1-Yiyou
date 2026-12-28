#ifndef DIWANG_RUNTIME_H
#define DIWANG_RUNTIME_H

 
 
 
 
 
 
 
 

#include <algorithm>
#include <any>
#include <fsm/battleContext.h>

constexpr int kDiwangPubZhang = 4691000;    
constexpr int kDiwangPubGu = 4691100;
constexpr int kDiwangPubGuCap = 4691200;
constexpr int kDiwangGuRound = 4691300;
constexpr int kDiwangGuHealDmg = 40;
constexpr int kDiwangGuLimit = 4;
constexpr int kDiwangShieldUnit = 400;      

inline int diwang_pub_get(const std::map<int, std::any>& store, int key) {
    auto it = store.find(key);
    if (it == store.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}

inline void diwang_pub_set(std::map<int, std::any>& store, int key, int value) {
    store[key] = value;
}

 
inline int diwang_gu_key(int base, int side, int slot) {
    return base + 2 * slot + side;
}

inline int diwang_gu_count(BattleContext* ctx, int side) {
    return diwang_pub_get(ctx->plugin_storage,
                          diwang_gu_key(kDiwangPubGu, side, ctx->on_stage[side]));
}

inline void diwang_plant_gu(BattleContext* ctx, int side, int count) {
    const int key = diwang_gu_key(kDiwangPubGu, side, ctx->on_stage[side]);
    diwang_pub_set(ctx->plugin_storage, key,
                   std::min(kDiwangGuLimit, diwang_gu_count(ctx, side) + count));
}

inline void diwang_add_zhang(BattleContext* ctx, int owner) {
    const int key = kDiwangPubZhang + owner;
    diwang_pub_set(ctx->plugin_storage, key, std::min(4, diwang_pub_get(ctx->plugin_storage, key) + 1));
}

#endif  
