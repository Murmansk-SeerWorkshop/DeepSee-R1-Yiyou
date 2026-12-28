 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

#include <effects/damage_pipeline.h>

namespace {

 
constexpr int k1834AuditBase = 1018340000;    
constexpr int k1849AuditBase = 1018490000;    

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 

 
 
void k466_1834_cap(BattleContext* c, int bucket_owner, int self, int generation) {
    if (!c || bucket_owner != self) {
        return;
    }
     
     
    if (storage_int_local(c, audit_key_of(k1834AuditBase, self, 8)) != generation) {
        return;
    }
    DamageSnapshot& d = c->resolvedDamage;
    if (d.defenderId != self || !d.isRed || d.final <= 0) {
        return;    
    }
    if (d.attribute_element[0] != 0 || d.attribute_element[1] != 0) {
        return;    
    }
    const int cnt_key = audit_key_of(k1834AuditBase, self, 0);
    const int remain = storage_int_local(c, cnt_key);
    set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 13), d.final);
    set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 14), 0);
    if (remain <= 0) {
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 7), 0);    
        return;    
    }
    set_storage_int_local(c, cnt_key, remain - 1);    
     
    if (d.attackerId >= 0 && d.attackerId <= 1
        && c->ws.attack_credential[d.attackerId].ignore_damage_limit) {
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 14), 1);
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 7), 0);
        return;
    }
    const int cap = storage_int_local(c, audit_key_of(k1834AuditBase, self, 3));
    if (d.final > cap) {
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 7), d.final - cap);
        d.final = cap;    
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 5), c->roundCount);
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 6),
                              storage_int_local(c, audit_key_of(k1834AuditBase, self, 6)) + 1);
    } else {
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 7), 0);    
    }
    set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 13), d.final);
}

 
void k466_1834_reflect(BattleContext* c, int bucket_owner, int self, int generation) {
    if (!c || bucket_owner != self) {
        return;
    }
    if (storage_int_local(c, audit_key_of(k1834AuditBase, self, 8)) != generation) {
        return;    
    }
    DamageSnapshot& d = c->resolvedDamage;
    if (d.defenderId != self || !d.isRed || d.attackerId < 0 || d.attackerId > 1
        || d.attackerId == self) {
        return;
    }
    const int exceed = storage_int_local(c, audit_key_of(k1834AuditBase, self, 7));
    if (exceed <= 0) {
        return;    
    }
     
     
    if (d.final != storage_int_local(c, audit_key_of(k1834AuditBase, self, 13))) {
        return;
    }
    const int pct = storage_int_local(c, audit_key_of(k1834AuditBase, self, 4));
    if (pct <= 0 || !g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 9), 1);    
        return;
    }
    const int back = exceed * pct / 100;
    if (back > 0) {
        (void)g_core->deal_pink_damage(c, d.attackerId, back, DamageKind::PERCENT_VALUE, self);
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 10), back);
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 11),
                              storage_int_local(c, audit_key_of(k1834AuditBase, self, 11)) + 1);
        set_storage_int_local(c, audit_key_of(k1834AuditBase, self, 12), c->roundCount);
    }
}

 
 
EffectResult effect_1834_cap_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1834, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1834, args,
                     "1834 布局=[owner,target,次数,封顶,反弹%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    const int cap = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1834,
                     args, "需要 owner/target ∈ {0,1} 且相异");
    EFFECT_ARG_GUARD(counts > 0 && cap >= 0 && pct >= 0 && pct <= 100, 1834, args,
                     "需要 次数>0、封顶>=0、反弹%∈[0,100]");
     
    set_storage_int_local(ctx, audit_key_of(k1834AuditBase, self, 0), counts);
    set_storage_int_local(ctx, audit_key_of(k1834AuditBase, self, 1), ctx->pipeline_valid_id[self]);
    set_storage_int_local(ctx, audit_key_of(k1834AuditBase, self, 2), counts);
    set_storage_int_local(ctx, audit_key_of(k1834AuditBase, self, 3), cap);
    set_storage_int_local(ctx, audit_key_of(k1834AuditBase, self, 4), pct);
    set_storage_int_local(ctx, audit_key_of(k1834AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k1834AuditBase, self, 8)) + 1);
    const int generation = storage_int_local(ctx, audit_key_of(k1834AuditBase, self, 8));
     
     
    ctx->register_damage_effect(
        DamagePhase::CAP, self, DamageEffectCategory::MITIGATE,
        [self, generation](BattleContext* c, int bucket_owner) {
            k466_1834_cap(c, bucket_owner, self, generation);
        });
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, generation](BattleContext* c, int bucket_owner) {
            k466_1834_reflect(c, bucket_owner, self, generation);
        });
    return EffectResult::kOk;
}

 

 
 
EffectResult effect_1849_on_skill_hit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
     
     
    if (ctx->ws.skill_type_view[self] == static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;
    }
     
    const int cnt_key = audit_key_of(k1849AuditBase, self, 0);
    const int epoch_key = audit_key_of(k1849AuditBase, self, 1);
    if (storage_int_local(ctx, epoch_key) != ctx->round_effect_valid_id[self]) {
        ctx->plugin_storage.erase(cnt_key);
        return EffectResult::kOk;
    }
     
    const int remain = storage_int_local(ctx, cnt_key);
    if (remain <= 0) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, cnt_key, remain - 1);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 5),
                          storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 5)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 4), ctx->roundCount);
     
     
    const int denom = storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 3));
    if (denom > 0 && g_core && g_core->deal_pink_damage) {
        const int amount = max_hp_of(ctx, opp) / denom;
        if (amount > 0) {
            (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, self);
            set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 6), amount);
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1849_purge_boosts_then_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1849, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1849, args,
                     "1849 布局=[owner,target,次数,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1849,
                     args, "需要 owner/target ∈ {0,1} 且相异");
    EFFECT_ARG_GUARD(counts > 0, 1849, args, "需要 次数>0");
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 2), counts);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 3), denom);
    if (!g_core || !g_core->clear_stat_boosts || !g_core->clear_stat_boosts_as || !g_core->clear_stat_drops) {
        set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 11), 0);
        set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 13), 1);   
        return EffectResult::kOk;
    }
     
    const int clear_self_up = g_core->clear_stat_boosts_as(ctx, self, self);
    const int clear_opp_up = g_core->clear_stat_boosts_as(ctx, opp, self);
    const int clear_self_down = g_core->clear_stat_drops(ctx, self);
    const int clear_opp_down = g_core->clear_stat_drops(ctx, opp);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 7), clear_self_up);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 8), clear_opp_up);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 9), clear_self_down);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 10), clear_opp_down);
     
    if (clear_self_up + clear_opp_up + clear_self_down + clear_opp_down <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 11), 0);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 11), 1);
     
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 0), counts);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 1),
                          ctx->round_effect_valid_id[self]);
    set_storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 12),
                          storage_int_local(ctx, audit_key_of(k1849AuditBase, self, 12)) + 1);
     
     
     
    for (const State st :
         {State::BATTLE_FIRST_ON_SKILL_HIT, State::BATTLE_SECOND_ON_SKILL_HIT}) {
        Effect e(1849, 0, self,  0, EffectArgs(std::vector<int>{self, opp}),
                 &effect_1849_on_skill_hit);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 1849;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1834, effect_1834_cap_reflect)
SKILL_EFFECT(1849, effect_1849_purge_boosts_then_amp)
