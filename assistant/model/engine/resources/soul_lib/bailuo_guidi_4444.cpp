 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "../entry_window.h"
#include "common.h"

#include "../bailuo_runtime.h"

namespace {

 
 
 
constexpr int kBailuoMarkId = 2507;
 
 
constexpr int kBailuoRuntimeKey = 20851;

 
constexpr int kMitigateBit = 1 << static_cast<int>(DamageEffectCategory::MITIGATE);

 
constexpr int kGuixiaoLowThreshold = 300;    
constexpr int kGuixiaoHighThreshold = 200;   

struct BailuoRuntime {
    bool watchers_registered = false;
    bool deploy_done = false;
     
    bool package_active = false;
    int cursed_side = -1;
    int cursed_slot = -1;
};

BailuoRuntime& bailuo_rt(ElfPet& pet) {
    auto it = pet.soulmark_storage.find(kBailuoRuntimeKey);
    if (it == pet.soulmark_storage.end()) {
        pet.soulmark_storage[kBailuoRuntimeKey] = BailuoRuntime{};
        it = pet.soulmark_storage.find(kBailuoRuntimeKey);
    }
    return std::any_cast<BailuoRuntime&>(it->second);
}

 
int fifth_skill_pp(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const ElfPet& pet = ctx->seerRobot[side].elfPets[ctx->on_stage[side]];
    const int idx = kFifthSkillSlot;
    if (idx < 0 || idx >= static_cast<int>(pet.skills.size())) {
        return 0;
    }
    const int pp = pet.skills[static_cast<std::size_t>(idx)].pp;
    return pp > 0 ? pp : 0;
}

void grant_guixiao_for_damage(BattleContext* ctx, int side, int raw_damage,
                              int kind_low, int kind_high) {
    if (raw_damage < kGuixiaoLowThreshold) {
        bailuo::hold_kind(ctx, side, kind_low);
    }
    if (raw_damage > kGuixiaoHighThreshold) {
        bailuo::hold_kind(ctx, side, kind_high);
    }
}

 
void teardown_package(BattleContext* ctx, BailuoRuntime& rt) {
    if (!rt.package_active) {
        return;
    }
    if (rt.cursed_side >= 0 && rt.cursed_side <= 1
        && rt.cursed_slot >= 0 && rt.cursed_slot < 6) {
        ElfPet& cursed = ctx->seerRobot[rt.cursed_side].elfPets[rt.cursed_slot];
        cursed.damage_suppress_mask &= ~kMitigateBit;    
        ctx->set_defeat_effects_suppressed(rt.cursed_side, false);
    }
    rt.package_active = false;
    rt.cursed_side = -1;
    rt.cursed_slot = -1;
}

 
void sync_package_suppression(BattleContext* ctx, const BailuoRuntime& rt) {
    if (!rt.package_active || rt.cursed_side < 0 || rt.cursed_side > 1) {
        return;
    }
    ctx->set_defeat_effects_suppressed(
        rt.cursed_side, ctx->on_stage[rt.cursed_side] == rt.cursed_slot);
}

 
void bailuo_enter_judgment(BattleContext* ctx, int owner, int host_slot, int first) {
     
     
    ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED, owner, ctx->roundCount, 0, false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == 1 - owner && c->getPet(owner).hp > 0)
                grant_guixiao_for_damage(c, owner, c->resolvedDamage.final, 0, 1);
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], kBailuoMarkId);
    ctx->register_damage_effect(DamagePhase::AMP_EXTRA, owner, DamageEffectCategory::AMP,
        [](BattleContext* b, int s) {
            auto& d = b->resolvedDamage;
            if (d.isRed && d.attackerId == s && !d.skip_routine_block
                && (bailuo::held_mask(b,s) & 1)) d.final *= 2;
        });
    ctx->register_damage_effect(DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
        [](BattleContext* b, int s) {
            auto& d = b->resolvedDamage;
            if (d.isRed && d.defenderId == s && !d.skip_routine_block
                && !b->ws.attack_credential[1-s].ignore_attack_immunity
                && (bailuo::held_mask(b,s) & 2)) d.final = 0;
        });
    ctx->register_pink_damage_effect(PinkDamagePhase::AMP, owner,
        [](BattleContext* b, int s) {
            auto& d = b->resolvedPink;
            if (d.target == 1-s && d.tier == PinkDamageTier::PERCENT
                && (bailuo::held_mask(b,s) & 4)) d.final += d.final / 4;
        });
    ctx->event_center_.register_watcher(EventType::EVENT_HIT, owner, ctx->roundCount,
        0, false, [owner](BattleContext* b, const BattleEvent& e) {
            if (e.actor == owner && (bailuo::held_mask(b,owner) & 8))
                b->ws.attack_credential[owner].ignore_damage_limit = true;
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], kBailuoMarkId);
    const int opp = 1 - owner;
    const int opp_slot = ctx->on_stage[opp];
    if (opp_slot < 0 || opp_slot > 5) {
        return;
    }
    ElfPet& opp_pet = ctx->seerRobot[opp].elfPets[opp_slot];
    if (opp_pet.hp <= 0 || ctx->is_vanished(opp, opp_slot)) {
        return;    
    }

     
    bool opponent_has_anomaly = false;
    bool converted = false;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (!g_core || !g_core->has_active_anomaly
            || !g_core->has_active_anomaly(ctx, opp, id)) {
            continue;
        }
        opponent_has_anomaly = true;
        if (is_effect_subsidiary_abnormal_status(static_cast<AbnormalStatusId>(id))) {
            if (g_core->set_abnormal_status_end_round) {
                g_core->set_abnormal_status_end_round(ctx, opp, id, ctx->roundCount);
            }
            converted = true;
        }
    }
    if (opponent_has_anomaly) {
        if (converted && g_core && g_core->set_abnormal_status_end_round) {
             
            g_core->set_abnormal_status_end_round(
                ctx, opp, static_cast<int>(AbnormalStatusId::Curse), first + 4);
        }
    } else {
         
        bailuo::gain_kinds(ctx, owner, fifth_skill_pp(ctx, owner));
        bailuo::lose_kinds(ctx, owner, fifth_skill_pp(ctx, opp));
    }

     
    if (g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, opp, static_cast<int>(AbnormalStatusId::Curse))) {
        ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
        BailuoRuntime& rt = bailuo_rt(host);
        teardown_package(ctx, rt);    
        rt.package_active = true;
        rt.cursed_side = opp;
        rt.cursed_slot = opp_slot;
        opp_pet.damage_suppress_mask |= kMitigateBit;
        sync_package_suppression(ctx, rt);
    }
}

 
EffectResult soulmark_2085_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_mark_in_roster(owner, kBailuoMarkId);
    if (host_slot < 0) {
        return EffectResult::kOk;    
    }
    BailuoRuntime& rt = bailuo_rt(ctx->seerRobot[owner].elfPets[host_slot]);

    if (!rt.watchers_registered) {
        rt.watchers_registered = true;

         
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx) {
                    return;
                }
                const int host = wctx->find_mark_in_roster(owner, kBailuoMarkId);
                if (host < 0) {
                    return;    
                }
                BailuoRuntime& rt2 = bailuo_rt(wctx->seerRobot[owner].elfPets[host]);
                 
                 
                 
                if (wctx->on_stage[owner] != host) {
                    bailuo::lose_kinds(wctx, owner, bailuo::kGuixiaoKindCount);
                    teardown_package(wctx, rt2);
                    return;
                }
                if (ev.actor == owner && wctx->on_stage[owner] == host
                    && !wctx->is_vanished(owner, host)) {
                     
                    bailuo_enter_judgment(wctx, owner, host, entry_window::first(wctx, ev));
                } else if (rt2.package_active) {
                     
                    sync_package_suppression(wctx, rt2);
                }
            },
            WatcherScope::TEAM);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.target != owner || ev.slot < 0 || ev.slot > 5) {
                    return;
                }
                ElfPet& dead = wctx->seerRobot[owner].elfPets[ev.slot];
                if (dead.soulMark.id != kBailuoMarkId
                    || !dead.soulmark_storage.count(kBailuoRuntimeKey)) {
                    return;
                }
                teardown_package(wctx, bailuo_rt(dead));
            },
            WatcherScope::TEAM);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_VANISH, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.target != owner) {
                    return;
                }
                const int host = wctx->find_mark_in_roster(owner, kBailuoMarkId);
                BailuoRuntime& rt2 = host >= 0
                    ? bailuo_rt(wctx->seerRobot[owner].elfPets[host])
                     
                    : bailuo_rt(wctx->seerRobot[owner].elfPets[ev.slot]);
                teardown_package(wctx, rt2);
            },
            WatcherScope::TEAM);
    }

     
     
    if (!rt.deploy_done && ctx->on_stage[owner] == host_slot) {
        rt.deploy_done = true;
        bailuo_enter_judgment(ctx, owner, host_slot, ctx->roundCount);
    }
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_2085_self_attack(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || ctx->ws.skill_exec_result[owner] == SkillExecResult::SKILL_INVALID
        || ctx->ws.skill_type_view[owner] == static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;
    }
    grant_guixiao_for_damage(ctx, owner, ctx->resolvedDamage.final,
                              2  ,  3  );
    return EffectResult::kOk;
}

 
 
void bailuo_2085_exit(BattleContext* ctx, int owner) {
    if (!ctx) {
        return;
    }
     
     
    for (int slot = 0; slot < 6; ++slot) {
        ElfPet& pet = ctx->seerRobot[owner].elfPets[slot];
        if (pet.soulMark.id == kBailuoMarkId && pet.soulmark_storage.count(kBailuoRuntimeKey)) {
            teardown_package(ctx, bailuo_rt(pet));
        }
    }
}

}   

 
SOUL_MARK_HOOKS(kBailuoMarkId, nullptr, &bailuo_2085_exit);
SOUL_PROGRAM(kBailuoMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2085_arm,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &soulmark_2085_self_attack,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &soulmark_2085_self_attack,
                               false,  false, SoulScope::STAGE)});
