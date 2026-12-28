#include <server/service.h>

#include <net/poller.h>
#include <net/reactor.h>
#include <server/room.h>
#include <server/session.h>
#include <thread_pool/native_thread_pool.h>

#include <algorithm>
#include <cstdio>
#include <mutex>
#include <thread>

namespace server {
namespace {

void log_svc(const char* level, const std::string& msg) {
    std::printf("[%s] [service] %s\n", level, msg.c_str());
    std::fflush(stdout);
}

}   

BattleService::BattleService(Options options) : options_(std::move(options)) {}

BattleService::~BattleService() {
    stop();
}

bool BattleService::start() {
    if (options_.seat_count != 1 && options_.seat_count != 2) {
        log_svc("ERROR", "seat_count must be 1 (solo) or 2 (pvp)");
        return false;
    }

    int workers = std::max(1, options_.worker_count);
    int acceptors = std::max(1, std::min(options_.acceptor_count, workers));
     
    if (options_.port == 0 && acceptors > 1) {
        log_svc("WARN", "port=0 with multiple acceptors would listen on random ports; "
                        "forcing acceptor_count=1");
        acceptors = 1;
    }

    battle_pool_ = std::make_shared<NativeThreadPool>(
        static_cast<std::size_t>(options_.battle_threads > 0 ? options_.battle_threads : 1));
    battle_pool_->start();

     
    for (int i = 0; i < workers; ++i) {
        net::Reactor::Options ropts;
        ropts.idle_sweep_interval_ms = 1000;
        reactors_.emplace_back(new net::Reactor(ropts));
    }

     
     
     
     
    std::vector<net::Reactor*> ring;
    ring.reserve(reactors_.size());
    for (auto& r : reactors_) {
        ring.push_back(r.get());
    }
    auto counter = std::make_shared<std::atomic<std::uint64_t>>(0);
    for (auto& r : reactors_) {
        r->set_connection_router([ring, counter]() -> net::Reactor* {
            return ring[counter->fetch_add(1, std::memory_order_relaxed) % ring.size()];
        });
    }

     
     
     
     
    for (auto& r : reactors_) {
        r->set_accept_handler([this](const net::ConnectionPtr& conn) { on_accept(conn); });
    }

     
    for (int i = 0; i < acceptors; ++i) {
        if (!reactors_[static_cast<std::size_t>(i)]->listen(options_.host, options_.port,
                                                            options_.backlog)) {
            log_svc("ERROR", "listen failed on " + options_.host + ":" +
                                 std::to_string(options_.port));
            return false;
        }
    }
    local_port_ = reactors_[0]->local_port();

     
    for (auto& r : reactors_) {
        net::Reactor* rr = r.get();
        loop_threads_.emplace_back([rr] { rr->run(); });
    }

    log_svc("INFO", "listening on " + options_.host + ":" + std::to_string(local_port_) + " (" +
                        std::to_string(workers) + " workers, " + std::to_string(acceptors) +
                        " acceptors, " +
                        (options_.seat_count == 1 ? "solo: 每连接一局，一个连接驱动双方)"
                                                  : "pvp: 两连接一局)"));
    return true;
}

void BattleService::on_accept(const net::ConnectionPtr& conn) {
     
    static std::atomic<int> next_session_id{1};
    auto session = std::make_shared<Session>(next_session_id.fetch_add(1), conn, *this);

    {
        std::lock_guard<std::mutex> lk(mu_);
        sessions_.push_back(session);
    }

     
     
    std::weak_ptr<Session> weak = session;
    conn->set_read_handler([weak](const net::ConnectionPtr&, const char* data, std::size_t len) {
        if (auto s = weak.lock()) {
            s->on_read(data, len);
        }
    });
    conn->set_close_handler([weak, this](const net::ConnectionPtr&) {
        if (auto s = weak.lock()) {
            s->on_close();
            on_session_closed(s);
        }
    });

    log_svc("INFO", "session " + std::to_string(session->id()) + " connected from " + conn->peer());
}

void BattleService::stop() {
     
     
     
    for (auto& r : reactors_) {
        r->stop();
    }
    for (auto& t : loop_threads_) {
        if (t.joinable()) {
            t.join();
        }
    }
    loop_threads_.clear();

    std::vector<RoomPtr> rooms;
    {
        std::lock_guard<std::mutex> lk(mu_);
        for (auto& kv : rooms_) {
            rooms.push_back(kv.second);
        }
        rooms_.clear();
        sessions_.clear();
    }
    rooms.clear();   

    if (battle_pool_) {
        battle_pool_->stop(true);
        battle_pool_.reset();
    }

    reactors_.clear();   
}

int BattleService::next_match_id() {
    std::lock_guard<std::mutex> lk(mu_);
    return next_match_id_++;
}

const char* BattleService::backend() const {
    return net::Poller::backend_name();
}

std::size_t BattleService::room_count() const {
    std::lock_guard<std::mutex> lk(mu_);
    return rooms_.size();
}

std::size_t BattleService::session_count() const {
    std::lock_guard<std::mutex> lk(mu_);
    return sessions_.size();
}

RoomPtr BattleService::assign_room(const SessionPtr& session, std::string& err) {
    err.clear();
    if (!session) {
        err = "null session";
        return nullptr;
    }

    std::lock_guard<std::mutex> lk(mu_);

    if (options_.seat_count == 2) {
         
        for (auto& kv : rooms_) {
            RoomPtr room = kv.second;
            if (room->battle_started()) {
                continue;
            }
            const int seat = room->attached_seat_count();
            if (seat >= room->seat_count()) {
                continue;
            }
            if (!room->attach_seat(seat, session)) {
                continue;
            }
            session->bind_room(room, seat);
            log_svc("INFO", "session " + std::to_string(session->id()) + " joined match " +
                                std::to_string(room->match_id()) + " as seat " +
                                std::to_string(seat));
            return room;
        }
    }

     
    const int match_id = next_match_id_++;
    auto room = std::make_shared<Room>(match_id, battle_pool_, options_.seat_count);
    rooms_[match_id] = room;
    if (!room->attach_seat(0, session)) {
        err = "failed to attach seat 0";
        rooms_.erase(match_id);
        return nullptr;
    }
    session->bind_room(room, 0);
    log_svc("INFO", "session " + std::to_string(session->id()) + " created match " +
                        std::to_string(match_id) + " seats=" + std::to_string(options_.seat_count));
    return room;
}

void BattleService::on_room_empty(int match_id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = rooms_.find(match_id);
    if (it == rooms_.end()) {
        return;
    }
     
     
    rooms_.erase(it);
    log_svc("INFO", "match " + std::to_string(match_id) + " recycled (no seats left)");
}

void BattleService::on_session_closed(const SessionPtr& session) {
    if (!session) {
        return;
    }

     
     
    {
        std::lock_guard<std::mutex> lk(mu_);
        sessions_.erase(std::remove(sessions_.begin(), sessions_.end(), session), sessions_.end());
    }

    RoomPtr room = session->room();
    const int seat = session->seat();
    if (room && seat >= 0) {
        room->detach_seat(seat);
    }

     
     
    if (room && !room->has_any_seat()) {
        on_room_empty(room->match_id());
    }

    log_svc("INFO", "session " + std::to_string(session->id()) + " closed");
}

}   
