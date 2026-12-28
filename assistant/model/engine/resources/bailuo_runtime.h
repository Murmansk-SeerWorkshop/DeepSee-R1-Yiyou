#ifndef BAILUO_RUNTIME_H
#define BAILUO_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include <fsm/battleContext.h>

namespace bailuo {

 
constexpr int kGuixiaoHeldBase = 44440000;
 
constexpr int kGuixiaoExpireBase = 44441000;
constexpr int kGuixiaoKindCount = 4;
 
constexpr int kGuixiaoWindowRounds = 2;

constexpr const char* kGuixiaoKindName[4] = {"魑", "魅", "魍", "魉"};

inline int held_key(int side) { return kGuixiaoHeldBase + side; }
inline int expire_key(int side, int kind) { return kGuixiaoExpireBase + side * 4 + kind; }

inline int get_int(const std::map<int, std::any>& storage, int key) {
    const auto it = storage.find(key);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

 
inline int held_mask(BattleContext* ctx, int side) {
    int mask = get_int(ctx->plugin_storage, held_key(side));
    for (int kind = 0; kind < kGuixiaoKindCount; ++kind) {
        if ((mask & (1 << kind)) == 0) {
            continue;
        }
        const int expire = get_int(ctx->plugin_storage, expire_key(side, kind));
        if (ctx->roundCount - expire >= 0) {
             
            mask &= ~(1 << kind);
            ctx->plugin_storage.erase(expire_key(side, kind));
        }
    }
    if (mask != get_int(ctx->plugin_storage, held_key(side))) {
        ctx->plugin_storage[held_key(side)] = mask;
    }
    return mask;
}

inline int kind_count(BattleContext* ctx, int side) {
    const int mask = held_mask(ctx, side);
    return ((mask & 1) != 0) + ((mask & 2) != 0) + ((mask & 4) != 0) + ((mask & 8) != 0);
}

 
 
inline bool hold_kind(BattleContext* ctx, int side, int kind) {
    if (kind < 0 || kind >= kGuixiaoKindCount) {
        return false;
    }
    ctx->plugin_storage[expire_key(side, kind)] = ctx->roundCount + kGuixiaoWindowRounds;
    ctx->plugin_storage[held_key(side)] = held_mask(ctx, side) | (1 << kind);
    return true;
}

 
 
inline void gain_kinds(BattleContext* ctx, int side, int n) {
    for (int i = 0; i < n; ++i) {
        const int mask = held_mask(ctx, side);
        int chosen = -1;
        for (int kind = 0; kind < kGuixiaoKindCount; ++kind) {
            if ((mask & (1 << kind)) == 0) {
                chosen = kind;
                break;
            }
        }
        if (chosen < 0) {
             
            chosen = 0;
            int oldest = get_int(ctx->plugin_storage, expire_key(side, 0));
            for (int kind = 1; kind < kGuixiaoKindCount; ++kind) {
                const int e = get_int(ctx->plugin_storage, expire_key(side, kind));
                if (e < oldest) {
                    oldest = e;
                    chosen = kind;
                }
            }
        }
        hold_kind(ctx, side, chosen);
    }
}

 
 
inline void lose_kinds(BattleContext* ctx, int side, int n) {
    for (int i = 0; i < n; ++i) {
        const int mask = held_mask(ctx, side);
        int chosen = -1;
        for (int kind = kGuixiaoKindCount - 1; kind >= 0; --kind) {
            if ((mask & (1 << kind)) != 0) {
                chosen = kind;
                break;
            }
        }
        if (chosen < 0) {
            return;    
        }
        int mask2 = held_mask(ctx, side);
        mask2 &= ~(1 << chosen);
        ctx->plugin_storage[held_key(side)] = mask2;
        ctx->plugin_storage.erase(expire_key(side, chosen));
    }
}

 
inline bool acquire_kind_not_held(BattleContext* ctx, int side) {
    const int mask = held_mask(ctx, side);
    for (int kind = 0; kind < kGuixiaoKindCount; ++kind) {
        if ((mask & (1 << kind)) == 0) {
            hold_kind(ctx, side, kind);
            return true;
        }
    }
    return false;
}

}   

#endif   
