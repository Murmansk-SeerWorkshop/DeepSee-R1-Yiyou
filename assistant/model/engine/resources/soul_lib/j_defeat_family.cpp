 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <utils/sbs_rand.h>

#include "common.h"
#include "ade_fa7053b3_water.h"
#include "../ade_ce8a893d_rong.h"

#include "../gaia_wudao_runtime.h"    

#include <abnormal-system/abnormal-types.h>
#include <entities/skills.h>

namespace {

 
 
constexpr int k187FangBase = 993200010;       
constexpr int k187AuditBase = 993200020;      
constexpr int k187ArmFlagBase = 993200030;    

constexpr int k201ArmedKey = 993200040;       
constexpr int k201ConsumedKey = 993200050;    
constexpr int k201AuditBase = 993200060;      
constexpr int k201ArmFlagBase = 993200070;    

constexpr int k218LedgerKey = 993200080;      
constexpr int k218LedgerRoundKey = 993200090;   
constexpr int k218ArmFlagBase = 993200100;    

constexpr int k349AuditBase = 993200110;      
constexpr int k349ArmFlagBase = 993200120;    
constexpr int k345AuditBase = 993200125;      

constexpr int k380AuditBase = 993200130;      
constexpr int k380ArmFlagBase = 993200140;    

constexpr int kMonZhixuShenghua = 4321;       
constexpr int kMark187 = 187;
constexpr int kMark201 = 201;
constexpr int kMark218 = 218;
constexpr int kMark345 = 345;
constexpr int kMark349 = 349;
constexpr int kMark380 = 380;
constexpr int k349HealPct = 35;               
constexpr int k345HealPct = 30;               

 
 
 
inline bool defeat_attributed_to(const BattleEvent& ev, int side) {
    return ev.actor == side && ev.actor != ev.target;
}

 
inline std::map<int, std::any>& host_storage(BattleContext* ctx, int side, int host_slot) {
    return ctx->seerRobot[side].elfPets[host_slot].soulmark_storage;
}

 
 
inline bool j324_executed_skill_is_attack(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->ws.skill_type_view[owner] != static_cast<int>(SkillType::Attribute);
}

 
inline int j324_pet_max_hp(const ElfPet& pet) {
    const int mh = pet.numericalBase[NumericalPropertyIndex::HP];
    return mh > 0 ? mh : std::max(1, pet.hp);
}


 
 
 
 
EffectResult j187_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int side = a.owner;
    if (ctx->plugin_storage.count(k187ArmFlagBase + side)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k187ArmFlagBase + side] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, side, ctx->roundCount,
         0,  false,
        [side](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->is_boss_challenge) {
                return;    
            }
            if (!defeat_attributed_to(ev, side)) {
                return;    
            }
            if (!onstage_has_soul_mark(c, side, kMark187)) {
                return;    
            }
            c->plugin_storage[k187FangBase + side] = 0;    
            c->plugin_storage[k187AuditBase + side] = c->roundCount;    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult j201_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int side = a.owner;
    const int slot = a.host_slot;
    auto& st = host_storage(ctx, side, slot);
    if (!st.count(k201ArmedKey) && !st.count(k201ConsumedKey)) {
        st[k201ArmedKey] = 1;    
    }
    if (ctx->plugin_storage.count(k201ArmFlagBase + side)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k201ArmFlagBase + side] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, side, ctx->roundCount,
         0,  false,
        [side, slot](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->is_boss_challenge) {
                return;    
            }
            if (!defeat_attributed_to(ev, side)) {
                return;
            }
            auto& st = host_storage(c, side, slot);
            auto it = st.find(k201ArmedKey);
            if (it == st.end() || any_int_or(it->second) != 1) {
                return;    
            }
            if (!g_core || !g_core->pp_restore) {
                return;
            }
             
             
            (void)g_core->heal_amount(c, side, j324_pet_max_hp(c->getPet(side)));
            (void)g_core->pp_restore(c, side, 9999,  false);    
            st.erase(k201ArmedKey);    
            st[k201ConsumedKey] = 1;
            c->plugin_storage[k201AuditBase + side] = c->roundCount;    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult j218_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int side = a.owner;
    const int slot = a.host_slot;
    if (ctx->plugin_storage.count(k218ArmFlagBase + side)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k218ArmFlagBase + side] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, side, ctx->roundCount,
         0,  false,
        [side, slot](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->is_boss_challenge) {
                return;    
            }
            if (!defeat_attributed_to(ev, side)) {
                return;
            }
            if (!onstage_has_soul_mark(c, side, kMark218)) {
                return;    
            }
            auto& st = host_storage(c, side, slot);
             
             
            st[k218LedgerKey] = c->ws.raw_attack_damage[side];
            st[k218LedgerRoundKey] = c->roundCount;    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult j218_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int side = a.owner;
    if (!onstage_has_soul_mark(ctx, side, kMark218)) {
        return EffectResult::kOk;    
    }
    ctx->ws.must_crit[side] = true;
    return EffectResult::kOk;
}

 
 
EffectResult j218_on_skill_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int side = a.owner;
    if (!onstage_has_soul_mark(ctx, side, kMark218)) {
        return EffectResult::kOk;
    }
    if (!j324_executed_skill_is_attack(ctx, side)) {
        return EffectResult::kOk;    
    }
    auto& st = host_storage(ctx, side, a.host_slot);
    auto it = st.find(k218LedgerKey);
    const int ledger = it == st.end() ? 0 : any_int_or(it->second);
    if (ledger <= 0) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_true_damage(ctx, 1 - side, ledger, side);
    return EffectResult::kOk;
}

 
 
 
 
 
void j324_support_heal_watch(BattleContext* ctx, int side, int mark_id, int audit_base,
                             int pct) {
    ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, side, ctx->roundCount,
         0,  false,
        [side, mark_id, audit_base, pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->is_boss_challenge) {
                return;    
            }
            if (!defeat_attributed_to(ev, side)) {
                return;
            }
            const int holder_slot = c->find_mark_in_roster(side, mark_id);
            if (holder_slot < 0) {
                return;    
            }
            const ElfPet& holder = c->seerRobot[side].elfPets[holder_slot];
            if (holder.hp <= 0) {
                return;    
            }
            if (holder_slot == c->on_stage[side]) {
                return;    
            }
             
            const int aided_slot = c->on_stage[side];
            const ElfPet& aided = c->seerRobot[side].elfPets[aided_slot];
            if (aided.hp <= 0) {
                return;    
            }
             
             
             
             
             
             
             
             
             
             
             
            if (ade_fa7053b3_water_blocks(c, side, side) || gaia_bench_target_locked(c, side)) {
                return;    
            }
             
            if (any_int_or(c->getPet(side).on_stage_storage[rong20::verdict]) > 0) {
                auto& support = c->seerRobot[side].elfPets[holder_slot];
                support.soulmark_storage[rong20::chain] = rong20::get(support,rong20::chain)+1;
            }
            if (!g_core || !g_core->heal_amount) {
                return;
            }
            const int amount = j324_pet_max_hp(aided) * pct / 100;    
            if (amount <= 0) {
                return;
            }
            (void)g_core->heal_amount(c, side, amount);
            c->plugin_storage[audit_base + side] = c->roundCount;    
        },
        WatcherScope::TEAM);
}

EffectResult j349_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int side = a.owner;
    if (ctx->plugin_storage.count(k349ArmFlagBase + side)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k349ArmFlagBase + side] = 1;
    j324_support_heal_watch(ctx, side, kMark349, k349AuditBase, k349HealPct);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult j380_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int side = a.owner;
    if (ctx->plugin_storage.count(k380ArmFlagBase + side)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k380ArmFlagBase + side] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, side, ctx->roundCount,
         0,  false,
        [side](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->is_boss_challenge) {
                return;    
            }
            if (!defeat_attributed_to(ev, side)) {
                return;    
            }
            if (!g_core || !g_core->revive_pet) {
                return;
            }
            for (int slot = 0; slot < 6; ++slot) {
                const ElfPet& pet = c->seerRobot[side].elfPets[slot];
                if (pet.hp > 0) {
                    continue;    
                }
                if (c->is_vanished(side, slot)) {
                    continue;    
                }
                if (pet.soulMark.monster_id != kMonZhixuShenghua) {
                    continue;    
                }
                const int hp = j324_pet_max_hp(pet);    
                (void)g_core->revive_pet(c, side, slot, hp);
                c->plugin_storage[k380AuditBase + side] = c->roundCount;    
                break;    
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
 

SOUL_PROGRAM(187, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &j187_arm,
                               false,  true)});

SOUL_PROGRAM(201, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &j201_arm,
                               false,  true)});

SOUL_PROGRAM(218, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &j218_arm,
                               false,  true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &j218_round_start),
                    SOUL_NODE(State::BATTLE_FIRST_ON_SKILL_HIT, &j218_on_skill_hit),
                    SOUL_NODE(State::BATTLE_SECOND_ON_SKILL_HIT, &j218_on_skill_hit)});

 
 
 
SOUL_PROGRAM(349, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &j349_arm,
                               false,  true,
                              SoulScope::ROSTER)});

SOUL_PROGRAM(380, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &j380_arm,
                               false,  true,
                              SoulScope::ROSTER)});

 
 
 
 
 
 
