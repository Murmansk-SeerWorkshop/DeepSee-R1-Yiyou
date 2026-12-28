#ifndef HAMO_WING_RUNTIME_H
#define HAMO_WING_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
#include <any>
#include <map>

#include <fsm/battleContext.h>    

 
 
constexpr int kWingLayersKey = 8660001;           
constexpr int kWingKillPendingKey = 8660002;      
constexpr int kWingKillActiveRoundKey = 8660003;  
constexpr int kWingActedOnceKey = 8660004;        
constexpr int kWingPinkDebtKey = 8660005;         
constexpr int kWingKillRoundKey = 8660006;        
constexpr int kWingEnterRoundKey = 8660007;       
constexpr int kWingReviveHpBaseKey = 8660010;     
constexpr int kWingPipelineValidKey = 8660030;    
constexpr int kWingReviveRecordedKey = 8660900;   
constexpr int kWingWatchersKey = 8660901;         

 
constexpr int kWingHandleAnomaly = 8660091;
constexpr int kWingHandleStatDrop = 8660092;

 
 
constexpr int kHamoJudgeRoundKey = 7150001;         
constexpr int kHamoHighKey = 7150002;               
constexpr int kHamoLowKey = 7150003;                
constexpr int kHamoLowConfirmedRoundKey = 7150004;  
constexpr int kHamoPipelineValidKey = 7150005;      
constexpr int kHamoWatchersKey = 7150900;           

 
constexpr int kHamoHandleWindow = 7150091;

 
inline int hamo_wing_get(const std::map<int, std::any>& storage, int key, int def = 0) {
    const auto it = storage.find(key);
    if (it == storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}
inline void hamo_wing_set(std::map<int, std::any>& storage, int key, int value) {
    storage[key] = value;
}

inline int wing_layers(const std::map<int, std::any>& storage) {
    return hamo_wing_get(storage, kWingLayersKey);
}

 
 
 
 
 
 
 
inline void wing_adjust_layers(BattleContext* ctx, int owner, int slot, int delta) {
    if (!ctx || owner < 0 || owner > 1 || slot < 0 || slot > 5 || delta == 0) {
        return;
    }
    std::map<int, std::any>& storage = ctx->seerRobot[owner].elfPets[slot].soulmark_storage;
    const int old_layers = wing_layers(storage);
    int new_layers = old_layers + delta;
    if (new_layers < 0) {
        new_layers = 0;
    }
    if (new_layers > 6) {
        new_layers = 6;
    }
    if (new_layers == old_layers) {
        return;
    }
    storage[kWingLayersKey] = new_layers;
    if (old_layers < 2 && new_layers >= 2) {
        auto onstage_wing = [owner, slot](const BattleContext* c, int) {
            if (!c || c->on_stage[owner] != slot) {
                return false;
            }
            const ElfPet& self = c->seerRobot[owner].elfPets[slot];
            return self.hp > 0 && wing_layers(self.soulmark_storage) >= 2;
        };
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                             0,  0, kWingHandleAnomaly,
                             true, EffectScope::TEAM,  0,  866,
                            ImmunityTier::Ancient, onstage_wing);
        ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                            0, 0, kWingHandleStatDrop,  true, EffectScope::TEAM,
                            0, 866, ImmunityTier::Ancient, onstage_wing);
    } else if (old_layers >= 2 && new_layers < 2) {
        ctx->revoke_immunity(owner, kWingHandleAnomaly);
        ctx->revoke_immunity(owner, kWingHandleStatDrop);
    }
}

 
inline int wing_consume_all_layers(BattleContext* ctx, int owner, int slot) {
    const int old_layers = wing_layers(ctx->seerRobot[owner].elfPets[slot].soulmark_storage);
    wing_adjust_layers(ctx, owner, slot, -old_layers);
    return old_layers;
}

#endif   
