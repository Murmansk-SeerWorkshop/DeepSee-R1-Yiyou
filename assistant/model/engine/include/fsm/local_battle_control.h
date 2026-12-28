#ifndef SBS_LOCAL_BATTLE_CONTROL_H
#define SBS_LOCAL_BATTLE_CONTROL_H

#include <fsm/battle_clone.h>
#include <fsm/chance_branch.h>

#include <array>
#include <cstdint>
#include <map>
#include <optional>

class SeerRobot;

 
 
class LocalBattleControl {
public:
    using Id = std::uint64_t;

    struct OpenResult {
        Id id = 0;
        std::string error;
        explicit operator bool() const noexcept { return id != 0; }
    };

    struct MirrorDifference {
        Id shadow;
        std::uint64_t input;
        std::string detail;
    };

    struct SubmitResult {
        BattleCloneResult primary;
         
        std::optional<MirrorDifference> difference;
    };

    OpenResult start(const std::array<SeerRobot, 2>& robots, unsigned int seed,
                     int max_rounds = 0, bool effect_arg_fail_fast = false, bool pvp = false,
                     BattleFsm::LogMode log_mode = BattleFsm::LogMode::Normal);
    OpenResult clone(Id source);
     
     
    OpenResult mirror(Id source);
    SubmitResult submit(Id id, int player, BattleCloneAction action, int index = 0);

    struct Branch {
        Id id;
        std::size_t dispatch_id;  
        long double weight;
        bool terminal;
        std::vector<BattleChanceRecord> trace;
        BattleChanceCoverage coverage;
    };
    struct RunResult {
        BattleChanceReport report;
        std::vector<Branch> branches;
        std::optional<MirrorDifference> difference;
    };
    struct View {
        State state;
        int round;
        int next_player;  
        bool terminal;
        std::array<int, 2> active_hp;
        std::string state_json;
    };

     
     
    BattleCloneResult set_auto_branching(Id id, std::optional<BattleChanceOptions> options = BattleChanceOptions{});
     
     
    RunResult run(Id id, BattleInput input);
    std::optional<View> inspect(Id id) const;

     
     
    const BattleContext* context(Id id) const noexcept;
     
    bool close(Id id);

private:
    struct Entry {
        std::unique_ptr<BattleCloneBranch> battle;
        Id shadow = 0;
        Id mirror_of = 0;
        std::uint64_t inputs = 0;
        std::shared_ptr<const BattleChanceOptions> auto_branching{};
        bool branch_managed = false;
    };

    OpenResult insert(std::unique_ptr<BattleCloneBranch> battle, std::uint64_t inputs = 0);
    void detach(Entry& source);

    std::map<Id, Entry> entries_;
    Id next_id_ = 1;
    bool dispatching_ = false;
};

#endif
