 
 
#include "common.h"

#include "../gaia_wudao_runtime.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 2547;
constexpr int k2547RiderWiredBase=990113020;
constexpr int k2547RecordBase=990113016;
constexpr int k2547HealWinBase=990113018;
constexpr int k2547BlockEpochKey=990112991;
constexpr int kBuWuCap=4;
constexpr int gained=2547100, lowRate=2547102, mitigate=2547103, recordRound=2547104;
STATE_DISPLAY(990112981,"不武（甲）","int")
STATE_DISPLAY(990112982,"不武（乙）","int")
STATE_DISPLAY(990112958,"胜之道","int")
STATE_DISPLAY(990113016,"上一回合攻击伤害","int")
inline bool attacking(BattleContext* c,int s){
    int i=c->roundChoice[s][1];
    return c->roundChoice[s][0]==1&&i>=0&&i<5&&c->getPet(s).skills[i].type!=SkillType::Attribute;
}
inline int next_rounds_effect(BattleContext* ctx, State trigger, int owner, int effect_id,
                              int rounds, std::vector<int> ints, EffectFn fn) {
    if (!ctx || owner < 0 || owner > 1 || rounds <= 0 || !fn) {
        return 0;
    }
    Effect e(effect_id, 0, owner, rounds, EffectArgs(std::move(ints)), fn);
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds);
    auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner, rounds, start);
    ce->source_id_ = effect_id;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
    return start;
}

 
 
inline void reduce_slot_write(BattleContext* ctx, int owner, int pct) {
    int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = pct;
            return;
        }
    }
}

 
 
void k2547_heal_window_beat(BattleContext* ctx, int owner) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return;
    }
    if (gaia_pet_int(ctx, owner, k2547HealWinBase) <= ctx->roundCount) {
        return;    
    }
    if (ctx->getPet(owner).hp <= 0) {
        return;
    }
    const int max_hp = std::max(
        1, ctx->getPet(owner).numericalBase[NumericalPropertyIndex::HP]);
    (void)g_core->heal_amount(ctx, owner, max_hp * 30 / 100);
}

EffectResult k2547_preempt_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[1];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if(attacking(ctx,owner))ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

 
 
 
void k2547_buwu_gain_side_effect(BattleContext* ctx, int gained_side) {
    if (!ctx || !g_core || gained_side < 0 || gained_side > 1) {
        return;
    }
     
    const int cur = gaia_buwu(ctx, gained_side);
    if (cur > kBuWuCap) {
        gaia_side_set(ctx, gained_side, kGaiaBuWuKey, kBuWuCap);
    }
    if (g_core->break_round_effects) {
        (void)g_core->break_round_effects(ctx, gained_side);
    }
    if (g_core->clear_stat_boosts) {
        (void)g_core->clear_stat_boosts_as(ctx, gained_side, gained_side);
    }
    if (g_core->apply_anomaly_checked) {
        (void)g_core->apply_anomaly_checked(ctx, gained_side,
                                            static_cast<int>(AbnormalStatusId::Fear),
                                            random_anomaly_duration(), gained_side,
                                             100, ChanceSource::SoulMark);
    }
}

 
EffectResult k2547_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->has_any_active_abnormal_status(owner))
        gaia_pet_set(ctx,owner,mitigate,ctx->roundCount+2);
    else
        gaia_pet_set(ctx,owner,k2547HealWinBase,ctx->roundCount+2);
    if(gaia_pet_int(ctx,owner,mitigate)>ctx->roundCount)reduce_slot_write(ctx,owner,50);
     
     
     
     
     
     
    if (gaia_side_has_wudao(ctx, 0) || gaia_side_has_wudao(ctx, 1)) {
        gaia_pet_set(ctx, owner, kGaiaShengKey, 1);
        const int opp_buwu = gaia_buwu(ctx, opp);
        if (opp_buwu > 0) {
            gaia_side_set(ctx, opp, kGaiaBuWuKey, opp_buwu - 1);
        }
    }
    return EffectResult::kOk;
}

EffectResult roster(BattleContext* c,const SoulNodeArgs& a){
    int s=a.owner;
    int h=c->find_mark_in_roster(s,kMarkId);
    if(h<0||!c->seerRobot[s].elfPets[h].soulmark_storage.emplace(lowRate,1).second)return EffectResult::kOk;
    for(auto event:{EventType::EVENT_RESISTANCE_TRIGGERED,EventType::EVENT_TRAIT_ATTEMPT})
        c->event_center_.register_watcher(event,s,c->roundCount,0,false,[s,h](BattleContext* w,const BattleEvent& e){
            int t=1-s;
            bool trait=e.type==EventType::EVENT_TRAIT_ATTEMPT;
            if((trait?e.actor:e.target)!=t||e.amount<=0||e.amount>(trait?100:10))return;
            if(w->on_stage[s]==h||w->seerRobot[s].elfPets[h].hp<=0||gaia_bench_target_locked(w,t)||
               w->block_offstage_to_onstage||gaia_buwu(w,t)>=kBuWuCap)return;
            gaia_side_set(w,t,kGaiaBuWuKey,gaia_buwu(w,t)+1);
            gaia_side_set(w,t,gained,1);
        },WatcherScope::TEAM,0,kMarkId);
    return EffectResult::kOk;
}
EffectResult endBuWu(BattleContext* c,const SoulNodeArgs& a){
    int t=1-a.owner;
    if(gaia_side_int(c,t,gained)){
        gaia_side_set(c,t,gained,0);
        k2547_buwu_gain_side_effect(c,t);
    }
    return EffectResult::kOk;
}
EffectResult order(BattleContext* c,const SoulNodeArgs& a){
    int s=a.owner,t=1-s;
    if(attacking(c,s)){
        auto& w=c->ws;
        w.speed_ignore_points[t]+=w.getTempAbilityValue(t,NumericalPropertyIndex::SPEED)-
                                  w.getTempAbilityValue(t,NumericalPropertyIndex::SPEED,true);
    }
    return EffectResult::kOk;
}
EffectResult k2547_round_end_settle(BattleContext* c,const SoulNodeArgs& a){
    int s=a.owner;
    k2547_heal_window_beat(c,s);
    for(int i:{0,1})if(c->skill_use_seq[i]>c->ws.skill_use_seq_round_start[i]&&
                      c->ws.skill_type_view[i]!=int(SkillType::Attribute)){
        gaia_side_set(c,s,k2547RecordBase,c->ws.round_taken_attack_damage[0]+c->ws.round_taken_attack_damage[1]);
        gaia_pet_set(c,s,recordRound,c->roundCount+2);
        return EffectResult::kOk;
    }
    gaia_side_set(c,s,k2547RecordBase,0);
    gaia_pet_set(c,s,recordRound,0);
    return EffectResult::kOk;
}
EffectResult k2547_arm(BattleContext* ctx,const SoulNodeArgs& a){
    int owner=a.owner;
    if(!onstage_has_soul_mark(ctx,owner,kMarkId))return EffectResult::kOk;
    if(ctx->plugin_storage.emplace(k2547RiderWiredBase+owner,1).second){
        ctx->event_center_.register_watcher(EventType::EVENT_SKILL_USED,owner,ctx->roundCount,0,false,
            [owner](BattleContext* c,const BattleEvent& e){
                if(e.actor!=owner||e.used_attribute||!onstage_has_soul_mark(c,owner,kMarkId))return;
                int t=1-owner;
                c->ws.boost_pierced[t]=true;
                bool up=false;
                for(int i=0;i<6;++i)up|=c->ability_levels[t][i]>0;
                if(!up)next_rounds_effect(c,State::BATTLE_FIRST_MOVE_RIGHT,owner,kMarkId,1,{owner,2},k2547_preempt_tick);
                if(gaia_pet_int(c,owner,recordRound)==c->roundCount+1&&gaia_side_int(c,owner,k2547RecordBase)<200)
                    c->ws.damage_add_pct[owner]+=100;
            },WatcherScope::TEAM,0,kMarkId);
        ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED,owner,ctx->roundCount,0,false,
            [owner](BattleContext* c,const BattleEvent& e){
                if(e.actor!=owner||!onstage_has_soul_mark(c,owner,kMarkId)||
                   gaia_pet_int(c,owner,recordRound)!=c->roundCount+1)return;
                int n=gaia_side_int(c,owner,k2547RecordBase)/2;
                if(n>0)g_core->deal_pink_damage(c,1-owner,n,DamageKind::PERCENT_VALUE,owner);
            },WatcherScope::TEAM,0,kMarkId);
    }
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.on_stage_storage.find(k2547BlockEpochKey);
    if (it == pet.on_stage_storage.end()) {
        it = pet.on_stage_storage.emplace(k2547BlockEpochKey, int{-1}).first;
    }
    if (int* epoch = std::any_cast<int>(&it->second)) {
        if (*epoch == ctx->pipeline_valid_id[owner]) {
            return EffectResult::kOk;    
        }
        *epoch = ctx->pipeline_valid_id[owner];
    }
    const int self = owner;
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self](BattleContext* c, int bucket_owner) {
            if (!c) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, self, kMarkId)) {
                return;
            }
             
            if (gaia_sheng_active(c, self) && gaia_side_has_wudao(c, 1 - self)) {
                gaia_pet_set(c,self,kGaiaShengKey,0);
                d.base = 0;
                d.afterAdd = 0;
                d.afterMul = 0;
                d.final = 0;
                d.addPct = 0;
                d.mulCoef = 0.0;
                 
            }
        });
    return EffectResult::kOk;
}

 }  
SOUL_PROGRAM(kMarkId,{
    SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE,&roster,false,true,SoulScope::ROSTER,true),
    SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE,&k2547_arm,false,true,SoulScope::STAGE,true),
    SOUL_NODE(State::BATTLE_ROUND_START,&k2547_round_start,false,false,SoulScope::STAGE,true),
    SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT,&order,false,false,SoulScope::STAGE,true),
    SOUL_NODE(State::BATTLE_ROUND_END,&k2547_round_end_settle,false,false,SoulScope::STAGE,true),
    SOUL_NODE(State::BATTLE_OLD_ROUND_END_2,&endBuWu,false,false,SoulScope::ROSTER,true)})
