 
 
 
 
 
#include "common.h"

namespace {
constexpr int kMarkId = 1877;

int db_at(const std::vector<int>& db, size_t index, int fallback) {
    return index < db.size() ? db[index] : fallback;
}

EffectResult defense_boost_heal(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const auto& self = ctx->getPet(a.owner);
    if (self.hp <= 0 || (ctx->ability_levels[a.owner][2] <= 0 &&
                        ctx->ability_levels[a.owner][3] <= 0)) {
        return EffectResult::kOk;
    }
    const int denominator = db_at(self.soulMark.args.owned_int_args, 0, 2);
     
    if (denominator > 0) {
        (void)g_core->heal_amount(ctx, a.owner, resolve_pet_max_hp(self) / denominator);
    }
    return EffectResult::kOk;
}
}   

SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &defense_boost_heal,
                         false,  false, SoulScope::STAGE,
                         false)});
