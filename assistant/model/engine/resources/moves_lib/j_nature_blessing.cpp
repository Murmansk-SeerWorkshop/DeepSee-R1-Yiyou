 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "limited_skill.h"

#include <utils/sbs_rand.h>

namespace {

 
constexpr int k1296AuditBase = 1012960000;

inline int key1296(int owner, int slot) {
    return k1296AuditBase + owner * 16 + slot;
}

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
 
constexpr int kBandW1 = 50;    
constexpr int kBandW2 = 30;    
constexpr int kBandAmount[3] = {200, 300, 400};

int band_of(int r) {
    if (r < kBandW1) {
        return 0;
    }
    return (r < kBandW1 + kBandW2) ? 1 : 2;
}

}   

 
 
 
 
 
 
 
EffectResult effect_1296_nature_blessing_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || chance < 0 || chance > 100) {
        return EffectResult::kOk;
    }

     
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    const int end = start + rounds;
    set_storage_int_local(ctx, key1296(owner, 0), start);
    set_storage_int_local(ctx, key1296(owner, 1), end);
    set_storage_int_local(ctx, key1296(owner, 2), chance);    
    set_storage_int_local(ctx, key1296(owner, 14), kBandW1);
    set_storage_int_local(ctx, key1296(owner, 15), kBandW2);

     
    set_storage_int_local(ctx, key1296(owner, 3), 1);
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 1296, rounds, {owner},
        [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    const int epoch = ctx->round_effect_valid_id[owner];
     
    for (auto type : limited_skill::kAttackedEvents) {
        limited_skill::cancel(ctx, owner, 1296, type);
        ctx->event_center_.register_watcher(type, owner, ctx->roundCount, 0, false,
            [owner, epoch](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.target != owner || !g_core || !g_core->heal_amount) {
                    return;
                }
                 
                if (ev.actor < 0 || ev.actor > 1 || ev.actor == owner) {
                    return;
                }
                 
                const int start2 = storage_int_local(c, key1296(owner, 0), -1);
                const int end2 = storage_int_local(c, key1296(owner, 1), -1);
                if (epoch != c->round_effect_valid_id[owner] && c->roundCount < end2) return;
                set_storage_int_local(c, key1296(owner, 11), c->roundCount + 1);
                if (end2 < 0) {
                    return;    
                }
                if (c->roundCount < start2) {
                    set_storage_int_local(c, key1296(owner, 10), 1);    
                    return;
                }
                if (c->roundCount >= end2) {
                    set_storage_int_local(c, key1296(owner, 10), 2);    
                    return;
                }
                 
                if (!limited_skill::attacked(c, ev, owner, 1296)) {
                    if (ev.type == EventType::EVENT_TAKE_DAMAGE) {
                        set_storage_int_local(c, key1296(owner, 10), 3);    
                    }
                    return;
                }
                set_storage_int_local(c, key1296(owner, 10), 0);    
                const int qualified = storage_int_local(c, key1296(owner, 4), 0) + 1;
                set_storage_int_local(c, key1296(owner, 4), qualified);

                 
                const int p = storage_int_local(c, key1296(owner, 2), 0);
                bool gate_pass = false;
                if (p <= 0) {
                    set_storage_int_local(c, key1296(owner, 13), -1);
                } else if (p >= 100) {
                    gate_pass = true;
                    set_storage_int_local(c, key1296(owner, 13), -1);
                } else {
                    const int r = choose_skill_range(*c, 1296, 0, owner, owner, 0, 99);
                    set_storage_int_local(c, key1296(owner, 13), r);
                    gate_pass = r < p;
                }
                if (!gate_pass) {
                     
                    set_storage_int_local(c, key1296(owner, 7), -1);
                    set_storage_int_local(c, key1296(owner, 8), 0);
                    set_storage_int_local(c, key1296(owner, 9), 0);
                    set_storage_int_local(c, key1296(owner, 10), 6);
                    return;
                }
                const int gates = storage_int_local(c, key1296(owner, 5), 0) + 1;
                set_storage_int_local(c, key1296(owner, 5), gates);
                const int attempts = storage_int_local(c, key1296(owner, 12), 0) + 1;
                set_storage_int_local(c, key1296(owner, 12), attempts);

                 
                const int r2 = choose_skill_range(*c, 1296, 1, owner, owner, 0, 99);
                const int band = band_of(r2);
                const int nominal = kBandAmount[band];
                set_storage_int_local(c, key1296(owner, 6), r2);
                set_storage_int_local(c, key1296(owner, 7), band);
                set_storage_int_local(c, key1296(owner, 8), nominal);

                 
                 
                if (c->getPet(owner).hp <= 0) {
                    set_storage_int_local(c, key1296(owner, 9), 0);
                    return;
                }
                (void)g_core->heal_amount(c, owner, nominal);
                 
                 
                set_storage_int_local(c, key1296(owner, 9), c->ws.last_heal_amount[owner]);
            }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 1296, BattleCallbackCopy::Audited);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1296, effect_1296_nature_blessing_window);
