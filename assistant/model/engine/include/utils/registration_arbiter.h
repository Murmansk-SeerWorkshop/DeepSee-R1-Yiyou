#ifndef UTILS_REGISTRATION_ARBITER_H
#define UTILS_REGISTRATION_ARBITER_H

#include <string>

namespace registration_arbiter {

 
 
 
 
 
 
 
 
 
 
 
 
 

inline std::string arbitration_key(const std::string& source) {
    const auto pos = source.find_last_of("/\\");
    const std::string base =
        (pos == std::string::npos) ? source : source.substr(pos + 1);
    return base + '\x1f' + source;    
}

 
 
 
 
inline bool should_replace(const std::string& existing_source,
                           const std::string& new_source) {
    if (new_source.empty()) {
        return false;    
    }
    if (existing_source.empty()) {
        return true;     
    }
    return arbitration_key(new_source) > arbitration_key(existing_source);
}

 
struct RegisteredFn {
    void* fn = nullptr;
    std::string source;
};

}   

#endif   
