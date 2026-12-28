 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int kJ121Node503Tick = 990050301;

 
 
constexpr int kOfficialCodeToSlot[5] = {0, 2, 1, 3, 4};

 
EffectResult j121_503_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int defender = args.int_args[1];
    const int amount = args.int_args[2];
    if (defender < 0 || defender > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->fixed_damage(ctx, defender, amount);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_473_insufficient_self_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 473, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 473, args,
                     "473 布局=[owner,target,阈值,槽码,等级]");
    const int owner = args.int_args[0];
    const int threshold = args.int_args[2];
    const int code = args.int_args[3];
    const int levels = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     473, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && levels != 0, 473, args, "需要 阈值>0 且 等级≠0");
    EFFECT_ARG_GUARD(code >= 0 && code <= 4, 473, args,
                     "槽码 " + std::to_string(code) + " 越界（官方码序 0..4）");
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, threshold, code, levels](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->stat_change) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId < 0 || d.defenderId > 1) {
                return;
            }
            if (!d.isRed || d.final >= threshold) {
                return;    
            }
            (void)g_core->stat_change(c, owner, kOfficialCodeToSlot[code], levels);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_503_insufficient_round_end_loss(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 503, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 503, args,
                     "503 布局=[owner,target,阈值,点数]");
    const int owner = args.int_args[0];
    const int threshold = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     503, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && amount > 0, 503, args, "需要 阈值/点数 > 0");
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, threshold, amount](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId < 0 || d.defenderId > 1) {
                return;
            }
            if (!d.isRed || d.final >= threshold) {
                return;    
            }
            register_round_effect(c, State::BATTLE_ROUND_END, owner, kJ121Node503Tick,
                                   1, {owner, d.defenderId, amount},
                                  &j121_503_round_end_tick);
        });
    return EffectResult::kOk;
}

SKILL_EFFECT(473, effect_473_insufficient_self_up)
SKILL_EFFECT(503, effect_503_insufficient_round_end_loss)
