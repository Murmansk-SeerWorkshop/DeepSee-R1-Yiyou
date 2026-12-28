#ifndef ICONTROLBLOCK_H
#define ICONTROLBLOCK_H

 
 
 
 
 
 
 
 

#include <memory>
#include <string>

class BattleContext;
class BattleFsm;

class IControlBlock {
public:
    virtual ~IControlBlock() = default;

     
     
    virtual void wait_for_input(BattleContext* ctx) = 0;

     
     
     
    virtual void async_write(int player_id, const std::string& data,
                             BattleContext* ctx, BattleFsm* fsm) = 0;

     
     
     
     
     
     
    virtual void on_fsm_paused(BattleContext* ctx) = 0;

     
     
     
    class StepPayload {
    public:
        virtual ~StepPayload() = default;
        StepPayload(const StepPayload&) = delete;
        StepPayload& operator=(const StepPayload&) = delete;
    protected:
        StepPayload() = default;
        StepPayload(StepPayload&&) noexcept = default;
        StepPayload& operator=(StepPayload&&) noexcept = default;
    };
    virtual void store_step_payload(std::unique_ptr<StepPayload>) noexcept {}
    virtual std::unique_ptr<StepPayload> take_step_payload() noexcept { return {}; }
};

#endif   
