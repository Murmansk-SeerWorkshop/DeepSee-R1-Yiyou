#ifndef BATTLEFSM_H
#define BATTLEFSM_H

#include <memory>
#include <map>
#include <unordered_map>
#include <mutex>
#include <functional>
#include <string_view>
#include <entities/seer-robot.h>

class BattleContext;
enum class State;

 
class BattleFsm;

class BattleFsm {
public:
    enum class ActionType {
        CHOOSE_PET,
        SELECT_SKILL,
        USE_MEDICINE,
        NONE,    
        SEND_EMOJI,
         
         
         
         
         
         
         
         
         
        EXPEL
    };

     
    enum class LogMode { Normal, Quiet };
    BattleFsm(bool enable_debug = true);
    BattleFsm(bool enable_debug, LogMode log_mode);
    static bool routine_logging_enabled(const BattleContext& context) noexcept;
    BattleFsm(const BattleFsm&) = delete;
    BattleFsm& operator=(const BattleFsm&) = delete;
    BattleFsm(BattleFsm&&) = delete;
    BattleFsm& operator=(BattleFsm&&) = delete;
    ~BattleFsm();

    using HandlerType = void (BattleFsm::*)(BattleContext*);

    void initHandler();
    void addStateAction(State state, HandlerType action);

     
     
     
     
    void run(BattleContext* battleContext);
     
     
    void operation(BattleContext* battleContext, int robotId, ActionType actionType, int index,
                   bool is_forced = false);
    void log(std::string_view message);

    bool id_debug = true;

     
     
     
     

private:
    friend class BattleClone;
    friend class BattleCloneBranch;
    std::unordered_map<State, HandlerType> stateHandlerMap;
    bool verbose_trace_ = false;
    LogMode log_mode_ = LogMode::Normal;

    bool debug_logging_enabled() const noexcept { return id_debug && log_mode_ == LogMode::Normal; }
    bool phase_logging_enabled() const noexcept;
    void trace_fsm(const BattleContext* battleContext, std::string_view phase) const;

     
    void bind_context_locked(BattleContext& context);
     
    bool run_loop(BattleContext* battleContext, bool one_state);
    bool runInternal(BattleContext* battleContext);

     
     
    void emit_before_hit_anchor(BattleContext* ctx, int mover_id);

     
    void record_tape_sample(BattleContext* ctx, State state);

    void General_Handler(BattleContext* battleContext, int robotId);
    void handle_GameStart(BattleContext* battleContext);
    void handle_OperationEnterExitStage(BattleContext* battleContext);
    void handle_OperationChooseSkillMedicament(BattleContext* battleContext);
    void handle_OperationProtectionMechanism1(BattleContext* battleContext);
    void handle_OperationEnterStage(BattleContext* battleContext);
    void handle_BattleRoundStart(BattleContext* battleContext);
    void handle_BattleFirstMoveRight(BattleContext* battleContext);
    void handle_BattleFirstActionStart(BattleContext* battleContext);
    void handle_BattleFirstBeforeSkillHit(BattleContext* battleContext);
    void handle_BattleFirstOnSkillHit(BattleContext* battleContext);
    void handle_BattleFirstSkillEffect(BattleContext* battleContext);
    void handle_BattleFirstAttackDamage(BattleContext* battleContext);
    void handle_BattleFirstAfterAction(BattleContext* battleContext);
    void handle_BattleFirstActionEnd(BattleContext* battleContext);
    void handle_BattleFirstAfterActionEnd(BattleContext* battleContext);
    void handle_BattleFirstExtraAction(BattleContext* battleContext);
    void handle_BattleFirstMoverDeath(BattleContext* battleContext);
    void handle_BattleSecondActionStart(BattleContext* battleContext);
    void handle_BattleSecondBeforeSkillHit(BattleContext* battleContext);
    void handle_BattleSecondOnSkillHit(BattleContext* battleContext);
    void handle_BattleSecondSkillEffect(BattleContext* battleContext);
    void handle_BattleSecondAttackDamage(BattleContext* battleContext);
    void handle_BattleSecondAfterAction(BattleContext* battleContext);
    void handle_BattleSecondActionEnd(BattleContext* battleContext);
    void handle_BattleSecondAfterActionEnd(BattleContext* battleContext);
    void handle_BattleSecondExtraAction(BattleContext* battleContext);
    void handle_BattleRoundEnd(BattleContext* battleContext);
    void handle_BattleSecondMoverDeath(BattleContext* battleContext);
    void handle_BattleOldRoundEnd1(BattleContext* battleContext);
    void handle_BattleRoundReductionAllRoundMinus(BattleContext* battleContext);
    void handle_BattleRoundReductionNewRoundEnd(BattleContext* battleContext);
    void handle_BattleOldRoundEnd2(BattleContext* battleContext);
    void handle_BattleDeathTiming(BattleContext* battleContext);
    void handle_BattleDefeatStatus(BattleContext* battleContext);
    void handle_BattleOpponentDefeatStatus(BattleContext* battleContext);
    void handle_BattleNewDefeatMechanism(BattleContext* battleContext);
    void handle_OperationProtectionMechanism2(BattleContext* battleContext);
    void handle_BattleAfterDefeated(BattleContext* battleContext);
    void handle_ChooseAfterDeath(BattleContext* battleContext);
    void handle_BattleAfterDefeatingOpponent(BattleContext* battleContext);
    void handle_BattleRoundCompletion(BattleContext* battleContext);
    void handle_Finished(BattleContext* battleContext);
};

#endif  
