#pragma once
#include <any>
#include <optional>

namespace life119 {
 
 
template<class Storage>
std::optional<bool> take_spent(Storage& storage) {
    constexpr int command = 119000001;
    auto it = storage.find(command);
    if (it == storage.end()) return std::nullopt;
    auto flag = std::any_cast<bool>(&it->second);
    std::optional<bool> result;
    if (flag) result = *flag;
    storage.erase(it);
    return result;
}
}
