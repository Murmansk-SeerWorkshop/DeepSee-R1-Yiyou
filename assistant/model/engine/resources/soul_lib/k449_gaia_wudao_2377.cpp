 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include "../gaia_wudao_runtime.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 2377;
constexpr int kWatchWiredKey = 990113001;    
                                             
 
 
 
 
constexpr int kOppTrackWiredKey = 990113003;  
                                             
 
constexpr int kBloodWindowRounds = 10;       
constexpr int kEvilStayThreshold = 2;        

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
HostRow host_row_probe(BattleContext* ctx, int owner, int mark_id) {
    SoulNodeArgs a;
    a.owner = owner;
    a.opp = 1 - owner;
    a.host_slot = ctx ? ctx->find_pet_with_soulmark(owner, mark_id) : -1;
    return host_row(ctx, a, mark_id);
}

 
int opp_max_hp(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return 1;
    }
    const ElfPet& opp = ctx->seerRobot[1 - owner].elfPets[ctx->on_stage[1 - owner]];
    return opp.numericalBase[NumericalPropertyIndex::HP];
}

 
int stay_rounds(const BattleContext* ctx, int entry_round) {
    if (!ctx) {
        return 0;
    }
    return ctx->roundCount - entry_round + 1;
}

 
void k2377_refresh_opp(BattleContext* ctx, int owner) {
    const int opp = 1 - owner;
    const int cur_slot = ctx->on_stage[opp];
    if (gaia_opp_slot(ctx, owner) != cur_slot) {
         
        gaia_side_set(ctx, owner, kGaiaOppSlotSideKey, cur_slot);
        gaia_side_set(ctx, owner, kGaiaOppEntrySideKey, ctx->roundCount);
    }
}

 
bool responds(BattleContext* c, int side, bool crit) {
    if (!gaia_traj_dao_active(c, side)) return false;
    switch (gaia_way(c, side)) {
        case 0: return gaia_soul_int(c, side, kGaiaFieldRoundsKey) <= kBloodWindowRounds;
        case 1: return stay_rounds(c, gaia_opp_entry_round(c, side)) > kEvilStayThreshold;
        case 2: return !crit;
        default: return false;
    }
}

EffectResult k2377_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->pp_restore || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
     
     
     
     
    gaia_pet_set(ctx, owner, kGaiaWayKey, 0);
    gaia_pet_set(ctx, owner, kGaiaActiveKey, 1);
    gaia_pet_set(ctx, owner, kGaiaTrajPosKey, 0);
    gaia_pet_set(ctx, owner, kGaiaEntryRoundKey, ctx->roundCount);
    gaia_pet_set(ctx, owner, kGaiaCycleKey, 0);
     
     
    if (!ctx->plugin_storage.count(kOppTrackWiredKey + owner)) {
        ctx->plugin_storage.emplace(kOppTrackWiredKey + owner, 1);
        gaia_side_set(ctx, owner, kGaiaOppSlotSideKey, ctx->on_stage[1 - owner]);
        gaia_side_set(ctx, owner, kGaiaOppEntrySideKey, 0);    
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.actor != 1 - owner) {
                    return;    
                }
                gaia_side_set(c, owner, kGaiaOppSlotSideKey, c->on_stage[1 - owner]);
                gaia_side_set(c, owner, kGaiaOppEntrySideKey, c->roundCount);
            },
            WatcherScope::TEAM);
    }
    k2377_refresh_opp(ctx, owner);
     
     
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.on_stage_storage.find(kGaiaBlockEpochKey);
    if (it == pet.on_stage_storage.end()) {
        it = pet.on_stage_storage.emplace(kGaiaBlockEpochKey, int{-1}).first;
    }
    if (int* epoch = std::any_cast<int>(&it->second)) {
        if (*epoch == ctx->pipeline_valid_id[owner]) {
            return EffectResult::kOk;    
        }
        *epoch = ctx->pipeline_valid_id[owner];
    }
    const int self = owner;
     
    ctx->register_damage_effect(
        DamagePhase::AMP, self, DamageEffectCategory::AMP,
        [](BattleContext* c, int side) {
            auto& d = c->resolvedDamage;
            if (d.attackerId != side || !d.isRed || d.final <= 0 ||
                !onstage_has_soul_mark(c, side, kMarkId)) return;
            const int amp = c->getPet(side).soulMark.args.owned_int_args.at(2);
            const bool heaven = gaia_traj_dao_active(c, side) && gaia_way(c, side) == 2;
            d.addPct += heaven ? 2 * amp : amp;
        });
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || !g_core->deal_pink_damage || !g_core->pp_restore) {
                return;
            }
            if (c->is_boss_challenge) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, self, kMarkId)) {
                return;
            }
            if (d.skip_routine_block) {
                return;    
            }
            if (!responds(c, self, d.isCrit)) return;
            const int blocked = d.final;
            if (gaia_stance(c, self) == 1) {
                g_core->deal_pink_damage(c, 1 - self, blocked, DamageKind::PERCENT_VALUE, self);
                gaia_wudao_evolve(c, self, g_core->stat_change, g_core->pp_restore);
                return;
            }
             
            if (gaia_stance(c, self) == 0 && !gaia_pet_int(c, self, kGaiaArmedKey)) {
                gaia_pet_set(c, self, kGaiaAccountKey, gaia_pet_int(c, self, kGaiaAccountKey) + blocked);
            }
             
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
             
             
             
             
            (void)gaia_wudao_evolve(c, self,
                                    g_core ? g_core->stat_change : nullptr,
                                    g_core ? g_core->pp_restore : nullptr);
        });
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_ARMOR_RESOLVED, owner, ctx->roundCount, 0, false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == owner && ev.target == 1 - owner && ev.amount == 2301 && ev.blocked &&
                !c->is_boss_challenge && onstage_has_soul_mark(c, owner, kMarkId) &&
                responds(c, owner, c->crit_happened[1-owner])) {
                gaia_wudao_evolve(c, owner, g_core->stat_change, g_core->pp_restore);
            }
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], kMarkId);
     
     
    if (!ctx->plugin_storage.count(kWatchWiredKey + owner)) {
        ctx->plugin_storage.emplace(kWatchWiredKey + owner, 1);
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c || !g_core || !g_core->deal_pink_damage) {
                    return;
                }
                if (ev.actor != owner) {
                    return;
                }
                if (c->is_boss_challenge) {
                    return;    
                }
                if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                    return;
                }
                const HostRow row = host_row_probe(c, owner, kMarkId);
                const int denom = db_at(row, 1, 6);    
                if (denom <= 0) {
                    return;
                }
                 
                 
                 
                const bool evil = gaia_traj_dao_active(c, owner) && gaia_way(c, owner) == 1;
                const int rider = int(1LL * opp_max_hp(c, owner) * (evil ? 2 : 1) / denom);
                if (rider > 0) {
                    g_core->deal_pink_damage(c, 1 - owner, rider,
                                             DamageKind::PERCENT_VALUE, owner);
                }
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
EffectResult k2377_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    k2377_refresh_opp(ctx, owner);
     
     
    gaia_soul_set(ctx, owner, kGaiaFieldRoundsKey,
                  gaia_soul_int(ctx, owner, kGaiaFieldRoundsKey) + 1);
    return EffectResult::kOk;
}

 
 
EffectResult k2377_round_end_heal(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int denom = db_at(row, 0, 6);    
    if (denom <= 0) {
        return EffectResult::kOk;
    }
     
     
    const int max_hp = std::max(
        1, ctx->getPet(owner).numericalBase[NumericalPropertyIndex::HP]);
    const bool blood = gaia_traj_dao_active(ctx, owner) && gaia_way(ctx, owner) == 0;
    const int amount = int(1LL * max_hp * (blood ? 2 : 1) / denom);
    if (amount > 0) {
        (void)g_core->heal_amount(ctx, owner, amount);
    }
    return EffectResult::kOk;
}

}   

 
 
 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k2377_enter,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k2377_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k2377_round_end_heal,
                         false,  false, SoulScope::STAGE,
                         true)});
