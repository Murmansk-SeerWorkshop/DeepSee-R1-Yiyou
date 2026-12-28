 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1105PanelBase = 991105100;    
constexpr int k1105PinkBase = 991105200;     
constexpr int k1105PctBase = 991105300;      

void j294_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
void j294_on_skill_used(BattleContext* c, const BattleEvent& ev, int owner, int pct,
                        int start, int expire) {
    if (!c || c->roundCount < start || c->roundCount >= expire) {
        return;    
    }
    if (ev.actor != owner || ev.used_attribute || ev.target < 0 || ev.target > 1) {
        return;    
    }
    if (!g_core || !g_core->deal_pink_damage) {
        return;
    }
     
    const int pa = c->ws.getTempAbilityValue(owner, NumericalPropertyIndex::PHYSICAL_ATTACK);
    const int sa = c->ws.getTempAbilityValue(owner, NumericalPropertyIndex::SPECIAL_ATTACK);
    const int panel = std::max(pa, sa);
     
    const int pink = panel * pct / 100;
    j294_set_storage(c, k1105PanelBase + owner, panel);
    j294_set_storage(c, k1105PinkBase + owner, pink);
    j294_set_storage(c, k1105PctBase + owner, pct);
    if (pink > 0) {
        (void)g_core->deal_pink_damage(c, ev.target, pink, DamageKind::PERCENT_VALUE, owner);
    }
}

}   

 
 
EffectResult effect_1105_attack_panel_pink_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1105, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1105, args,
                     "1105 布局=[owner,target,回合,pct]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1105, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(rounds > 0 && pct >= 0, 1105, args, "需要 回合>0 且 pct≥0");
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
     
    const int duration = (start - ctx->roundCount) + rounds;
    const int epoch=ctx->round_effect_valid_id[owner];
    auto& serial=ctx->getPet(owner).on_stage_storage[66110501];
    const int version=any_int_or(serial)+1;
    serial=version;
    ctx->rule_center_.grant_carrier(owner,1105,rounds,start,EffectScope::ON_STAGE,epoch);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount, duration,  false,
        [owner, pct, start, expire, epoch, version](BattleContext* c, const BattleEvent& ev) {
            if(c->round_effect_valid_id[owner]!=epoch ||
               any_int_or(c->getPet(owner).on_stage_storage[66110501])!=version)return;
            j294_on_skill_used(c, ev, owner, pct, start, expire);
        },
        WatcherScope::ON_STAGE,ctx->watcher_valid_id[owner],1105,BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

SKILL_EFFECT(1105, effect_1105_attack_panel_pink_window)
