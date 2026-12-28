 
 
 
 
 
#include "common.h"

namespace {
constexpr int kMarkId = 1493;
int db_at(const std::vector<int>& db, size_t index, int fallback) {
    return index < db.size() ? db[index] : fallback;
}
EffectResult boost_kind_damage(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) return EffectResult::kOk;
    const int pct = std::max(0, db_at(ctx->getPet(a.owner).soulMark.args.owned_int_args, 0, 10));
    int kinds = 0;
    for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
        if (ctx->ability_levels[a.owner][slot] > 0) ++kinds;
    }
     
    ctx->ws.damage_add_pct[a.owner] += static_cast<float>(kinds) * static_cast<float>(pct);
    return EffectResult::kOk;
}
}   
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &boost_kind_damage,
                         false,  false, SoulScope::STAGE,
                         false)});
