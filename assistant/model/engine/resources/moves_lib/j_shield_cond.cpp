 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "ade_3d4684ff_shields.h"

namespace {

 
EffectResult effect_1342_add_hood(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1342, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1342, args,
                     "布局=[owner,target,amount]");
    const int self = args.int_args[0];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1342, args, "owner 越界");
    EFFECT_ARG_GUARD(amount > 0, 1342, args, "需要 amount>0");
    ctx->getPet(self).hood_bank_.add( 0, amount,  1342,
                                      0);
    self_shield::expire_on_leave(ctx, self, 1342, 1342, true);
    return EffectResult::kOk;
}

 
EffectResult effect_1120_low_dmg_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1120, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1120, args,
                     "布局=[owner,target,threshold,amount]");
    const int self = args.int_args[0];
    const int threshold = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1120, args, "owner 越界");
    EFFECT_ARG_GUARD(threshold > 0 && amount > 0, 1120, args, "需要 阈值/数量 > 0");
     
     
    struct ShieldUse { int seq, threshold, amount; };
    auto& state = ctx->getPet(self).on_stage_storage;
    if (!state.insert_or_assign(1120, ShieldUse{ctx->skill_use_seq[self], threshold, amount}).second)
        return EffectResult::kOk;
    self_shield::expire_on_leave(ctx, self, 1120, 1120);
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [](BattleContext* c, int side) {
            const auto& hit = c->resolvedDamage;
            if (!hit.isRed || hit.attackerId != side || hit.defenderId != 1 - side) return;
            auto& pet = c->getPet(side);
            auto it = pet.on_stage_storage.find(1120);
            if (it == pet.on_stage_storage.end()) return;
            auto* use = std::any_cast<ShieldUse>(&it->second);
            if (!use || use->seq != c->skill_use_seq[side]) return;
            use->seq = -1;
            if (hit.final < use->threshold)
                self_shield::renew(pet.shield_bank_, 1120, use->amount);
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

 
EffectResult effect_1008_high_dmg_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1008, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1008, args,
                     "布局=[owner,target,threshold,amount]");
    const int self = args.int_args[0];
    const int threshold = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1008, args, "owner 越界");
    EFFECT_ARG_GUARD(threshold > 0 && amount > 0, 1008, args, "需要 阈值/数量 > 0");
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, threshold, amount](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != self || d.defenderId < 0 || d.defenderId > 1) {
                return;
            }
            if (!d.isRed || d.final <= threshold) {
                return;    
            }
            c->getPet(self).shield_bank_.add( 0, amount,  1008,
                                              0);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1342, effect_1342_add_hood)
SKILL_EFFECT(1120, effect_1120_low_dmg_shield)
SKILL_EFFECT(1008, effect_1008_high_dmg_shield)
