 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../sv_9ae2271f.h"
#include <effects/burn_perception.h>
#include "../burn_trio_runtime.h"

namespace {

 
 
 
 
 
 
constexpr int kZhiyanReactedRoundKey = 2301;

bool zhiyan_on_stage(BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->on_stage[side] >= 0
        && ctx->on_stage[side] < 6 && ctx->getPet(side).id == kZhiyanPetId;
}

int first_mover_of(const BattleContext* ctx) {
    return ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
}

bool opponent_used_skill(const BattleContext* ctx, int side) {
    const int opp = 1 - side;
    return ctx->roundChoice[opp][0] == 1  ;
}

 
void zhiyan_swap_hp(BattleContext* ctx, int side) {
    if(stars66::frostArmor(ctx,1-side))return;
    const int opp = 1 - side;
    if (!is_burn_effective(ctx, side) && !is_burn_effective(ctx, opp)) {
        return;
    }
    ElfPet& self = ctx->getPet(side);
    ElfPet& foe = ctx->getPet(opp);
    const long long self_max = std::max(1, self.numericalBase[NumericalPropertyIndex::HP]);
    const long long foe_max = std::max(1, foe.numericalBase[NumericalPropertyIndex::HP]);
     
    const long long new_self = static_cast<long long>(foe.hp) * self_max / foe_max;
    const long long new_foe = static_cast<long long>(self.hp) * foe_max / self_max;
    self.hp = static_cast<int>(std::min<long long>(std::max<long long>(new_self, 0), self_max));
    foe.hp = static_cast<int>(std::min<long long>(std::max<long long>(new_foe, 0), foe_max));
     
    if (g_core && g_core->defeat_pet) {
        if (self.hp <= 0) {
            self.hp = 0;
            g_core->defeat_pet(ctx, side, ctx->on_stage[side],  opp,
                               DefeatCause::EFFECT);
        }
        if (foe.hp <= 0) {
            foe.hp = 0;
            g_core->defeat_pet(ctx, opp, ctx->on_stage[opp],  side,
                               DefeatCause::EFFECT);
        }
    }
}

 
EffectResult zhiyan_after_opp_as_second(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !zhiyan_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    if (!opponent_used_skill(ctx, side)) {
        return EffectResult::kOk;    
    }
    ElfPet& host = ctx->getPet(side);
    host.on_stage_storage[kZhiyanReactedRoundKey] = ctx->roundCount;
    zhiyan_swap_hp(ctx, side);
    return EffectResult::kOk;
}

 
EffectResult zhiyan_after_opp_as_first(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !zhiyan_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    if (first_mover_of(ctx) != side || !opponent_used_skill(ctx, side)) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->getPet(side);
    const auto it = host.on_stage_storage.find(kZhiyanReactedRoundKey);
    if (it != host.on_stage_storage.end()
        && any_int_or(it->second) == ctx->roundCount) {
        return EffectResult::kOk;    
    }
    host.on_stage_storage[kZhiyanReactedRoundKey] = ctx->roundCount;
    zhiyan_swap_hp(ctx, side);
    return EffectResult::kOk;
}

 
EffectResult zhiyan_round_end(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !zhiyan_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    if (is_burn_effective(ctx, 0) && is_burn_effective(ctx, 1)) {
        return EffectResult::kOk;    
    }
    ElfPet& self = ctx->getPet(side);
    const int max_hp = resolve_pet_max_hp(self);
    const int lost = max_hp - self.hp;
    if (lost <= 0 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    g_core->heal_amount(ctx, side, lost * 30 / 100);
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kZhiyanMarkId,
             {SoulMarkNodeRef(State::BATTLE_SECOND_ACTION_START, &zhiyan_after_opp_as_second,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_END, &zhiyan_after_opp_as_first,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_END, &zhiyan_round_end,
                               false,  false, SoulScope::STAGE)});
