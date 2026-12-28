 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <primitives/battle_primitives.h>

void sv_772c7fd0_limit_order(BattleContext*,int);

namespace {

constexpr int kMark1409 = 1409;
constexpr int kMark1638 = 1638;
constexpr int kMark2494 = 2494;

constexpr int kOwnerStride = 16;    

 
constexpr int k1409Base = 1014090000;
constexpr int k1409OnceUsed = 0;    
constexpr int k1409PlLedger = 1;    
constexpr int k1409LowStamp = 2;    
constexpr int k1409Wired = 3;       

constexpr int k1638Base = 1016380000;
constexpr int k1638OnceUsed = 0;    
constexpr int k1638WinStart = 1;    
constexpr int k1638WinEnd = 2;      
constexpr int k1638DrainHits = 3;   
constexpr int k1638AttrHits = 4;    
constexpr int k1638EffReduce = 5;   
constexpr int k1638Wired = 6;       

constexpr int k2494Base = 1024940000;
constexpr int k2494ZeroStamp = 0;   
constexpr int k2494Wired = 1;       
constexpr int k2494DeathEpoch = 2;  

 
constexpr int k2494FloorBasePct = 40;

 

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

void write_int(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

void erase_int(BattleContext* ctx, int key) {
    ctx->plugin_storage.erase(key);
}

 
const std::vector<int>* live_row_db(BattleContext* ctx, int owner, int mark_id) {
    if (!ctx || owner < 0 || owner > 1 || ctx->on_stage[owner] < 0
        || ctx->on_stage[owner] > 5) {
        return nullptr;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.soulMark.id != mark_id) {
        return nullptr;
    }
    return &host.soulMark.args.owned_int_args;
}

int db_at(const std::vector<int>* db, int idx, int fallback) {
    if (db && idx >= 0 && idx < static_cast<int>(db->size())) {
        return (*db)[static_cast<std::size_t>(idx)];
    }
    return fallback;
}

 
bool attacker_pierces_damage_limit(const BattleContext* c, int attacker_id) {
    return attacker_id >= 0 && attacker_id <= 1
        && c->ws.attack_credential[attacker_id].ignore_damage_limit;
}

 
 
int selected_skill_kind(const BattleContext* c, int side) {
    constexpr int kActionSelectSkill = 1;
    if (!c || side < 0 || side > 1 || c->roundChoice[side][0] != kActionSelectSkill) {
        return -1;
    }
    const int idx = c->roundChoice[side][1];
    const auto& skills = c->seerRobot[side].elfPets[c->on_stage[side]].skills;
    if (idx < 0 || idx >= static_cast<int>(skills.size())) {
        return -1;
    }
    return skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute ? 0 : 1;
}

 
 
 
 

 
EffectResult k404_1409_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int wired_key = k1409Base + owner * kOwnerStride + k1409Wired;
    if (read_int(ctx, wired_key) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, wired_key, 1);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || c->is_boss_challenge) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != 1 - owner || !d.isRed
                || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1409)) {
                return;
            }
            const std::vector<int>* db = live_row_db(c, owner, kMark1409);
            const int threshold = db_at(db, 3, 300);
            const int foe = 1 - owner;
            if (d.final > threshold) {
                 
                const int drain = db_at(db, 4, 300);
                if (drain > 0) (void)g_core->drain_hp_amount(c, owner, foe, drain);
            } else if (d.final < threshold) {
                 
                write_int(c, k1409Base + owner * kOwnerStride + k1409LowStamp,
                          c->roundCount + 1);
            }
             
        });
    return EffectResult::kOk;
}

 
EffectResult k404_1409_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMark1409)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1409Base + owner * kOwnerStride;
    const std::vector<int>* db = live_row_db(ctx, owner, kMark1409);
     
    const int stamp = read_int(ctx, base + k1409LowStamp);
    if (stamp > 0 && stamp == ctx->roundCount) {
        erase_int(ctx, base + k1409LowStamp);
        const int pl = db_at(db, 5, 1);
        const int amp = db_at(db, 6, 100);
        if (pl > 0) {
            ctx->ws.preemptive_level[owner] += pl;    
        }
        if (amp > 0) {
            ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);    
        }
    }
     
    if (read_int(ctx, base + k1409PlLedger) == 1) {
        const int pl1 = db_at(db, 2, 1);
        if (pl1 > 0) {
            ctx->ws.preemptive_level[owner] += pl1;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult k404_1409_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1409)) {
        return EffectResult::kOk;
    }
    const int base = k1409Base + owner * kOwnerStride;
    if (read_int(ctx, base + k1409OnceUsed) == 1) {
        return EffectResult::kOk;    
    }
    ElfPet& me = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(me);
    const int denom = db_at(live_row_db(ctx, owner, kMark1409), 0, 2);
     
    if (me.hp <= 0 || max_hp <= 0 || denom <= 0 || me.hp * denom >= max_hp) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k1409OnceUsed, 1);
     
    if (g_core->dispel_active_anomalies) {
        (void)g_core->dispel_active_anomalies(ctx, owner);
    }
     
    const int missing = max_hp - me.hp;
    if (missing > 0) {
        (void)g_core->heal_amount(ctx, owner, missing);
        const int healed = ctx->ws.last_heal_amount[owner];
        if (healed > 0) {
            (void)g_core->deal_pink_damage(ctx, 1 - owner, healed, DamageKind::FIXED,
                                           owner);
        }
    }
     
    write_int(ctx, base + k1409PlLedger, 1);
    return EffectResult::kOk;
}

 
 
 
 

 
EffectResult k404_1638_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1638Base + owner * kOwnerStride;
    if (read_int(ctx, base + k1638Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k1638Wired, 1);
    const int foe = 1 - owner;
     
    ctx->register_pink_damage_effect(
        PinkDamagePhase::CAP, owner,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || c->is_boss_challenge) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1638)) {
                return;
            }
            const int base2 = k1638Base + owner * kOwnerStride;
            if (read_int(c, base2 + k1638OnceUsed) == 1) {
                return;    
            }
            PinkDamageResolved& r = c->resolvedPink;
            if (r.target != owner || r.final <= 0) {
                return;
            }
             
            const int cur_hp = c->getPet(owner).hp;
            if (r.final < cur_hp || cur_hp <= 0) {
                return;
            }
            write_int(c, base2 + k1638OnceUsed, 1);
            const std::vector<int>* db = live_row_db(c, owner, kMark1638);
            const int convert = db_at(db, 0, 150);    
            const int rounds = db_at(db, 1, 3);       
            const int dmg = r.final;
             
            r.final = 0;
             
            if (convert > 0) {
                (void)g_core->heal_amount(c, owner, dmg * convert / 100);
            }
             
            if (rounds > 0) {
                const int win_start = c->roundCount + 1;
                write_int(c, base2 + k1638WinStart, win_start);
                write_int(c, base2 + k1638WinEnd, win_start + rounds);
            }
        },
        EffectScope::TEAM);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, owner, ctx->roundCount,  0,
         false,
        [owner, foe](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || c->is_boss_challenge) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1638)) {
                return;
            }
            const int kind = selected_skill_kind(c, owner);
            const int base2 = k1638Base + owner * kOwnerStride;
            const std::vector<int>* db = live_row_db(c, owner, kMark1638);
            if (kind == 1) {
                 
                const int init_pct = db_at(db, 2, 20);
                const int step = db_at(db, 3, 5);
                const int cap = db_at(db, 4, 35);
                if (init_pct <= 0) {
                    return;
                }
                const int hits = read_int(c, base2 + k1638DrainHits) + 1;
                write_int(c, base2 + k1638DrainHits, hits);
                int pct = init_pct + (hits - 1) * step;
                if (cap > 0) {
                    pct = std::min(pct, cap);
                }
                const int amount =
                    resolve_pet_max_hp(c->getPet(foe)) * pct / 100;
                if (amount > 0) {
                    absorb_hp::take(c, owner, foe, amount, DamageKind::PERCENT_VALUE);
                }
            } else if (kind == 0) {
                 
                const int init_pct = db_at(db, 5, 20);
                if (init_pct > 0) {
                    write_int(c, base2 + k1638AttrHits,
                              read_int(c, base2 + k1638AttrHits) + 1);
                }
            }
        },
        WatcherScope::TEAM);
     
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || c->is_boss_challenge) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1638)) {
                return;
            }
            const int reduce =
                read_int(c, k1638Base + owner * kOwnerStride + k1638EffReduce);
            if (reduce <= 0) {
                return;
            }
            d.reduce_general(reduce);
        });
    return EffectResult::kOk;
}

 
EffectResult k404_1638_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMark1638)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1638Base + owner * kOwnerStride;
     
    const int win_start = read_int(ctx, base + k1638WinStart);
    const int win_end = read_int(ctx, base + k1638WinEnd);
    if (win_start > 0 && ctx->roundCount >= win_start && ctx->roundCount < win_end) {
        ctx->ws.must_crit[owner] = true;
    } else {
        ctx->ws.must_crit[owner] = false;
    }
     
    const int hits = read_int(ctx, base + k1638AttrHits);
    int reduce = 0;
    if (hits > 0) {
        const std::vector<int>* db = live_row_db(ctx, owner, kMark1638);
        const int init_pct = db_at(db, 5, 20);
        const int step = db_at(db, 6, 5);
        const int cap = db_at(db, 7, 35);
        reduce = init_pct + (hits - 1) * step;
        if (cap > 0) {
            reduce = std::min(reduce, cap);
        }
    }
    write_int(ctx, base + k1638EffReduce, reduce);
    return EffectResult::kOk;
}

 
 
 
 
 

 
EffectResult k404_2494_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    sv_772c7fd0_limit_order(ctx,owner);
    const int base = k2494Base + owner * kOwnerStride;
    if (read_int(ctx, base + k2494Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k2494Wired, 1);
    const int foe = 1 - owner;
     
    ctx->register_default_damage_effect(
        DamagePhase::CAP, owner, DamageEffectCategory::MITIGATE,
        [](BattleContext* c, int s) {
            auto& d = c->resolvedDamage;
            if (c->is_boss_challenge || d.defenderId != s || !d.isRed || d.isDirect || d.final <= 0 ||
                !onstage_has_soul_mark(c,s,kMark2494) || attacker_pierces_damage_limit(c,d.attackerId)) return;
            const auto& db = c->getPet(s).soulMark.args.owned_int_args;
            const int rate = std::max(0,db.at(0)-db.at(1)*std::max(0,c->ws.preemptive_level[1-s]));
            d.final = std::min(d.final,resolve_pet_max_hp(c->getPet(s))*rate/100);
        }, BattleCallbackCopy::Audited);
    ctx->register_default_damage_effect(
        DamagePhase::FLOOR, owner, DamageEffectCategory::AMP,
        [](BattleContext* c, int s) {
            auto& d = c->resolvedDamage;
            if (c->is_boss_challenge || d.attackerId != s || d.defenderId != 1-s || !d.isRed ||
                d.isDirect || d.final <= 0 || !onstage_has_soul_mark(c,s,kMark2494)) return;
            const auto& db = c->getPet(s).soulMark.args.owned_int_args;
            const int rate = k2494FloorBasePct + db.at(3)*std::max(0,c->ws.preemptive_level[1-s]);
            d.final = std::max(d.final,resolve_pet_max_hp(c->getPet(1-s))*rate/100);
        }, BattleCallbackCopy::Audited);
     
    ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED,owner,ctx->roundCount,0,false,
        [owner,foe](BattleContext* c,const BattleEvent& ev){
            if(c->is_boss_challenge || !onstage_has_soul_mark(c,owner,kMark2494) ||
               c->getPet(owner).hp<=0)return;
            const auto& db=c->getPet(owner).soulMark.args.owned_int_args;
            const int priority=std::max(0,c->ws.preemptive_level[foe]);
            if(ev.target==owner && ev.actor==foe){
                const int cap=std::max(0,db.at(0)-db.at(1)*priority);
                g_core->heal_amount(c,owner,db.at(2)*(200-cap)/100);
            }else if(ev.actor==owner && ev.target==foe && c->resolvedDamage.final>0 &&
                     c->getPet(foe).hp>0){
                int rate=k2494FloorBasePct+db.at(3)*priority;
                g_core->deal_pink_damage(c,foe,db.at(4)*rate/100,DamageKind::FIXED,owner);
            }
        },WatcherScope::TEAM,0,kMark2494,BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

 
EffectResult k404_2494_death(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMark2494)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int slot = ctx->on_stage[owner];
    if (slot < 0 || slot > 5 || ctx->seerRobot[owner].elfPets[slot].hp > 0) {
        return EffectResult::kOk;    
    }
    const int epoch = ctx->pipeline_valid_id[owner];
    const int epoch_key = k2494Base + owner * kOwnerStride + k2494DeathEpoch;
    if (read_int(ctx, epoch_key) == epoch) {
        return EffectResult::kOk;    
    }
    write_int(ctx, epoch_key, epoch);
    write_int(ctx, k2494Base + owner * kOwnerStride + k2494ZeroStamp,
              ctx->roundCount + 1);
    return EffectResult::kOk;
}

 
EffectResult k404_2494_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int key = k2494Base + owner * kOwnerStride + k2494ZeroStamp;
    const int stamp = read_int(ctx, key);
    if (stamp <= 0 || stamp != ctx->roundCount) {
        return EffectResult::kOk;
    }
    erase_int(ctx, key);
    ctx->ws.priority_nullified[1 - owner] = true;    
    return EffectResult::kOk;
}

}   

 
 
 
 
SOUL_PROGRAM(kMark1409, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k404_1409_enter,
                                false,  true, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k404_1409_fmr,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k404_1409_round_end,
                                    false,  false, SoulScope::STAGE,
                                    true)});

SOUL_PROGRAM(kMark1638, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k404_1638_enter,
                                    false,  true, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k404_1638_round_start,
                                    false,  false, SoulScope::STAGE,
                                    true)});

SOUL_PROGRAM(kMark2494, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k404_2494_enter,
                                    false,  true, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k404_2494_round_start,
                                    false,  false, SoulScope::ROSTER,
                                    true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVER_DEATH, &k404_2494_death,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_SECOND_MOVER_DEATH, &k404_2494_death,
                                    false,  false, SoulScope::STAGE,
                                    true)});
