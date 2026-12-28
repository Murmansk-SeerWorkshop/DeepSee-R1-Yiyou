 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kSuitYingyi = 462;

 
constexpr int kEntryBonus = 462;   
constexpr int kPinkEntryInstalledKey = 46201;    
constexpr int kPinkReduce = 46210;               

 
 
EffectResult suit_462_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }

     
    ElfPet& host = on_stage_pet(ctx, owner);
    const auto bonus = host.on_stage_storage.find(kEntryBonus);
    ctx->ws.damage_add_pct[owner] += 40 + (bonus == host.on_stage_storage.end()
        ? 0 : any_int_or(bonus->second));

     
    const int max_hp = resolve_pet_max_hp(host);
    host.on_stage_storage[kPinkReduce] = host.hood_bank_.total() != 0 || max_hp <= 0
        ? 0 : std::min(25, 5 + (max_hp - host.hp) * 100 / max_hp / 15 * 5);

     
     
     
    if (!ctx->plugin_storage.count(kPinkEntryInstalledKey + owner)) {
        ctx->plugin_storage[kPinkEntryInstalledKey + owner] = true;
         
        ctx->register_pink_damage_effect(
            PinkDamagePhase::REDUCE_EXTRA,
            owner,
            [](BattleContext* pctx, int bucket_owner) {
                if (!pctx) {
                    return;
                }
                PinkDamageResolved& pink = pctx->resolvedPink;
                if (pink.target < 0 || pink.target > 1 || bucket_owner != pink.target) {
                    return;
                }
                if (pink.final <= 0) {
                    return;
                }
                const auto& stage = on_stage_pet(pctx, pink.target).on_stage_storage;
                const auto reduce = stage.find(kPinkReduce);
                if (reduce == stage.end()) {
                    return;    
                }
                 
                pink.final = pink.final * (100 - any_int_or(reduce->second)) / 100;
            },
            EffectScope::TEAM
        );
    }
    return EffectResult::kOk;
}

EffectResult suit_462_unbeaten(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) return EffectResult::kOk;
    const int owner = resolve_owner_from_args(ctx, args);
    auto& host = on_stage_pet(ctx, owner);
    const int cap = resolve_pet_max_hp(host);
    if (cap <= 0 || host.hp <= 0 || host.on_stage_storage.count(kEntryBonus))
        return EffectResult::kOk;
    const int tenths = static_cast<int>(10LL * (cap - host.hp) / cap);
    if (tenths > 0)
        host.hood_bank_.add(0, std::min(6, tenths) * 50, kSuitYingyi, 0);
    host.on_stage_storage[kEntryBonus] = std::min(4, host.hood_bank_.total() / 50) * 10;
    return EffectResult::kOk;
}
}   

SUIT_PROGRAM(kSuitYingyi,
             SoulMarkNodeRef(State::BATTLE_ROUND_START, &suit_462_round_start,
                              false,  false),
              
             SoulMarkNodeRef(State::BATTLE_NEW_DEFEAT_MECHANISM, &suit_462_unbeaten))
