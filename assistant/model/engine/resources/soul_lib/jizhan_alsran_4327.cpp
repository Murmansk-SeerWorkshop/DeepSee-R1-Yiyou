 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 
 
 
constexpr int kAlslanMarkId = 1912;

 
void alslan_4327_panel_snapshot(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return;
    }
    ElfPet& self = ctx->seerRobot[side].elfPets[slot];
    const int my_atk = self.numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK];
    bool beats_all = true;
    for (int opp_slot = 0; opp_slot < 6; ++opp_slot) {
        const ElfPet& opp = ctx->seerRobot[1 - side].elfPets[opp_slot];
        if (opp.numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK] >= my_atk) {
            beats_all = false;   
            break;
        }
    }
    self.soulmark_storage[kAlslanMarkId] = beats_all;
}

 
EffectResult alslan_4327_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->getPet(owner);
    const auto it = host.soulmark_storage.find(kAlslanMarkId);
    if (it == host.soulmark_storage.end()) {
        return EffectResult::kOk;
    }
    if (const bool* beats_all = std::any_cast<bool>(&it->second); beats_all && *beats_all) {
        ctx->ws.preemptive_level[owner] += 1;
    }
    return EffectResult::kOk;
}

}   

 
