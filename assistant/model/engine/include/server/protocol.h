#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

 
 
 
 
 
 
 

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace proto {

constexpr std::size_t kHeaderSize = 10;

 
 
 
constexpr std::uint16_t kProtocolVersion = 1;

enum class Command : std::uint16_t {
    INVALID = 0,

     
    SELECT_SKILL = 1,     
    USE_MEDICINE = 2,     
    CHOOSE_PET = 3,       
    SEND_EMOJI = 4,       
    INIT_BATTLE = 5,      
    INIT_BATTLE_JSON = 6,   

     
    SYNC_STATE = 10,      
    HEARTBEAT = 11,

     
    DEBUG_STEP = 20,         
    DEBUG_CONTINUE = 21,     
    DEBUG_BREAKPOINT = 22,   
    DEBUG_FULLSTATE = 23,    
    DEBUG_MUTATE = 24,       
                             

     
     
    TAPE = 30,
     
    INPUT_REQUIRED = 31,
     
    LEGAL_ACTIONS = 32,
     
    CMD_ERROR = 33,
     
    ROOM_INFO = 34,
     
    BATTLE_OVER = 35,
     
     
     
    HELLO = 36,
};

inline const char* command_name(Command cmd) {
    switch (cmd) {
        case Command::INVALID: return "INVALID";
        case Command::SELECT_SKILL: return "SELECT_SKILL";
        case Command::USE_MEDICINE: return "USE_MEDICINE";
        case Command::CHOOSE_PET: return "CHOOSE_PET";
        case Command::INIT_BATTLE: return "INIT_BATTLE";
        case Command::INIT_BATTLE_JSON: return "INIT_BATTLE_JSON";
        case Command::SYNC_STATE: return "SYNC_STATE";
        case Command::HEARTBEAT: return "HEARTBEAT";
        case Command::DEBUG_STEP: return "DEBUG_STEP";
        case Command::DEBUG_CONTINUE: return "DEBUG_CONTINUE";
        case Command::DEBUG_BREAKPOINT: return "DEBUG_BREAKPOINT";
        case Command::DEBUG_FULLSTATE: return "DEBUG_FULLSTATE";
        case Command::DEBUG_MUTATE: return "DEBUG_MUTATE";
        case Command::TAPE: return "TAPE";
        case Command::INPUT_REQUIRED: return "INPUT_REQUIRED";
        case Command::LEGAL_ACTIONS: return "LEGAL_ACTIONS";
        case Command::CMD_ERROR: return "ERROR";
        case Command::ROOM_INFO: return "ROOM_INFO";
        case Command::BATTLE_OVER: return "BATTLE_OVER";
        case Command::HELLO: return "HELLO";
        default: return "UNKNOWN";
    }
}

struct Header {
    std::uint32_t total_length = 0;
    Command command = Command::INVALID;
    std::uint32_t uuid = 0;
};

 
 
 

inline void write_u16_be(char* p, std::uint16_t v) {
    p[0] = static_cast<char>((v >> 8) & 0xff);
    p[1] = static_cast<char>(v & 0xff);
}

inline void write_u32_be(char* p, std::uint32_t v) {
    p[0] = static_cast<char>((v >> 24) & 0xff);
    p[1] = static_cast<char>((v >> 16) & 0xff);
    p[2] = static_cast<char>((v >> 8) & 0xff);
    p[3] = static_cast<char>(v & 0xff);
}

inline std::uint16_t read_u16_be(const char* p) {
    return static_cast<std::uint16_t>((static_cast<std::uint8_t>(p[0]) << 8) |
                                      static_cast<std::uint8_t>(p[1]));
}

inline std::uint32_t read_u32_be(const char* p) {
    return (static_cast<std::uint32_t>(static_cast<std::uint8_t>(p[0])) << 24) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(p[1])) << 16) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(p[2])) << 8) |
           static_cast<std::uint32_t>(static_cast<std::uint8_t>(p[3]));
}

 
inline std::string build_frame(Command cmd, std::uint32_t uuid, const std::string& payload) {
    std::string frame(kHeaderSize, '\0');
    const std::uint32_t total = static_cast<std::uint32_t>(kHeaderSize + payload.size());
    write_u32_be(&frame[0], total);
    write_u16_be(&frame[4], static_cast<std::uint16_t>(cmd));
    write_u32_be(&frame[6], uuid);
    frame += payload;
    return frame;
}

 
inline bool parse_header(const char* frame, std::size_t frame_len, Header& out) {
    if (frame == nullptr || frame_len < kHeaderSize) {
        return false;
    }
    out.total_length = read_u32_be(frame);
    out.command = static_cast<Command>(read_u16_be(frame + 4));
    out.uuid = read_u32_be(frame + 6);
    return true;
}

 
struct ActionPayload {
    int robot = -1;
    int action_type = -1;
    int index = -1;
};

inline std::string build_action_payload(int robot, int action_type, int index) {
    std::string out(3 * sizeof(std::int32_t), '\0');
    write_u32_be(&out[0], static_cast<std::uint32_t>(robot));
    write_u32_be(&out[4], static_cast<std::uint32_t>(action_type));
    write_u32_be(&out[8], static_cast<std::uint32_t>(index));
    return out;
}

 
 
 
 
 
 
 
 
 
inline std::string build_fsm_input(int robot, int action_type, int index) {
    std::string out(4 * sizeof(std::int32_t), '\0');
    const std::int32_t native_input[4] = {robot, action_type, index, 0};
    std::memcpy(&out[0], native_input, sizeof(native_input));
    return out;
}

inline ActionPayload decode_action_payload(const char* data, std::size_t len) {
    ActionPayload out;
    if (data == nullptr || len < 3 * sizeof(std::int32_t)) {
        return out;
    }
    out.robot = static_cast<int>(read_u32_be(data));
    out.action_type = static_cast<int>(read_u32_be(data + 4));
    out.index = static_cast<int>(read_u32_be(data + 8));
    return out;
}

 
enum class ActionType : int {
    CHOOSE_PET = 0,
    SELECT_SKILL = 1,
    USE_MEDICINE = 2,
    NONE = 3,    
};

inline const char* action_type_name(int t) {
    switch (t) {
        case 0: return "choose_pet";
        case 1: return "skill";
        case 2: return "medicine";
        default: return "unknown";
    }
}

}   

#endif   
