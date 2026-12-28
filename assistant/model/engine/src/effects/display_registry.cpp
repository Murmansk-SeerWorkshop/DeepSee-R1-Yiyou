 
 

#include <effects/display_registry.h>

#include <cstdio>
#include <string>

#include <server/output_json.h>    

namespace display_reg {

std::string DisplayRegistry::display_section_json() const {
    auto escape = [](const std::string& s) { return server::json_escape(s); };
    std::string out = "{\"storageKeys\":[";
    bool first = true;
    for (const auto& [key, spec] : storage_) {
        if (!first) {
            out += ',';
        }
        first = false;
        out += "{\"key\":" + std::to_string(key)
             + ",\"name\":\"" + escape(spec.name_zh)
             + "\",\"kind\":\"" + escape(spec.kind) + "\"}";
    }
    out += "],\"markTypes\":[";
    first = true;
    for (const auto& [id, spec] : mark_types_) {
        if (!first) {
            out += ',';
        }
        first = false;
        out += "{\"id\":" + std::to_string(id)
             + ",\"name\":\"" + escape(spec.name_zh)
             + "\",\"des\":\"" + escape(spec.des) + "\"}";
    }
    out += "],\"duplicateKeys\":[";
    first = true;
    for (const int key : duplicate_keys_) {
        if (!first) {
            out += ',';
        }
        first = false;
        out += std::to_string(key);
    }
    out += "]}";
    return out;
}

}   

 
 
 
 
 
namespace {
const bool kKernelDisplaySeed = [] {
    auto& reg = display_reg::DisplayRegistry::instance();
    reg.register_storage({990238000, "暴击充能(方0)", "int", nullptr,
                          "内核种子 display_registry.cpp（写入方 skills.cpp:992）"});
    reg.register_storage({990238001, "暴击充能(方1)", "int", nullptr,
                          "内核种子 display_registry.cpp（写入方 skills.cpp:992）"});
    reg.register_mark_type({0, "异常免疫", "免控/魂免标记（Mark 0，条件魂免按 count 倒计时）",
                            "内核种子 display_registry.cpp（include/entities/mark.h）"});
    return true;
}();
}   
