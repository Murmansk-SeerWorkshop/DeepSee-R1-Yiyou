 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/resistance-system.h>

namespace {

constexpr int kSuitShengmang = 476;
constexpr int kNodeInstall = 0;      
constexpr int kNodeRoundStart = 1;   
 
constexpr int kResistCountKey = 476;

 
 
 
void transform_on_stage_resistance(BattleContext* ctx, int owner) {
    ElfPet& pet = on_stage_pet(ctx, owner);
    ResistanceSystem& rs = pet.resistance;

     
    struct Item { bool control; int slot; int id; int pct; };
    Item items[kResistanceSlotCount * 2];
    int n = 0;
    for (int i = 0; i < kResistanceSlotCount; ++i) {
        const auto c = rs.getControlSlot(i);
        if (c.second > 0) {
            items[n++] = Item{true, i, c.first, c.second};
        }
        const auto u = rs.getUncontrolSlot(i);
        if (u.second > 0) {
            items[n++] = Item{false, i, u.first, u.second};
        }
    }
    if (n == 0) {
        return;    
    }
    int max_pct = -1;
    int max_count = 0;
    int max_idx = -1;
    for (int i = 0; i < n; ++i) {
        if (items[i].pct > max_pct) {
            max_pct = items[i].pct;
            max_count = 1;
            max_idx = i;
        } else if (items[i].pct == max_pct) {
            ++max_count;    
        }
    }
    if (max_count != 1) {
        return;    
    }
    for (int i = 0; i < n; ++i) {
        const int target_pct = (i == max_idx) ? 100 : 0;
        if (items[i].pct == target_pct) {
            continue;    
        }
        if (items[i].control) {
            rs.setControlSlot(items[i].slot, items[i].id, target_pct);
        } else {
            rs.setUncontrolSlot(items[i].slot, items[i].id, target_pct);
        }
    }
}

 
EffectResult shengmang_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.hit_rate_mod[owner] = 1.15f;
    transform_on_stage_resistance(ctx, owner);
    return EffectResult::kOk;
}

 
EffectResult shengmang_install(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kSuitShengmang * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[key] = true;

     
    ctx->anomaly_duration_cap[owner] = 2;

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE,
        owner,
        ctx->roundCount,
         0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner) {
                return;    
            }
            transform_on_stage_resistance(wctx, owner);
        },
        WatcherScope::TEAM,
         0
    );

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_RESISTED,
        owner,
        ctx->roundCount,
         0,    
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core) {
                return;
            }
            if (ev.target != owner) {
                return;    
            }
            ElfPet& resister = on_stage_pet(wctx, owner);
            const int count = [&] {
                auto it = resister.on_stage_storage.find(kResistCountKey);
                return it == resister.on_stage_storage.end()
                           ? 0 : any_int_or(it->second);
            }();
            int pct = 30 - 5 * count;
            if (pct <= 0) {
                 
                resister.on_stage_storage[kResistCountKey] = count + 1;
                return;
            }
            resister.on_stage_storage[kResistCountKey] = count + 1;
            const int max_hp = resolve_pet_max_hp(resister);
            if (max_hp <= 0) {
                return;
            }
            g_core->heal_amount(wctx, owner, max_hp * pct / 100);
        },
        WatcherScope::TEAM,
         0
    );
    return EffectResult::kOk;
}

}   

SUIT_PROGRAM(kSuitShengmang,
             SoulMarkNodeRef(State::BATTLE_ROUND_START, &shengmang_install,
                              false,  true),
             SoulMarkNodeRef(State::BATTLE_ROUND_START, &shengmang_round_start))
