#ifndef ORACLE_RUNTIME_H
#define ORACLE_RUNTIME_H

 
 
 
 
 
 
 

#include <any>
#include <map>

#include <fsm/battleContext.h>

 
struct OracleRuntime {
    bool gained_this_presence = false;     
    int pp_restore_budget = 0;             
    bool pp_restored_this_round = false;
    int lock_triggers_used = 0;            
    bool arm_heal_phase_end = false;       
    bool arm_weaken_phase_end = false;     
    int seal_handle = 0;                   
    bool watchers_registered = false;
    bool tracking_holder = false;
    int holder_enter_round = 0;           
    int last_skill_type = -1;             
    int extra_lock_budget = 0;             
};

 
 
constexpr int kOraclePubSundial = 4680000;
 
constexpr int kOraclePubZhie = 4680100;
 
constexpr int kOraclePubVanish = 4680200;
 
constexpr int kOraclePubClearFirstUse = 4680300;
 
constexpr int kOraclePubPrevAlly = 4680400;
 
constexpr int kOraclePubStarUses = 4680500;
inline int oracle_pub_get(const std::map<int, std::any>& storage, int key) {
    auto it = storage.find(key);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void oracle_pub_set(std::map<int, std::any>& storage, int key, int value) {
    storage[key] = value;
}

 
inline void oracle_sync_freeze(BattleContext* ctx, int zhie_holder_side, int layers) {
    if (!ctx || zhie_holder_side < 0 || zhie_holder_side > 1) {
        return;
    }
    ctx->set_anomaly_rounds_frozen(zhie_holder_side, layers > 0);
}

#endif   
