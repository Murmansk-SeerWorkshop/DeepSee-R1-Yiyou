 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <utils/sbs_rand.h>

namespace {

constexpr int k410AuditBase = 1004100000;

inline int key410(int owner, int slot) {
    return k410AuditBase + owner * 16 + slot;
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

}   

 
 
 
 
 
 
EffectResult effect_410_prob_heal_fraction(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || chance < 0 || chance > 100 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int nominal = max_hp_of(ctx, owner) / denom;
    set_storage_int_local(ctx, key410(owner, 0), chance);
    set_storage_int_local(ctx, key410(owner, 1), denom);
    set_storage_int_local(ctx, key410(owner, 3), nominal);

     
    bool pass = false;
    if (chance <= 0) {
        set_storage_int_local(ctx, key410(owner, 6), -1);
    } else if (chance >= 100) {
        pass = true;
        set_storage_int_local(ctx, key410(owner, 6), -1);
        set_storage_int_local(ctx, key410(owner, 2), 1);
    } else {
        const int r = choose_skill_range(*ctx, 410, 0, owner, owner, 0, 99);
        set_storage_int_local(ctx, key410(owner, 6), r);
        pass = r < chance;
        set_storage_int_local(ctx, key410(owner, 2), pass ? 1 : 0);
    }
    if (!pass) {
        set_storage_int_local(ctx, key410(owner, 4), 0);    
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, key410(owner, 5),
                          storage_int_local(ctx, key410(owner, 5), 0) + 1);
     
    if (ctx->getPet(owner).hp <= 0) {
        set_storage_int_local(ctx, key410(owner, 4), 0);
        return EffectResult::kOk;
    }
    const int actual = heal_max_hp_fraction(ctx, owner, denom);
    set_storage_int_local(ctx, key410(owner, 4), actual);
    return EffectResult::kOk;
}

SKILL_EFFECT(410, effect_410_prob_heal_fraction);
