 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

namespace {

 
 
constexpr int k1786AuditBase = 1017860000;
 
 
constexpr int k1786WatchBase = 1017860101;   
constexpr int k1786TrigBase  = 1017860102;   

inline int audit_key(int owner, int slot) { return k1786AuditBase + owner * 16 + slot; }

int k1786_stor(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
 
 
EffectResult expire_1786(BattleContext* c, const EffectArgs& a) {
    const auto* p = a.int_args;
    const int attacker = p[0], defender = 1 - attacker;
    if (c->watcher_valid_id[attacker] == p[1] && c->round_effect_valid_id[attacker] == p[2])
        return EffectResult::kOk;
    for (const auto& t : c->rule_center_.entries()) {
        if (t.category != RuleCategory::HIT_INVALID_ATTACK || t.target != defender) continue;
        if (t.is_round_type() && c->roundCount < t.register_round - int(t.covers_previous)) continue;
        if (t.source_effect_id == 1786) {
            const int count = t.remaining_counts;
            for (int i = 0; i < count; ++i)
                c->rule_center_.consume_hit_invalid(defender, false, c->roundCount);
        }
        break;
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1786_hit_invalid_on_purge(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1786, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1786, args,
                     "1786 布局=[owner,target,回合,次数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int count = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1786, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1786, args, "需要 回合 > 0");
     
    EFFECT_ARG_GUARD(count > 0, 1786, args, "需要 次数 > 0");
    if (!g_core || !g_core->hit_effect_invalid) {
        ctx->plugin_storage[audit_key(self, 9)] = 1;    
        return EffectResult::kOk;
    }

     
    ctx->plugin_storage[audit_key(self, 0)] = rounds;
    ctx->plugin_storage[audit_key(self, 1)] = count;

     
     
    const int old_watcher = k1786_stor(ctx, k1786WatchBase + 2 * self);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }

     
     
    const auto grant_charge = [self, count](BattleContext* c) {
        if (!c) {
            return;
        }
        c->rule_center_.grant_hit_invalid(self, -1, 1786, int(HitInvalidMode::kEffectsOnly),
                                           count, false, EffectScope::TEAM);
        const int foe = 1 - self;
        const std::vector<int> version{foe, c->watcher_valid_id[foe], c->round_effect_valid_id[foe]};
        for (auto type : {EventType::EVENT_BREAK, EventType::EVENT_ENTER_STAGE}) {
            limited_skill::watch(c, foe, 1786, type, WatcherScope::TEAM, 0,
                [version](BattleContext* b, const BattleEvent&) {
                    const int t = version[0];
                    if (b->watcher_valid_id[t] == version[1] && b->round_effect_valid_id[t] == version[2])
                        return false;
                    expire_1786(b, EffectArgs(version));
                    return true;
                });
        }
         
        for (auto st : {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT}) {
            Effect e(1786, 0, foe, -1, EffectArgs(version), expire_1786);
            auto node = std::make_unique<ContinuousEffect>(e, st, foe, -1, c->roundCount);
            node->source_id_ = 1786;
            node->scope_ = EffectScope::TEAM;
            c->register_skill_effect(st, foe, std::move(node));
        }
        c->plugin_storage[audit_key(self, 2)] = c->roundCount;           
        c->plugin_storage[audit_key(self, 3)] =
            c->rule_center_.hit_invalid_remaining(self,  0);   
    };

     
     
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_BREAK, self, ctx->roundCount,  rounds,
         false,
        [self, grant_charge](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self) {
                return;    
            }
            const int tkey = k1786TrigBase + 2 * self;
            c->plugin_storage[tkey] = any_int_or(c->plugin_storage[tkey]) + 1;
            grant_charge(c);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    ctx->plugin_storage[k1786WatchBase + 2 * self] = watcher_id;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1786, effect_1786_hit_invalid_on_purge)
