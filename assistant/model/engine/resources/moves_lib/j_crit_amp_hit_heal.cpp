 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {


 
 
EffectResult effect_1840_crit_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1840, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1840, args,
                     "1840 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1840, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 1840, args, "需要 pct > 0");
    if (!ctx->crit_happened[owner]) {
        return EffectResult::kOk;    
    }
    EffectArgs tick_args(std::vector<int>{owner, args.int_args[1], pct});
    return effect_set_damage_amp(ctx, tick_args);    
}

 
 
EffectResult effect_1073_hit_heal_recoil(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1073, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1073, args,
                     "1073 布局=[owner,target,回合,阈值]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1073, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0, 1073, args, "需要 回合/阈值 > 0");
    if (!g_core || !g_core->heal_amount || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, owner, 1073, EventType::EVENT_TAKE_DAMAGE, rounds,
        [owner, opp, threshold](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || ev.actor != opp) return;
             
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL) || ev.amount <= threshold) {
                return;
            }
            const int before = c->getPet(owner).hp;
            (void)heal_max_hp_fraction(c, owner, 1);    
            const int healed = c->getPet(owner).hp - before;
            if (healed > 0 && c->getPet(opp).hp > 0) {
                (void)g_core->fixed_damage(c, opp, healed);
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1840, effect_1840_crit_amp)
SKILL_EFFECT(1073, effect_1073_hit_heal_recoil)
