 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>
#include <utility>
#include <vector>

namespace {

constexpr int kEffect2417 = 2417;
constexpr int k2417AuditBase = 1024170000;    

 
 
constexpr int kDragonTypedIds[] = {15, 26, 28, 32, 39, 40, 43, 55,
                                   63, 67, 70, 73, 83, 106, 120};

inline int k2417_audit_key_of(int side, int slot) { return k2417AuditBase + side * 16 + slot; }

int k2417_storage_int(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

void k2417_set_storage_int(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
inline bool k2417_slots_have_dragon(int a, int b) {
    for (int v : {a, b}) {
        if (v <= 0) {
            continue;    
        }
        for (const int typed : kDragonTypedIds) {
            if (v == typed) {
                return true;
            }
        }
    }
    return false;
}

 
bool k2417_skill_carries(const Skills& s) {
    for (const auto& [effect_id, fn] : s.carryEffects) {
        (void)fn;
        if (effect_id == kEffect2417) {
            return true;
        }
    }
    return false;
}

 
 
 
void k2417_evaluate_side(BattleContext* ctx, int side, bool is_tick) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    for (int slot = 0; slot < 6; ++slot) {
        ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
        bool any_carrier = false;
        for (Skills& s : pet.skills) {
            if (k2417_skill_carries(s)) {
                any_carrier = true;
                break;
            }
        }
        if (!any_carrier) {
            continue;    
        }
        bool dragon = false;
        if (!is_tick || ctx->elf_element_view_bound_slot[side] < 0) {
             
            dragon = k2417_slots_have_dragon(pet.elementalAttributes[0],
                                             pet.elementalAttributes[1]);
        } else if (slot == ctx->on_stage[side]) {
             
            dragon = k2417_slots_have_dragon(ctx->ws.view_elementalAttributes[side][0],
                                             ctx->ws.view_elementalAttributes[side][1]);
        } else {
             
            dragon = k2417_slots_have_dragon(pet.elementalAttributes[0],
                                             pet.elementalAttributes[1]);
        }
        for (Skills& s : pet.skills) {
            if (k2417_skill_carries(s)) {
                s.is_locked = !dragon;    
            }
        }
        k2417_set_storage_int(ctx, k2417_audit_key_of(side, slot), dragon ? 1 : 0);
    }
    if (is_tick) {
        k2417_set_storage_int(ctx, k2417_audit_key_of(side, 7),
                              k2417_storage_int(ctx, k2417_audit_key_of(side, 7)) + 1);
        k2417_set_storage_int(ctx, k2417_audit_key_of(side, 8), ctx->roundCount);
    } else {
        k2417_set_storage_int(ctx, k2417_audit_key_of(side, 6),
                              k2417_storage_int(ctx, k2417_audit_key_of(side, 6)) + 1);
    }
}

 
EffectResult k2417_reeval_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int side = args.int_args[0];
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    k2417_evaluate_side(ctx, side,  true);
    return EffectResult::kOk;
}

 
 
 
void carry_2417_dragon_gate(BattleContext* ctx, int owner, int skill_slot, int effect_id) {
    (void)skill_slot;
    if (!ctx || owner < 0 || owner > 1 || effect_id != kEffect2417) {
        return;
    }
    const int armed_key = k2417_audit_key_of(owner, 9);
    if (k2417_storage_int(ctx, armed_key, 0) == 1) {
        return;    
    }
    k2417_set_storage_int(ctx, armed_key, 1);
    k2417_evaluate_side(ctx, owner,  false);
     
     
     
    Effect e(kEffect2417, 0, owner, -1, EffectArgs(std::vector<int>{owner}),
             &k2417_reeval_tick);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_COMPLETION, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = kEffect2417;
    ce->scope_ = EffectScope::TEAM;
    ctx->updater_effects.register_effect(State::BATTLE_ROUND_COMPLETION, owner,
                                         std::move(ce),
                                         ctx->round_effect_valid_id[owner]);
}

}   

 
 
 
CARRY_EFFECT(2417, carry_2417_dragon_gate)
