#ifndef SERVER_SERVICE_H
#define SERVER_SERVICE_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <net/reactor.h>
#include <server/protocol.h>
#include <thread_pool/thread_pool_base.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace server {

class Room;
class Session;

using RoomPtr = std::shared_ptr<Room>;
using SessionPtr = std::shared_ptr<Session>;

class BattleService {
public:
    struct Options {
        std::string host = "127.0.0.1";
        std::uint16_t port = 4399;
        int seat_count = 1;       
        int battle_threads = 4;   
        int backlog = 128;
        int worker_count = 1;     
        int acceptor_count = 1;   
                                  
                                  
         
        std::size_t max_write_queue_bytes = 8u * 1024u * 1024u;
         
        int idle_timeout_ms = 0;
    };

    explicit BattleService(Options options);
    ~BattleService();

    BattleService(const BattleService&) = delete;
    BattleService& operator=(const BattleService&) = delete;

     
     
    bool start();
     
    void stop();

     
     
     
    RoomPtr assign_room(const SessionPtr& session, std::string& err);
    void on_session_closed(const SessionPtr& session);

     
    void on_room_empty(int match_id);

    int seat_count() const { return options_.seat_count; }
    std::size_t room_count() const;
    std::size_t session_count() const;

     
    std::uint16_t local_port() const { return local_port_; }
    const char* backend() const;

private:
    int next_match_id();
    void on_accept(const net::ConnectionPtr& conn);

    Options options_;

     
    std::vector<std::unique_ptr<net::Reactor>> reactors_;
    std::vector<std::thread> loop_threads_;
    std::uint16_t local_port_ = 0;

    std::shared_ptr<ThreadPoolBase> battle_pool_;

    mutable std::mutex mu_;
    std::unordered_map<int, RoomPtr> rooms_;
    std::vector<SessionPtr> sessions_;
    int next_match_id_ = 1;
};

}   

#endif   
