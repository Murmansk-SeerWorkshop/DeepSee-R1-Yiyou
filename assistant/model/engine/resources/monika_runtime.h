#ifndef MONIKA_RUNTIME_H
#define MONIKA_RUNTIME_H

#include <algorithm>
#include <fsm/battleContext.h>

 
 
 
 
 
 
 
 
 
constexpr int kMoniPubLv = 4693000;       
constexpr int kMoniPubBi = 4693100;       
constexpr int kMoniPubOptUntil = 4693200; 
constexpr int kMoniPubNz = 4693300;       
constexpr int kMoniBiPrioUntilBase = 4693400;  
constexpr int kMoniProtectBase = 4693600;    
constexpr int kMoniInstallBase = 4693500;     

inline int moni_pub_get(const std::map<int, std::any>& store, int key) {
    auto it = store.find(key);
    if (it == store.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}

inline void moni_pub_set(std::map<int, std::any>& store, int key, int value) {
    store[key] = value;
}

 
inline void moni_set_law(BattleContext* ctx, int side, int value) {
    auto& store = ctx->plugin_storage;
    const int lv = std::clamp(value, 0, 5);
    moni_pub_set(store, kMoniPubLv + side, lv);
     
    if (ctx->getPet(side).soulMark.id == 2492) ctx->ignore_pp[side] = lv > 0;
    const int ticket = moni_pub_get(store, kMoniProtectBase + side);
    if (lv == 5 && !ticket) {
        moni_pub_set(store, kMoniProtectBase + side,
                     ctx->rule_center_.grant_off_field_protect(side, 2492, side));
        ctx->ws.optimal_elem_rounds[side] = 2;    
    } else if (lv < 5 && ticket) {
        ctx->rule_center_.revoke(ticket);
        store.erase(kMoniProtectBase + side);
        ctx->ws.optimal_elem_rounds[side] =
            ctx->roundCount <= moni_pub_get(store, kMoniPubOptUntil + side);
    }
}

inline bool moni_slot_alive(const BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return false;
    }
    const ElfPet& p = ctx->seerRobot[side].elfPets[slot];
    return p.hp > 0 && !ctx->is_vanished(side, slot);
}

inline int moni_bi_layers(const BattleContext* ctx, int side, int slot) {
    if (!moni_slot_alive(ctx, side, slot)) {
        return 0;
    }
    const int n = ctx->pp_retain_pet[side][slot];
    return n > 0 ? n : 0;
}

inline int moni_bi_active_layers(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    return moni_bi_layers(ctx, side, ctx->on_stage[side]);
}

inline int moni_bi_total(const BattleContext* ctx, int side) {
    int sum = 0;
    for (int s = 0; s < 6; ++s) {
        sum += moni_bi_layers(ctx, side, s);
    }
    return sum;
}

inline void moni_bi_sync_pub(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    moni_pub_set(ctx->plugin_storage, kMoniPubBi + side, moni_bi_total(ctx, side));
}

inline int moni_bi_add(BattleContext* ctx, int side, int slot, int delta = 1) {
    if (!moni_slot_alive(ctx, side, slot)) {
        return 0;
    }
    int n = ctx->pp_retain_pet[side][slot] + delta;
    if (n < 0) n = 0;
    if (n > 4) n = 4;
    ctx->pp_retain_pet[side][slot] = n;
    moni_bi_sync_pub(ctx, side);
    return n;
}

inline void moni_bi_clear(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return;
    }
    ctx->pp_retain_pet[side][slot] = 0;
    moni_bi_sync_pub(ctx, side);
}

inline void moni_bi_clear_dead(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    bool touched = false;
    for (int slot = 0; slot < 6; ++slot) {
        if (ctx->pp_retain_pet[side][slot] != 0 && !moni_slot_alive(ctx, side, slot)) {
            ctx->pp_retain_pet[side][slot] = 0;
            touched = true;
        }
    }
    if (touched) {
        moni_bi_sync_pub(ctx, side);
    }
}

#endif  
