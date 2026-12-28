#ifndef SBS_BATTLE_CLONE_H
#define SBS_BATTLE_CLONE_H

#include <fsm/battleFsm.h>
#include <memory>
#include <string>

class BattleContext;
class BattleFsm;
class LocalBattleControl;
class SeerRobot;

 
 
class BattleCloneControl {
public:
    virtual ~BattleCloneControl() = default;
    virtual bool clone_source_certified(const BattleContext&, const BattleFsm&) const noexcept = 0;
};

enum class BattleCloneAction { ChoosePet, SelectSkill, UseMedicine, Skip };
struct BattleInput {
    int player;
    BattleCloneAction action;
    int index = 0;
};
struct BattleCloneResult {
    bool ok = false;
    std::string error;
    explicit operator bool() const noexcept { return ok; }
};

 
class BattleCloneBranch {
public:
    ~BattleCloneBranch();
    BattleCloneBranch(const BattleCloneBranch&) = delete;
    BattleCloneBranch& operator=(const BattleCloneBranch&) = delete;
    BattleContext& context() noexcept;
    const BattleContext& context() const noexcept;
    const BattleFsm& fsm() const noexcept;
    BattleCloneResult run();
    BattleCloneResult submit(int player, BattleCloneAction action, int index = 0);
     
    BattleCloneResult step();
    BattleCloneResult step(int player, BattleCloneAction action, int index = 0);
     
     
     
    std::unique_ptr<BattleCloneBranch> clone(std::string& error) const;
private:
    struct Impl;
    explicit BattleCloneBranch(std::unique_ptr<Impl>);
    BattleCloneResult advance(bool one_state);
    BattleCloneResult submit_action(int player, BattleCloneAction action, int index, bool one_state);
    static std::unique_ptr<BattleCloneBranch> start_local(
        const SeerRobot* robots, unsigned int seed, int max_rounds,
        bool effect_arg_fail_fast, bool pvp, BattleFsm::LogMode log_mode, std::string& error);
    std::unique_ptr<Impl> impl_;
    friend class BattleClone;
    friend class LocalBattleControl;
};

class BattleClone {
public:
     
     
     
    static std::unique_ptr<BattleCloneBranch> owned_at_decision(
        const BattleContext& source, std::string& error);
private:
    friend class BattleCloneBranch;
    static std::unique_ptr<BattleCloneBranch> owned_from_pause(
        const BattleContext& source, bool at_move_right_entry, std::string& error);
};

#endif
