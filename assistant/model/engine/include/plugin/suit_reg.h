#ifndef SUIT_REG_H
#define SUIT_REG_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <string>
#include <vector>

#include <plugin/core_api.h>
#include <plugin/id_collision.h>

 
 
 
#if defined(__GNUC__) || defined(__clang__)
#define SBS_SUIT_HIDDEN_VIS_BEGIN _Pragma("GCC visibility push(hidden)")
#define SBS_SUIT_HIDDEN_VIS_END _Pragma("GCC visibility pop")
#else
#define SBS_SUIT_HIDDEN_VIS_BEGIN
#define SBS_SUIT_HIDDEN_VIS_END
#endif

SBS_SUIT_HIDDEN_VIS_BEGIN
namespace suit_reg {

struct SuitEntry {
    int id;
    EffectFn fn;
    std::string source;    
};
struct SuitProgramEntry {
    int id;
    std::vector<SoulMarkNodeRef> nodes;
    std::string source;    
};

 
 
inline std::vector<SuitEntry>& suits() {
    static std::vector<SuitEntry> table;
    return table;
}
inline std::vector<SuitProgramEntry>& suit_programs() {
    static std::vector<SuitProgramEntry> table;
    return table;
}

inline bool add_suit(int id, EffectFn fn, const std::string& source = {}) {
    suits().push_back(SuitEntry{id, fn, source});
    return true;
}
inline bool add_suit_program(int id, std::vector<SoulMarkNodeRef> nodes,
                             const std::string& source = {}) {
    suit_programs().push_back(SuitProgramEntry{id, std::move(nodes), source});
    return true;
}

 
 
 
struct SuitPluginApi {
    const CoreApi* core;
    void (*register_suit)(int suit_id, EffectFn fn, const std::string& source);
    void (*register_suit_program)(int suit_id, const std::vector<SoulMarkNodeRef>& nodes,
                                  const std::string& source);
};

 
constexpr const char* kSuitPluginInitFn = "suit_plugin_register";

 
inline void flush(void* api) {
    SuitPluginApi* init = static_cast<SuitPluginApi*>(api);
    if (!init) {
        return;
    }
    for (const SuitEntry& e : suits()) {
        init->register_suit(e.id, e.fn, e.source);
    }
    for (const SuitProgramEntry& e : suit_programs()) {
        init->register_suit_program(e.id, e.nodes, e.source);
    }
}

}   
SBS_SUIT_HIDDEN_VIS_END

 
 
#define SUIT(id, fn)                                                                    \
    namespace {                                                                         \
    [[maybe_unused]] const bool kSuitReg_##fn = ::suit_reg::add_suit((id), &(fn),       \
        ::id_collision::source_of(__FILE__, __LINE__, "SUIT"));                         \
    }
#define SUIT_PROGRAM(id, ...)                                                           \
    namespace {                                                                         \
    [[maybe_unused]] const bool kSuitProgramReg_##id =                                  \
        ::suit_reg::add_suit_program((id), std::vector<SoulMarkNodeRef>{__VA_ARGS__},    \
            ::id_collision::source_of(__FILE__, __LINE__, "SUIT_PROGRAM"));             \
    }

#endif   
