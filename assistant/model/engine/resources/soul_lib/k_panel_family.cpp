 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <map>

namespace {

 

struct PanelBonus {
    int flat[6] = {0, 0, 0, 0, 0, 0};
};

 
const PanelBonus* panel_table(int mark_id, int monster_id) {
    static const std::map<int, PanelBonus> k247 = {
         
        {2519, {{10, 10, 10, 10, 10, 15}}}, {2497, {{10, 10, 10, 10, 10, 15}}},
        {2488, {{10, 10, 10, 10, 10, 15}}}, {2489, {{10, 10, 10, 10, 10, 15}}},
        {2510, {{10, 10, 10, 10, 10, 15}}}, {2525, {{10, 10, 10, 10, 10, 15}}},
        {2754, {{0, 0, 0, 0, 0, 250}}},             
        {2234, {{10, 0, 0, 10, 0, 0}}},             
        {2359, {{0, 12, 0, 0, 6, 15}}},             
        {2267, {{10, 0, 0, 0, 10, 0}}},             
        {1178, {{10, 0, 10, 10, 10, 0}}},           
        {2278, {{0, 0, 10, 10, 0, 0}}},             
        {2298, {{0, 0, 10, 10, 0, 0}}},             
        {2328, {{0, 10, 10, 10, 0, 10}}},           
        {2339, {{0, 10, 0, 15, 10, 15}}},           
        {2320, {{0, 10, 10, 0, 5, 10}}},            
        {2332, {{0, 0, 5, 5, 0, 11}}},              
        {2375, {{0, 0, 5, 5, 0, 11}}},              
        {2371, {{0, 0, 8, 8, 4, 10}}},              
        {2384, {{12, 0, 5, 5, 5, 15}}},             
        {2484, {{0, 10, 10, 10, 10, 20}}},          
    };
    static const std::map<int, PanelBonus> k137 = {
        {2432, {{0, 0, 16, 16, 0, 40}}},    
        {2417, {{25, 0, 0, 0, 11, 40}}},    
        {2460, {{20, 0, 0, 0, 20, 25}}},    
        {2478, {{0, 25, 0, 0, 12, 20}}},    
        {2442, {{22, 0, 13, 13, 0, 0}}},    
        {1948, {{5, 5, 5, 5, 5, 5}}},       
    };
    if (mark_id == 247) {
        const auto it = k247.find(monster_id);
        return it != k247.end() ? &it->second : nullptr;
    }
    if (mark_id == 137) {
        const auto it = k137.find(monster_id);
        return it != k137.end() ? &it->second : nullptr;
    }
    return nullptr;
}

void apply_panel_patch(BattleContext* ctx, int side, int slot, int mark_id) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    if (pet.soulMark.id != mark_id) {
        return;
    }
     
     
    const int monster_id = pet.soulMark.monster_id != 0 ? pet.soulMark.monster_id : pet.id;
    const PanelBonus* bonus = panel_table(mark_id, monster_id);
    if (!bonus) {
        return;    
    }
     
    for (int i = 0; i < 6; ++i) {
        const int delta = bonus->flat[i];
        if (delta == 0) {
            continue;
        }
        const auto idx = static_cast<NumericalPropertyIndex>(i);
        pet.numericalBase[idx] += delta;
        pet.numericalProperties[idx] += delta;
    }
}

void panel_247_pre_battle(BattleContext* ctx, int side, int slot) {
    apply_panel_patch(ctx, side, slot, 247);
}

void panel_137_pre_battle(BattleContext* ctx, int side, int slot) {
    apply_panel_patch(ctx, side, slot, 137);
}

 

bool armed_this_epoch(BattleContext* ctx, int owner, int storage_key) {
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.soulmark_storage.find(storage_key);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(storage_key, int{-1}).first;
    }
    int* armed_epoch = std::any_cast<int>(&it->second);
    if (!armed_epoch) {
        return true;    
    }
    if (*armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    *armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

EffectResult soulmark_203_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 203 * 100 + 9)) {
        return EffectResult::kOk;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, 203);
    }
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const std::vector<int>& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int amp_pct = db.size() > 0 ? db[0] : 0;
    const int reduce_pct = db.size() > 1 ? db[1] : 0;
    if (amp_pct <= 0 && reduce_pct <= 0) {
        return EffectResult::kOk;
    }
    if (amp_pct > 0) {
         
        ctx->register_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [amp_pct](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, bucket_owner, 203)) {
                    return;
                }
                d.addPct += amp_pct;
                d.final = d.final * (100 + amp_pct) / 100;
            });
    }
    if (reduce_pct > 0) {
         
         
        ctx->register_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [reduce_pct](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, bucket_owner, 203)) {
                    return;
                }
                d.reduce_general(reduce_pct);
            });
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PRE_BATTLE(247, PreBattlePhase::STAT_MODIFY, panel_247_pre_battle);
SOUL_PRE_BATTLE(137, PreBattlePhase::STAT_MODIFY, panel_137_pre_battle);
SOUL_PROGRAM(203, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_203_arm,
                    false,  true)});
