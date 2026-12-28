#ifndef SERVER_ROOM_H
#define SERVER_ROOM_H

 
 
 
 
 
 
 
 
 
 
 
 
 

#include <fsm/iControlBlock.h>

#include <array>
#include <deque>
#include <memory>
#include <mutex>
#include <string>

#include <entities/pet_factory.h>
#include <server/protocol.h>
#include <thread_pool/thread_pool_base.h>

 
class BattleContext;
class BattleFsm;

namespace server {

 
 
class Session;

using SessionPtr = std::shared_ptr<Session>;

class Room : public IControlBlock, public std::enable_shared_from_this<Room> {
public:
    Room(int match_id, std::shared_ptr<ThreadPoolBase> battle_pool, int seat_count);
    ~Room() override;

    Room(const Room&) = delete;
    Room& operator=(const Room&) = delete;

    int match_id() const { return match_id_; }
    int seat_count() const { return seat_count_; }
    bool solo() const { return seat_count_ == 1; }

     
     
    bool attach_seat(int seat, const SessionPtr& session);
     
    void detach_seat(int seat);
    int attached_seat_count() const;
    bool has_any_seat() const;

     
     
    bool submit_lineup(const BattleCreateRequest& request, std::string& err);
     
    bool submit_side(int seat, const std::array<BattlePetMessage, 6>& party, std::string& err);

    bool battle_started() const;
    bool ready_to_start() const;

     
     
    void submit_action(int seat, int robot, int action_type, int index);

    void set_step_mode(bool on);
    void toggle_breakpoint(int state_id);
     
     
     
    void debug_mutate(const std::string& payload);
    std::string state_json();
    std::string full_state_json();
     
    std::string legal_actions_json(int player);
    int current_state() const;
    bool is_waiting_for_input() const;
    int waiting_player() const;

     
    void wait_for_input(BattleContext* ctx) override;
    void async_write(int player_id, const std::string& data, BattleContext* ctx,
                     BattleFsm* fsm) override;
    void on_fsm_paused(BattleContext* ctx) override;

     
    int seat_for_player(int player) const { return solo() ? 0 : player; }
    bool seat_owns_player(int seat, int player) const {
        if (seat < 0 || seat >= seat_count_ || player < 0 || player > 1) {
            return false;
        }
        return solo() || seat == player;
    }

private:
     
     
    bool try_start_battle(std::string& err);

     
    void dispatch_input_locked(int player, std::string input);
    void post_run();
    void send_frame_to_all_seats(const std::string& frame);
    void send_frame_to_player(int player, const std::string& frame);
    void send_error_to_seat(int seat, const std::string& text);
    int attached_seat_count_locked() const;
    bool sides_ready_locked() const;
     
    int resolve_acting_player(const BattleContext* ctx) const;
     
    void finish_battle(BattleContext& ctx, const std::string& reason);

    const int match_id_;
    const int seat_count_;
    std::shared_ptr<ThreadPoolBase> battle_pool_;
    std::shared_ptr<BattleFsm> fsm_;

    mutable std::mutex mu_;
     
     
     
     
    mutable std::mutex run_mutex_;
    std::array<SessionPtr, 2> seats_;
     
    std::array<std::deque<std::string>, 2> pending_inputs_;
    bool waiting_ = false;
    int waiting_player_ = -1;

    bool battle_started_ = false;
    bool battle_finished_reported_ = false;
    BattleCreateRequest lineup_;
    bool side_received_[2] = {false, false};

     
    int last_reported_seq_ = -1;
    int last_reported_waiting_player_ = -2;

     
    std::unique_ptr<BattleContext> context_;
};

}   

#endif   
