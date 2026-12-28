 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <any>
#include <map>

namespace {

constexpr int k883PoolKey = 88300001;    
constexpr int k883ArmedKey = 88300004;   

int storage_int(const BattleContext* ctx, int key) {
    if (!ctx) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}

 
void effect_883_enter_consume(BattleContext* ctx, const BattleEvent& ev, int owner) {
    if (!ctx || ev.actor != 1 - owner || ev.actor < 0 || ev.actor > 1) {
        return;    
    }
    const int pool = storage_int(ctx, k883PoolKey + owner);
    if (pool <= 0 || !g_core || !g_core->reduce_max_hp_pct) {
        return;
    }
    const int slot = ctx->on_stage[ev.actor];
    (void)g_core->reduce_max_hp_pct(ctx, ev.actor, slot, pool,  1);
    ctx->plugin_storage[k883PoolKey + owner] = 0;    
}

 
EffectResult effect_883_pool_hit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int foe = args.int_args[1];
    const int per_hit = args.int_args[2];
    const int cap = args.int_args[3];
    if (owner < 0 || owner > 1 || foe < 0 || foe > 1 || per_hit <= 0 || cap <= 0) {
        return EffectResult::kOk;
    }
    const int version = ctx->watcher_valid_id[owner];
    if (!ctx->plugin_storage.count(k883ArmedKey+owner) || storage_int(ctx,k883ArmedKey+owner)!=version)
        ctx->plugin_storage[k883PoolKey+owner]=0;
    int pool = storage_int(ctx, k883PoolKey + owner);
    pool = std::min(cap, pool + per_hit);
    ctx->plugin_storage[k883PoolKey + owner] = pool;
    if (!ctx->plugin_storage.count(k883ArmedKey+owner) || storage_int(ctx,k883ArmedKey+owner)!=version) {
        ctx->plugin_storage[k883ArmedKey+owner]=version;
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,
             0,  false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                effect_883_enter_consume(c, ev, owner);
            },
            WatcherScope::ON_STAGE,ctx->watcher_valid_id[owner],883);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(883, effect_883_pool_hit);
