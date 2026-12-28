#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "limited_skill.h"
#include <array>
#include <memory>
#include <vector>

namespace {

constexpr int k604UsesKeyBase = 94060400;    
 
int consecutive_uses(BattleContext* ctx, int owner) {
    const int slot = ctx->executing_skill_slot(owner);
    if (slot < 0 || slot >= 5) return 1;
    const int id = ctx->getPet(owner).skills[slot].id;
    const int seq = ctx->skill_use_seq[owner];
    using Last = std::array<int, 3>;
    auto& history = ctx->plugin_storage[k604UsesKeyBase + 2 + owner];
    auto& count = ctx->plugin_storage[k604UsesKeyBase + owner];
    const auto* prev = std::any_cast<Last>(&history);
    if (prev && *prev != Last{ctx->watcher_valid_id[owner], id, seq - 1}) count = 0;
    history = Last{ctx->watcher_valid_id[owner], id, seq};
    const int uses = any_int_or(count) + 1;
    count = uses;
    return uses;
}

 
EffectResult effect_604_random_power_ramp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 604, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 6, 604, args, "需要 [owner,target,lo,hi,step,cap]");
    const int owner = args.int_args[0];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    const int step = args.int_args[4];
    const int cap = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 604, args, "owner 越界");
    EFFECT_ARG_GUARD(lo >= 0 && hi >= lo && step >= 0 && cap >= lo, 604, args,
                     "参数域非法（要求 0<=lo<=hi、step>=0、cap>=lo）");
    const int uses = consecutive_uses(ctx, owner);
    const int ramp = step * (uses - 1);
    int power = choose_skill_range(*ctx, 604, 0, owner, args.int_args[1], lo, hi, ChanceSingleton::SkipDraw) + ramp;
    if (power > cap) {
        power = cap;    
    }
    ctx->ws.skill_power_view[owner] = power;    
    return EffectResult::kOk;
}

EffectResult effect_696_crit_rate_ramp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count >= 5, 696, args, "缺首发、步长、上限");
    const int s = args.int_args[0], slot = ctx->roundChoice[s][1];
    if (slot < 0 || slot >= 5) return EffectResult::kOk;
    const int move = ctx->getPet(s).skills[slot].id;
    const int key = 94069600 + move;
    const int uses = any_int_or(ctx->getPet(s).on_stage_storage[key]);
    const int rate = std::min(args.int_args[2] + uses * args.int_args[3], args.int_args[4]);
    ctx->ws.crit_rate_add[s] += rate;
    limited_skill::watch(ctx,s,696,EventType::EVENT_SKILL_USED,WatcherScope::ON_STAGE,1,
        [s,move,key](BattleContext* c,const BattleEvent& ev) {
            if (ev.actor != s || ev.skill_id != move) return false;
            auto& count = c->getPet(s).on_stage_storage[key];
            count = any_int_or(count) + 1;
            return true;
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(604, effect_604_random_power_ramp);
SKILL_EFFECT(696, effect_696_crit_rate_ramp);
