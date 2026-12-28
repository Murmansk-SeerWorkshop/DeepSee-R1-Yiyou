 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

namespace {

 
constexpr int k131GenderAudit   = 101310001;
constexpr int k563ArmAudit      = 105630001;
constexpr int k563TriggerAudit  = 105630002;
constexpr int k563ApplyAudit    = 105630003;
constexpr int k1311ArmAudit     = 1013110001;
constexpr int k1311TriggerAudit = 1013110002;
constexpr int k2022GateAudit    = 1020220001;
constexpr int k2340MineAudit    = 1023400001;
constexpr int k2340LandAudit    = 1023400002;
constexpr int k2371ApplyAudit   = 1023710001;
constexpr int k2371ImmuneAudit  = 1023710002;
constexpr int k2376ModeAudit    = 1023760001;

 
constexpr int kLyricCountBase = 4697000;    

 
inline bool k419_anomaly_landed(ApplyAnomalyResult r) {
    switch (r) {
        case ApplyAnomalyResult::SUCCESS:
        case ApplyAnomalyResult::REPLACED_EXISTING:
        case ApplyAnomalyResult::DURATION_EXTENDED:
        case ApplyAnomalyResult::CONVERTED:
            return true;
        default:
            return false;
    }
}

 
inline bool k419_transfer_landed(ApplyAnomalyResult r) {
    switch (r) {
        case ApplyAnomalyResult::SUCCESS:
        case ApplyAnomalyResult::REPLACED_EXISTING:
        case ApplyAnomalyResult::DURATION_EXTENDED:
            return true;
        default:
            return false;
    }
}

 
inline ApplyAnomalyResult k419_checked_apply(BattleContext* ctx, int target, int anomaly,
                                             int actor, int chance) {
    return g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                         actor, chance, ChanceSource::Skill);
}

 
 
EffectResult effect_131_gender_cond_damage_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 131, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 131, args,
                     "131 布局=[owner,target,性别码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int gender_code = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     131, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(gender_code == 1 || gender_code == 2, 131, args,
                     "性别码 " + std::to_string(gender_code) + " 越界（官方码 1=雄 / 2=雌；"
                     "BWIKI 效果:130/129/131 三页互证，J336 勘误）");
     
    const Gender want = (gender_code == 1) ? Gender::MALE : Gender::FEMALE;
     
    const bool matched = ctx->getPet(target).gender == want;
    ctx->plugin_storage[k131GenderAudit] = matched ? 1 : 0;
    if (!matched) {
        return EffectResult::kOk;    
    }
     
    ctx->grant_immunity(owner, ImmunityType::DAMAGE, coverage_all(),  0,
                         1,  131,
                         false, EffectScope::ON_STAGE,
                         0,  131);
    return EffectResult::kOk;
}

 
EffectResult effect_563_special_damage_burn_watch(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 563, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 563, args,
                     "563 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     563, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(rounds > 0, 563, args, "需要 回合>0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k563ArmAudit] = rounds;
    ctx->plugin_storage[k563TriggerAudit] = 0;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount, rounds,  false,
        [owner, opp](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != opp) {
                return;    
            }
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;    
            }
            if (c->ws.skill_type_view[ev.actor] != static_cast<int>(SkillType::Special)) {
                return;    
            }
            const auto it = c->plugin_storage.find(k563TriggerAudit);
            c->plugin_storage[k563TriggerAudit] =
                (it == c->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
            const ApplyAnomalyResult r =
                k419_checked_apply(c, opp, static_cast<int>(AbnormalStatusId::Burn), owner,
                                    100);
            c->plugin_storage[k563ApplyAudit] = static_cast<int>(r);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult effect_1311_opp_attr_all_down_watch(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1311, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1311, args,
                     "1311 布局=[owner,target,回合,降幅]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int down = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     1311, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(rounds > 0 && down > 0, 1311, args, "需要 回合/降幅>0");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1311ArmAudit] = rounds;
    ctx->plugin_storage[k1311TriggerAudit] = 0;
     
    auto fn=[owner, opp, down](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp || !ev.used_attribute) {
                return;    
            }
            const auto it = c->plugin_storage.find(k1311TriggerAudit);
            c->plugin_storage[k1311TriggerAudit] =
                (it == c->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
             
            for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
                (void)g_core->stat_drop(c, opp, slot, down, owner);
            }
        };
    limited_skill::during(ctx,owner,1311,EventType::EVENT_SKILL_USED,rounds,fn);
    return EffectResult::kOk;
}

 
EffectResult effect_2022_cond_attr_hit_invalid(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2022, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2022, args,
                     "2022 布局=[owner,target,状态码,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int status = args.int_args[2];
    const int rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     2022, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(status), 2022, args, "{0} 须为合法异常码");
    EFFECT_ARG_GUARD(rounds > 0, 2022, args, "需要 回合>0");
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
     
    const bool in_state = g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, target, status);
    ctx->plugin_storage[k2022GateAudit] = in_state ? 1 : 0;
    if (!in_state) {
        return EffectResult::kOk;    
    }
     
     
    (void)g_core->seal_skill(ctx, owner, target,  2022,
                              true,  false,  0,
                              rounds,  true,
                              -1, EffectScope::ON_STAGE,
                              true,  100,
                              false);
    return EffectResult::kOk;
}

 
EffectResult effect_2340_transfer_own_anomalies(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2340, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2340, args,
                     "2340 布局=[owner,target]（零参载体，引擎注入双方）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     2340, args, "需要 owner/target ∈ {0,1} 且不同侧");
    if (!g_core || !g_core->has_active_anomaly || !g_core->dispel_active_anomalies
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    std::vector<int> mine;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, owner, id)) {
            mine.push_back(id);
        }
    }
    ctx->plugin_storage[k2340MineAudit] = static_cast<int>(mine.size());
    if (mine.empty()) {
        return EffectResult::kOk;    
    }
    g_core->dispel_active_anomalies(ctx, owner);
    int landed = 0;
    for (const int id : mine) {
        const ApplyAnomalyResult r = k419_checked_apply(ctx, opp, id, owner,  100);
        if (k419_transfer_landed(r)) {
            ++landed;
        }
    }
    ctx->plugin_storage[k2340LandAudit] = landed;
    return EffectResult::kOk;
}

 
EffectResult effect_2371_self_anomaly_attack_immune(BattleContext* ctx,
                                                    const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2371, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2371, args,
                     "2371 布局=[owner,target,概率,异常码,次数]");
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    const int counts = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2371, args, "需要 owner∈{0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(status), 2371, args, "{1} 须为合法异常码");
    EFFECT_ARG_GUARD(chance > 0 && chance <= 100 && counts > 0, 2371, args,
                     "需要 概率∈(0,100] 且 次数>0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    const ApplyAnomalyResult r =
        k419_checked_apply(ctx, owner, status, owner, chance);
    ctx->plugin_storage[k2371ApplyAudit] = static_cast<int>(r);
    if (!k419_anomaly_landed(r)) {
        return EffectResult::kOk;    
    }
     
     
    g_core->seal_skill(ctx, owner, 1 - owner, 2371, false, true, counts, 0,
                       true, -1, EffectScope::ON_STAGE, false, 100, false);
    ctx->plugin_storage[k2371ImmuneAudit] = counts;
    return EffectResult::kOk;
}

 
EffectResult effect_2376_all_stats_lyric_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2376, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2376, args,
                     "2376 布局=[owner,target]（零参载体，引擎注入双方）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2376, args, "需要 owner∈{0,1}");
     
    const auto it = ctx->plugin_storage.find(kLyricCountBase + owner);
    const int songs = it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
    const int delta = songs > 0 ? 1 : 2;
    ctx->plugin_storage[k2376ModeAudit] = songs > 0 ? 1 : 2;
    all_stats_up(ctx, owner, delta);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(131, effect_131_gender_cond_damage_immune)
SKILL_EFFECT(563, effect_563_special_damage_burn_watch)
SKILL_EFFECT(1311, effect_1311_opp_attr_all_down_watch)
SKILL_EFFECT(2022, effect_2022_cond_attr_hit_invalid)
SKILL_EFFECT(2340, effect_2340_transfer_own_anomalies)
SKILL_EFFECT(2371, effect_2371_self_anomaly_attack_immune)
SKILL_EFFECT(2376, effect_2376_all_stats_lyric_double)
