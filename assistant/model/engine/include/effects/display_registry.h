#ifndef EFFECTS_DISPLAY_REGISTRY_H
#define EFFECTS_DISPLAY_REGISTRY_H

 
 
 
 
 
 
 
 
 
 
 
 
 

#include <map>
#include <set>
#include <string>

#include <plugin/plugin_interface.h>    

namespace display_reg {

class DisplayRegistry {
public:
    static DisplayRegistry& instance() {
        static DisplayRegistry reg;
        return reg;
    }

     
    bool register_storage(const StorageDisplaySpec& spec) {
        const auto it = storage_.find(spec.key);
        if (it != storage_.end()) {
            duplicate_keys_.insert(spec.key);
            return false;
        }
        storage_.emplace(spec.key, spec);
        return true;
    }
    bool register_mark_type(const MarkTypeSpec& spec) {
        const auto it = mark_types_.find(spec.id);
        if (it != mark_types_.end()) {
            duplicate_mark_ids_.insert(spec.id);
            return false;
        }
        mark_types_.emplace(spec.id, spec);
        return true;
    }

    const StorageDisplaySpec* find_storage(int key) const {
        const auto it = storage_.find(key);
        return it == storage_.end() ? nullptr : &it->second;
    }
    const MarkTypeSpec* find_mark_type(int id) const {
        const auto it = mark_types_.find(id);
        return it == mark_types_.end() ? nullptr : &it->second;
    }

     
     
     
     
     
    static bool decode_generic(const StorageDisplaySpec& spec, const std::any& stored,
                               DecodedValue& out) {
        try {
            if (spec.kind == "int") {
                std::snprintf(out.text, sizeof(out.text), "%d", std::any_cast<int>(stored));
                return true;
            }
            if (spec.kind == "bool") {
                std::snprintf(out.text, sizeof(out.text), "%s",
                              std::any_cast<bool>(stored) ? "true" : "false");
                return true;
            }
            if (spec.kind == "str") {
                const auto s = std::any_cast<std::string>(stored);
                std::snprintf(out.text, sizeof(out.text), "%.*s",
                              static_cast<int>(s.size()), s.c_str());
                return true;
            }
        } catch (const std::bad_any_cast&) {
            return false;
        }
        return false;
    }

     
     
    std::string display_section_json() const;

private:
    DisplayRegistry() = default;
    std::map<int, StorageDisplaySpec> storage_;       
    std::map<int, MarkTypeSpec> mark_types_;          
    std::set<int> duplicate_keys_;                    
    std::set<int> duplicate_mark_ids_;
};

}   

#endif   
