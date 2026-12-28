 
 
 
 
#include "common.h"
namespace {
constexpr int kMarkId = 2374;
EffectResult foe_boost_crit_damage(BattleContext* ctx,const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx,a.owner,kMarkId)) return EffectResult::kOk;
    for (int slot=0;slot<BattleContext::kAbilityLevelSlotCount;++slot) {
        if (ctx->ability_levels[1-a.owner][slot] > 0) {
            ctx->ws.must_crit[a.owner]=true;
            ctx->ws.damage_add_pct[a.owner]+=50.0f;
            break;   
        }
    }
    return EffectResult::kOk;
}
}   
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START,&foe_boost_crit_damage,
                        false,false,SoulScope::STAGE, true)});
