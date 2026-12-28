#ifndef NET_REACTOR_H
#define NET_REACTOR_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <net/poller.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace net {

class Reactor;
class Connection;

using ConnectionPtr = std::shared_ptr<Connection>;

 
using ReadHandler = std::function<void(const ConnectionPtr&, const char* data, std::size_t len)>;
 
using CloseHandler = std::function<void(const ConnectionPtr&)>;
 
using AcceptHandler = std::function<void(const ConnectionPtr&)>;
 
using WriteDoneHandler = std::function<void()>;

using TimerId = std::uint64_t;

class Connection : public std::enable_shared_from_this<Connection> {
public:
    ~Connection();

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    int fd() const { return fd_; }
     
    const std::string& peer() const { return peer_; }
    bool closed() const { return closed_.load(std::memory_order_acquire); }

     
    std::size_t pending_write_bytes() const;

    void set_read_handler(ReadHandler h) { read_handler_ = std::move(h); }
    void set_close_handler(CloseHandler h) { close_handler_ = std::move(h); }

     
    void set_idle_timeout_ms(int ms) { idle_timeout_ms_ = ms; }
    int idle_timeout_ms() const { return idle_timeout_ms_; }

     
     
    bool write(std::string bytes, WriteDoneHandler on_done = {});

     
    void close();

     
    bool is_in_loop_thread() const;

private:
    friend class Reactor;

    Connection(Reactor* reactor, int fd, std::string peer);

    struct OutEntry {
        std::string bytes;
        std::size_t sent = 0;
        WriteDoneHandler on_done;
    };

     
    void touch();
    void handle_readable();
    void flush();
    void do_close();

    Reactor* reactor_ = nullptr;
    int fd_ = -1;
    std::string peer_;
    std::atomic<bool> closed_{false};

    ReadHandler read_handler_;
    CloseHandler close_handler_;

    mutable std::mutex write_mutex_;
    std::deque<OutEntry> out_queue_;
    std::size_t queued_bytes_ = 0;
    bool want_write_registered_ = false;

    bool close_handler_fired_ = false;
    std::chrono::steady_clock::time_point last_active_ = std::chrono::steady_clock::now();
    int idle_timeout_ms_ = 0;
};

 
class Reactor {
public:
    struct Options {
         
        std::size_t max_write_queue_bytes = 8u * 1024u * 1024u;
         
        int idle_sweep_interval_ms = 1000;
    };

    Reactor();
    explicit Reactor(Options options);
    ~Reactor();

    Reactor(const Reactor&) = delete;
    Reactor& operator=(const Reactor&) = delete;

     
    bool listen(const std::string& host, std::uint16_t port, int backlog = 128);

     
    std::uint16_t local_port() const { return local_port_; }

     
    void set_accept_handler(AcceptHandler h) { accept_handler_ = std::move(h); }

     
     
     
     
    using ConnectionRouter = std::function<Reactor*()>;
    void set_connection_router(ConnectionRouter router) { connection_router_ = std::move(router); }

     
    void run();
     
    void run_once(int timeout_ms);
     
    void stop();

     
    void post(std::function<void()> fn);

     
     
     
     
    TimerId run_after(int delay_ms, std::function<void()> fn);
    TimerId run_every(int interval_ms, std::function<void()> fn);
    void cancel_timer(TimerId id);

    bool in_loop_thread() const;
    std::size_t connection_count() const;

     
     
     
     
     
     
     
     
     
    void adopt_connection(const ConnectionPtr& conn);

    const Options& options() const { return options_; }
    const char* backend() const { return Poller::backend_name(); }

private:
    friend class Connection;

    struct TimerEntry {
        TimerId id = 0;
        int interval_ms = 0;   
        std::function<void()> fn;
    };

    void register_connection(const ConnectionPtr& conn);
    void request_close(const ConnectionPtr& conn);
    void sweep_closed();
    void sweep_timers();
    void sweep_idle();
    void drain_posted();
    void accept_ready();
    void wakeup();
    void drain_wakeup();
    int next_timeout_ms() const;
    void schedule_flush(const ConnectionPtr& conn);

    Options options_;
    std::unique_ptr<Poller> poller_;
    int listen_fd_ = -1;
    std::uint16_t local_port_ = 0;
    AcceptHandler accept_handler_;
    ConnectionRouter connection_router_;

    std::unordered_map<int, ConnectionPtr> connections_;
    std::vector<int> closing_;

     
     
    using TimerMap = std::multimap<std::chrono::steady_clock::time_point, TimerEntry>;
    TimerMap timers_;
    TimerId next_timer_id_ = 1;
    std::unordered_map<TimerId, TimerMap::iterator> timer_index_;

     
    std::mutex posted_mutex_;
    std::deque<std::function<void()>> posted_;
    int wakeup_pipe_[2] = {-1, -1};

    std::atomic<bool> running_{false};
    std::atomic<bool> stop_requested_{false};
    std::thread::id loop_thread_id_{};
};

}   

#endif   
