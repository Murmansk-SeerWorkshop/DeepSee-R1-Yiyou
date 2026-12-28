 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include <algorithm>

namespace {

constexpr int kMiaoShiMarkId = 2478;                
constexpr int kMiaoShiModeKey = kMiaoShiMarkId * 100 + 7;    
constexpr int kActionSelectSkill = 1;               
constexpr int kAnomalyConvertDuration = 2;          

 
int miaoshi_mode_of_pub(BattleContext* ctx, int owner) {
    for (int slot = 0; slot < 6; ++slot) {
        const ElfPet& pet = ctx->seerRobot[owner].elfPets[slot];
        if (pet.soulMark.id != kMiaoShiMarkId) {
            continue;
        }
        const auto it = pet.soulmark_storage.find(kMiaoShiModeKey);
        return it == pet.soulmark_storage.end() ? 0 : any_int_or(it->second);
    }
    return 0;
}

 
std::vector<int> collect_active_anomalies(BattleContext* ctx, int target) {
    std::vector<int> found;
    if (!g_core || !g_core->has_active_anomaly) {
        return found;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, target, id)) {
            found.push_back(id);
        }
    }
    return found;
}

 
void convert_anomalies_to(BattleContext* ctx, int owner, int target, int to) {
    if (!g_core) {
        return;
    }
    const std::vector<int> found = collect_active_anomalies(ctx, target);
    if (found.empty() || !g_core->cure_anomalies) {
        return;
    }
    g_core->cure_anomalies(ctx, target, found.data(), static_cast<int>(found.size()));
    if (g_core->apply_anomaly && is_valid_abnormal_status_id(to)) {
        g_core->apply_anomaly(ctx, target, to, kAnomalyConvertDuration, owner);
    }
}

 
 
EffectResult effect_2410_heal_restore_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[1];
    const int orig = args.int_args[2];
    if (target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ctx->heal_mod_pct[target] = orig;
    return EffectResult::kOk;
}

 
EffectResult effect_2410_form_strike(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int mode = miaoshi_mode_of_pub(ctx, owner);
    if (mode != 1 && mode != 2) {
        return EffectResult::kOk;    
    }

     
    convert_anomalies_to(ctx, owner, target, mode == 1 ? 7 : 6);

    if (mode == 1) {
         
        const int gain = ctx->getPet(target).shield_bank_.total() * 99 / 100;
        if (gain > 0) {
            ctx->getPet(owner).shield_bank_.add( 0, gain,  2410,
                                                 0);
        }
    } else {
         
        const int orig = ctx->heal_mod_pct[target];
        ctx->heal_mod_pct[target] = orig - 99;
        register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 2410,  2,
                              {owner, target, orig}, &effect_2410_heal_restore_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2269_arm_invalid_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->plugin_storage;
    const int arm_key = 2269000 + owner;
    if (storage.count(arm_key)) {
        return EffectResult::kOk;    
    }
    storage[arm_key] = true;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner) {
                return;    
            }
             
            if (wctx->roundChoice[owner][0] != kActionSelectSkill) {
                return;
            }
            const int idx = wctx->roundChoice[owner][1];
            const auto& skills = wctx->getPet(owner).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || std::ranges::none_of(skills[static_cast<std::size_t>(idx)].rawEffectRecords,
                                        [](const auto& rec) { return rec.effect_id == 2269; })) {
                return;
            }
             
            const int fire_key = 2269100 + owner;
            auto it = wctx->plugin_storage.find(fire_key);
            if (it != wctx->plugin_storage.end()
                && any_int_or(it->second) == wctx->roundCount) {
                return;
            }
            wctx->plugin_storage[fire_key] = wctx->roundCount;

             
            if (g_core && g_core->break_round_effects) {
                g_core->break_round_effects(wctx, 1 - owner);
            }
             
            if (g_core && g_core->seal_skill) {
                g_core->seal_skill(wctx,  owner,  1 - owner,
                                    2269,  false,  true,
                                    1,  0,  true,
                                    -1, EffectScope::ON_STAGE,
                                    false,  100,
                                    false);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
void arm_2269(BattleContext* ctx, int owner, int, int) {
    effect_2269_arm_invalid_bridge(ctx, EffectArgs(std::vector<int>{owner}));
}
}   
CARRY_EFFECT(2269, arm_2269)

 
SKILL_EFFECT(2410, effect_2410_form_strike);
SKILL_EFFECT(2269, effect_2269_arm_invalid_bridge);
