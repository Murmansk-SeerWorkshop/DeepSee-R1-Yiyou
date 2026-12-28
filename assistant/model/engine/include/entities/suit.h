#ifndef SUIT_H
#define SUIT_H

#include <string>
#include <vector>

#include <entities/suit_manager.h>
#include <fsm/battleContext.h>

 
 
 
 
 
 
 
 
 
 
 
class Suit {
public:
    Suit() = default;

    Suit(int suit_id, std::string suit_name, std::string suit_description)
        : id(suit_id)
        , name(std::move(suit_name))
        , description(std::move(suit_description)) {
        SuitManager& mgr = SuitManager::getInstance();
        if (const std::vector<SoulMarkNodeRef>* program = mgr.getSuitProgram(id)) {
            program_ = *program;
            has_program_ = true;
            effect = nullptr;
        } else {
            effect = mgr.getSuitFunc(id);
        }
    }

    int id = 0;
    std::string name;
    std::string description;
     
     
    std::vector<SoulMarkNodeRef> program_;
    bool has_program_ = false;
     
    EffectFn effect = nullptr;

     
     
     
     
     
     
    void register_suit_effect(BattleContext* context, int owner) const {
        if (!context || owner < 0 || owner > 1) {
            return;
        }
        if (has_program_) {
            for (std::size_t node_idx = 0; node_idx < program_.size(); ++node_idx) {
                const SoulMarkNodeRef& node = program_[node_idx];
                if (!node.effect_fn) {
                    continue;
                }
                 
                 
                const int node_effect_id = id * 100 + static_cast<int>(node_idx);
                Effect wrapper(node_effect_id, 0, owner,  -1,
                               bind_suit_args(owner), node.effect_fn);
                auto ce = std::make_unique<ContinuousEffect>(
                    wrapper, node.trigger_state, owner,  -1, context->roundCount
                );
                ce->source_id_ = id;
                ce->scope_ = EffectScope::TEAM;    
                ce->once_ = node.once;
                context->register_suit_effect(node.trigger_state, owner, std::move(ce));
            }
            for (const SoulMarkNodeRef& node : program_) {
                if (node.early && node.effect_fn) {
                    node.effect_fn(context, bind_suit_args(owner));
                }
            }
            return;
        }
        if (!effect) {
            return;
        }
        Effect wrapper(id, 0, owner,  -1, bind_suit_args(owner), effect);
        auto ce = std::make_unique<ContinuousEffect>(
            wrapper, State::BATTLE_ROUND_START, owner,  -1, context->roundCount
        );
        ce->source_id_ = id;
        ce->scope_ = EffectScope::TEAM;
        context->register_suit_effect(State::BATTLE_ROUND_START, owner, std::move(ce));
    }

private:
     
    static EffectArgs bind_suit_args(int owner) {
        return EffectArgs(std::vector<int>{owner, 1 - owner});
    }
};

#endif   
