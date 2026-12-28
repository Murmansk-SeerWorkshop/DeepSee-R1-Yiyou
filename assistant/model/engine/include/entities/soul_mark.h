#ifndef SOUL_MARK_H
#define SOUL_MARK_H

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include <effects/effect.h>
#include <entities/soul_mark_manager.h>

 
 
 
 
 
 
class SoulMark {
public:
    SoulMark() = default;

    SoulMark(int id, std::string name, std::string description, EffectArgs args = {})
        : id(id)
        , name(std::move(name))
        , description(std::move(description))
        , args(std::move(args)) {
        SoulMarkManager& mgr = SoulMarkManager::getInstance();
        const std::vector<SoulMarkNodeRef>* program = mgr.getSoulMarkProgram(id);
        if (program && !program->empty()) {
            program_ = *program;
            has_program_ = true;
            effect = nullptr;
        } else {
            effect = mgr.getEffectFunc(id);
        }
        if (const SoulMarkHooks* hooks = mgr.getSoulMarkHooks(id)) {
            hooks_ = *hooks;
        }
    }

    int id = 0;
    std::string name;
    std::string description;
     
     
     
    std::vector<SoulMarkNodeRef> program_;
    bool has_program_ = false;
     
    EffectFn effect = nullptr;
    EffectArgs args;
     
    std::vector<int> kind_tags;
     
    int monster_id = 0;
     
    SoulMarkHooks hooks_;
     
     
     
    std::map<int, int> window_anchor_round_;

     
    bool has_roster_nodes() const {
        for (const SoulMarkNodeRef& node : program_) {
            if (node.scope == SoulScope::ROSTER) {
                return true;
            }
        }
        return false;
    }
     
     
     
     
     
     
    void register_soul_effect(BattleContext* context, int owner, bool owner_on_stage,
                              int host_slot);

     
     
     
     
    void activate_soul_mark(BattleContext* context, int owner, bool owner_on_stage,
                            int host_slot, bool switched_in = false);

     
     
     
     
    void retrigger_entrance(BattleContext* context, int owner, int host_slot);

     
     
    void register_updater(BattleContext* context, int owner);

     
     
     
    void deactivate_soul_mark(BattleContext* context, int owner);
};

#endif  
