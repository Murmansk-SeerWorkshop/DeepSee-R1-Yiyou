#ifndef NET_POLLER_H
#define NET_POLLER_H

 
 
 
 
 
 
 
 
 
 
 
 
 

#include <cstdint>
#include <memory>

namespace net {

enum class PollOp {
    kAdd,   
    kMod,   
    kDel,   
};

struct PollEvent {
    int fd = -1;
    bool readable = false;
    bool writable = false;
    bool error = false;   
};

class Poller {
public:
    virtual ~Poller() = default;

     
    virtual bool control(int fd, bool want_read, bool want_write, PollOp op) = 0;

     
     
    virtual int wait(PollEvent* out, int max_events, int timeout_ms) = 0;

     
    static std::unique_ptr<Poller> create();

     
    static const char* backend_name();
};

}   

#endif   
