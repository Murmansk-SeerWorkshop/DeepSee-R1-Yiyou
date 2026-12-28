#ifndef SOUL_NODE_ARGS_H
#define SOUL_NODE_ARGS_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <cstddef>
#include <vector>

#include <effects/effect.h>           
#include <fsm/state.h>
#include <plugin/plugin_interface.h>  

struct SoulNodeArgs {
    int owner = -1;         
    int opp = -1;           
    int host_slot = -1;     
    std::vector<int> row;   

     
    int row_or(size_t i, int fallback) const {
        return i < row.size() ? row[i] : fallback;
    }
    bool has_row(size_t i) const { return i < row.size(); }
    size_t row_count() const { return row.size(); }
};

using SoulNodeFn = EffectResult (*)(BattleContext*, const SoulNodeArgs&);

 
 
 
 
 
 
 
template <SoulNodeFn Fn>
EffectResult soul_node_shim(BattleContext* ctx, const EffectArgs& bound) {
    SoulNodeArgs a;
    if (bound.int_args != nullptr && bound.int_count >= 3) {
        a.owner = bound.int_args[0];
        a.opp = bound.int_args[1];
        a.host_slot = bound.int_args[2];
        a.row.assign(bound.int_args + 3, bound.int_args + bound.int_count);
    }
    return Fn(ctx, a);
}

 
 
 
 
#define SOUL_NODE(trigger, fn, ...)                                                        \
    SoulMarkNodeRef(trigger, &::soul_node_shim<fn>, ##__VA_ARGS__)

 
#define SOUL_MARK_TYPED(id, fn)                                                            \
    namespace {                                                                            \
    EffectResult soul_mark_typed_shim_##fn(BattleContext* ctx, const EffectArgs& bound) {  \
        return ::soul_node_shim<fn>(ctx, bound);                                           \
    }                                                                                      \
    [[maybe_unused]] const bool kSoulMarkTypedReg_##fn =                                   \
        ::plugin_reg::add_soul_mark((id), &soul_mark_typed_shim_##fn,                       \
            ::id_collision::source_of(__FILE__, __LINE__, "SOUL_MARK_TYPED"));             \
    }

#endif   
