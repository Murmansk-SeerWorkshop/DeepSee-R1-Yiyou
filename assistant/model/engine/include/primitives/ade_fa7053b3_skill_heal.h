#pragma once
#include <fsm/battleContext.h>

 
namespace skill_heal {
constexpr int key = 14490001;
constexpr int convert = 0, deny = 1;
struct Block {
    int round, epoch, target_epoch, denom;
};

 
 
constexpr int denominator_key = 1449;
 
constexpr int bound_ids[] = {797, 679, 905, 1199, 2291, 1449, 1370, 1675};
inline bool bound(int id) {
    for (int n : bound_ids) if (id == n) return true;
    return false;
}

 
 
inline std::optional<int> restriction(const BattleContext* c, int target) {
    if (!c->rule_center_.has_round_type(target)) return std::nullopt;
    const auto active = [&](int id) { return c->rule_center_.has_carrier(target, id, c->roundCount); };
    if (active(1449)) {
        const auto& data = c->seerRobot[target].elfPets[c->on_stage[target]].on_stage_storage;
        return std::any_cast<int>(data.at(denominator_key));
    }
    for (int id : bound_ids) if (id != 1449 && active(id)) return 0;
    return std::nullopt;
}

 
 
struct Scope {
    inline static thread_local Scope *current = nullptr;
    Scope *previous = current;
    BattleContext *ctx;
    int owner;
    Scope(BattleContext *battle, int side) : ctx(battle), owner(side) { current = this; }
    ~Scope() { restore(); current = previous; }
    static bool self(BattleContext *battle, int side) {
        if (!current || current->ctx != battle || current->owner != side) return false;
        current->restore();
        if (auto amount = restriction(battle, side)) current->expose(*amount);
        return true;
    }
private:
    using Slots = std::map<int, std::any>;
    Slots* slots = nullptr;
    Slots::node_type prior;
    int channel = 0;
    void expose(int denominator) {
        const int source = 1 - owner;
        channel = key + (denominator > 0 ? convert : deny);
        slots = &ctx->getPet(source).on_stage_storage;
        prior = slots->extract(channel);
        slots->emplace(channel, Block{ctx->roundCount, ctx->round_effect_valid_id[source],
                                     ctx->watcher_valid_id[owner], denominator});
    }
    void restore() {
        if (!slots) return;
        slots->erase(channel);
        if (prior) slots->insert(std::move(prior));
        slots = nullptr;
    }
};
}  
