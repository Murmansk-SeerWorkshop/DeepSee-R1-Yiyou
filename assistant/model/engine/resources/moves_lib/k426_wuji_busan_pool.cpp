 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

#include "../wuji_shengwu_runtime.h"

namespace {

 
constexpr int k2344Audit      = 1023440001;    
constexpr int k2348Audit      = 1023480001;    
constexpr int k2342Levels     = 1023420001;    
constexpr int k2342Fixed      = 1023420002;    
constexpr int k1193Audit      = 1011930001;    
constexpr int k1193ArmedBase  = 990119300;     

constexpr int k426WeiqieRounds = 3;            
constexpr int kActionSelectSkill = 1;          

int storage_int(const BattleContext* ctx, int key) {
    if (!ctx) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
 
bool selected_skill_has_effect(const BattleContext* ctx, int owner, int effect_id) {
    if (!ctx || owner < 0 || owner > 1 ||
        ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return false;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills =
        ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]].skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return false;
    }
    for (const official_data::SkillEffectRecord& rec :
         skills[static_cast<std::size_t>(slot)].rawEffectRecords) {
        if (rec.effect_id == effect_id) {
            return true;
        }
    }
    return false;
}

}   

 
namespace {
 
bool temple_member(int id) {
    constexpr int members[]={2607,2873,2987,3291,3311,3404,3512,3550,3661,
                             3788,3888,4069,4677,4682,15519,1400899};
    return std::find(std::begin(members),std::end(members),id)!=std::end(members);
}

void grant_precept(BattleContext* c,int side,int self) {
    unsigned recipients=0;
    for(int i=0;i<6;++i) {
        auto& pet=c->seerRobot[side].elfPets[i];
        if(i==self || pet.hp<=0 || c->is_vanished(side,i) || !temple_member(pet.id))continue;
        recipients|=1u<<i;
         
        constexpr int bonus=65;
        g_core->raise_max_hp_flat(c,side,i,bonus);
        for(auto stat:{NumericalPropertyIndex::PHYSICAL_ATTACK,NumericalPropertyIndex::SPECIAL_ATTACK,
                       NumericalPropertyIndex::DEFENSE,NumericalPropertyIndex::SPECIAL_DEFENSE,
                       NumericalPropertyIndex::SPEED}) {
            pet.numericalBase[stat]+=bonus;
            pet.numericalProperties[stat]+=bonus;
        }
        auto& r=pet.resistance;
        int peak=0;
        for(int j=0;j<kResistanceSlotCount;++j)
            peak=std::max({peak,r.getControlSlot(j).second,r.getUncontrolSlot(j).second});
        for(int j=0;j<kResistanceSlotCount && peak>0;++j) {
            auto [a,x]=r.getControlSlot(j);
            auto [b,y]=r.getUncontrolSlot(j);
            if(x==peak)r.setControlSlot(j,a,100);
            if(y==peak)r.setUncontrolSlot(j,b,100);
        }
        r.setCompleteImmunity(0);
    }
    if(!recipients)return;
     
    c->event_center_.register_watcher(EventType::EVENT_ENTER_STAGE,side,c->roundCount,0,false,
        [side,recipients](BattleContext* b,const BattleEvent& ev) {
            if(ev.actor!=side || !(recipients & (1u<<b->on_stage[side])))return;
            auto& t=b->trait_state_[side].own;
            int odds=trait_proc_permille(t);
            if(odds>0)t.proc_override_permille=odds<=500?0:1000;
        },WatcherScope::TEAM,0,2344);
}
}  
EffectResult effect_2344_consume_vanish_self(BattleContext* ctx,
                                             const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2344, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2344, args,
                     "2344 零参布局=[owner,target]（引擎注入双方）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2344, args, "需要 owner ∈ {0,1}");
    if (!g_core) {
        return EffectResult::kOk;
    }
    const int slot = ctx->on_stage[owner];
    ElfPet& self = ctx->seerRobot[owner].elfPets[slot];
    if (self.hp <= 0) {
        ctx->plugin_storage[k2344Audit + owner] = 0;    
        return EffectResult::kOk;
    }
     
     
    self.hp = 0;
    if (g_core->defeat_pet) {
        (void)g_core->defeat_pet(ctx, owner, slot, 1 - owner, DefeatCause::HP_CONSUME);
    }
    grant_precept(ctx,owner,slot);
    self.soulmark_storage[kWujiLeavingKey]=true;
     
    limited_skill::watch(ctx, owner, 2344, EventType::EVENT_ENTER_STAGE,
        WatcherScope::TEAM, 0, [owner, slot](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner || c->on_stage[owner] == slot) return false;
            if (g_core && g_core->vanish_spirit)
                g_core->vanish_spirit(c, owner, slot, 1 - owner);
            return true;
        });
    ctx->plugin_storage[k2344Audit + owner] = 1;
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2348_hp_high_weiqie_grant(BattleContext* ctx,
                                              const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2348, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2348, args,
                     "2348 零参布局=[owner,target]（引擎注入双方）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2348, args, "需要 owner/target ∈ {0,1} 且互异");
    ElfPet& self = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    ElfPet& foe = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]];
    if (self.hp <= 0 || foe.hp <= 0 || self.hp <= foe.hp) {
        ctx->plugin_storage[k2348Audit + owner] = 0;    
        return EffectResult::kOk;
    }
    wuji_mark_grant(foe.on_stage_storage, kWujiWeiqieKey,
                    ctx->roundCount + k426WeiqieRounds);
    ctx->plugin_storage[k2348Audit + owner] = 1;
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2342_clear_boosts_fixed(BattleContext* ctx,
                                            const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2342, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2342, args,
                     "2342 布局=[owner,target,每X级,每级固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per_levels = args.int_args[2];
    const int fixed_per = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 &&
                     owner != target, 2342, args, "需要 owner/target ∈ {0,1} 且互异");
    EFFECT_ARG_GUARD(per_levels > 0, 2342, args, "需要 每X级 > 0（除零防）");
     
    int total_levels = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[target][i] > 0) {
            total_levels += ctx->ability_levels[target][i];
        }
    }
    int effective_levels = 0;    
    int fixed_total = 0;
    if (g_core && g_core->clear_stat_boosts) {
        const int cleared_slots = g_core->clear_stat_boosts(ctx, target);
        if (cleared_slots > 0 && total_levels > 0) {
            effective_levels = total_levels;    
             
            const int groups = effective_levels / per_levels;
            fixed_total = groups * fixed_per;
            if (fixed_total > 0 && g_core->fixed_damage) {
                (void)g_core->fixed_damage(ctx, target, fixed_total);
            }
        }
    }
    ctx->plugin_storage[k2342Levels + owner] = effective_levels;
    ctx->plugin_storage[k2342Fixed + owner] = fixed_total;
    return EffectResult::kOk;
}

 
EffectResult effect_1193_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[1];
    const int bonus = args.int_args[2];
    if (owner < 0 || owner > 1 || denom <= 0 || bonus <= 0 ||
        !selected_skill_has_effect(ctx, owner, 1193)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
     
    const int max_hp = self.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0 || self.hp * denom >= max_hp) {
        ctx->plugin_storage[k1193Audit + owner] = 0;    
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += bonus;
    ctx->plugin_storage[k1193Audit + owner] = bonus;
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1193_low_hp_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1193, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1193, args,
                     "1193 布局=[owner,target,阈值分母,先制加成]");
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    const int bonus = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1193, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1193, args, "需要 阈值分母 > 0");
    EFFECT_ARG_GUARD(bonus > 0, 1193, args, "需要 先制加成 > 0");
    const int key = k1193ArmedBase + owner;
    if (storage_int(ctx, key) == 1) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[key] = 1;
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1193,
                           999, {owner, denom, bonus},
                          &effect_1193_priority_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1911_switch_hood(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1911, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1911, args,
                     "1911 布局=[owner,target,护罩点]");
    const int owner = args.int_args[0];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 &&
                     args.int_args[1] <= 1, 1911, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0, 1911, args, "需要 护罩点 > 0");
    limited_skill::on_active_switch(ctx, owner, 1911, [owner, points](BattleContext* c) {
        c->getPet(owner).hood_bank_.add(0, points, 1911, 0);
    });
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2237_alive_diff_power(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2237, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2237, args,
                     "2237 布局=[owner,target,每只威力点]");
    const int owner = args.int_args[0];
    const int per_pet = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 &&
                     args.int_args[1] <= 1 && owner != args.int_args[1], 2237, args,
                     "需要 owner/target ∈ {0,1} 且互异");
    EFFECT_ARG_GUARD(per_pet > 0, 2237, args, "需要 每只威力点 > 0");
    int alive[2] = {0, 0};
    for (int side = 0; side < 2; ++side) {
        for (const ElfPet& pet : ctx->seerRobot[side].elfPets) {
            if (pet.hp > 0) {
                ++alive[side];
            }
        }
    }
    const int extras = alive[1 - owner] - alive[owner];
    if (extras <= 0) {
        return EffectResult::kOk;    
    }
    ctx->ws.skill_power_view[owner] += per_pet * extras;
    return EffectResult::kOk;
}

 
SKILL_EFFECT(2344, effect_2344_consume_vanish_self)
SKILL_EFFECT(2348, effect_2348_hp_high_weiqie_grant)
SKILL_EFFECT(2342, effect_2342_clear_boosts_fixed)
SKILL_EFFECT(1193, effect_1193_low_hp_priority)
SKILL_EFFECT(1911, effect_1911_switch_hood)
SKILL_EFFECT(2237, effect_2237_alive_diff_power)
