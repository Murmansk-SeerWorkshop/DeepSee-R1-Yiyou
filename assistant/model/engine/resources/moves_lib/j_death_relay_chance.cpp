 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

#include <abnormal-system/abnormal-types.h>

#include <algorithm>

namespace {

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

constexpr int kAudit1424Base = 990142400;    

 
bool j81_has_any_stat_up(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

}   

 
 
EffectResult effect_1424_chance_double_on_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1424, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1424, args,
                     "1424 布局=[owner,target,概率,异常]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1424, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1424, args,
                     "{1} 须为合法异常码");
    EFFECT_ARG_GUARD(chance > 0, 1424, args, "需要 概率 > 0");
     
    const int eff = j81_has_any_stat_up(ctx, owner) ? std::min(2 * chance, 100) : chance;
    ctx->plugin_storage[kAudit1424Base + owner] = eff;
    if (g_core && g_core->apply_anomaly_checked) {
        (void)g_core->apply_anomaly_checked(ctx, target, args.int_args[3],
                                            random_anomaly_duration(), owner, eff,
                                            ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1319_defeat_relay_sixslot(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1319, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 1319, args,
                     "1319 布局=[owner,target,六槽×6]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1319, args, "owner 越界");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
     
    const int slot = ctx->on_stage[owner];
    const std::vector<int> vec(args.int_args + 2, args.int_args + 8);
    limited_skill::watch(ctx, owner, 1319, EventType::EVENT_DEATH, WatcherScope::ON_STAGE, 0,
        [owner, slot, vec](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || ev.slot != slot) return false;
            limited_skill::watch(c, owner, 1319, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, 0,
                [owner, vec](BattleContext* b, const BattleEvent& entry) {
                    if (entry.actor != owner) return false;
                    for (int i = 0; i < 6; ++i)
                        if (vec[i]) g_core->stat_change(b, owner, kStatMap[i], vec[i]);
                    return true;
                });
            return true;
        });
    return EffectResult::kOk;
}

SKILL_EFFECT(1424, effect_1424_chance_double_on_boosts)
SKILL_EFFECT(1319, effect_1319_defeat_relay_sixslot)
