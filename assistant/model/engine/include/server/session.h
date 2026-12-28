#ifndef SERVER_SESSION_H
#define SERVER_SESSION_H

 
 
 
 
 
 
 
 
 
 

#include <net/framing.h>
#include <net/reactor.h>
#include <server/protocol.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

namespace server {

class Session;
class Room;
class BattleService;

using SessionPtr = std::shared_ptr<Session>;
using RoomPtr = std::shared_ptr<Room>;

class Session : public std::enable_shared_from_this<Session> {
public:
    Session(int id, const net::ConnectionPtr& conn, BattleService& service);
    ~Session();

    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    int id() const { return id_; }
    int seat() const { return seat_; }
    bool in_room() const;
    RoomPtr room() const;

     
    void bind_room(const RoomPtr& room, int seat);

     
    void send_frame(const std::string& frame);

     
    void on_read(const char* data, std::size_t len);
    void on_close();

private:
    void dispatch(proto::Command cmd, std::uint32_t uuid, const std::string& payload);
    void handle_init_battle(std::uint32_t uuid, const std::string& payload, bool json_form);
    void handle_action(std::uint32_t uuid, const std::string& payload);
    void send_error(const std::string& text);
    void send_payload(proto::Command cmd, const std::string& payload);
    bool ensure_room(std::string& err);

    const int id_;
    net::ConnectionPtr conn_;
    BattleService& service_;

    net::LengthPrefixedFramer framer_;
    std::weak_ptr<Room> room_;
    int seat_ = -1;
};

}   

#endif   
