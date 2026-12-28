 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "../entry_window.h"
#include "common.h"
#include "../ade_d43d5761_songs.h"
#include "ade_fa7053b3_water.h"
#include <fsm/battleFsm.h>

#include "../gaia_wudao_runtime.h"    
#include "../meiheweite_bao_runtime.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 2456;

 
 
constexpr int kLyricCountBase = 4697000;   
constexpr int kLyricKindBase = 4697010;    
constexpr int kLyricMaxTotal = 4;          

 
constexpr int kZhaoxiAudit      = 1024560001;
constexpr int kJuansongAudit    = 1024560002;
constexpr int kChiyaoRedAudit   = 1024560003;
constexpr int kGainRoundKey     = 1024560004;
constexpr int kOwnSkillIdKey    = 1024560005;
constexpr int kOwnSkillRoundKey = 1024560006;
constexpr int kFoeSkillRoundKey = 1024560007;
constexpr int kNarrPendingKey   = 1024560008;
constexpr int kZansongAudit     = 1024560009;
constexpr int kHuangetAudit     = 1024560010;
constexpr int kWiredKey         = 1024560011;    
constexpr int kNarrApplyAudit   = 1024560012;
constexpr int kYaolanAudit      = 1024560013;
 
constexpr int kYongmuAudit      = 1024560014;    
constexpr int kZhaoxiBaoAudit   = 1024560015;    
constexpr int kYuhuiBaoAudit    = 1024560016;    
constexpr int kZhaoxiVerseKey   = 1024560017;    
constexpr int kZhaoxiEmptyKey   = 1024560018;    
 
constexpr int kFullPpGrant      = 99;

 
constexpr int kChiyaoRedPerSong = 15;
constexpr int kChiyaoRedCap     = 60;

 
inline int k421_read(BattleContext* ctx, int key, int fallback) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return fallback;
    }
    return any_int_or(it->second, fallback);
}

inline void k421_write(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

inline int k421_song_copies(BattleContext* ctx, int owner, int kind) {
    return k421_read(ctx, kLyricKindBase + owner * 10 + kind, 0);
}

inline int k421_total(BattleContext* ctx, int owner) {
    return k421_read(ctx, kLyricCountBase + owner, 0);
}

 
inline bool k421_gain_lyric(BattleContext* ctx, int owner, int kind, int audit_base) {
    if (kind < 0 || kind > 3) {
        return false;
    }
    if (k421_total(ctx, owner) >= kLyricMaxTotal) {
        return false;
    }
    k421_write(ctx, kLyricCountBase + owner, k421_total(ctx, owner) + 1);
    k421_write(ctx, kLyricKindBase + owner * 10 + kind, k421_song_copies(ctx, owner, kind) + 1);
    k421_write(ctx, songs09::key(kGainRoundKey,owner), ctx->roundCount);
    k421_write(ctx, songs09::key(audit_base,owner), k421_read(ctx, songs09::key(audit_base,owner), 0) + 1);
    return true;
}

 
inline void k421_clear_lyrics(BattleContext* ctx, int owner) {
    ctx->plugin_storage.erase(kLyricCountBase + owner);
    for (int kind = 0; kind <= 3; ++kind) {
        ctx->plugin_storage.erase(kLyricKindBase + owner * 10 + kind);
    }
}

 
 
 
inline int k421_lyric_kind_of_skill(const ElfPet& pet, int skill_id) {
    if (skill_id < 0) {
        return -1;
    }
    for (const Skills& s : pet.skills) {
        if (s.id != skill_id) {
            continue;
        }
        for (const auto& rec : s.rawEffectRecords) {
            if (rec.effect_id >= 2372 && rec.effect_id <= 2375) {
                return rec.effect_id - 2372;
            }
        }
        return -1;
    }
    return -1;
}

 
 
inline bool k421_foe_has_anomaly(BattleContext* ctx, int owner) {
    const int foe = 1 - owner;
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, foe, id)) {
            return true;
        }
    }
    return false;
}

 
inline bool k421_foe_has_boost(BattleContext* ctx, int owner) {
    for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
        if (ctx->ability_levels[1 - owner][slot] > 0) {
            return true;
        }
    }
    return false;
}

 
 
inline void k421_all_stats_up(BattleContext* ctx, int owner, int delta) {
    if (!ctx || delta == 0 || !g_core || !g_core->stat_change) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        g_core->stat_change(ctx, owner, i, delta);
    }
}

 
 
 
 
 
 
 
 
 
 
inline void k421_bao_refresh_suppression(BattleContext* ctx) {
    if (!ctx) {
        return;
    }
    for (int side = 0; side < 2; ++side) {
        const int slot = ctx->on_stage[side];
        const bool arm = slot >= 0 && slot < 6 && meiheweite_bao::has_bao(ctx, side, slot);
        ctx->set_defeat_effects_suppressed(side, arm);
    }
}

 
 
 
inline int k421_yongmu_host_slot(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return -1;
    }
    for (int slot = 0; slot < 6; ++slot) {
        const ElfPet& pet = ctx->seerRobot[owner].elfPets[slot];
        if (pet.id == meiheweite_bao::kMeiheweitePetId && !ctx->is_vanished(owner, slot)) {
            return slot;
        }
    }
    return -1;
}

inline bool k421_yongmu_host_in_party(BattleContext* ctx, int owner) {
    return k421_yongmu_host_slot(ctx, owner) >= 0;
}

 
 
 
 
 
 
void k421_fire_lyrics(BattleContext* ctx, int owner, int kind) {
    if (!ctx || owner < 0 || owner > 1 || !g_core || k421_song_copies(ctx, owner, kind) <= 0
        || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return;
    }
    const int foe = 1 - owner;
    const ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return;
    }
    const bool met = kind == 0 ? k421_foe_has_anomaly(ctx, owner)
        : kind == 1 ? ctx->getPet(foe).hp > 0 && self.hp < ctx->getPet(foe).hp
        : kind == 2 ? k421_foe_has_boost(ctx, owner)
                    : ctx->has_round_effects(foe);
    if (!met) {
        return;
    }
    if (const int n = k421_song_copies(ctx, owner, 0)) {
        k421_all_stats_up(ctx, owner, n);
        k421_write(ctx, songs09::key(kZansongAudit,owner), n);
    }
    if (const int n = k421_song_copies(ctx, owner, 1)) {
        (void)g_core->pp_restore(ctx, owner, n,  false);
        k421_write(ctx, songs09::key(kHuangetAudit,owner), n);
    }
    if (const int n = k421_song_copies(ctx, owner, 2)) {
         
         
        Effect effect(2374, 0, foe, 2,
            EffectArgs({foe, n, ctx->watcher_valid_id[foe], ctx->roundCount + 1, owner}),
            [](BattleContext* c, const EffectArgs& a) {
                const int* v = a.int_args;
                if (c->roundCount == v[3] && c->watcher_valid_id[v[0]] == v[2]) {
                    c->ws.preemptive_level[v[0]] -= v[1];
                    k421_write(c, songs09::key(kNarrApplyAudit,v[4]), -v[1]);
                }
                return EffectResult::kOk;
            });
        auto node = std::make_unique<ContinuousEffect>(
            effect, State::BATTLE_FIRST_MOVE_RIGHT, foe, 2, ctx->roundCount);
        node->source_id_ = kMarkId;
        node->scope_ = EffectScope::TEAM;
        ctx->register_soulmark_effect(State::BATTLE_FIRST_MOVE_RIGHT, foe, std::move(node));
        k421_write(ctx, songs09::key(kNarrPendingKey,owner), ctx->roundCount);
    }
    if (const int n = k421_song_copies(ctx, owner, 3)) {
        const int amount = resolve_pet_max_hp(self) / 6 * n;
        if (amount > 0) {
            (void)g_core->heal_amount(ctx, owner, amount);
            k421_write(ctx, songs09::key(kYaolanAudit,owner), amount);
        }
    }
}

 
void k421_2456_exit(BattleContext*, int, int);
 
 
EffectResult k421_yuhui_ward(BattleContext* c,const EffectArgs& a) {
    int s=a.int_args[0], old=c->prev_on_stage_slot[s], foe=1-s;
    if(c->currentState==State::CHOOSE_AFTER_DEATH && old>=0 && old<6 &&
       c->seerRobot[s].elfPets[old].id==meiheweite_bao::kMeiheweitePetId &&
       meiheweite_bao::has_bao(c,foe,c->on_stage[foe])){
        entry_window::immune(c,s,ImmunityType::ANOMALY,1,kMarkId,false,kMarkId,0,-1,
                             ImmunityTier::Modern,EffectScope::TEAM);
        c->rule_center_.grant_reflect(s,-1,kMarkId,s,1,EffectScope::TEAM,0,c->roundCount);
        k421_write(c,songs09::key(kYuhuiBaoAudit,s),c->roundCount);
    }
    return EffectResult::kOk;
}
 
void k421_zhaoxi_entry(BattleContext* c, int owner) {
    const int foe = 1 - owner;
    const ElfPet& self = c->getPet(owner);
    if (self.hp <= 0 || !onstage_has_soul_mark(c, owner, kMarkId)
        || !meiheweite_bao::has_bao(c, foe, c->on_stage[foe])) {
        return;
    }
    if (self.skills[0].id > 0 && self.skills[0].pp == 0) {
        k421_write(c, songs09::key(kZhaoxiEmptyKey,owner), c->roundCount);
    }
    (void)g_core->heal_amount(c, owner, resolve_pet_max_hp(self));
    (void)g_core->pp_restore(c, owner, kFullPpGrant,  false);
     
    entry_window::immune(c,owner,ImmunityType::ANOMALY,1,kMarkId,false,kMarkId);
    c->rule_center_.grant_reflect(owner, -1, kMarkId, owner, 1, EffectScope::ON_STAGE, 0, c->roundCount);
    k421_write(c, songs09::key(kZhaoxiBaoAudit,owner), c->roundCount);
}
EffectResult k421_2456_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
     
    if (ctx->currentState == State::CHOOSE_AFTER_DEATH && ctx->on_stage[owner] == a.host_slot)
        k421_zhaoxi_entry(ctx,owner);
    if (ctx->plugin_storage.count(songs09::key(kWiredKey,owner))) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(songs09::key(kWiredKey,owner), 1);
    entry_window::handoff(ctx,owner,kMarkId,k421_yuhui_ward,false);

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SWAP, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner) {
                return;
            }
             
             
            if (!onstage_has_soul_mark(c, owner, kMarkId)
                || k421_read(c, songs09::key(kZhaoxiEmptyKey,owner), -1) == c->roundCount) {
                return;
            }
            const ElfPet& self = c->getPet(owner);
            if (self.skills[0].pp != 0) {
                c->rewrite_round_choice(owner,int(BattleFsm::ActionType::SELECT_SKILL),0);
                k421_write(c, songs09::key(kZhaoxiVerseKey,owner),
                           k421_lyric_kind_of_skill(self, self.skills[0].id));
            }
        },
        WatcherScope::TEAM);

     
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;    
            }
            if (ev.actor == owner) {
                k421_write(c, songs09::key(kOwnSkillIdKey,owner), ev.skill_id);
                k421_write(c, songs09::key(kOwnSkillRoundKey,owner), c->roundCount);
            } else if (ev.actor == 1 - owner) {
                k421_write(c, songs09::key(kFoeSkillRoundKey,owner), c->roundCount);
            }
        },
        WatcherScope::TEAM);

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.actor != 1 - owner) {
                return;
            }
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;    
            }
            k421_fire_lyrics(c, owner, 2);
        },
        WatcherScope::TEAM);

     
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_BREAK, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return;
            }
            k421_fire_lyrics(c, owner, 3);
        },
        WatcherScope::TEAM);

     
     
     
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_ATTACH_LOW_CHANCE, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor < 0 || ev.actor > 1 || ev.actor == owner) {
                return;    
            }
            if (ev.chance_source == static_cast<int>(ChanceSource::Trait)) {
                return;    
            }
            if (!k421_yongmu_host_in_party(c, owner)) {
                return;    
            }
             
             
             
             
             
             
             
            const int yongmu_host_slot = k421_yongmu_host_slot(c, owner);
            if (yongmu_host_slot >= 0 && yongmu_host_slot != c->on_stage[owner]
                && (c->block_offstage_to_onstage || ade_fa7053b3_water_blocks(c, owner, ev.actor) || gaia_bench_target_locked(c, ev.actor))) {
                return;    
            }
            const int target_slot = c->on_stage[ev.actor];
            if (target_slot < 0 || target_slot >= 6) {
                return;
            }
            (void)meiheweite_bao::attach_bao(c, ev.actor, target_slot);
            k421_write(c, songs09::key(kYongmuAudit,owner), k421_read(c, songs09::key(kYongmuAudit,owner), 0) + 1);
            k421_bao_refresh_suppression(c);    
        },
        WatcherScope::TEAM);

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
             
            int old=c->prev_on_stage_slot[owner];
            if(ev.actor==owner && old>=0 && old<6 &&
               c->seerRobot[owner].elfPets[old].id==meiheweite_bao::kMeiheweitePetId)
                k421_2456_exit(c,owner,ev.switch_cause==int(SwitchCause::DEATH)?0:1);
            if(ev.actor==owner && ev.switch_cause!=int(SwitchCause::DEATH))k421_zhaoxi_entry(c,owner);
             
            const int left=c->prev_on_stage_slot[ev.actor];
            if(left!=c->on_stage[ev.actor])meiheweite_bao::clear_bao(c,ev.actor,left);
            k421_bao_refresh_suppression(c);
        },
        WatcherScope::TEAM);

     
     
     
     
     
     
     
    const auto k421_bao_death_clear = [](BattleContext* c, const BattleEvent& ev) {
        if (!c || ev.target < 0 || ev.target > 1 || ev.slot < 0 || ev.slot >= 6) {
            return;
        }
        if (meiheweite_bao::has_bao(c, ev.target, ev.slot)) {
            meiheweite_bao::clear_bao(c, ev.target, ev.slot);
            if(ev.type==EventType::EVENT_DEATH)g_core->vanish_spirit(c,ev.target,ev.slot,1-ev.target);
        }
    };
    ctx->event_center_.register_watcher(EventType::EVENT_DEATH, owner, ctx->roundCount,
                                         0,  false,
                                        k421_bao_death_clear, WatcherScope::TEAM);
    ctx->event_center_.register_watcher(EventType::EVENT_VANISH, owner, ctx->roundCount,
                                         0,  false,
                                        k421_bao_death_clear, WatcherScope::TEAM);

     
    ctx->register_damage_effect(DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (bucket_owner == owner && d.defenderId == owner && d.isRed
                && onstage_has_soul_mark(c, owner, kMarkId)) {
                d.reduce_general(k421_read(c, songs09::key(kChiyaoRedAudit,owner), 0));
            }
        }, EffectScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k421_2456_shared_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    k421_bao_refresh_suppression(ctx);    
    k421_fire_lyrics(ctx, a.owner, 1);
    return EffectResult::kOk;
}

 
 
EffectResult k421_2372_zansong(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (k421_read(ctx, songs09::key(kOwnSkillRoundKey,owner), -1) == ctx->roundCount) {
        k421_fire_lyrics(ctx, owner, 0);
    }
    return EffectResult::kOk;
}

 
EffectResult k421_2456_juansong(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
     
    const auto due = ctx->plugin_storage.find(songs09::key(kZhaoxiVerseKey,owner));
    if (due != ctx->plugin_storage.end()) {
        const int kind = any_int_or(due->second, -1);
        ctx->plugin_storage.erase(due);
        (void)k421_gain_lyric(ctx, owner, kind, kZhaoxiAudit);
        return EffectResult::kOk;
    }
    if (k421_read(ctx, songs09::key(kOwnSkillRoundKey,owner), -1) != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    if (k421_read(ctx, songs09::key(kGainRoundKey,owner), -1) == ctx->roundCount) {
        return EffectResult::kOk;    
    }
    if (k421_read(ctx, songs09::key(kFoeSkillRoundKey,owner), -1) == ctx->roundCount) {
        return EffectResult::kOk;    
    }
    const int skill_id = k421_read(ctx, songs09::key(kOwnSkillIdKey,owner), -1);
    auto& rec=songs09::runtime09(ctx,owner);
    const int kind=rec.round==ctx->roundCount?rec.verse:k421_lyric_kind_of_skill(ctx->getPet(owner),skill_id);
    (void)k421_gain_lyric(ctx, owner, kind, kJuansongAudit);
    return EffectResult::kOk;
}

 
 
 
EffectResult k421_2456_chiyao_clear(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (k421_total(ctx, owner) < kLyricMaxTotal) {
        return EffectResult::kOk;
    }
    ctx->declare_extra_action(owner);
    return EffectResult::kOk;
}
EffectResult song_start09(BattleContext* c,const SoulNodeArgs& a){
    k421_write(c,songs09::key(kChiyaoRedAudit,a.owner),std::min(kChiyaoRedCap,k421_total(c,a.owner)*kChiyaoRedPerSong));
    return EffectResult::kOk;
}
EffectResult concert09(BattleContext* c,const SoulNodeArgs& a){
    int s=a.owner,t=1-s,n=k421_total(c,s),distinct=0;
    if(n<kLyricMaxTotal)return EffectResult::kOk;
    for(int i=0;i<4;i++) distinct+=k421_song_copies(c,s,i)>0;
    k421_clear_lyrics(c,s);
    int elem[2]={130,0};
    for(int i=0;i<distinct;i++)g_core->deal_attribute_damage(c,t,50,elem,s);
    for(int i=0;i<6;i++){
        auto& p=c->seerRobot[s].elfPets[i];
        if(i!=c->on_stage[s] && p.hp>0)p.hp=std::min(resolve_pet_max_hp(p),p.hp+50*(n-distinct));
    }
    if(meiheweite_bao::has_bao(c,t,c->on_stage[t])){
        auto& me=c->getPet(s);
        songs09::add(c,s,k421_lyric_kind_of_skill(me,me.skills[3].id));
    }else{
        meiheweite_bao::attach_bao(c,t,c->on_stage[t]);
        k421_bao_refresh_suppression(c);
    }
    return EffectResult::kOk;
}

void k421_2456_exit(BattleContext* ctx, int owner, int rounds) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    k421_clear_lyrics(ctx, owner);
    ctx->plugin_storage.erase(songs09::key(kGainRoundKey,owner));
    ctx->plugin_storage.erase(songs09::key(kOwnSkillIdKey,owner));
    ctx->plugin_storage.erase(songs09::key(kOwnSkillRoundKey,owner));
    ctx->plugin_storage.erase(songs09::key(kFoeSkillRoundKey,owner));
    ctx->plugin_storage.erase(songs09::key(kZhaoxiVerseKey,owner));
    ctx->plugin_storage.erase(songs09::key(kNarrPendingKey,owner));
    ctx->plugin_storage.erase(songs09::key(kChiyaoRedAudit,owner));
    ctx->plugin_storage.erase(songs09::key(kZansongAudit,owner));
    ctx->plugin_storage.erase(songs09::key(kHuangetAudit,owner));
    ctx->plugin_storage.erase(songs09::key(kNarrApplyAudit,owner));
    ctx->plugin_storage.erase(songs09::key(kYaolanAudit,owner));
     
     
     
     
    {
        const int foe = 1 - owner;
        const int foe_slot = ctx->on_stage[foe];
        if (rounds > 0 && foe_slot >= 0 && foe_slot < 6 && meiheweite_bao::has_bao(ctx, foe, foe_slot)) {
            ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                 0,  rounds,
                                 kMarkId,  false,
                                EffectScope::TEAM,  0,
                                 kMarkId, ImmunityTier::Modern);
            ctx->rule_center_.grant_reflect(owner,  -1,
                                             kMarkId,
                                             owner, rounds,
                                            EffectScope::TEAM);
            ctx->plugin_storage[songs09::key(kYuhuiBaoAudit,owner)] = ctx->roundCount;
        }
    }
     
     
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k421_2456_arm,
                         false,  true, SoulScope::ROSTER,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START,&song_start09,false,false,SoulScope::STAGE,true),
              SOUL_NODE(State::BATTLE_FIRST_EXTRA_ACTION,&concert09,false,false,SoulScope::STAGE,true),
              SOUL_NODE(State::BATTLE_SECOND_EXTRA_ACTION,&concert09,false,false,SoulScope::STAGE,true),
              SOUL_NODE(State::BATTLE_FIRST_AFTER_ACTION, &k421_2372_zansong,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_AFTER_ACTION, &k421_2372_zansong,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_AFTER_ACTION_END, &k421_2456_chiyao_clear,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_AFTER_ACTION_END, &k421_2456_chiyao_clear,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k421_2456_shared_round_end,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_OLD_ROUND_END_2, &k421_2456_juansong,
                         false,  false, SoulScope::STAGE,
                         true)});
void k421_2456_hook(BattleContext* c, int owner) { k421_2456_exit(c, owner, 1); }
SOUL_MARK_HOOKS(kMarkId, nullptr, &k421_2456_hook);
