 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1930AuditBase = 1019300100;    

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int get_audit(const BattleContext* ctx, int base, int owner, int slot, int def = 0) {
    const auto it = ctx->plugin_storage.find(audit_key_of(base, owner, slot));
    return it == ctx->plugin_storage.end() ? def : any_int_or(it->second, def);
}

void set_audit(BattleContext* ctx, int base, int owner, int slot, int value) {
    ctx->plugin_storage[audit_key_of(base, owner, slot)] = value;
}

void add_audit(BattleContext* ctx, int base, int owner, int slot, int delta) {
    set_audit(ctx, base, owner, slot, get_audit(ctx, base, owner, slot) + delta);
}

 
 
 
EffectResult effect_1930_prio_combo(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1930, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1930, args,
                     "1930 布局=[owner,target,门槛,加数,上限]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int gate = args.int_args[2];
    const int bonus = args.int_args[3];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1930, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(gate > 0, 1930, args, "需要 {0}门槛级数 > 0（除零防线）");
    EFFECT_ARG_GUARD(bonus >= 0, 1930, args, "需要 {1}加数 >= 0（+0 关闸档合法）");
    EFFECT_ARG_GUARD(cap >= 1, 1930, args, "需要 {2}上限 >= 1（至少容纳自然单击）");

     
     
     
     
    const int prio = ctx->roundChoice[1 - owner][0] == 1  
                   ? ctx->ws.preemptive_level[owner] : 0;
    const int tiers = prio > 0 ? prio / gate : 0;    
    const int raw_total = 1 + tiers * bonus;         
    const bool capped = raw_total > cap;
    const int total = capped ? cap : raw_total;

    set_audit(ctx, k1930AuditBase, owner, 0, gate);
    set_audit(ctx, k1930AuditBase, owner, 1, bonus);
    set_audit(ctx, k1930AuditBase, owner, 2, cap);
    set_audit(ctx, k1930AuditBase, owner, 3, prio);
    set_audit(ctx, k1930AuditBase, owner, 4, raw_total);
    set_audit(ctx, k1930AuditBase, owner, 5, total);
    set_audit(ctx, k1930AuditBase, owner, 7, ctx->roundCount);
    add_audit(ctx, k1930AuditBase, owner, 6, 1);

     
     
    ctx->ws.combo_count_resolver[owner] = [total](BattleContext*) { return total; };
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1930, effect_1930_prio_combo);
