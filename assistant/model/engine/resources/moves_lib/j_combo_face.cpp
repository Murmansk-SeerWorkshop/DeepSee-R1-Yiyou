#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "official_levels.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

#include <cstdlib>

namespace {

constexpr int k484RampKeyBase = 990181100;    

int jcf_stor(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
 
EffectResult effect_484_ramp_combo(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 484, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 484, args,
                     "484 布局=[owner,target,基数,步长,上限]");
    const int owner = args.int_args[0];
    const int base = args.int_args[2];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && base > 0 && step > 0 && cap >= base, 484,
                     args, "需要 base>0、step>0、cap>=base");
    const int slot = ctx->executing_skill_slot(owner);
    const int skill_id = (slot >= 0 && slot < 5)
                             ? ctx->getPet(owner).skills[static_cast<std::size_t>(slot)].id
                             : 0;
    const int ramp = jcf_stor(ctx, k484RampKeyBase + owner * 40000 + (skill_id % 40000));
    const int count = std::min(base + ramp * step, cap);
    ctx->ws.combo_count_resolver[owner] = [count](BattleContext*) { return count; };
     
    const int ramp_key = k484RampKeyBase + owner * 40000 + (skill_id % 40000);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(
            ctx, st, owner, 484,  1, {owner, ramp_key},
            [](BattleContext* c, const EffectArgs& tick_args) -> EffectResult {
                const int side = tick_args.int_args[0];
                if (c->resolvedDamage.attackerId != side || c->resolvedDamage.final <= 0) {
                    return EffectResult::kOk;    
                }
                const int key = tick_args.int_args[1];
                c->plugin_storage[key] = jcf_stor(c, key) + 1;
                return EffectResult::kOk;
            });
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_612_chance_combo(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 612, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 612, args,
                     "612 布局=[owner,target,概率,次数]");
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int count = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && chance > 0 && count > 1, 612, args,
                     "需要 概率>0 且 次数>1");
    ctx->ws.combo_count_resolver[owner] = [owner, chance, count](BattleContext* c) {
        return roll_skill_percent(*c, 612, 0, owner, 1 - owner, chance) ? count : 1;
    };
    return EffectResult::kOk;
}

 
 
EffectResult effect_1454_perhit_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1454, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1454, args,
                     "1454 布局=[owner,target,下限,上限,概率,固伤]");
    const int owner = args.int_args[0];
    const int chance = args.int_args[4];
    const int fixed = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && chance > 0 && fixed > 0, 1454, args,
                     "需要 概率/固伤 > 0");
     
    ctx->ws.combo_hit_hook[owner] = [owner, chance, fixed](BattleContext* c, int) {
        if (!g_core || !g_core->fixed_damage) {
            return;
        }
        const int defender = c->resolvedDamage.defenderId;
        if (defender < 0 || defender > 1) {
            return;
        }
        if (roll_skill_percent(*c, 1454, 0, owner, defender, chance)) {
            (void)g_core->fixed_damage(c, defender, fixed);
        }
    };
    return EffectResult::kOk;
}

 
 
EffectResult effect_1172_perhit_stats(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count>=12,1172,args,"连击区间、概率和六项变化");
    int s=args.int_args[0], chance=args.int_args[5];
    std::array<int,6> delta{};
    std::copy_n(args.int_args+6,6,delta.begin());
    ctx->ws.combo_hit_hook[s]=[s,chance,delta](BattleContext* b,int hit){
        if(!roll_skill_percent(*b,1172,hit,s,s,chance))return;
        for(int i=0;i<6;++i)if(delta[i])g_core->stat_change(b,s,official_levels::slot[i],delta[i]);
    };
    return EffectResult::kOk;
}

 
 
EffectResult effect_1685_status_cap_combo(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1685, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1685, args,
                     "1685 布局=[owner,target,下限,上限,上限提至]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    const int cap_raise = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && lo > 0 && hi >= lo && cap_raise >= hi, 1685,
                     args, "需要 lo>0、hi>=lo、cap>=hi");
    ctx->ws.combo_count_resolver[owner] = [owner, target, lo, hi, cap_raise](BattleContext* c) {
        const int up = c->has_any_active_abnormal_status(target) ? cap_raise : hi;
        if (up <= lo) {
            return lo;
        }
        return choose_skill_range(*c, 1685, 0, owner, target, lo, up);
    };
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(484, effect_484_ramp_combo)
SKILL_EFFECT(612, effect_612_chance_combo)
SKILL_EFFECT(1454, effect_1454_perhit_fixed)
SKILL_EFFECT(1172, effect_1172_perhit_stats)
SKILL_EFFECT(1685, effect_1685_status_cap_combo)
