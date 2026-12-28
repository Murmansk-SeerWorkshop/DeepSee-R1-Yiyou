 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "../entry_window.h"
#include "../lingchao_layers.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include "common.h"

namespace {

 
 
 
constexpr int kLingchaoMarkId = 2193;
 
 
constexpr int kLayerSum = kLingchaoLayerSum;
constexpr int kThresholdPerLayer = 40;

 
constexpr int kMingqiKey = kLingchaoMingqiKey;    
constexpr int kHunluoKey = kLingchaoHunluoKey;    
constexpr int kArmGuardKey = 990459923;       
constexpr int kLastAnomaliesKey = 990459925;  
constexpr int kTransferPendingBase = 990459931;  
constexpr int kTransferWatchBase = 990459941;    

struct DefeatTransfer {
    std::vector<std::pair<int, int>> anomalies;   
    std::vector<std::pair<int, int>> drops;       
};

 
int get_layers(BattleContext* ctx, int side, int slot, int which_key) {
    auto& storage = ctx->seerRobot[side].elfPets[slot].soulmark_storage;
    auto it = storage.find(which_key);
    return it == storage.end() ? 0 : any_int_or(it->second);
}

void set_layers(BattleContext* ctx, int side, int slot, int mingqi, int hunluo) {
    auto& storage = ctx->seerRobot[side].elfPets[slot].soulmark_storage;
    storage[kMingqiKey] = mingqi;
    storage[kHunluoKey] = hunluo;
}

bool sleep_landed(BattleContext* ctx, int foe_side, int actor, ApplyAnomalyResult r) {
    (void)ctx;
    (void)actor;
    return anomaly_triggered(r);
}

 
bool try_sleep(BattleContext* ctx, int foe_side, int actor) {
    if (!g_core || !g_core->apply_anomaly) {
        return false;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly(
        ctx, foe_side, static_cast<int>(AbnormalStatusId::Sleep),
         2, actor);
    return sleep_landed(ctx, foe_side, actor, r);
}

EffectResult soulmark_4599_power_gate(BattleContext* ctx, const EffectArgs& args);   

 
EffectResult soulmark_4599_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, kLingchaoMarkId);
    if (slot < 0) {
        return EffectResult::kOk;
    }
    auto& host_storage = ctx->seerRobot[owner].elfPets[slot].soulmark_storage;
    if (!host_storage.count(kMingqiKey)) {
        set_layers(ctx, owner, slot,  2,  2);
    }

    const int guard = kArmGuardKey + owner;
    if (ctx->plugin_storage.count(guard)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[guard] = true;

     
     
     
     
    {
        const int foe = 1 - owner;
        auto make_gate = [&](State st) {
            Effect wrapper(kLingchaoMarkId * 100 + 90, 0, foe,  -1,
                           EffectArgs(std::vector<int>{owner, foe, slot}),
                           &soulmark_4599_power_gate);
            auto ce = std::make_unique<ContinuousEffect>(
                wrapper, st, foe,  -1, ctx->roundCount);
            ce->source_id_ = kLingchaoMarkId;
            ce->scope_ = EffectScope::TEAM;    
            ce->once_ = false;
            ctx->register_soulmark_effect(st, foe, std::move(ce));
        };
        make_gate(State::BATTLE_FIRST_BEFORE_SKILL_HIT);
        make_gate(State::BATTLE_SECOND_BEFORE_SKILL_HIT);
    }

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,
         0,  false,
        [](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target < 0 || ev.target > 1) {
                return;
            }
            const int side = ev.target;
            const int slot = wctx->find_mark_in_roster(side, kLingchaoMarkId);
            if (slot < 0 || (ev.slot >= 0 && ev.slot != wctx->on_stage[side])) return;
            {
                std::vector<int> ids;
                for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
                    if (g_core && g_core->has_active_anomaly
                        && g_core->has_active_anomaly(wctx, side, id)) {
                        ids.push_back(id);
                    }
                }
                wctx->plugin_storage[kLastAnomaliesKey + side] = ids;
            }
        },
        WatcherScope::TEAM);

     
    return EffectResult::kOk;
}

 
EffectResult soulmark_4599_power_gate(BattleContext* c,const EffectArgs& a) {
    const int s=resolve_owner_from_args(c,a), slot=resolve_subject_slot_from_args(a);
    if(s<0 || s>1 || slot<0 || c->on_stage[s]!=slot || c->getPet(s).hp<=0)
        return EffectResult::kOk;
    const int t=1-s;
    const bool defend=c->currentState==State::BATTLE_FIRST_BEFORE_SKILL_HIT ||
                      c->currentState==State::BATTLE_SECOND_BEFORE_SKILL_HIT;
    const int mover=defend?t:s, index=c->roundChoice[mover][1];
    if(index<0 || index>=5 || c->roundChoice[mover][0]!=1 ||
       (!defend && !c->ws.skill_used[s]))return EffectResult::kOk;
    const auto& move=c->getPet(mover).skills[index];
    const int mq=get_layers(c,s,slot,kMingqiKey),hl=get_layers(c,s,slot,kHunluoKey);
    const int layers=defend?mq:hl;
    if(move.type==SkillType::Attribute || layers<=0 || move.power>layers*kThresholdPerLayer)
        return EffectResult::kOk;
    const int next=mq+(defend?-1:1);
    set_layers(c,s,slot,next,kLayerSum-next);
    if(c->getPet(t).hp<=0 || try_sleep(c,t,s))return EffectResult::kOk;
    if(defend){
        c->rule_center_.grant_seal(s,slot,kLingchaoMarkId,t,SealKind::SEAL_ATTACK,
            0,1,true,EffectScope::ON_STAGE,nullptr,c->round_effect_valid_id[s],false,c->roundCount);
    }else{
        g_core->deal_pink_damage(c,t,resolve_pet_max_hp(c->getPet(t))/3,DamageKind::PERCENT_VALUE,s);
    }
    return EffectResult::kOk;
}

EffectResult soulmark_4599_enter_immunity(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int self_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || self_slot < 0 || ctx->on_stage[owner] != self_slot) {
        return EffectResult::kOk;
    }
    auto it = ctx->plugin_storage.find(kLastAnomaliesKey + owner);
    if (it == ctx->plugin_storage.end()) {
        return EffectResult::kOk;    
    }
    const auto ids = std::any_cast<std::vector<int>>(it->second);
    if (ids.empty()) {
        return EffectResult::kOk;
    }
    uint64_t mask = 0;
    for (const int id : ids) {
        if (id >= 0 && id <= kOfficialAbnormalStatusMaxId) {
            mask |= (1ULL << id);
        }
    }
    if (static_cast<int>(ids.size()) >= 4) {
        mask = ~0ULL;    
    }
    entry_window::immune(ctx, owner, ImmunityType::ANOMALY, 2,
                         kLingchaoMarkId, false, kLingchaoMarkId, mask);
    return EffectResult::kOk;
}

 
EffectResult soulmark_4599_sample_anomalies(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    std::vector<int> ids;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core && g_core->has_active_anomaly
            && g_core->has_active_anomaly(ctx, owner, id)) {
            ids.push_back(id);
        }
    }
    ctx->plugin_storage[kLastAnomaliesKey + owner] = ids;
    return EffectResult::kOk;
}

 
EffectResult soulmark_4599_not_defeat(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int self_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || self_slot < 0 || ctx->on_stage[owner] != self_slot) {
        return EffectResult::kOk;
    }
    if (find_defeated_foe_slot(ctx, owner) >= 0) {
        return EffectResult::kOk;    
    }
    const int foe = 1 - owner;
    if (ctx->seerRobot[foe].elfPets[ctx->on_stage[foe]].hp <= 0) {
        return EffectResult::kOk;    
    }
    const int mingqi = get_layers(ctx, owner, self_slot, kMingqiKey);
    const int hunluo = get_layers(ctx, owner, self_slot, kHunluoKey);
    if (mingqi >= hunluo && g_core && g_core->heal_amount) {
        const int max_hp = resolve_pet_max_hp(ctx->seerRobot[owner].elfPets[self_slot]);
        g_core->heal_amount(ctx, owner, max_hp / 4);
    }
    if (hunluo >= mingqi) {
        g_core->pp_restore(ctx,owner,1,false);
    }
    if (mingqi == hunluo) {
         
         
         
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                             0,  45990001,
                             false, EffectScope::TEAM,  1,
                             45990001);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_4599_defeat_transfer(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int subject_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || subject_slot < 0) {
        return EffectResult::kOk;
    }
    if (ctx->is_vanished(owner, subject_slot)) {
        return EffectResult::kOk;
    }
    const int foe_slot = find_defeated_foe_slot(ctx, owner);
    if (foe_slot < 0) {
        return EffectResult::kOk;
    }
    const int foe = 1 - owner;

    DefeatTransfer pending;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (!g_core || !g_core->has_active_anomaly(ctx, foe, id)) {
            continue;
        }
        const int remain = g_core->get_abnormal_status_end_round(ctx, foe, id) - ctx->roundCount;
        if (remain < 1) {
            continue;    
        }
        pending.anomalies.emplace_back(id, remain);
    }
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {
        const int lv = ctx->ability_level(foe, stat);
        if (lv < 0) {
            pending.drops.emplace_back(stat, lv);
        }
    }

     
    ctx->plugin_storage[kTransferPendingBase + foe] = pending;

     
    const int flag_key = kTransferWatchBase + foe;
    if (!ctx->plugin_storage.count(flag_key)) {
        ctx->plugin_storage[flag_key] = true;
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, foe, ctx->roundCount,
             0,  false,
            [foe](BattleContext* wctx, const BattleEvent& ev) {
                if(ev.actor!=foe)return;
                if (!wctx) {
                    return;
                }
                 
                 
                const int foe_side = ev.actor;
                if (foe_side < 0 || foe_side > 1) {
                    return;
                }
                const int pend_key = kTransferPendingBase + foe_side;
                auto it = wctx->plugin_storage.find(pend_key);
                if (it == wctx->plugin_storage.end()) {
                    return;
                }
                DefeatTransfer pending = std::any_cast<DefeatTransfer&>(it->second);
                wctx->plugin_storage.erase(it);


                if (!g_core) {
                    return;
                }
                for (const auto& [status_id, rounds] : pending.anomalies) {
                     
                    g_core->apply_anomaly_raw(wctx, foe_side, status_id, rounds,
                                               1 - foe_side);
                }
                for (const auto& [stat, lv] : pending.drops) {
                    g_core->stat_change(wctx, foe_side, stat, lv);    
                }
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kLingchaoMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_4599_arm,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_4599_enter_immunity,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_4599_sample_anomalies,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &soulmark_4599_power_gate,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &soulmark_4599_power_gate,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_OPPONENT_DEFEAT_STATUS, &soulmark_4599_not_defeat,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_OPPONENT_DEFEAT_STATUS, &soulmark_4599_defeat_transfer,
                               false,  false, SoulScope::STAGE)});
