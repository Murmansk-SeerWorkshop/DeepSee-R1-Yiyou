 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1035 = 1035;
constexpr int kMark1764 = 1764;

constexpr int kOwnerStride = 16;    

 
constexpr int k1035Base = 1010350000;
constexpr int k1035ExtraSlot = 0;    
constexpr int k1035GateAudit = 1;    
constexpr int k1035Wired = 2;        

constexpr int k1764Base = 1017640000;
constexpr int k1764AmpWritten = 0;      
constexpr int k1764AmpAudit = 1;        
constexpr int k1764HealGateAudit = 2;   
constexpr int k1764BurnAudit = 3;       
constexpr int k1764Wired = 4;           

constexpr int kMulSlotCount = 4;        

 

struct HostRow {
    const std::vector<int>* db = nullptr;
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
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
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

int live_db_at(const std::vector<int>* db, int idx, int fallback) {
    if (db && idx >= 0 && idx < static_cast<int>(db->size())) {
        return (*db)[static_cast<std::size_t>(idx)];
    }
    return fallback;
}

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

 

 
 
EffectResult k410_1035_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1035Base + owner * kOwnerStride;
    if (read_int(ctx, base + k1035Wired) == 1) {
        return EffectResult::kOk;    
    }
    write_int(ctx, base + k1035Wired, 1);

     
     
    ctx->register_default_damage_effect(
        DamagePhase::GUARD_DETECT, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1035)) {
                return;
            }
            const int key_base = k1035Base + owner * kOwnerStride;
             
            const int stale = read_int(c, key_base + k1035ExtraSlot);
            if (stale > 0 && stale <= kMulSlotCount) {
                c->ws.damage_add_extra_mul[owner][stale - 1] = 0;
                erase_int(c, key_base + k1035ExtraSlot);
            }
            const int opp = c->opponent(owner);
            const ElfPet& self = c->getPet(owner);
            const ElfPet& foe = c->getPet(opp);
             
            const bool gate = self.hp > 0 && foe.hp > 0 && self.hp < foe.hp;
            write_int(c, key_base + k1035GateAudit, gate ? 1 : 0);    
            if (!gate) {
                return;
            }
            const int pct = live_db_at(live_row_db(c, owner, kMark1035), 1, 25);
            if (pct <= 0) {
                return;
            }
            int (&slots)[kMulSlotCount] = c->ws.damage_add_extra_mul[owner];
            for (int i = 0; i < kMulSlotCount; ++i) {
                if (slots[i] == 0) {
                    slots[i] = pct;
                    write_int(c, key_base + k1035ExtraSlot, i + 1);    
                    return;
                }
            }
             
        });
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const int key_base = k1035Base + owner * kOwnerStride;
            const int written = read_int(c, key_base + k1035ExtraSlot);
            if (written > 0 && written <= kMulSlotCount) {
                c->ws.damage_add_extra_mul[owner][written - 1] = 0;    
                erase_int(c, key_base + k1035ExtraSlot);
            }
        });
     
     
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->deal_pink_damage
                || !g_core->heal_amount) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1035)) {
                return;
            }
            const int amount = live_db_at(live_row_db(c, owner, kMark1035), 2, 200);
            (void)g_core->drain_hp_amount(c, owner, c->opponent(owner), amount);
        });
    return EffectResult::kOk;
}

 
 
EffectResult k410_1035_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1035)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1035);
    const int base_amp = db_at(row, 0, 50);    
    if (base_amp > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(base_amp);
    }
    return EffectResult::kOk;
}

 
 
EffectResult pierce_1035(BattleContext* c,const SoulNodeArgs& a){
    int s=a.owner;
    if(!onstage_has_soul_mark(c,s,kMark1035))return EffectResult::kOk;
    int slot=c->executing_skill_slot(s);
    if(slot>=0&&slot<5&&c->getPet(s).skills[slot].type!=SkillType::Attribute)
        c->ws.boost_pierced[a.opp]=true;
    return EffectResult::kOk;
}
EffectResult bonus_1035(BattleContext* c,const SoulNodeArgs& a){
    int owner=a.owner;
    auto* row=live_row_db(c,owner,kMark1035);
    if(!row||row->size()<5||c->ws.skill_exec_result[owner]==SkillExecResult::SKILL_INVALID||
       c->ws.skill_type_view[owner]==int(SkillType::Attribute))return EffectResult::kOk;
    auto& d=c->resolvedDamage;
    if(d.isRed&&d.attackerId==owner&&d.final>0&&c->getPet(a.opp).hp>0&&
       roll_soul_percent(*c,kMark1035,0,owner,1-owner,row->at(3)))
        g_core->deal_pink_damage(c,a.opp,d.final*row->at(4)/100,DamageKind::PERCENT_VALUE,owner);
    return EffectResult::kOk;
}

 

 
 
 
EffectResult k410_1764_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1764Base + owner * kOwnerStride;
    if (read_int(ctx, base + k1764Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k1764Wired, 1);

     
     
     
    ctx->register_default_damage_effect(
        DamagePhase::GUARD_DETECT, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || c->is_boss_challenge) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1764)) {
                return;
            }
            const int key_base = k1764Base + owner * kOwnerStride;
             
            const int stale = read_int(c, key_base + k1764AmpWritten);
            if (stale > 0) {
                c->ws.damage_add_pct[owner] -= static_cast<float>(stale);
                erase_int(c, key_base + k1764AmpWritten);
            }
            const ElfPet& self = c->getPet(owner);
            const int max_hp = resolve_pet_max_hp(self);
            if (self.hp <= 0 || max_hp <= 0) {
                return;
            }
            const int amp = self.hp * 100 / max_hp;    
            if (amp <= 0) {
                return;
            }
            c->ws.damage_add_pct[owner] += static_cast<float>(amp);
            write_int(c, key_base + k1764AmpWritten, amp);
            write_int(c, key_base + k1764AmpAudit, amp);    
        });
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const int key_base = k1764Base + owner * kOwnerStride;
            const int written = read_int(c, key_base + k1764AmpWritten);
            if (written > 0) {
                c->ws.damage_add_pct[owner] -= static_cast<float>(written);
                erase_int(c, key_base + k1764AmpWritten);
            }
        });
     
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || c->is_boss_challenge || !g_core
                || !g_core->heal_amount) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1764)) {
                return;
            }
            const std::vector<int>* db = live_row_db(c, owner, kMark1764);
            const int heal_pct = live_db_at(db, 2, 100);
            const int gate_denom = live_db_at(db, 1, 3);
            const int key_base = k1764Base + owner * kOwnerStride;
            const ElfPet& self = c->getPet(owner);
            const int max_hp = resolve_pet_max_hp(self);
            const bool gate = heal_pct > 0 && gate_denom > 0 && self.hp > 0
                && max_hp > 0 && self.hp * gate_denom < max_hp;
            write_int(c, key_base + k1764HealGateAudit, gate ? 1 : 0);
            if (!gate) {
                return;
            }
            const int amount = d.final * heal_pct / 100;
            if (amount > 0) {
                (void)g_core->heal_amount(c, owner, amount);
            }
        });
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || c->is_boss_challenge || !g_core
                || !g_core->apply_anomaly_checked) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1764)) {
                return;
            }
            const int pct = live_db_at(live_row_db(c, owner, kMark1764), 0, 50);
            write_int(c, k1764Base + owner * kOwnerStride + k1764BurnAudit,
                      pct);    
            if (pct <= 0) {
                return;
            }
            (void)g_core->apply_anomaly_checked(
                c, c->opponent(owner), static_cast<int>(AbnormalStatusId::Burn),
                random_anomaly_duration(), owner, pct, ChanceSource::SoulMark);
        });
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kMark1035, {SOUL_NODE(State::BATTLE_FIRST_BEFORE_SKILL_HIT,&pierce_1035),
                         SOUL_NODE(State::BATTLE_SECOND_BEFORE_SKILL_HIT,&pierce_1035),
                         SOUL_NODE(State::BATTLE_FIRST_AFTER_ACTION,&bonus_1035),
                         SOUL_NODE(State::BATTLE_SECOND_AFTER_ACTION,&bonus_1035),
                         SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k410_1035_arm,
                               false,  true, SoulScope::STAGE,
                               false),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k410_1035_round_start,
                               false,  false, SoulScope::STAGE,
                               false)});
SOUL_PROGRAM(kMark1764, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k410_1764_arm,
                               false,  true, SoulScope::STAGE,
                               true)});
