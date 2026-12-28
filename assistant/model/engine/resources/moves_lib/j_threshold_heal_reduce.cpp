 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

namespace {

 
 
EffectResult effect_507_next_hit_heal_full(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 507, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 507, args,
                     "507 布局=[owner,target,阈值]");
    const int self = args.int_args[0];
    const int threshold = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     507, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0, 507, args, "需要 阈值 > 0");
     
     
     
     
    const int start = ctx->round_effect_start_round(self,  1,
                                                    EffectWindowKind::NextRounds);
    const int duration = (start - ctx->roundCount) + 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount, duration,  false,
        [self, threshold, start](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->roundCount != start) {
                return;    
            }
            if (ev.target != self || !g_core || !g_core->heal_amount) {
                return;
            }
             
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL) || ev.amount <= threshold) {
                return;
            }
            (void)heal_max_hp_fraction(c, self, 1);    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult effect_624_purge_then_flat_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 624, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 624, args,
                     "624 布局=[owner,target,回合,点数]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int reduce = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1 && self != target,
                     624, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && reduce > 0, 624, args, "需要 回合/点数 > 0");
    if (!g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
     
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
        return EffectResult::kOk;
    }
     
    const int start = register_round_effect(ctx, State::BATTLE_ROUND_START, self, 624, rounds,
        {self}, [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    struct Window { int start, end, amount, epoch; };
    constexpr int key = 624000;
    auto& store = ctx->getPet(self).on_stage_storage;
    const bool installed = store.count(key) != 0;
    store[key] = Window{start, start + rounds, reduce, ctx->round_effect_valid_id[self]};
    if (!installed) {
        ctx->register_damage_effect(DamagePhase::REDUCE_FLAT, self, DamageEffectCategory::MITIGATE,
            [self, key](BattleContext* c, int owner) {
                if (!c || owner != self) return;
                const auto& data = c->getPet(self).on_stage_storage;
                auto it = data.find(key);
                if (it == data.end()) return;
                const auto* win = std::any_cast<Window>(&it->second);
                if (!win || win->epoch != c->round_effect_valid_id[self]
                    || c->roundCount < win->start || c->roundCount >= win->end) return;
                auto& d = c->resolvedDamage;
                if (d.defenderId == self && d.isRed && d.final > 0) {
                    d.final = std::max(0, d.final - win->amount);
                }
            }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_134_low_damage_pp_restore(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 134, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 134, args,
                     "134 布局=[owner,target,阈值,点数]");
    const int owner = args.int_args[0];
    const int threshold = args.int_args[2];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     134, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && points > 0, 134, args, "需要 阈值/点数 > 0");
     
    ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED, owner,
        ctx->roundCount, 1, true, [owner, threshold, points](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner || ev.target != 1 - owner) return;
            const auto& d = c->resolvedDamage;
            if (d.isRed && d.attackerId == owner && d.final < threshold && g_core && g_core->pp_restore)
                (void)g_core->pp_restore(c, owner, points,  false);
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 134, BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(507, effect_507_next_hit_heal_full)
SKILL_EFFECT(624, effect_624_purge_then_flat_reduce)
SKILL_EFFECT(134, effect_134_low_damage_pp_restore)
