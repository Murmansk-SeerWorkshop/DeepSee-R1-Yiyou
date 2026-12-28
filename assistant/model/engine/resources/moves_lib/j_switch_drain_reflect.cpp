 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ratio_absorb.h"
#include "next_attack_36.h"

namespace {

constexpr int k1779CntBase = 990177900;    

 
 
EffectResult effect_1779_switch_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1779, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1779, args,
                     "1779 布局=[owner,target,次数,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1779, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(count > 0 && denom > 0, 1779, args, "需要 次数/分母 > 0");
    if (!g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1779CntBase + owner] = count;
    limited_skill::watch(ctx, owner, 1779, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, 0,
        [owner, opp, denom](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != opp || (ev.switch_cause != int(SwitchCause::ACTIVE) &&
                                    ev.switch_cause != int(SwitchCause::DEATH))) return false;
            auto& storage = c->plugin_storage;
            auto it = storage.find(k1779CntBase + owner);
            if (it == storage.end()) return true;
            const int left = any_int_or(it->second);
            if (left <= 1) storage.erase(it);
            else it->second = left - 1;
            if (left > 0) ratio_absorb::apply(c, owner, opp, denom);
            return left <= 1;
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_855_damage_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 855, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 855, args,
                     "855 布局=[owner,target,反馈%]");
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     855, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 855, args, "需要 反馈% > 0");
    EFFECT_ARG_GUARD(g_core && g_core->deal_true_damage, 855, args, "需要真伤原语");
    next_attack::arm_reflect(ctx, owner, pct);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1779, effect_1779_switch_drain)
SKILL_EFFECT(855, effect_855_damage_reflect)

STATE_DISPLAY(990177900, "切换吸取剩余次数（方0）", "int")
STATE_DISPLAY(990177901, "切换吸取剩余次数（方1）", "int")
