#include <cstdint>
#include <server/room.h>

#include <fsm/battleContext.h>
#include <fsm/battleFsm.h>
#include <fsm/battle_mutate.h>
#include <server/output_json.h>
#include <server/session.h>

#include <nlohmann/json.hpp>

#include <cstdio>
#include <exception>
#include <mutex>
#include <string>

namespace server {
namespace {

void log_room(const char* level, int match_id, const std::string& msg) {
    std::printf("[%s] [match %d] %s\n", level, match_id, msg.c_str());
    std::fflush(stdout);
}

}   

Room::Room(int match_id, std::shared_ptr<ThreadPoolBase> battle_pool, int seat_count)
    : match_id_(match_id),
      seat_count_(seat_count == 1 ? 1 : 2),
      battle_pool_(std::move(battle_pool)) {
     
     
    fsm_ = std::make_shared<BattleFsm>(true);
}

Room::~Room() = default;

 

int Room::attached_seat_count_locked() const {
    int n = 0;
    for (int i = 0; i < seat_count_; ++i) {
        if (seats_[i]) {
            ++n;
        }
    }
    return n;
}

int Room::attached_seat_count() const {
    std::lock_guard<std::mutex> lk(mu_);
    return attached_seat_count_locked();
}

bool Room::attach_seat(int seat, const SessionPtr& session) {
    if (seat < 0 || seat >= seat_count_ || !session) {
        return false;
    }
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (seats_[seat]) {
            return false;   
        }
        seats_[seat] = session;
    }

    {
        const std::string payload = room_info_to_json(match_id_, seat, seat_count_, solo());
        session->send_frame(proto::build_frame(proto::Command::ROOM_INFO,
                                              static_cast<std::uint32_t>(match_id_), payload));
    }
    log_room("INFO", match_id_, "seat " + std::to_string(seat) + " attached");

     
    std::string err;
    try_start_battle(err);
    if (!err.empty()) {
        send_error_to_seat(seat, err);
    }
    return true;
}

void Room::detach_seat(int seat) {
    if (seat < 0 || seat >= seat_count_) {
        return;
    }
    std::lock_guard<std::mutex> lk(mu_);
    seats_[seat].reset();
    log_room("INFO", match_id_, "seat " + std::to_string(seat) + " detached");
}

bool Room::has_any_seat() const {
    std::lock_guard<std::mutex> lk(mu_);
    return attached_seat_count_locked() > 0;
}

bool Room::ready_to_start() const {
    std::lock_guard<std::mutex> lk(mu_);
    return sides_ready_locked() && attached_seat_count_locked() == seat_count_;
}

bool Room::battle_started() const {
    std::lock_guard<std::mutex> lk(mu_);
    return battle_started_;
}

bool Room::sides_ready_locked() const {
     
     
    return side_received_[0] && side_received_[1];
}

 

 
 
bool Room::try_start_battle(std::string& err) {
    err.clear();
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (battle_started_ || !sides_ready_locked()) {
            return false;   
        }
        if (attached_seat_count_locked() != seat_count_) {
            return false;   
        }
    }

     
    std::unique_ptr<BattleContext> fresh;
    try {
        SeerRobot robots[2] = {
            SeerRobotFactory::create_robot(lineup_.side1, lineup_.medicines[0],
                                           lineup_.equip_item_ids[0]),
            SeerRobotFactory::create_robot(lineup_.side2, lineup_.medicines[1],
                                           lineup_.equip_item_ids[1]),
        };
        fresh.reset(new BattleContext(this, robots, lineup_.pvp_battle,
                                      static_cast<unsigned int>(match_id_)));
         
         
        fresh->is_boss_challenge = lineup_.boss_challenge;
         
         
         
        for (int side = 0; side < 2; ++side) {
            const auto& ids = lineup_.standby_pet_ids[side];
            if (!ids.empty()) {
                fresh->standby_initialized = true;
                for (std::size_t i = 0; i < ids.size() && i < 6; ++i) {
                    fresh->standby_pet_ids[side][i] = ids[i];
                    fresh->standby_is_spirit_king[side][i] =
                        PetFactory::pet_is_spirit_king(ids[i]);
                    fresh->standby_hp_consume_kit[side][i] =
                        PetFactory::pet_has_hp_consume_kit(ids[i]);
                }
            }
        }
    } catch (const std::exception& ex) {
        std::lock_guard<std::mutex> lk(mu_);
        side_received_[0] = false;   
        side_received_[1] = false;
        err = std::string("failed to build teams: ") + ex.what();
        log_room("ERROR", match_id_, err);
        return false;
    }

    {
        std::lock_guard<std::mutex> lk(mu_);
        if (battle_started_) {
            return false;   
        }
        context_ = std::move(fresh);
        context_->uuid = static_cast<unsigned int>(match_id_);
         
        context_->enable_tape(true);
        battle_started_ = true;
         
        last_reported_seq_ = -1;
        last_reported_waiting_player_ = -2;
    }

    log_room("INFO", match_id_, "battle started, seats=" + std::to_string(seat_count_));

     
    post_run();
    return true;
}

bool Room::submit_lineup(const BattleCreateRequest& request, std::string& err) {
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (battle_started_) {
            err = "battle already started";
            return false;
        }
        if (side_received_[0] || side_received_[1]) {
            err = "lineup already submitted";
            return false;
        }
         
        lineup_ = request;
        side_received_[0] = true;
        side_received_[1] = true;
    }
    const bool started = try_start_battle(err);
    if (!started) {
        err.clear();   
    }
    return true;
}

bool Room::submit_side(int seat, const std::array<BattlePetMessage, 6>& party, std::string& err) {
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (battle_started_) {
            err = "battle already started";
            return false;
        }
        if (seat < 0 || seat >= seat_count_) {
            err = "bad seat";
            return false;
        }
        if (side_received_[seat]) {
            err = "side already submitted for your seat";
            return false;
        }
        if (solo()) {
            err = "solo room takes both sides at once (submit_lineup)";
            return false;
        }
        if (seat == 0) {
            lineup_.side1 = party;
        } else {
            lineup_.side2 = party;
        }
        side_received_[seat] = true;
    }
    const bool started = try_start_battle(err);
    if (!started) {
        err.clear();
    }
    return true;
}

 

 
 
int Room::resolve_acting_player(const BattleContext* ctx) const {
    if (ctx == nullptr) {
        return -1;
    }
    if (ctx->currentState != State::CHOOSE_AFTER_DEATH) {
        return ctx->current_player_id_;
    }
    auto on_stage_dead = [ctx](int side) {
        const int slot = ctx->on_stage[side];
        if (slot < 0 || slot >= 6) {
            return false;
        }
        return ctx->seerRobot[side].elfPets[slot].hp <= 0;
    };
    const bool dead0 = on_stage_dead(0);
    const bool dead1 = on_stage_dead(1);
    if (dead0 && !dead1) {
        return 0;
    }
    if (dead1 && !dead0) {
        return 1;
    }
     
    return ctx->current_player_id_;
}

void Room::dispatch_input_locked(int player, std::string input) {
    context_->m_buffer.assign(input.begin(), input.end());
    context_->is_empty = false;
    waiting_ = false;
    waiting_player_ = -1;
}

void Room::post_run() {
     
     
     
     
     
     
     
     
     
     
    auto self = shared_from_this();
    battle_pool_->post([self] {
        if (self->context_ != nullptr && self->fsm_ != nullptr) {
             
             
            std::lock_guard<std::mutex> lk(self->run_mutex_);
            self->fsm_->run(self->context_.get());
        }
    });
}

void Room::submit_action(int seat, int robot, int action_type, int index) {
    std::string err;
    bool need_post = false;

    {
        std::lock_guard<std::mutex> lk(mu_);

        const int max_index = (action_type == static_cast<int>(proto::ActionType::CHOOSE_PET)) ? 6
            : (action_type == static_cast<int>(proto::ActionType::NONE)) ? 1 : 5;
        if (!battle_started_ || context_ == nullptr) {
            err = "battle not started";
        } else if (!seat_owns_player(seat, robot)) {
            err = "your seat cannot act for player " + std::to_string(robot);
        } else if (action_type < 0 || action_type > 3) {
            err = "bad action type";
        } else if (action_type == static_cast<int>(proto::ActionType::NONE)
                   ? (index != 0)
                   : (index < 0 || index >= max_index)) {
            err = "bad action index";
        } else if (waiting_ && waiting_player_ == robot && pending_inputs_[robot].empty()) {
             
            dispatch_input_locked(robot, proto::build_fsm_input(robot, action_type, index));
            need_post = true;
        } else {
             
             
             
             
             
             
            if (!pending_inputs_[robot].empty()) {
                err = "player " + std::to_string(robot) +
                      " already has a pending action; wait for INPUT_REQUIRED";
            } else {
                pending_inputs_[robot].push_back(proto::build_fsm_input(robot, action_type, index));
            }
        }
    }

    if (!err.empty()) {
        send_error_to_seat(seat, err);
        return;
    }
    if (need_post) {
        post_run();
    }
}

void Room::wait_for_input(BattleContext* ctx) {
    bool need_post = false;
    {
        std::lock_guard<std::mutex> lk(mu_);
        waiting_ = true;
        waiting_player_ = resolve_acting_player(ctx);
        if (waiting_player_ < 0 || waiting_player_ > 1) {
            return;   
        }

         
         
        auto& queue = pending_inputs_[waiting_player_];
        if (!queue.empty()) {
            std::string input = std::move(queue.front());
            queue.pop_front();
            dispatch_input_locked(waiting_player_, std::move(input));
            need_post = true;
        }
    }

    if (need_post) {
        post_run();
    }
}

void Room::async_write(int player_id, const std::string& data, BattleContext* ctx, BattleFsm* fsm) {
     
     
     
    send_frame_to_player(
        player_id,
        proto::build_frame(proto::Command::CMD_ERROR, static_cast<std::uint32_t>(match_id_), data));

     
     
     
    (void)ctx;
    auto self = shared_from_this();
    battle_pool_->post([self] {
        if (self->context_ != nullptr && self->fsm_ != nullptr) {
             
             
            std::lock_guard<std::mutex> lk(self->run_mutex_);
            self->fsm_->run(self->context_.get());
        }
    });
}

 

void Room::send_frame_to_all_seats(const std::string& frame) {
    std::array<SessionPtr, 2> snapshot;
    {
        std::lock_guard<std::mutex> lk(mu_);
        snapshot = seats_;
    }
    for (auto& s : snapshot) {
        if (s) {
            s->send_frame(frame);
        }
    }
}

void Room::send_frame_to_player(int player, const std::string& frame) {
    if (player < 0 || player > 1) {
        return;
    }
    SessionPtr target;
    {
        std::lock_guard<std::mutex> lk(mu_);
        target = seats_[seat_for_player(player)];
    }
    if (target) {
        target->send_frame(frame);
    }
}

void Room::send_error_to_seat(int seat, const std::string& text) {
    SessionPtr target;
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (seat >= 0 && seat < seat_count_) {
            target = seats_[seat];
        }
    }
    if (target) {
        target->send_frame(proto::build_frame(proto::Command::CMD_ERROR,
                                              static_cast<std::uint32_t>(match_id_), text));
    }
}

void Room::on_fsm_paused(BattleContext* ctx) {
    if (ctx == nullptr) {
        return;
    }

    const int seq = ctx->tape_.next_seq();
    int waiting_player = -1;
    {
        std::lock_guard<std::mutex> lk(mu_);
         
         
        if (waiting_) {
            waiting_player = waiting_player_;
        }
        if (seq == last_reported_seq_ && waiting_player == last_reported_waiting_player_) {
            return;
        }
        last_reported_seq_ = seq;
        last_reported_waiting_player_ = waiting_player;
    }

     
    const auto& samples = ctx->tape_.samples();
    if (!samples.empty()) {
        const std::string payload = tape_to_json(match_id_, samples);
        if (!payload.empty()) {
            send_frame_to_all_seats(proto::build_frame(
                proto::Command::TAPE, static_cast<std::uint32_t>(match_id_), payload));
        }
        ctx->tape_.clear_delivered();
    }

     
    if (ctx->currentState == State::FINISHED) {
        finish_battle(*ctx, "normal");
        return;
    }

    if (waiting_player < 0) {
        return;
    }

     
     
     
     
     
     
     
    const LegalActions legal = compute_legal_actions(*ctx, waiting_player);
    if (!has_any_legal_action(legal)) {
        log_room("ERROR", match_id_,
                 std::string("引擎卡死：等待玩家 ") + std::to_string(waiting_player) +
                     " 在「" + state_name_cn(ctx->currentState) +
                     "」操作，但没有任何合法动作（该方精灵是否已全灭？）。"
                     "服务端兜底结束本局 —— 这是引擎缺口，不是正常结束。");
        finish_battle(*ctx, "engine_no_legal_action");
        return;
    }

     
    const std::string payload =
        input_required_to_json(match_id_, *ctx, waiting_player, ctx->getStateJson());
    send_frame_to_player(waiting_player, proto::build_frame(
        proto::Command::INPUT_REQUIRED, static_cast<std::uint32_t>(match_id_), payload));

     
    log_room("INFO", match_id_,
             std::string("等待玩家 ") + std::to_string(waiting_player) + " 操作（回合 " +
                 std::to_string(ctx->roundCount) + "，" + state_name_cn(ctx->currentState) + "）");
}

void Room::finish_battle(BattleContext& ctx, const std::string& reason) {
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (battle_finished_reported_) {
            return;   
        }
        battle_finished_reported_ = true;
    }
    const std::string payload = battle_over_to_json(match_id_, ctx, ctx.getStateJson(), reason);
    send_frame_to_all_seats(proto::build_frame(proto::Command::BATTLE_OVER,
                                              static_cast<std::uint32_t>(match_id_), payload));
    log_room("INFO", match_id_, "battle finished (" + reason + ")");
}

 

void Room::set_step_mode(bool on) {
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (context_ == nullptr) {
            return;
        }
        context_->debug_step_mode = on;
    }
     
    post_run();
}

void Room::toggle_breakpoint(int state_id) {
    std::lock_guard<std::mutex> lk(mu_);
    if (context_ == nullptr) {
        return;
    }
    auto& bps = context_->breakpoints;
    if (bps.count(state_id)) {
        bps.erase(state_id);
    } else {
        bps.insert(state_id);
    }
}

int Room::current_state() const {
    std::lock_guard<std::mutex> lk(mu_);
    return context_ == nullptr ? -999 : static_cast<int>(context_->currentState);
}

 

 
 
 
 
 
void Room::debug_mutate(const std::string& payload) {
    const auto reply = [this](const std::string& body) {
        send_frame_to_all_seats(proto::build_frame(
            proto::Command::DEBUG_MUTATE, static_cast<std::uint32_t>(match_id_), body));
    };

    nlohmann::json doc;
    try {
        doc = nlohmann::json::parse(payload);
    } catch (const std::exception& ex) {
        reply(std::string("{\"ok\":false,\"error\":\"bad json: ") + ex.what() + "\"}");
        return;
    }
    if (!doc.is_object() || !doc.contains("ops") || !doc["ops"].is_array()) {
        reply("{\"ok\":false,\"error\":\"expected {\\\"ops\\\": [...]}}\"}");
        return;
    }

     
    BattleContext* ctx = nullptr;
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (!battle_started_ || context_ == nullptr) {
            reply("{\"ok\":false,\"error\":\"battle not started\"}");
            return;
        }
        if (!waiting_) {
            reply("{\"ok\":false,\"error\":"
                  "\"引擎未泊车：等输入提示出现（或逐步/断点停下）后再注入\"}");
            return;
        }
        ctx = context_.get();
    }

     
    nlohmann::json notes = nlohmann::json::array();
    {
        std::lock_guard<std::mutex> run_lk(ctx->run_mutex);
        for (const auto& item : doc["ops"]) {
            if (!item.is_object() || !item.contains("op")) {
                notes.push_back("✗ 非法操作项");
                continue;
            }
            const std::string op = item.value("op", "");
            const auto ival = [&item](const char* key, int dflt) {
                return item.contains(key) && item[key].is_number_integer()
                           ? item[key].get<int>() : dflt;
            };
            battle_mutate::Outcome out;
            if (op == "set_hp") {
                out = battle_mutate::set_hp(*ctx, ival("side", -1), ival("slot", -1),
                                            ival("value", 0));
            } else if (op == "set_pp") {
                out = battle_mutate::set_pp(*ctx, ival("side", -1), ival("slot", -1),
                                            ival("skill", -1), ival("value", 0));
            } else if (op == "set_level") {
                out = battle_mutate::set_level(*ctx, ival("side", -1), ival("stat", -1),
                                               ival("value", 0));
            } else if (op == "anomaly") {
                out = battle_mutate::apply_anomaly(*ctx, ival("side", -1), ival("id", -1),
                                                   ival("rounds", 1));
            } else if (op == "cure") {
                out = battle_mutate::cure_anomaly(*ctx, ival("side", -1), ival("id", -1));
            } else if (op == "mark") {
                out = battle_mutate::attach_mark(*ctx, ival("src", -1), ival("dst", -1));
            } else if (op == "unmark") {
                out = battle_mutate::clear_marks(*ctx, ival("side", -1));
            } else {
                out = battle_mutate::Outcome{false, "", "unknown op: " + op};
            }
            if (out.ok) {
                notes.push_back(out.note);
                log_room("INFO", match_id_, "手术: " + out.note);
            } else {
                notes.push_back("✗ " + out.err);
                log_room("WARN", match_id_, "手术被拒: " + out.err);
            }
        }
    }

    nlohmann::json body;
    body["ok"] = true;
    body["notes"] = notes;
    reply(body.dump());
     
    send_frame_to_all_seats(proto::build_frame(
        proto::Command::SYNC_STATE, static_cast<std::uint32_t>(match_id_), state_json()));
}

bool Room::is_waiting_for_input() const {
    std::lock_guard<std::mutex> lk(mu_);
    return waiting_;
}

int Room::waiting_player() const {
    std::lock_guard<std::mutex> lk(mu_);
    return waiting_player_;
}

std::string Room::state_json() {
    std::lock_guard<std::mutex> lk(mu_);
    if (context_ == nullptr) {
        return std::string("{\"error\":\"battle not started\"}");
    }
    return context_->getStateJson();
}

std::string Room::legal_actions_json(int player) {
    std::lock_guard<std::mutex> lk(mu_);
    if (context_ == nullptr) {
        return std::string("{\"error\":\"battle not started\"}");
    }
    if (player < 0) {
        player = waiting_ ? waiting_player_ : 0;
    }
    return legal_actions_to_json(compute_legal_actions(*context_, player));
}

std::string Room::full_state_json() {
    std::lock_guard<std::mutex> lk(mu_);
    if (context_ == nullptr) {
        return std::string("{\"error\":\"battle not started\"}");
    }
    return context_->getFullStateJson();
}

}   
