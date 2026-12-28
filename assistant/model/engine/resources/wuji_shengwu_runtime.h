#ifndef WUJI_SHENGWU_RUNTIME_H
#define WUJI_SHENGWU_RUNTIME_H

 
 
 
 
 
 
 

#include <any>
#include <map>

 
 
 
constexpr int kWujiMarkId = 2436;

constexpr int kWujiLeavingKey = kWujiMarkId * 100 + 5;  
constexpr int kWujiYaoltKey = kWujiMarkId * 100 + 1;      
constexpr int kWujiLiangjieKey = kWujiMarkId * 100 + 2;   
constexpr int kWujiWeiqieKey = kWujiMarkId * 100 + 3;     
constexpr int kWujiWuzhuKey = kWujiMarkId * 100 + 4;      

 
 
 
 
 
 
constexpr int kJ332PpFreeUsabilityId = kWujiMarkId * 10 + 1;    

 
inline bool wuji_mark_active(const std::map<int, std::any>& storage, int key, int round_count) {
    auto it = storage.find(key);
    return it != storage.end() && round_count < std::any_cast<int>(it->second);
}

 
inline void wuji_mark_grant(std::map<int, std::any>& storage, int key, int end_round) {
    auto it = storage.find(key);
    if (it == storage.end() || end_round > std::any_cast<int>(it->second)) {
        storage[key] = end_round;
    }
}

#endif   
