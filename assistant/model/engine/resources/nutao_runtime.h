#ifndef NUTAO_RUNTIME_H
#define NUTAO_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
 
 

#include <any>
#include <fsm/battleContext.h>

constexpr int kNutaoPubWater = 4690000;    
constexpr int kNutaoPubWaterLock = 4690100;   
constexpr int kNutaoPubTears = 4690200;    

inline int nutao_pub_get(const std::map<int, std::any>& store, int key) {
    auto it = store.find(key);
    if (it == store.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}

inline void nutao_pub_set(std::map<int, std::any>& store, int key, int value) {
    store[key] = value;
}

 
inline int nutao_effective_water(const std::map<int, std::any>& store, int side) {
    const int cur = nutao_pub_get(store, kNutaoPubWater + side);
    const int lock = nutao_pub_get(store, kNutaoPubWaterLock + side);
    return cur > lock ? cur : lock;
}

 
inline int nutao_tears(BattleContext* ctx, int owner) {
    return nutao_pub_get(ctx->getPet(1 - owner).soulmark_storage, kNutaoPubTears + owner);
}
inline void nutao_add_tears(BattleContext* ctx, int owner, int add) {
    const int now = nutao_tears(ctx, owner) + add;
    auto& target = ctx->getPet(1 - owner);
    nutao_pub_set(target.soulmark_storage, kNutaoPubTears + owner, now > 4 ? 4 : now);
     
    if (now >= 4)
        target.damage_suppress_mask |= (1 << static_cast<int>(DamageEffectCategory::BLOCK))
                                     | (1 << static_cast<int>(DamageEffectCategory::DETECT));
}

#endif  
