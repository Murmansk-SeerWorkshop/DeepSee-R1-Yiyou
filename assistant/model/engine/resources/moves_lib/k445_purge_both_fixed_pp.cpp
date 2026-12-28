 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <utils/sbs_rand.h>

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1468AuditBase = 1014680000;    

inline int audit_key(int owner, int slot) { return k1468AuditBase + owner * 16 + slot; }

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

 
 
int k445_zero_random_pp_slots(BattleContext* ctx, int target, int want, int actor) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || want <= 0) {
        return 0;
    }
    constexpr int kN = 5;    
    int slots[kN] = {0, 1, 2, 3, 4};
    for (int i = kN - 1; i > 0; --i) {
        const int j = choose_skill_range(*ctx, 1468, 0, actor, target, 0, i);
        std::swap(slots[i], slots[j]);
    }
    int zeroed = 0;
    for (int k = 0; k < want && k < kN; ++k) {
        if (g_core->pp_zero_slot(ctx, target, slots[k], actor) == PpReduceResult::SUCCESS) {
            ++zeroed;
        }
    }
    return zeroed;
}

}   

 
 
 
 
 
 
 
EffectResult effect_1468_purge_both_fixed_pp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1468, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1468, args,
                     "1468 布局=[owner,opp,固伤,PP槽数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int fixed = args.int_args[2];
    const int pp_slots = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1468,
                     args, "需要 owner/opp ∈ {0,1}");
    set_storage_int_local(ctx, audit_key(owner, 8),
                          storage_int_local(ctx, audit_key(owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key(owner, 0), fixed);
    set_storage_int_local(ctx, audit_key(owner, 1), pp_slots);
     
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(owner, 9), 2);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->clear_stat_boosts_as || !g_core->clear_stat_drops
        || !g_core->deal_pink_damage || !g_core->pp_zero_slot) {
        set_storage_int_local(ctx, audit_key(owner, 9), 3);
        return EffectResult::kOk;
    }
     
     
    int boosts = 0;
    int drops = 0;
    int shield_pts = 0;
    for (const int side : {owner, opp}) {
        boosts += g_core->clear_stat_boosts_as(ctx, side, owner);
        drops += g_core->clear_stat_drops(ctx, side);
        ElfPet& p = ctx->getPet(side);
        const int t = p.shield_bank_.total();
        if (t > 0) {
            p.shield_bank_.clear();
            shield_pts += t;
            ctx->event_center_.emit(
                BattleEvent{EventType::EVENT_SHIELD_BROKEN, owner, side, t});
        }
    }
    set_storage_int_local(ctx, audit_key(owner, 2), boosts);
    set_storage_int_local(ctx, audit_key(owner, 3), drops);
    set_storage_int_local(ctx, audit_key(owner, 4), shield_pts);
     
    const int gate_open = (boosts + drops + (shield_pts > 0 ? 1 : 0)) > 0 ? 1 : 0;
    set_storage_int_local(ctx, audit_key(owner, 5), gate_open);
    if (!gate_open) {
        set_storage_int_local(ctx, audit_key(owner, 6), 0);    
        set_storage_int_local(ctx, audit_key(owner, 9), 0);    
        return EffectResult::kOk;
    }
     
    if (fixed <= 0 && pp_slots <= 0) {
        set_storage_int_local(ctx, audit_key(owner, 9), 1);    
        return EffectResult::kOk;
    }
     
    if (fixed > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, fixed, DamageKind::FIXED, owner);
    }
     
    set_storage_int_local(ctx, audit_key(owner, 6),
                          k445_zero_random_pp_slots(ctx, opp, pp_slots, owner));
    set_storage_int_local(ctx, audit_key(owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(1468, effect_1468_purge_both_fixed_pp)
