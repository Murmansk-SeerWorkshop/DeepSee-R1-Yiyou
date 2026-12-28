 
 
 
 
 
 
#include "common.h"
#include "ade_d43d5761_viers_field.h"
#include "ade_fa7053b3_water.h"
#include "ade_afa3e96e_star.h"
#include "../ade_ce8a893d_rong.h"

#include "../gaia_wudao_runtime.h"    

namespace {

constexpr int kViersFieldMarkId = 2513;

 
 
 
 
 
 
 
 
 
inline bool offstage_source_suppressed(BattleContext* ctx, int owner, int mark_id) {
    const int src_slot = ctx->find_mark_in_roster(owner, mark_id);
    if (src_slot < 0) {
        return true;    
    }
    return ctx->block_offstage_to_onstage && src_slot != ctx->on_stage[owner];
}

struct ViersFieldRuntime {
    bool watcher_registered = false;   
};

EffectResult soulmark_2513_open_field(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[args.int_args[2]];
    auto& storage = host.soulmark_storage;
    if (!storage.count(kViersFieldMarkId)) {
        storage[kViersFieldMarkId] = ViersFieldRuntime{};
    }
    ViersFieldRuntime& rt = std::any_cast<ViersFieldRuntime&>(storage[kViersFieldMarkId]);

    ctx->block_offstage_to_onstage = true;   
    if (!rt.watcher_registered) {
        rt.watcher_registered = true;
        viers09::team(ctx,owner,args.int_args[2]);
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_DEATH,
            owner,
            ctx->roundCount,
             0,   
             false,
            [](BattleContext* wctx, const BattleEvent&) {
                if (wctx->find_pet_with_soulmark(0, kViersFieldMarkId) < 0
                    && wctx->find_pet_with_soulmark(1, kViersFieldMarkId) < 0) {
                    wctx->block_offstage_to_onstage = false;
                }
            },
            WatcherScope::TEAM);   
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
constexpr int kStarEmperorMarkId = 903;

 
 
 
struct StarEmperorRuntime {
    int gift_round = -1;               
    int bless_sids[2] = {0, 0};        
    bool watcher_registered = false;   
};

 
 
 
EffectResult soulmark_903_star_bless(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || offstage_source_suppressed(ctx, owner, kStarEmperorMarkId)) {
        return EffectResult::kOk;
    }
     
    if (rong20::paired(ctx->getPet(1-owner)) && ctx->getPet(owner).soulMark.id!=2552)
        return EffectResult::kOk;
    const int rounds = rong20::paired(ctx->getPet(owner)) ? 0 :
        (args.int_args && args.int_count >= 5) ? args.int_args[4] : 3;
    const int holder = ctx->find_mark_in_roster(owner, kStarEmperorMarkId);
    if (holder < 0) {
        return EffectResult::kOk;    
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[holder];
    auto& storage = host.soulmark_storage;
    if (!storage.count(kStarEmperorMarkId)) {
        storage[kStarEmperorMarkId] = StarEmperorRuntime{};
    }
    StarEmperorRuntime& rt = std::any_cast<StarEmperorRuntime&>(storage[kStarEmperorMarkId]);

    if (rt.watcher_registered) return EffectResult::kOk;  
     
     
     
    rt.bless_sids[0] = ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                            0, rounds,
                                            kStarEmperorMarkId * 10 + 1);
    rt.bless_sids[1] = ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                                            0, rounds,
                                            kStarEmperorMarkId * 10 + 2);

     
     
    if (!rt.watcher_registered) {
        rt.watcher_registered = true;
        ctx->event_center_.register_watcher(
            EventType::EVENT_VANISH,
            owner,
            ctx->roundCount,
             0,   
             false,
            [owner, holder](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.target != owner || ev.slot != holder) {
                    return;    
                }
                auto& st = wctx->seerRobot[owner].elfPets[holder].soulmark_storage;
                if (!st.count(kStarEmperorMarkId)) {
                    return;
                }
                StarEmperorRuntime& rt2 = std::any_cast<StarEmperorRuntime&>(st[kStarEmperorMarkId]);
                for (int sid : rt2.bless_sids) {
                    if (sid > 0) {
                        wctx->rule_center_.revoke(sid);
                    }
                }
                rt2.bless_sids[0] = 0;
                rt2.bless_sids[1] = 0;
                 
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult soulmark_903_star_gift(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || offstage_source_suppressed(ctx, owner, kStarEmperorMarkId)) {
        return EffectResult::kOk;
    }
    ElfPet& actor = ctx->getPet(owner);
    if (actor.hp <= 0) {
        return EffectResult::kOk;
    }
     
     
     
     
    const int holder = ctx->find_mark_in_roster(owner, kStarEmperorMarkId);
    if (holder < 0 || holder > 5) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->seerRobot[owner].elfPets[holder].soulmark_storage;
    auto it = storage.try_emplace(kStarEmperorMarkId, StarEmperorRuntime{}).first;
    auto& rt = std::any_cast<StarEmperorRuntime&>(it->second);
    if (rt.gift_round == ctx->roundCount) return EffectResult::kOk;
    rt.gift_round = ctx->roundCount;
     
     
     
     
    if (holder != ctx->on_stage[owner] && (ade_fa7053b3_water_blocks(ctx, owner, owner) || gaia_bench_target_locked(ctx, owner))) {
        return EffectResult::kOk;    
    }
    const auto& host_args = ctx->seerRobot[owner].elfPets[holder].soulMark.args.owned_int_args;
    const int denom = (host_args.size() > 2) ? host_args[2] : 8;
    const int max_hp = resolve_pet_max_hp(actor);
    if (max_hp <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
     
     
     
    if (ctx->is_immune(owner, ImmunityType::HEAL_BLOCK, ctx->currentState)) {
        return EffectResult::kOk;
    }
    if ((rong20::paired(ctx->getPet(1-owner)) || rong20::bench_paired(ctx,owner)) && actor.soulMark.id!=2552)
        return EffectResult::kOk;
     
    if (holder != ctx->on_stage[owner] && any_int_or(actor.on_stage_storage[rong20::verdict])) {
        auto& source = ctx->seerRobot[owner].elfPets[holder];
        source.soulmark_storage[rong20::chain] = rong20::get(source, rong20::chain) + 1;
    }
    const int amount = max_hp / denom * (rong20::paired(actor) ? 2 : 1);
    if (amount <= 0) {
        return EffectResult::kOk;
    }
     
     
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, amount);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 

 
     
     
     
    SOUL_PROGRAM(kViersFieldMarkId, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2513_open_field,
                          false,  false, SoulScope::ROSTER),
         SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,&viers09::enter),
         SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT,&viers09::attack),
         SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT,&viers09::attack),
         SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_2,&viers09::end)});
     
     
     
     
    SOUL_PROGRAM(kStarEmperorMarkId, {
         SOUL_NODE(State::BATTLE_ROUND_START, &pets_a::on_stage<star05::protect>,false,false,SoulScope::STAGE),
         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &pets_a::on_stage<star05::prepare>,false,false,SoulScope::STAGE),
         SOUL_NODE(State::BATTLE_FIRST_AFTER_ACTION_END, &pets_a::on_stage<star05::invalid>,false,false,SoulScope::STAGE),
         SOUL_NODE(State::BATTLE_SECOND_AFTER_ACTION_END, &pets_a::on_stage<star05::invalid>,false,false,SoulScope::STAGE),
         SOUL_NODE(State::BATTLE_FIRST_EXTRA_ACTION, &pets_a::on_stage<star05::extra>,false,false,SoulScope::STAGE),
         SOUL_NODE(State::BATTLE_SECOND_EXTRA_ACTION, &pets_a::on_stage<star05::extra>,false,false,SoulScope::STAGE),
         SoulMarkNodeRef(State::OPERATION_PROTECTION_MECHANISM_1, &soulmark_903_star_bless,
                          false,  false, SoulScope::ROSTER),
         SOUL_NODE(State::BATTLE_FIRST_AFTER_ACTION_END, &soulmark_903_star_gift,
                    false,  false, SoulScope::ROSTER),
         SOUL_NODE(State::BATTLE_ROUND_END, &soulmark_903_star_gift,
                   false, false, SoulScope::ROSTER),
         SOUL_NODE(State::BATTLE_SECOND_AFTER_ACTION_END, &soulmark_903_star_gift,
                    false,  false, SoulScope::ROSTER)});

}   
