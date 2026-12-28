 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMiss187 = 1870010;    

 
EffectResult j42_1320_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    auto& mem=ctx->getPet(owner).on_stage_storage;
    if(any_int_or(mem[kMiss187],-1)!=ctx->roundCount)return EffectResult::kOk;
    mem.erase(kMiss187);
    (void)g_core->drain_hp(ctx,  owner,  target, denom);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1320_miss_drain_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1320, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1320, args,
                     "1320 布局=[owner,target,回合,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1320, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 1320, args, "需要 回合/分母 > 0");
     
    limited_skill::during(ctx,owner,1320,EventType::EVENT_SKILL_INVALID,rounds,
        [owner,opp](BattleContext* c,const BattleEvent& ev){
            if(ev.actor!=opp || ev.blocked)return;
            int k=c->roundChoice[opp][1];
            if(k>=0 && k<5 && c->getPet(opp).skills[k].type!=SkillType::Attribute)
                c->getPet(owner).on_stage_storage[kMiss187]=c->roundCount;
        },false);
    register_round_effect(ctx,State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END,owner,1320,rounds,
                          {owner,opp,denom},&j42_1320_round_end_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_989_low_damage_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 989, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 989, args,
                     "989 布局=[owner,target,阈值,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int fixed = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     989, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && fixed > 0, 989, args, "需要 阈值/固伤 > 0");
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, threshold, fixed](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final <= 0) {
                return;    
            }
            if (d.final >= threshold) {
                return;    
            }
            const int amount = (c->getPet(owner).hp < c->getPet(target).hp) ? fixed * 2 : fixed;
            if (g_core && g_core->fixed_damage) {
                (void)g_core->fixed_damage(c, target, amount);
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1320, effect_1320_miss_drain_window)
SKILL_EFFECT(989, effect_989_low_damage_fixed)
