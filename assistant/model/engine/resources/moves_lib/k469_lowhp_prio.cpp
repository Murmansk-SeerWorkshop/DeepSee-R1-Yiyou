 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
constexpr int k616AuditBase = 1016160100;    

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

 
 
 
EffectResult effect_616_lowhp_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 616, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 616, args,
                     "616 布局=[owner,target,除数,先制量]");
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    const int bonus = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 616, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0 && bonus > 0, 616, args, "需要 除数/先制量 > 0");
     
    const bool open = ctx->getPet(self).hp * denom < max_hp_of(ctx, self);
    set_audit(ctx, k616AuditBase, self, 0, denom);
    set_audit(ctx, k616AuditBase, self, 1, bonus);
    set_audit(ctx, k616AuditBase, self, 2, open ? 1 : 0);
    set_audit(ctx, k616AuditBase, self, 5, ctx->roundCount);
    add_audit(ctx, k616AuditBase, self, 4, 1);
    if (!open) {
        return EffectResult::kOk;
    }
    add_audit(ctx, k616AuditBase, self, 3, 1);
    ctx->ws.preemptive_level[self] += bonus;
    set_audit(ctx, k616AuditBase, self, 6, ctx->ws.preemptive_level[self]);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(616, effect_616_lowhp_priority);
