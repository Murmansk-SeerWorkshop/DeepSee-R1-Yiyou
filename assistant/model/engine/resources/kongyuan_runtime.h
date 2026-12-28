#ifndef KONGYUAN_RUNTIME_H
#define KONGYUAN_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include <any>
#include <map>

namespace kongyuan {

 
 
 
 
constexpr int kPoemsPublishBase = 21751000;    
constexpr int kPoemsTargetBase = 21751100;     
constexpr int kPoemsAddBase = 21751200;        

 
constexpr int kMaxPoems = 12;

inline int& kongyuan_slot(std::map<int, std::any>& storage, int key) {
    auto it = storage.find(key);
    if (it == storage.end()) {
        it = storage.emplace(key, 0).first;
    }
    return std::any_cast<int&>(it->second);
}

inline void kongyuan_publish_poems(std::map<int, std::any>& storage, int side, int n) {
    kongyuan_slot(storage, kPoemsPublishBase + side) = n;
}

inline int kongyuan_pub_poems(const std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kPoemsPublishBase + side);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

 
inline void kongyuan_cmd_poems_target(std::map<int, std::any>& storage, int side, int n) {
    int& v = kongyuan_slot(storage, kPoemsTargetBase + side);
    v = v > n ? v : n;    
}

inline void kongyuan_cmd_poems_add(std::map<int, std::any>& storage, int side, int n) {
    kongyuan_slot(storage, kPoemsAddBase + side) += n;
}

}   

#endif   
