 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../tudie_runtime.h"
#include <primitives/battle_primitives.h>
#include "tudie_colors.h"

namespace {

 
 
 
constexpr int kTudieMarkId = 2468;
constexpr int kTudieRuntimeKey = 48612;    
struct TudieRuntime {
    bool deploy_done = false;   
};

 
 
bool* tudie_armed_flag(BattleContext* ctx, int owner) {
    auto& storage = ctx->plugin_storage;
    const int key = tudie::kArmedFlagBase + owner;
    auto it = storage.find(key);
    if (it == storage.end()) {
        it = storage.emplace(key, false).first;
    }
    return &std::any_cast<bool&>(it->second);
}

 
 
void tudie_4861_enter_grant(BattleContext* ctx, int owner) {
    if (!ctx) {
        return;
    }
    const int foe = 1 - owner;
    if (tudie::curtain_color(ctx->plugin_storage, foe) <= tudie::kWhite) {
        tudie::grant_white(ctx->plugin_storage, foe);
    }
}

 
 
 
EffectResult tudie_4861_deploy(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    const int holder = ctx->find_mark_in_roster(owner, kTudieMarkId);
    if (holder < 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->seerRobot[owner].elfPets[holder];
    auto& storage = self.soulmark_storage;
    if (!storage.count(kTudieRuntimeKey)) {
        storage[kTudieRuntimeKey] = TudieRuntime{};
    }
    TudieRuntime& rt = std::any_cast<TudieRuntime&>(storage[kTudieRuntimeKey]);
    if (rt.deploy_done) {
        return EffectResult::kOk;
    }
    rt.deploy_done = true;
    curtain_entry::install(ctx, owner);
    curtain_entry::install(ctx, 1-owner);

    tudie::grant_white(ctx->plugin_storage, owner);
    const int color = tudie::name_color(self.skills[0].name);
    if (color > tudie::kWhite)
        tudie::dye_curtain(ctx->plugin_storage, owner, color, ctx->roundCount);
     
    curtain_entry::apply(ctx, owner);
    if (ctx->on_stage[owner] == holder) tudie_4861_enter_grant(ctx, owner);

     
     
     
     
    if (!*tudie_armed_flag(ctx, owner)) {
        *tudie_armed_flag(ctx, owner) = true;
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.actor != owner) {
                    return;
                }
                const int h = wctx->find_mark_in_roster(owner, kTudieMarkId);
                if (h < 0) {
                    return;                        
                }
                if (wctx->on_stage[owner] != h ||
                    wctx->seerRobot[owner].elfPets[h].hp <= 0) {
                    return;                        
                }
                tudie_4861_enter_grant(wctx, owner);
            },
            WatcherScope::TEAM);                   
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult tudie_4861_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
    if (tudie::change_round(ctx->plugin_storage) != ctx->roundCount) {
        return EffectResult::kOk;
    }
    const int holder = ctx->find_mark_in_roster(owner, kTudieMarkId);
    if (holder < 0) {
        return EffectResult::kOk;                  
    }
    ElfPet& self = ctx->seerRobot[owner].elfPets[holder];
    if (ctx->on_stage[owner] != holder || self.hp <= 0) {
        return EffectResult::kOk;                  
    }
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
     
     
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, std::max(1, max_hp / 3));
    }
    for (Skills& s : self.skills) {
        if (s.pp >= 0) {
            s.pp = std::min(s.maxPP, s.pp + 1);
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
SOUL_PROGRAM(kTudieMarkId, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,
                         &tudie_4861_deploy,
                          false,  false, SoulScope::ROSTER,  true),
         SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END,
                         &tudie_4861_round_end,
                          false,  false, SoulScope::ROSTER,  true)});

}   
