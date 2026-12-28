 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include "../hamo_wing_runtime.h"

namespace {

 
constexpr int kHamoHandleWindow = 7150091;     
constexpr int kWingHandleAnomaly = 8660091;    
constexpr int kWingHandleStatDrop = 8660092;   

constexpr int kWingMarkId = 866;
constexpr int kHamoMarkId = 715;
constexpr int kWingAmpWrittenKey = 8660031;        
constexpr int kWingPinkReflectNodeId = 8660201;    

 
 
EffectResult wing_866_pink_reflect_action_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !args.int_args
        || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int host_slot = args.int_args[1];
    if (owner < 0 || owner > 1 || host_slot < 0 || host_slot > 5) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
    const int debt = hamo_wing_get(host.soulmark_storage, kWingPinkDebtKey);
    if (debt <= 0 || host.hp <= 0) {
        return EffectResult::kOk;
    }
    hamo_wing_set(host.soulmark_storage, kWingPinkDebtKey, 0);
    g_core->deal_pink_damage(ctx, 1 - owner, debt, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

int pet_int(const ElfPet& pet, int key, int def = 0) {
    return hamo_wing_get(pet.soulmark_storage, key, def);
}
void set_pet_int(ElfPet& pet, int key, int value) {
    hamo_wing_set(pet.soulmark_storage, key, value);
}

 
 
 

 
 
 
EffectResult hamo_715_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->getPet(owner);
    if (host.hp <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& opp = ctx->getPet(1 - owner);
    const bool high = host.hp > opp.hp;
    const bool low = host.hp < opp.hp;
    set_pet_int(host, kHamoJudgeRoundKey, ctx->roundCount);
    set_pet_int(host, kHamoHighKey, high ? 1 : 0);
    set_pet_int(host, kHamoLowKey, low ? 1 : 0);
    return EffectResult::kOk;
}

 
EffectResult hamo_715_low_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->getPet(owner);
    if (host.hp <= 0) {
        return EffectResult::kOk;
    }
    if (pet_int(host, kHamoJudgeRoundKey, -1) != ctx->roundCount || !pet_int(host, kHamoLowKey)) {
        return EffectResult::kOk;
    }
    const int amount = resolve_pet_max_hp(host) / 3;
    if (amount > 0) {
        g_core->heal_amount(ctx, owner, amount);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult hamo_715_arm(BattleContext* ctx, const EffectArgs& args);

void hamo_715_register_pipeline(BattleContext* ctx, int owner, ElfPet& host) {
    const int current = ctx->pipeline_valid_id[owner];
    if (pet_int(host, kHamoPipelineValidKey, -1) == current) {
        return;    
    }
    set_pet_int(host, kHamoPipelineValidKey, current);
    ctx->register_damage_effect(
        DamagePhase::LEGACY_REDUCE, owner, DamageEffectCategory::MITIGATE,
        [](BattleContext* wctx, int bucket_owner) {
            DamageSnapshot& d = wctx->resolvedDamage;
            if (d.defenderId != bucket_owner || d.final <= 0) {
                return;
            }
            ElfPet& self = wctx->getPet(bucket_owner);
            if (self.hp <= 0 || self.soulMark.id != kHamoMarkId) {
                return;    
            }
            const int max_hp = resolve_pet_max_hp(self);
             
            const int missing_tenths = std::max(0, (max_hp - self.hp) * 10 / std::max(1, max_hp));
            int pct = 75 - 15 * missing_tenths;
            if (pct < 0) {
                pct = 0;
            }
            d.final = d.final * (100 - pct) / 100;    
            d.final = d.final * 80 / 100;             
        },
        EffectScope::ON_STAGE);
}

 
EffectResult hamo_715_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_mark_in_roster(owner, kHamoMarkId);
    if (host_slot < 0) {
        return EffectResult::kOk;    
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
    hamo_715_register_pipeline(ctx, owner, host);

     
    if (hamo_wing_get(host.soulmark_storage, kHamoWatchersKey) == 0) {
        hamo_wing_set(host.soulmark_storage, kHamoWatchersKey, 1);

         
         
         
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_BEFORE_SKILL_HIT, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                (void)ev;
                if (!wctx) {
                    return;
                }
                const int slot = wctx->find_mark_in_roster(owner, kHamoMarkId);
                if (slot < 0) {
                    return;    
                }
                ElfPet& host = wctx->seerRobot[owner].elfPets[slot];
                wctx->revoke_immunity(owner, kHamoHandleWindow);    
                if (pet_int(host, kHamoJudgeRoundKey, -1) != wctx->roundCount) {
                    return;    
                }
                if (pet_int(host, kHamoHighKey) == 1) {
                     
                    wctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                          0,  0,
                                         kHamoHandleWindow,  true,
                                         EffectScope::TEAM,  0, kHamoMarkId,
                                         ImmunityTier::Ancient);
                }

            },
            WatcherScope::TEAM);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_VANISH, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.target != owner) {
                    return;
                }
                if (wctx->is_vanished(owner, ev.slot)
                    && wctx->seerRobot[owner].elfPets[ev.slot].soulMark.id == kHamoMarkId) {
                    wctx->revoke_immunity(owner, kHamoHandleWindow);
                }
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
 
 

 
EffectResult wing_866_arm(BattleContext* ctx, const EffectArgs& args);

void wing_866_register_pipeline(BattleContext* ctx, int owner, ElfPet& host) {
    const int current = ctx->pipeline_valid_id[owner];
    if (pet_int(host, kWingPipelineValidKey, -1) == current) {
        return;
    }
    set_pet_int(host, kWingPipelineValidKey, current);
     
    ctx->register_damage_effect(
        DamagePhase::LEGACY_REDUCE, owner, DamageEffectCategory::MITIGATE,
        [](BattleContext* wctx, int bucket_owner) {
            DamageSnapshot& d = wctx->resolvedDamage;
            if (d.defenderId != bucket_owner || d.final <= 0) {
                return;
            }
            ElfPet& self = wctx->getPet(bucket_owner);
            const int layers = wing_layers(self.soulmark_storage);
            if (layers <= 0) {
                return;
            }
            const int pct = 8 * layers;
            d.final = d.final * (100 - pct) / 100;
        },
        EffectScope::ON_STAGE);
     
     
    ctx->register_pink_damage_effect(
        PinkDamagePhase::IMMUNE, owner,
        [](BattleContext* wctx, int bucket_owner) {
            PinkDamageResolved& r = wctx->resolvedPink;
            if (r.target != bucket_owner || r.final <= 0) {
                return;
            }
            ElfPet& self = wctx->getPet(bucket_owner);
            if (wing_layers(self.soulmark_storage) < 4
                || r.tier != PinkDamageTier::FIXED) {
                return;    
            }
            const int debt = hamo_wing_get(self.soulmark_storage, kWingPinkDebtKey);
            hamo_wing_set(self.soulmark_storage, kWingPinkDebtKey, debt + r.final);
            r.final = 0;
        },
        EffectScope::ON_STAGE);
     
     
    ctx->register_damage_effect(
        DamagePhase::GUARD_DETECT, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* wctx, int bucket_owner) {
            if (!wctx || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = wctx->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            ElfPet& self = wctx->getPet(owner);
            if (self.hp <= 0 || self.soulMark.id != kWingMarkId
                || wing_layers(self.soulmark_storage) < 6) {
                return;
            }
            wctx->ws.damage_add_pct[owner] += 60.0f;
            const int written = hamo_wing_get(self.on_stage_storage, kWingAmpWrittenKey, 0);
            hamo_wing_set(self.on_stage_storage, kWingAmpWrittenKey, written + 60);
        },
        EffectScope::ON_STAGE);
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* wctx, int bucket_owner) {
            if (!wctx || bucket_owner != owner) {
                return;
            }
            ElfPet& self = wctx->getPet(owner);
            const int written = hamo_wing_get(self.on_stage_storage, kWingAmpWrittenKey, 0);
            if (written != 0) {
                wctx->ws.damage_add_pct[owner] -= static_cast<float>(written);
                hamo_wing_set(self.on_stage_storage, kWingAmpWrittenKey, 0);
            }
        },
        EffectScope::ON_STAGE);
}

 
 
EffectResult wing_866_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) return EffectResult::kOk;
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner >= 0 && owner < 2 && ctx->getPet(owner).soulMark.id == kWingMarkId)
        wing_866_register_pipeline(ctx, owner, ctx->getPet(owner));
    return EffectResult::kOk;
}

 
template<int Mark>
EffectResult wing_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_mark_in_roster(owner, Mark);
    if (host_slot < 0) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];

     
     
    if (ctx->currentState == State::OPERATION_ENTER_EXIT_STAGE && hamo_wing_get(host.soulmark_storage, kWingReviveRecordedKey) == 0) {
        hamo_wing_set(host.soulmark_storage, kWingReviveRecordedKey, 1);
        for (int slot = 0; slot < 6; ++slot) {
            hamo_wing_set(host.soulmark_storage, kWingReviveHpBaseKey + slot,
                          ctx->seerRobot[owner].elfPets[slot].hp);
        }
    }

    if (hamo_wing_get(host.soulmark_storage, kWingWatchersKey) == 0) {
        hamo_wing_set(host.soulmark_storage, kWingWatchersKey, 1);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
             false,
            [owner, host_slot](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx) {
                    return;
                }
                ElfPet& host = wctx->seerRobot[owner].elfPets[host_slot];
                 
                 
                if (ev.target == owner && ev.slot == host_slot) {
                    if (wctx->on_stage[owner] != host_slot) {
                        return;    
                    }
                    std::vector<ChanceOption> candidates;
                    for (int slot = 0; slot < 6; ++slot) {
                        if (slot == host_slot) {
                            continue;    
                        }
                        const ElfPet& pet = wctx->seerRobot[owner].elfPets[slot];
                        if (pet.hp > 0 || wctx->is_vanished(owner, slot)) {
                            continue;
                        }
                         
                         
                        const std::string& desc = pet.soulMark.description;
                        if (desc.find("复活") != std::string::npos
                            || desc.find("重生") != std::string::npos) {
                            continue;
                        }
                        candidates.push_back({slot, 1});
                    }
                    if (!candidates.empty() && g_core && g_core->revive_pet) {
                        if constexpr (Mark == 685) {
                            const auto& a = host.soulMark.args.owned_int_args;
                            if (a.empty() || !roll_soul_percent(*wctx, Mark, 0, owner, owner, a.front()))
                                return;
                        }
                        const int slot = choose_soul_slot(*wctx, Mark, Mark == 685 ? 1 : 0, owner, owner, candidates);
                        const int hp = hamo_wing_get(host.soulmark_storage,
                                                     kWingReviveHpBaseKey + slot,
                                                     resolve_pet_max_hp(
                                                         wctx->seerRobot[owner].elfPets[slot]));
                        g_core->revive_pet(wctx, owner, slot, hp);
                    }
                    return;
                }
                if constexpr (Mark == 685) return;
                 
                if (ev.actor != owner || ev.target != 1 - owner) {
                    return;
                }
                set_pet_int(host, kWingKillRoundKey, wctx->roundCount);   
                 
                if (!wctx->is_boss_challenge && wing_layers(host.soulmark_storage) >= 6
                    && hamo_wing_get(host.soulmark_storage, kWingKillPendingKey) == 0) {
                    hamo_wing_set(host.soulmark_storage, kWingKillPendingKey, 1);
                    hamo_wing_set(host.soulmark_storage, kWingKillActiveRoundKey, -1);
                    wing_adjust_layers(wctx, owner, host_slot,
                                       -wing_layers(host.soulmark_storage));
                }
            },
            WatcherScope::TEAM);

        if constexpr (Mark == 685) return EffectResult::kOk;
         
         
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner, host_slot](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.actor != owner || wctx->on_stage[owner] != host_slot) {
                    return;
                }
                hamo_wing_set(wctx->seerRobot[owner].elfPets[host_slot].soulmark_storage,
                              kWingEnterRoundKey, wctx->roundCount);
            },
            WatcherScope::TEAM);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_BEFORE_SKILL_HIT, owner, ctx->roundCount,  0,
             false,
            [owner, host_slot](BattleContext* wctx, const BattleEvent& ev) {
                (void)ev;
                if (!wctx) {
                    return;
                }
                ElfPet& host = wctx->seerRobot[owner].elfPets[host_slot];
                if (hamo_wing_get(host.soulmark_storage, kWingKillPendingKey) != 1) {
                    return;
                }
                 
                if (hamo_wing_get(host.soulmark_storage, kWingKillActiveRoundKey, -1)
                    != wctx->roundCount) {
                    return;
                }
                wing_adjust_layers(wctx, owner, host_slot, -wing_layers(host.soulmark_storage));
                hamo_wing_set(host.soulmark_storage, kWingKillPendingKey, 0);
                hamo_wing_set(host.soulmark_storage, kWingKillActiveRoundKey, -1);
            },
            WatcherScope::TEAM);

         
         
        for (const State st : {State::BATTLE_FIRST_EXTRA_ACTION,
                               State::BATTLE_SECOND_EXTRA_ACTION}) {
            Effect wrapper(kWingPinkReflectNodeId, 0, 1 - owner,  -1,
                           EffectArgs(std::vector<int>{owner, host_slot}),
                           &wing_866_pink_reflect_action_end);
            auto ce = std::make_unique<ContinuousEffect>(
                wrapper, st, 1 - owner,  -1, ctx->roundCount);
            ce->source_id_ = kWingPinkReflectNodeId;
            ce->scope_ = EffectScope::TEAM;
            ctx->passive_effects.register_effect(st, 1 - owner, std::move(ce),
                                                 ctx->round_effect_valid_id[1 - owner]);
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult wing_866_arm(BattleContext* ctx, const EffectArgs& args) {
    return wing_arm<kWingMarkId>(ctx, args);
}

EffectResult wing_866_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->find_mark_in_roster(owner, kWingMarkId) < 0) {
        return EffectResult::kOk;
    }
    ElfPet& onstage = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (onstage.soulMark.id != kWingMarkId) {
        return EffectResult::kOk;
    }
    if (wing_layers(onstage.soulmark_storage) >= 5
        && ctx->roundChoice[owner][0] == 1  ) {
        const int chosen = ctx->roundChoice[owner][1];
        if (chosen >= 0 && chosen < 5
            && onstage.skills[static_cast<std::size_t>(chosen)].type != SkillType::Attribute) {
            ctx->ws.preemptive_level[owner] += 1;    
        }
    }
     
     
     
     
    if (hamo_wing_get(onstage.soulmark_storage, kWingKillPendingKey) == 1
        && hamo_wing_get(onstage.soulmark_storage, kWingEnterRoundKey, -1) != ctx->roundCount) {
        ctx->ws.preemptive_level[owner] += 3;    
        hamo_wing_set(onstage.soulmark_storage, kWingKillActiveRoundKey, ctx->roundCount);
    }
    return EffectResult::kOk;
}

 
EffectResult wing_866_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->getPet(owner);
    if (host.soulMark.id == kWingMarkId) {
        set_pet_int(host, kWingActedOnceKey, 1);    
    }
    return EffectResult::kOk;
}

 
EffectResult wing_866_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->getPet(owner);
    if (host.hp <= 0) {
        return EffectResult::kOk;
    }
    const int layers = wing_layers(host.soulmark_storage);
     
    if (layers >= 3 && pet_int(host, kWingActedOnceKey) == 1 && g_core->heal_amount) {
        const int amount = resolve_pet_max_hp(host) / 3;
        if (amount > 0) {
            g_core->heal_amount(ctx, owner, amount);
        }
    }
     
     
    if (ctx->is_boss_challenge) {
        constexpr int kWingBossRounds = 8660008;
        const int elapsed = pet_int(host, kWingBossRounds);
        if (layers < 6) {
            set_pet_int(host, kWingBossRounds, 0);
        } else if (elapsed >= 4) {
            wing_adjust_layers(ctx, owner, ctx->on_stage[owner], -layers);
            set_pet_int(host, kWingBossRounds, 0);
            set_pet_int(host, kWingKillPendingKey, 1);
            set_pet_int(host, kWingKillActiveRoundKey, -1);
        } else {
            set_pet_int(host, kWingBossRounds, elapsed + 1);
        }
    }
    return EffectResult::kOk;
}

 
 
 
void hamo_715_pre_battle(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    const int old_max = pet.numericalBase[NumericalPropertyIndex::HP];
    if (old_max <= 0) {
        return;
    }
    const int new_max = old_max * 120 / 100;
    pet.numericalBase[NumericalPropertyIndex::HP] = new_max;
    if (pet.hp == old_max) {
        pet.hp = new_max;
    }
}

}   

 
 
 
SOUL_PRE_BATTLE(kHamoMarkId, PreBattlePhase::STAT_MODIFY, hamo_715_pre_battle);
SOUL_PROGRAM(kHamoMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &hamo_715_arm,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &hamo_715_round_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_END, &hamo_715_low_heal,
                               false,  false, SoulScope::STAGE)});

SOUL_PROGRAM(685, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &wing_arm<685>,
                                    true, false, SoulScope::ROSTER)});

SOUL_PROGRAM(kWingMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &wing_866_arm,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &wing_866_enter,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &wing_866_move_right,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &wing_866_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &wing_866_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, &wing_866_round_end,
                               false,  false, SoulScope::STAGE)});
