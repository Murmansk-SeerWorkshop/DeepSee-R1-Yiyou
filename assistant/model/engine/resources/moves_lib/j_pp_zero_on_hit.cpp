#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

#include <cstdlib>
#include <vector>

namespace {

constexpr int k1126AuditBase = 996260100;    
constexpr int k1126ExtraBase = 996260200;    
constexpr int k1126GuardBase = 996260300;    

int j258_storage_int(BattleContext* ctx, int key, int fallback = -999) {
    if (!ctx) {
        return fallback;
    }
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? fallback : any_int_or(it->second, fallback);
}

 
int j258_zero_random_pp(BattleContext* ctx, int actor, int side, int count, int subsite) {
    if (!ctx || side < 0 || side > 1 || count <= 0) {
        return 0;
    }
    ElfPet& pet = ctx->getPet(side);
    std::vector<ChanceOption> candidates;
    for (int i = 0; i < static_cast<int>(pet.skills.size()); ++i) {
        if (pet.skills[static_cast<std::size_t>(i)].pp > 0) {
            candidates.push_back({i, 1});
        }
    }
    int zeroed = 0;
    for (int k = 0; k < count && !candidates.empty(); ++k) {
        const int slot = choose_skill_slot(*ctx, 1126, subsite, actor, side, candidates);
        g_core->pp_zero_slot(ctx, side, slot, actor);
        candidates.erase(std::find(candidates.begin(), candidates.end(), ChanceOption{slot, 1}));
        ++zeroed;
    }
    return zeroed;
}

 
 
EffectResult effect_1126_pp_zero_on_hit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1126, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1126, args,
                     "1126 布局=[owner,target,立即项数,额外项数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int immediate = args.int_args[2];
    const int extra = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1126, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(immediate >= 0 && extra >= 0, 1126, args, "需要 项数 >= 0");

     
    ctx->plugin_storage[k1126AuditBase + owner] =
        j258_zero_random_pp(ctx, owner, target, immediate,  0);
    ctx->plugin_storage[k1126ExtraBase + owner] = 0;
    if (extra == 0) {
        return EffectResult::kOk;    
    }

     
    if (ctx->is_second_mover(owner) && executed_skill_this_round(ctx, target)
        && executed_skill_is_attack(ctx, target)
        && ctx->ws.skill_exec_result[target] != SkillExecResult::SKILL_INVALID) {
        ctx->plugin_storage[k1126ExtraBase + owner] =
            j258_zero_random_pp(ctx, owner, target, extra, 1);
        return EffectResult::kOk;
    }
    const int token = ctx->skill_use_seq[owner];
    ctx->plugin_storage[k1126GuardBase + owner] = token;
    const int start = ctx->round_effect_start_round(owner, 1, EffectWindowKind::InRounds);
    for (const EventType type : limited_skill::kAttackedEvents) ctx->event_center_.register_watcher(
        type, owner, start,  1,  false,
        [owner, target, extra, token](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, owner, 1126)) {
                return;
            }
            if (j258_storage_int(c, k1126GuardBase + owner) != token) {
                return;    
            }
            c->plugin_storage[k1126GuardBase + owner] = -1;    
            c->plugin_storage[k1126ExtraBase + owner] =
                j258_zero_random_pp(c, owner, target, extra,  1);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner]);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1126, effect_1126_pp_zero_on_hit);
