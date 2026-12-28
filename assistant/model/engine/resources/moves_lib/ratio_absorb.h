#pragma once
#include "common.h"
#include "../absorb.h"

 
namespace ratio_absorb {
inline absorb_hp::Result apply(BattleContext* ctx, int self, int target, int denominator,
                               int damage_factor = 1, int recover_factor = 1) {
    if (!ctx || denominator <= 0 || self < 0 || self > 1 || target != 1 - self) return {};
    const int amount = max_hp_of(ctx, target) / denominator * damage_factor;
    return absorb_hp::take(ctx, self, target, amount, DamageKind::PERCENT_VALUE,
                           amount * recover_factor);
}
}
