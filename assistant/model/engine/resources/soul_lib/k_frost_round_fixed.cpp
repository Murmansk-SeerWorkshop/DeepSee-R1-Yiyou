 
 
 
 
#include "common.h"
#include <numerical-calculation/calculation.h>

namespace {
constexpr int kMarkId = 1723;
constexpr int kFrostbite = static_cast<int>(AbnormalStatusId::Frostbite);

int db_at(const std::vector<int>& db, size_t index, int fallback) {
    return index < db.size() ? db[index] : fallback;
}

EffectResult frost_round_fixed(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->has_active_anomaly ||
        a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int enemy = 1 - a.owner;
    const auto& self = ctx->getPet(a.owner);
    if (self.hp <= 0 || ctx->getPet(enemy).hp <= 0) return EffectResult::kOk;
    const int base = db_at(self.soulMark.args.owned_int_args, 0, 200);
    if (base <= 0) return EffectResult::kOk;   
     
    const int damage = g_core->has_active_anomaly(ctx, enemy, kFrostbite)
        ? checked_pct_mul(base, 100, "soul1723_frost_double") : base;
    (void)g_core->deal_pink_damage(ctx, enemy, damage, DamageKind::FIXED, a.owner);
    return EffectResult::kOk;
}
}   

SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &frost_round_fixed,
                         false,  false, SoulScope::STAGE,
                         false)});
