 
 
 
 
#include "common.h"
namespace {
constexpr int kMarkId=1505;
int db_at(const std::vector<int>& db,size_t index,int fallback) {
    return index<db.size() ? db[index] : fallback;
}
EffectResult dualdef_boost_crit(BattleContext* ctx,const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change || a.owner<0 || a.owner>1 ||
        !onstage_has_soul_mark(ctx,a.owner,kMarkId)) return EffectResult::kOk;
    const auto& db=ctx->getPet(a.owner).soulMark.args.owned_int_args;
    (void)g_core->stat_change(ctx,a.owner,2,std::max(0,db_at(db,0,1)));
    (void)g_core->stat_change(ctx,a.owner,3,std::max(0,db_at(db,1,1)));
    if (ctx->ability_levels[a.owner][2]>0 && ctx->ability_levels[a.owner][3]>0) {
        ctx->ws.crit_rate_add[a.owner]+=static_cast<float>(std::max(0,db_at(db,2,50)));
    }
    return EffectResult::kOk;
}
}   
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START,&dualdef_boost_crit,
                        false,false,SoulScope::STAGE, true)});
