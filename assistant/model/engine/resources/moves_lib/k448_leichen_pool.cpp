 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <numerical-calculation/calculation.h>
#include <primitives/battle_primitives.h>

#include "../leichen_runtime.h"

namespace {

 
 
inline int audit_key_of(int base, int owner, int slot) { return base + owner * 32 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
int leichen_alive_count(BattleContext* ctx, int side) {
    return ctx->seerRobot[side].allive();
}

 
 
constexpr int k2289FloorArmRoundBase = 1022891100;    

 
 
void leichen_floor_install(BattleContext* ctx, int owner) {
    const int key = 1022891200 + owner;    
    if (ctx->plugin_storage.count(key)) {
        return;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->register_default_damage_effect(
        DamagePhase::FLOOR, owner, DamageEffectCategory::MITIGATE,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const auto arm = c->plugin_storage.find(k2289FloorArmBase + owner);
            if (arm == c->plugin_storage.end()) {
                return;
            }
            const int floor_amt = leichen_int_or(arm->second, 0);
            const auto arm_round = c->plugin_storage.find(k2289FloorArmRoundBase + owner);
            const int armed_round = arm_round == c->plugin_storage.end()
                                        ? -1
                                        : leichen_int_or(arm_round->second, -1);
             
            c->plugin_storage.erase(arm);
            c->plugin_storage.erase(arm_round);
            DamageSnapshot& d = c->resolvedDamage;
            const bool this_attack = d.attackerId == owner && d.isRed
                                  && armed_round == c->roundCount;
            set_storage_int_local(c, audit_key_of(k2289AuditBase, owner, 12),
                                  storage_int_local(c, audit_key_of(k2289AuditBase, owner, 12), 0) + 1);
            if (!this_attack || floor_amt <= 0) {
                return;
            }
            set_storage_int_local(c, audit_key_of(k2289AuditBase, owner, 7), d.final);
            if (d.final < floor_amt) {
                d.final = floor_amt;    
            }
            set_storage_int_local(c, audit_key_of(k2289AuditBase, owner, 10), d.final);
        });
}

}   

 
 
 
 
 
 
 
EffectResult effect_2289_leichen_power_or_floor(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2289, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2289, args,
                     "2289 布局=[owner,opp,amt,floor]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amt = args.int_args[2];
    const int floor_amt = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2289, args, "需要 owner/opp ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 11),
                          storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 11), 0) + 1);
    set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 0), amt);
    set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 1), floor_amt);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    ElfPet& me = ctx->getPet(owner);
    const int lit = leichen_lit_count(me, ctx->plugin_storage, owner);
    set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 2), lit);
    leichen_floor_install(ctx, owner);
    if (lit > 0) {
         
         
        auto& view = ctx->ws.skill_power_view[owner];
        set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 4), view.value);
        const long long after = static_cast<long long>(view.value)
                              + static_cast<long long>(lit) * amt;
        view = static_cast<int>(after);    
        set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 5), view.value);
        set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 9), 0);
        return EffectResult::kOk;
    }
     
     
    const int alive = leichen_alive_count(ctx, owner);
    set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 3), alive);
    const int floor_total = alive * floor_amt;    
    set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 6), floor_total);
    ctx->plugin_storage[k2289FloorArmBase + owner] = floor_total;
    ctx->plugin_storage[k2289FloorArmRoundBase + owner] = ctx->roundCount;
    set_storage_int_local(ctx, audit_key_of(k2289AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(2289, effect_2289_leichen_power_or_floor)

 
 
 
 
 
 
EffectResult effect_2290_leichen_all_stats(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2290, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2290, args,
                     "2290 布局=[owner,opp]（零参载体，引擎注入双方）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2290, args, "需要 owner∈{0,1}");
    set_storage_int_local(ctx, audit_key_of(k2290AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k2290AuditBase, owner, 8), 0) + 1);
    if (!g_core || !g_core->stat_change) {
        set_storage_int_local(ctx, audit_key_of(k2290AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    ElfPet& me = ctx->getPet(owner);
    const int lit = leichen_lit_count(me, ctx->plugin_storage, owner);
    set_storage_int_local(ctx, audit_key_of(k2290AuditBase, owner, 0), lit);
    if (lit <= 0) {
         
        set_storage_int_local(ctx, audit_key_of(k2290AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    int called = 0;
    int changed = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int before = ctx->ability_levels[owner][i];
        (void)g_core->stat_change(ctx, owner, i, lit);
        ++called;
        const int after = ctx->ability_levels[owner][i];
        if (after != before) {
            ++changed;    
        }
    }
    set_storage_int_local(ctx, audit_key_of(k2290AuditBase, owner, 1), called);
    set_storage_int_local(ctx, audit_key_of(k2290AuditBase, owner, 2), changed);
    set_storage_int_local(ctx, audit_key_of(k2290AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(2290, effect_2290_leichen_all_stats)
