 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "../entry_window.h"
#include "../wuji_shengwu_runtime.h"
#include "../moves_lib/ade_d43d5761_carrier.h"
#include "../chance_gate_lib.h"
#include "common.h"

namespace {

constexpr int kDinliRounds = 1;    
constexpr int kMarkRounds = 3;     
constexpr int kWeiqieMulNum = 40;  
constexpr int kLiangjiePpRestore = 5;

 
constexpr int kOnceCountBase = 48000100;    
constexpr int kOnceWatchBase = 48000110;    
constexpr int kOnceRiderBase = 48000120;    
constexpr int kOnceWeiqie = 48000003;       
 
constexpr int kStrikeDefenderBase = 48000200;    
constexpr int kStrikeHadSealBase = 48000210;     
constexpr int kStrikeNoWuzhuBase = 48000220;     
constexpr int kViewClampedBase = 48000230;       
constexpr int kViewSnapBase = 48000240;          

constexpr int kWeizhuDmgPct = 50;         
constexpr int kWuzhuPerRoundPct = 20;     
constexpr int kHoodBonusStep = 10;        
constexpr int kYaoBoostPct = 15;          

 
 
 

struct AnomalyAttachMeta {
    bool has_attach = false;
    int prob_permille = 0;    
};

 
 
 
inline AnomalyAttachMeta trait_anomaly_meta(const EffectiveTrait& t) {
    AnomalyAttachMeta meta;
    if (t.kind == TraitKind::ActivePoisonPhysical || t.kind == TraitKind::ActivePoisonSpecial
        || t.kind == TraitKind::PassivePoison) {
        meta.has_attach = true;
        meta.prob_permille = t.args[0] * 10;
    }
    return meta;
}

 

ElfPet* shengwu_pet(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return nullptr;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, kWujiMarkId);
    if (slot < 0) {
        return nullptr;    
    }
    return &ctx->seerRobot[owner].elfPets[slot];
}

 
 
void dinli_for_entering(BattleContext* ctx, int shengwu_owner, int entering_side, int offset = 0) {
     
    if (!ctx || ctx->find_mark_in_roster(shengwu_owner,kWujiMarkId)<0 ||
        entering_side < 0 || entering_side > 1) {
        return;
    }
     
    const int source=ctx->find_mark_in_roster(shengwu_owner,kWujiMarkId);
    if(ctx->seerRobot[shengwu_owner].elfPets[source].soulmark_storage.count(kWujiLeavingKey))return;
     
    ElfPet& entering = ctx->seerRobot[entering_side].elfPets[ctx->on_stage[entering_side]];
    if (entering.hp <= 0) {
        return;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        return;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, entering_side, static_cast<int>(AbnormalStatusId::Resolution),
        kDinliRounds, shengwu_owner, -1, ChanceSource::SoulMark);
    const bool landed = (anomaly_triggered(r));
    const int end = ctx->roundCount + offset + kMarkRounds;
     
    if (landed) {
        wuji_mark_grant(entering.on_stage_storage, kWujiLiangjieKey, end);
         
         
        chance_gate::grant_liangjie(ctx, entering_side, kMarkRounds);
    } else {
        wuji_mark_grant(entering.on_stage_storage, kWujiWeiqieKey, end);
    }
}

 
 
 
EffectResult soulmark_4800_battle_start_wuji(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    ElfPet* self = shengwu_pet(ctx, owner);
    if (!self) {
        return EffectResult::kOk;
    }

     
    if (!ctx->plugin_storage.count(kOnceCountBase + owner)) {
        ctx->plugin_storage.emplace(kOnceCountBase + owner, true);
        const int self_slot = ctx->find_pet_with_soulmark(owner, kWujiMarkId);
        int layers = 0;
        for (int slot = 0; slot < 6; ++slot) {
            if (slot == self_slot || ctx->is_vanished(owner, slot)) {
                continue;    
            }
            const ElfPet& mate = ctx->seerRobot[owner].elfPets[slot];
            if (mate.id <= 0) continue;
             
            const EffectiveTrait trait = effective_trait_from_common(mate.commonTrait);
            const AnomalyAttachMeta meta = trait_anomaly_meta(trait);
            const bool dirty = meta.has_attach && meta.prob_permille <= 500;
            const bool heavy = meta.has_attach && meta.prob_permille > 500;
            if (dirty) {
                --layers;
            } else if (!heavy) {
                ++layers;
            }
        }
        if (layers < 0) {
            layers = 0;    
        }
        self->soulmark_storage[kWujiYaoltKey] = layers;

         
        const int atk = self->numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK];
        const int spa = self->numericalProperties[NumericalPropertyIndex::SPECIAL_ATTACK];
        const int boost = std::abs(atk - spa) * kYaoBoostPct * layers / 100;
        if (boost > 0) {
            g_core->raise_max_hp_flat(ctx, owner, self_slot, boost);
            self->hp += boost;
            self->numericalProperties[NumericalPropertyIndex::DEFENSE] += boost;
            self->numericalProperties[NumericalPropertyIndex::SPECIAL_DEFENSE] += boost;
            self->numericalProperties[NumericalPropertyIndex::SPEED] += boost;
        }
    }

     
    if (!ctx->plugin_storage.count(kOnceRiderBase + owner)) {
        ctx->plugin_storage.emplace(kOnceRiderBase + owner, true);
        ctx->plugin_storage.emplace(kStrikeDefenderBase + owner, -1);
        ctx->plugin_storage.emplace(kStrikeHadSealBase + owner, 0);
        ctx->plugin_storage.emplace(kStrikeNoWuzhuBase + owner, 0);
        ctx->plugin_storage.emplace(kViewClampedBase + owner, 0);
    }

     
     
     
     
    if (!ctx->plugin_storage.count(kOnceWatchBase + owner)) {
        ctx->plugin_storage.emplace(kOnceWatchBase + owner, true);
         
         
        constexpr auto when = State::OPERATION_ENTER_EXIT_STAGE;
        const int last = ctx->challenger_side();
        Effect initial(kWujiMarkId, 0, last, -1, EffectArgs(std::vector<int>{owner}),
            [](BattleContext* c, const EffectArgs& a) {
                dinli_for_entering(c, a.int_args[0], c->host_side);
                dinli_for_entering(c, a.int_args[0], c->challenger_side());
                return EffectResult::kOk;
            });
        auto once = std::make_unique<ContinuousEffect>(initial, when, last, -1, ctx->roundCount);
        once->once_ = true;
        ctx->passive_effects.register_effect(when, last, std::move(once), ctx->round_effect_valid_id[last]);

        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                 
                if (c && ev.actor >= 0 && ev.actor <= 1) {
                    dinli_for_entering(c, owner, ev.actor, entry_window::first(c, ev) - c->roundCount);
                }
            },
            WatcherScope::TEAM);
    }

     
    if (!ctx->plugin_storage.count(kOnceWeiqie)) {
        ctx->plugin_storage.emplace(kOnceWeiqie, true);
        for (int side = 0; side < 2; ++side) {
             
            ctx->register_default_damage_effect(
                DamagePhase::AMP_EXTRA, side, DamageEffectCategory::AMP,
                [](BattleContext* c, int bucket_owner) {
                    DamageSnapshot& d = c->resolvedDamage;
                    if (d.attackerId != bucket_owner || !d.isRed || d.final <= 0) {
                        return;
                    }
                    const ElfPet& attacker =
                        c->seerRobot[bucket_owner].elfPets[c->on_stage[bucket_owner]];
                    if (!wuji_mark_active(attacker.on_stage_storage, kWujiWeiqieKey,
                                          c->roundCount)) {
                        return;
                    }
                    d.final = d.final * kWeiqieMulNum / 100;
                });
             
            ctx->register_default_damage_effect(DamagePhase::BLOCK,side,DamageEffectCategory::AMP,
                [](BattleContext* c,int actor){
                    auto& d=c->resolvedDamage;
                    if(d.attackerId==actor && d.attribute_element[0] &&
                       wuji_mark_active(c->getPet(actor).on_stage_storage,kWujiWeiqieKey,c->roundCount))
                        d.final=d.final*kWeiqieMulNum/100;
                });
             
            ctx->register_default_pink_effect(
                PinkDamagePhase::AMP, side,
                [](BattleContext* c, int bucket_owner) {
                    PinkDamageResolved& r = c->resolvedPink;
                    if (r.target != bucket_owner || r.final <= 0) {
                        return;    
                    }
                    if (r.actor < 0 || r.actor > 1) {
                        return;
                    }
                    const ElfPet& actor_pet = c->seerRobot[r.actor].elfPets[c->on_stage[r.actor]];
                    if (!wuji_mark_active(actor_pet.on_stage_storage, kWujiWeiqieKey,
                                          c->roundCount)) {
                        return;
                    }
                    r.final = r.final * kWeiqieMulNum / 100;
                });

             
             
            ctx->register_default_damage_effect(
                DamagePhase::AMP_EXTRA, side, DamageEffectCategory::AMP,
                [](BattleContext* c, int bucket_owner) {
                    DamageSnapshot& d = c->resolvedDamage;
                    if (!d.isRed || d.final <= 0) {
                        return;
                    }
                    const ElfPet& holder =
                        c->seerRobot[bucket_owner].elfPets[c->on_stage[bucket_owner]];
                    if (!wuji_mark_active(holder.on_stage_storage, kWujiWuzhuKey,
                                          c->roundCount)) {
                        return;
                    }
                    const int max_hp = resolve_pet_max_hp(holder);
                    if (d.defenderId == bucket_owner && holder.hp * 2 > max_hp) {
                        d.final = d.final * (100 + kWeizhuDmgPct) / 100;    
                    } else if (d.attackerId == bucket_owner && holder.hp * 2 < max_hp) {
                        d.final = d.final * (100 - kWeizhuDmgPct) / 100;    
                    }
                });

             
             
            ctx->register_default_damage_effect(
                DamagePhase::AMP, side, DamageEffectCategory::AMP,
                [](BattleContext* c, int bucket_owner) {
                    DamageSnapshot& d = c->resolvedDamage;
                    if (d.attackerId != bucket_owner || !d.isRed || d.final <= 0) {
                        return;
                    }
                    if (!onstage_has_soul_mark(c, bucket_owner, kWujiMarkId)) {
                        return;    
                    }
                    const int foe = 1 - bucket_owner;
                    const ElfPet& defender = c->seerRobot[foe].elfPets[c->on_stage[foe]];
                    auto it = defender.on_stage_storage.find(kWujiWuzhuKey);
                    if (it == defender.on_stage_storage.end()) {
                        return;
                    }
                    const int rounds_left = any_int_or(it->second) - c->roundCount;
                    if (rounds_left > 0) {
                         
                        const int pct = kWuzhuPerRoundPct * rounds_left;
                        d.addPct += pct;
                        d.final = d.final * (100 + pct) / 100;
                    }
                });
             
            ctx->register_default_damage_effect(
                DamagePhase::AMP_EXTRA, side, DamageEffectCategory::AMP,
                [](BattleContext* c, int bucket_owner) {
                    DamageSnapshot& d = c->resolvedDamage;
                    if (d.attackerId != bucket_owner || !d.isRed || d.final <= 0) {
                        return;
                    }
                    if (!onstage_has_soul_mark(c, bucket_owner, kWujiMarkId)) {
                        return;
                    }
                    const int foe = 1 - bucket_owner;
                    const ElfPet& defender = c->seerRobot[foe].elfPets[c->on_stage[foe]];
                    if (!wuji_mark_active(defender.on_stage_storage, kWujiWuzhuKey,
                                          c->roundCount)) {
                        return;
                    }
                    const int banked = defender.shield_bank_.total() + defender.cover;
                    const int bonus = std::min(100, banked / 100 * kHoodBonusStep);
                    if (bonus > 0) {
                        d.final = d.final * (100 + bonus) / 100;
                    }
                });
        }
    }

    return EffectResult::kOk;
}

 
 
EffectResult soulmark_4800_entry_wuzhu(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    ElfPet* self = shengwu_pet(ctx, owner);
    if (!self || ctx->on_stage[owner] != ctx->find_pet_with_soulmark(owner, kWujiMarkId)) {
        return EffectResult::kOk;    
    }
    auto it = self->soulmark_storage.find(kWujiYaoltKey);
    const int layers = it == self->soulmark_storage.end() ? 0 : any_int_or(it->second);
    if (layers <= 0) {
        return EffectResult::kOk;
    }
    const int foe = 1 - owner;
    ElfPet& defender = ctx->seerRobot[foe].elfPets[ctx->on_stage[foe]];
    if (defender.hp > 0) {
        wuji_mark_grant(defender.on_stage_storage, kWujiWuzhuKey, ctx->roundCount + layers);
    }
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_4800_round_start_liangjie(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    for (int side = 0; side < 2; ++side) {
        const int slot = ctx->on_stage[side];
        if (slot < 0 || slot >= 6) {
            continue;
        }
        ElfPet& holder = ctx->seerRobot[side].elfPets[slot];
        const bool active = wuji_mark_active(holder.on_stage_storage, kWujiLiangjieKey,
                                             ctx->roundCount);
        ctx->trait_state_[side].own.proc_zeroed_le50 = active;
        if (active) {
            const int end = any_int_or(holder.on_stage_storage[kWujiLiangjieKey]);
            const int remaining = end - ctx->roundCount;
            if (remaining > 0) {
                chance_gate::grant_liangjie(ctx, side, remaining);
            }
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
EffectResult soulmark_4800_round_start_ppfree_sync(BattleContext* ctx,
                                                   const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    ElfPet* self = shengwu_pet(ctx, owner);
    if (!self || ctx->on_stage[owner] != ctx->find_pet_with_soulmark(owner, kWujiMarkId)) {
        return EffectResult::kOk;    
    }
    const auto it = self->soulmark_storage.find(kWujiYaoltKey);
    const int layers = it == self->soulmark_storage.end() ? 0 : any_int_or(it->second);
    const bool free_pp = layers >= 3;
    for (Skills& s : self->skills) {
        if (s.id == 38086 || s.id == 29149 || s.id == 29150) {
            s.register_usability_effect(kJ332PpFreeUsabilityId,
                                        SkillUsabilityEffectType::IgnorePP, free_pp);
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_4800_move_right_wuzhu(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner=resolve_owner_from_args(ctx,args);
    if(onstage_has_soul_mark(ctx,owner,kWujiMarkId))
         
         
        ctx->grant_penetration(owner,1,true,false,99,0,RuleCategory::PENETRATE_ATTACK,
                               EffectScope::ON_STAGE,kWujiMarkId);
    for (int side = 0; side < 2; ++side) {
        const ElfPet& holder = ctx->seerRobot[side].elfPets[ctx->on_stage[side]];
        if (!wuji_mark_active(holder.on_stage_storage, kWujiWuzhuKey, ctx->roundCount)) {
            continue;
        }
        if (!onstage_has_soul_mark(ctx, 1 - side, kWujiMarkId)) {
            continue;    
        }
        ctx->ws.preemptive_level[side] -= 2;
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
EffectResult soulmark_4800_skill_effect_wuji(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (!onstage_has_soul_mark(ctx, owner, kWujiMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_type_view[owner] == static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;    
    }
    const int foe = 1 - owner;
    ElfPet& defender = ctx->seerRobot[foe].elfPets[ctx->on_stage[foe]];
    auto it = defender.on_stage_storage.find(kWujiWuzhuKey);
    const bool foe_has_wuzhu = it != defender.on_stage_storage.end()
                               && ctx->roundCount < any_int_or(it->second);

     
    ctx->plugin_storage[kStrikeDefenderBase + owner] = foe_has_wuzhu ? foe : -1;
    ctx->plugin_storage[kStrikeNoWuzhuBase + owner] = foe_has_wuzhu ? 0 : 1;
    bool had_seal = false;
    for (const RuleTicket& t : ctx->rule_center_.entries()) {
        if (t.category == RuleCategory::SEAL && t.source_owner == foe && t.penetrable
            && t.subtype == static_cast<int>(SealKind::SEAL_ATTACK)) {
            had_seal = true;
            break;
        }
    }
    ctx->plugin_storage[kStrikeHadSealBase + owner] = had_seal ? 1 : 0;
    ctx->ws.ignore_shield[owner] = true;    

     
    if (ctx->plugin_storage.count(kViewClampedBase + owner)
        && any_int_or(ctx->plugin_storage[kViewClampedBase + owner]) == 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kViewClampedBase + owner] = 1;
     
    std::array<int, 12> snap{};
    for (int side = 0; side < 2; ++side) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            snap[side * 6 + i] = ctx->ws.view_levels[side][i];
        }
    }
    ctx->plugin_storage[kViewSnapBase + owner] = snap;
    auto& def_view = ctx->ws.view_levels[foe];
    auto& own_view = ctx->ws.view_levels[owner];
     
    constexpr int kDef = 2, kSpDef = 3;
    for (int i : {kDef, kSpDef}) {
        if (def_view[i] > 0) {
            def_view[i] = foe_has_wuzhu ? -def_view[i] : 0;    
        }
    }
    if (foe_has_wuzhu) {
         
        const int atk_drop = own_view[kAbilityLevelIndexAttack] < 0
                                 ? -own_view[kAbilityLevelIndexAttack] : 0;
        const int spa_drop = own_view[kAbilityLevelIndexSpecialAttack] < 0
                                 ? -own_view[kAbilityLevelIndexSpecialAttack] : 0;
        def_view[kDef] -= atk_drop;
        def_view[kSpDef] -= spa_drop;
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            def_view[i] = std::max(-6, std::min(6, def_view[i]));
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_4800_after_action_wuji(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.ignore_shield[owner] = false;
    if (ctx->plugin_storage.count(kViewClampedBase + owner)
        && any_int_or(ctx->plugin_storage[kViewClampedBase + owner]) == 1) {
        ctx->plugin_storage[kViewClampedBase + owner] = 0;
        auto it = ctx->plugin_storage.find(kViewSnapBase + owner);
        if (it != ctx->plugin_storage.end()) {
            const auto snap = std::any_cast<std::array<int, 12>>(it->second);
            for (int side = 0; side < 2; ++side) {
                for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                    ctx->ws.view_levels[side][i] = snap[side * 6 + i];
                }
            }
        }
    }
    auto it = ctx->plugin_storage.find(kStrikeDefenderBase + owner);
    const int defender = (it != ctx->plugin_storage.end()) ? any_int_or(it->second) : -1;
    if (it != ctx->plugin_storage.end()) {
        ctx->plugin_storage[kStrikeDefenderBase + owner] = -1;
    }
    if (defender >= 0 && defender <= 1) {
        ElfPet& foe_pet = ctx->seerRobot[defender].elfPets[ctx->on_stage[defender]];
        foe_pet.on_stage_storage.erase(kWujiWuzhuKey);    
         
        const bool had_seal = ctx->plugin_storage.count(kStrikeHadSealBase + owner)
                              && any_int_or(ctx->plugin_storage[kStrikeHadSealBase + owner]) == 1;
        if (had_seal && ctx->ws.skill_exec_result[owner] == SkillExecResult::HIT
            && g_core && g_core->pp_restore) {
            wuji_mark_grant(foe_pet.on_stage_storage, kWujiWeiqieKey, ctx->roundCount + kMarkRounds);
        }
    }
     
    const bool used_attack_no_wuzhu = ctx->plugin_storage.count(kStrikeNoWuzhuBase + owner)
        && any_int_or(ctx->plugin_storage[kStrikeNoWuzhuBase + owner]) == 1;
    if (used_attack_no_wuzhu) {
        ctx->plugin_storage[kStrikeNoWuzhuBase + owner] = 0;
        ElfPet* self = shengwu_pet(ctx, owner);
        if (self && g_core) {
            auto lit = self->soulmark_storage.find(kWujiYaoltKey);
            const int layers = lit == self->soulmark_storage.end() ? 0 : any_int_or(lit->second);
            const int foe = 1 - owner;
            if (layers > 0 && ctx->on_stage[foe] >= 0 && ctx->on_stage[foe] < 6) {
                ElfPet& foe_pet = ctx->seerRobot[foe].elfPets[ctx->on_stage[foe]];
                if (foe_pet.hp > 0) {
                    wuji_mark_grant(foe_pet.on_stage_storage, kWujiWuzhuKey,
                                    ctx->roundCount + layers);
                }
            }
        }
    }
    ctx->plugin_storage[kStrikeHadSealBase + owner] = 0;
    return EffectResult::kOk;
}


 
 
EffectResult soulmark_4800_round_end_wuji(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->pp_restore) {
        return EffectResult::kOk;
    }
     
    if (resolve_owner_from_args(ctx, args) == 1 && shengwu_pet(ctx, 0)) {
        return EffectResult::kOk;
    }
    for (int side = 0; side < 2; ++side) {
        const int slot = ctx->on_stage[side];
        if (slot < 0 || slot >= 6) {
            continue;
        }
        const ElfPet& holder = ctx->seerRobot[side].elfPets[slot];
        if (wuji_mark_active(holder.on_stage_storage, kWujiLiangjieKey, ctx->roundCount)) {
            (void)g_core->pp_restore(ctx, 1 - side, kLiangjiePpRestore,  true);
        }
    }
    return EffectResult::kOk;
}

 
SOUL_PROGRAM(kWujiMarkId, {
    SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_4800_battle_start_wuji,
                     false,  true, SoulScope::ROSTER),
    SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_4800_entry_wuzhu,
                     false,  true, SoulScope::STAGE),
    SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_4800_round_start_liangjie,
                     false,  false, SoulScope::ROSTER),
    SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_4800_round_start_ppfree_sync,
                     false,  true, SoulScope::STAGE),
    SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_4800_move_right_wuzhu,
                     false,  false, SoulScope::STAGE),
    SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &soulmark_4800_skill_effect_wuji,
                     false,  false, SoulScope::STAGE),
    SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &soulmark_4800_skill_effect_wuji,
                     false,  false, SoulScope::STAGE),
    SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &soulmark_4800_after_action_wuji,
                     false,  false, SoulScope::STAGE),
    SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &soulmark_4800_after_action_wuji,
                     false,  false, SoulScope::STAGE),
    SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_4800_round_end_wuji,
                     false,  false, SoulScope::ROSTER)});

}   
