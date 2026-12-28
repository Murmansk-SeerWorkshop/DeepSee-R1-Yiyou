#ifndef GAIA_WUDAO_RUNTIME_H
#define GAIA_WUDAO_RUNTIME_H
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kGaiaStanceKey = 990112911;       
                                                
constexpr int kGaiaAccountKey = 990112921;      
constexpr int kGaiaEvolveKey = 990112931;       
constexpr int kGaiaArmedKey = 990112941;        
constexpr int kGaiaWayKey = 990112951;          
constexpr int kGaiaEntryRoundKey = 990112952;   
                                                
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kGaiaOppSlotSideKey = 990112973;    
constexpr int kGaiaOppEntrySideKey = 990112975;   
                                                  
constexpr int kGaiaCycleKey = 990112955;        
constexpr int kGaiaBlockEpochKey = 990112956;   
 
 
 
constexpr int kGaiaFieldRoundsKey = 990112977;   
                                                
 
constexpr int kGaiaTrajPosKey = 990112978;       
constexpr int kGaiaStepsKey = 990112983;         
 
 
 
 
 
constexpr int kGaiaActiveKey = 990112957;       
                                                
                                                
                                                
constexpr int kGaiaShengKey = 990112958;        
                                                
 
 
 
 
 
 
constexpr int kGaiaShield2574Key = 990112959;   
                                                
 
constexpr int kGaiaW2300HandleKey = 990112971;   
                                                
constexpr int kGaiaBuWuKey = 990112981;          
                                                
                                                
                                                
                                                
                                                
                                                
                                                

#include <any>
#include <map>

 
 
 
inline int gaia_int_or(const std::any& a, int fallback = 0) {
    if (const int* p = std::any_cast<int>(&a)) {
        return *p;
    }
    return fallback;
}

 
inline int gaia_pet_int(const BattleContext* ctx, int side, int key) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const auto& slot = ctx->seerRobot[side].elfPets[ctx->on_stage[side]]
                           .on_stage_storage;
    const auto it = slot.find(key);
    return it == slot.end() ? 0 : gaia_int_or(it->second);
}

inline void gaia_pet_set(BattleContext* ctx, int side, int key, int value) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    auto& data = ctx->getPet(side).on_stage_storage;
     
    if (key == kGaiaStanceKey && gaia_pet_int(ctx, side, key) != value)
        data[kGaiaStepsKey] = 0;
    data[key] = value;
}

 
 
 
inline int gaia_soul_int(const BattleContext* ctx, int side, int key) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const auto& slot = ctx->seerRobot[side].elfPets[ctx->on_stage[side]]
                           .soulmark_storage;
    const auto it = slot.find(key);
    return it == slot.end() ? 0 : gaia_int_or(it->second);
}

inline void gaia_soul_set(BattleContext* ctx, int side, int key, int value) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    ctx->getPet(side).soulmark_storage[key] = value;
}

 
inline int gaia_stance(const BattleContext* ctx, int side) {
    return gaia_pet_int(ctx, side, kGaiaStanceKey);
}

 
inline int gaia_way(const BattleContext* ctx, int side) {
    return gaia_pet_int(ctx, side, kGaiaWayKey);
}

 
 
inline int gaia_side_int(const BattleContext* ctx, int side, int key) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(key + side);
    return it == ctx->plugin_storage.end() ? 0 : gaia_int_or(it->second);
}

inline void gaia_side_set(BattleContext* ctx, int side, int key, int value) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    ctx->plugin_storage[key + side] = value;
}

 
 
inline int gaia_opp_slot(const BattleContext* ctx, int side) {
    return gaia_side_int(ctx, side, kGaiaOppSlotSideKey);
}

inline int gaia_opp_entry_round(const BattleContext* ctx, int side) {
    return gaia_side_int(ctx, side, kGaiaOppEntrySideKey);
}

inline bool gaia_traj_dao_active(const BattleContext* ctx, int side) {
    return gaia_pet_int(ctx, side, kGaiaActiveKey) == 1;
}

 
inline bool gaia_sheng_active(const BattleContext* ctx, int side) {
    return gaia_pet_int(ctx, side, kGaiaShengKey) == 1;
}

 
inline int gaia_buwu(const BattleContext* ctx, int side) {
    return gaia_side_int(ctx, side, kGaiaBuWuKey);
}

 
 
 
inline bool gaia_side_has_wudao(const BattleContext* ctx, int side) {
    return gaia_traj_dao_active(ctx, side) || gaia_sheng_active(ctx, side)
           || gaia_buwu(ctx, side) >= 1;
}

 
 
 
 
 
 
 
 
 
 
template <typename StatChangeFn, typename PpRestoreFn>
inline bool gaia_wudao_evolve(BattleContext* ctx, int side,
                              StatChangeFn stat_change_fn,
                              PpRestoreFn pp_restore_fn) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    constexpr int kSeqLen = 4;
     
    const int pos = gaia_pet_int(ctx, side, kGaiaTrajPosKey) % (kSeqLen - 1);
    const int seq_fwd[kSeqLen] = {0, 1, 2, 0};
    const int seq_rev[kSeqLen] = {0, 2, 1, 0};
    const bool reverse = gaia_stance(ctx, side) == 1;
    const int next_pos = pos + 1;
    const int next_way = reverse ? seq_rev[next_pos] : seq_fwd[next_pos];
    gaia_pet_set(ctx, side, kGaiaTrajPosKey, next_pos);
    gaia_pet_set(ctx, side, kGaiaWayKey, next_way);
     
    const int evolve_left = gaia_pet_int(ctx, side, kGaiaEvolveKey);
    if (evolve_left > 0) {
        gaia_pet_set(ctx, side, kGaiaEvolveKey, evolve_left - 1);
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            if (stat_change_fn) {
                (void)stat_change_fn(ctx, side, i, 1);
            }
        }
    }
    const int steps = (gaia_pet_int(ctx, side, kGaiaStepsKey) + 1) % (kSeqLen - 1);
    gaia_pet_set(ctx, side, kGaiaStepsKey, steps);
    if (steps == 0) {
        if (pp_restore_fn) (void)pp_restore_fn(ctx, side,  999,  false);
         
        gaia_pet_set(ctx, side, kGaiaCycleKey, gaia_pet_int(ctx, side, kGaiaCycleKey) + 1);
    }
    return true;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
inline bool gaia_bench_target_locked(const BattleContext* ctx, int target_side) {
    if (!ctx || target_side < 0 || target_side > 1) {
        return false;
    }
    const int stamp = gaia_side_int(ctx, target_side, kGaiaShield2574Key);
    return stamp != 0 && stamp == ctx->roundCount + 1;
}

 
inline int gaia_shield_stamp(const BattleContext* ctx, int target_side) {
    return gaia_side_int(ctx, target_side, kGaiaShield2574Key);
}

#endif  
