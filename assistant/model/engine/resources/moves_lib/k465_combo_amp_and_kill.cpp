 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k1863AuditBase = 1018630100;    
constexpr int k1627AuditBase = 1016270100;    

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

 

 
 
int count_pp_not_full(const ElfPet& pet, int& mask) {
    int count = 0;
    mask = 0;
    for (int i = 0; i < static_cast<int>(pet.skills.size()); ++i) {
        const Skills& s = pet.skills[static_cast<std::size_t>(i)];
        if (s.pp >= 0 && s.maxPP > 0 && s.pp < s.maxPP) {
            ++count;
            mask |= (1 << i);
        }
    }
    return count;
}

 
 
EffectResult effect_1863_pp_amp_combo(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1863, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1863, args,
                     "1863 布局=[owner,target,基数,加数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int bonus = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1863, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base > 0, 1863, args, "需要 {0}基数 > 0");
    EFFECT_ARG_GUARD(bonus >= 0, 1863, args, "需要 {1}加数 >= 0（+0 关闸档合法）");

    int mask = 0;
    const int not_full = count_pp_not_full(ctx->getPet(owner), mask);
    const int total = base + not_full * bonus;

    set_audit(ctx, k1863AuditBase, owner, 0, base);
    set_audit(ctx, k1863AuditBase, owner, 1, bonus);
    set_audit(ctx, k1863AuditBase, owner, 2, not_full);
    set_audit(ctx, k1863AuditBase, owner, 3, total);
    set_audit(ctx, k1863AuditBase, owner, 5, mask);
    set_audit(ctx, k1863AuditBase, owner, 6, ctx->roundCount);
    add_audit(ctx, k1863AuditBase, owner, 4, 1);

     
    ctx->ws.combo_count_resolver[owner] = [total](BattleContext*) { return total; };
    return EffectResult::kOk;
}

 

 
 
EffectResult effect_1627_max_kill_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->force_hp_to_zero) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int hi = args.int_args[2];
    const int arm_round = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
     
    if (arm_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
     
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    int acting = -1;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            acting = first;
            break;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            acting = 1 - first;
            break;
        default:
            acting = -1;
            break;
    }
    if (acting != self) {
        return EffectResult::kOk;
    }
     
     
    if (ctx->ws.skill_exec_result[self] != SkillExecResult::HIT) {
        set_audit(ctx, k1627AuditBase, self, 5, 0);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_audit(ctx, k1627AuditBase, self, 5, 0);
        return EffectResult::kOk;
    }
     
     
     
     
     
    const int n_at_arm = args.int_args[4];
    if (args.int_count >= 5 && n_at_arm >= hi) {
        set_audit(ctx, k1627AuditBase, self, 5, 1);
        add_audit(ctx, k1627AuditBase, self, 7, 1);
        const HpZeroResult r = g_core->force_hp_to_zero(ctx, opp, self);
        set_audit(ctx, k1627AuditBase, self, 6, static_cast<int>(r));
        return EffectResult::kOk;
    }
    set_audit(ctx, k1627AuditBase, self, 5, 0);    
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1627_combo_max_kill(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1627, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1627, args,
                     "1627 布局=[owner,target,回合,下限,上限]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int lo = args.int_args[3];
    const int hi = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1627, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds >= 1, 1627, args, "需要 {0}回合 >= 1");
    EFFECT_ARG_GUARD(lo >= 1 && hi >= lo, 1627, args, "需要 1 <= {1}下限 <= {2}上限");

     
     
    const int n = static_cast<int>(ctx->ws.combo_view[owner]);
    set_audit(ctx, k1627AuditBase, owner, 0, rounds);
    set_audit(ctx, k1627AuditBase, owner, 1, lo);
    set_audit(ctx, k1627AuditBase, owner, 2, hi);
    set_audit(ctx, k1627AuditBase, owner, 3, n);
    set_audit(ctx, k1627AuditBase, owner, 4, n >= hi ? 1 : 0);
    add_audit(ctx, k1627AuditBase, owner, 8, 1);

     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1627, 0, owner,  0,
                 EffectArgs(std::vector<int>{owner, target, hi, ctx->roundCount, n}),
                 &effect_1627_max_kill_probe);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1627;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1863, effect_1863_pp_amp_combo);
SKILL_EFFECT(1627, effect_1627_combo_max_kill);
