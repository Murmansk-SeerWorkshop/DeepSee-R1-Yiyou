 
 
 
 
 
 
 

#include <cstdint>
#include <net/reactor.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <mutex>
#include <string>
#include <vector>

#if defined(_WIN32)
 
 
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>   
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace net {
namespace {

constexpr int kMaxEventsPerWait = 256;
 
constexpr int kMaxReadBurstPerEvent = 64;
 
constexpr int kMaxAcceptBurst = 128;

#if defined(MSG_NOSIGNAL)
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
 
 
 
constexpr int kSendFlags = 0;
#endif

#if defined(_WIN32)

 
 
 
void ensure_winsock() {
    static std::once_flag once;
    std::call_once(once, [] {
        WSADATA data{};
        const int rc = ::WSAStartup(MAKEWORD(2, 2), &data);
        if (rc != 0) {
            std::fprintf(stderr, "[net] WSAStartup failed: %d\n", rc);
        }
    });
}

 
 
 
 
inline int socket_to_fd(SOCKET s) { return static_cast<int>(s); }
inline SOCKET fd_to_socket(int fd) { return static_cast<SOCKET>(fd); }

 
inline int sock_err() { return static_cast<int>(::WSAGetLastError()); }
constexpr int kSockErrWouldBlock = WSAEWOULDBLOCK;
constexpr int kSockErrInProgress = WSAEINPROGRESS;
constexpr int kSockErrInterrupted = WSAEINTR;
constexpr int kSockErrBadFd = WSAENOTSOCK;
constexpr int kSockErrConnAborted = WSAECONNABORTED;

 
std::string sock_err_str(int err) {
    char buf[256] = {0};
    ::FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
                     static_cast<DWORD>(err), MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), buf,
                     sizeof(buf), nullptr);
    std::string text(buf);
    while (!text.empty() &&
           (text.back() == '\n' || text.back() == '\r' || text.back() == ' ')) {
        text.pop_back();
    }
    if (text.empty()) {
        text = "winsock error";
    }
    return text + " (code " + std::to_string(err) + ")";
}

void close_socket_fd(int fd) { ::closesocket(fd_to_socket(fd)); }

 
bool set_nonblocking(int fd) {
    u_long mode = 1;
    return ::ioctlsocket(fd_to_socket(fd), FIONBIO, &mode) == 0;
}

 
 
 
bool create_wakeup_pair(int out[2]) {
    SOCKET listener = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) {
        return false;
    }
    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ::htonl(0x7F000001u);   
    addr.sin_port = 0;
    if (::bind(listener, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 ||
        ::listen(listener, 1) != 0) {
        ::closesocket(listener);
        return false;
    }
    sockaddr_in bound;
    std::memset(&bound, 0, sizeof(bound));
    int bound_len = sizeof(bound);
    if (::getsockname(listener, reinterpret_cast<sockaddr*>(&bound), &bound_len) != 0) {
        ::closesocket(listener);
        return false;
    }
    SOCKET write_end = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (write_end == INVALID_SOCKET) {
        ::closesocket(listener);
        return false;
    }
    if (::connect(write_end, reinterpret_cast<sockaddr*>(&bound), sizeof(bound)) != 0) {
        ::closesocket(write_end);
        ::closesocket(listener);
        return false;
    }
    SOCKET read_end = ::accept(listener, nullptr, nullptr);
    ::closesocket(listener);
    if (read_end == INVALID_SOCKET) {
        ::closesocket(write_end);
        return false;
    }

    int one = 1;
    const char* one_p = reinterpret_cast<const char*>(&one);
    ::setsockopt(write_end, IPPROTO_TCP, TCP_NODELAY, one_p, sizeof(one));
    ::setsockopt(read_end, IPPROTO_TCP, TCP_NODELAY, one_p, sizeof(one));
    u_long nonblocking = 1;
    ::ioctlsocket(write_end, FIONBIO, &nonblocking);
    ::ioctlsocket(read_end, FIONBIO, &nonblocking);

    out[0] = socket_to_fd(read_end);    
    out[1] = socket_to_fd(write_end);   
    return true;
}

 
inline int wakeup_notify(int fd, const void* buf, std::size_t len) {
    return ::send(fd_to_socket(fd), static_cast<const char*>(buf), static_cast<int>(len), 0);
}
inline int wakeup_drain_once(int fd, void* buf, std::size_t len) {
    return ::recv(fd_to_socket(fd), static_cast<char*>(buf), static_cast<int>(len), 0);
}
inline int sock_send(int fd, const char* buf, int len, int flags) {
    return ::send(fd_to_socket(fd), buf, len, flags);
}
inline int sock_recv(int fd, char* buf, int len, int flags) {
    return ::recv(fd_to_socket(fd), buf, len, flags);
}

#else   

 
inline int socket_to_fd(int fd) { return fd; }
inline int fd_to_socket(int fd) { return fd; }

inline int sock_err() { return errno; }
constexpr int kSockErrWouldBlock = EAGAIN;
constexpr int kSockErrInProgress = EINPROGRESS;
constexpr int kSockErrInterrupted = EINTR;
constexpr int kSockErrBadFd = EBADF;
constexpr int kSockErrConnAborted = ECONNABORTED;

std::string sock_err_str(int err) { return std::strerror(err); }

void close_socket_fd(int fd) { ::close(fd); }

bool set_nonblocking(int fd) {
    const int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return false;
    }
    return ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

bool create_wakeup_pair(int out[2]) {
    if (::pipe(out) != 0) {
        return false;
    }
    set_nonblocking(out[0]);
    set_nonblocking(out[1]);
    return true;
}

 
inline ssize_t wakeup_notify(int fd, const void* buf, std::size_t len) {
    return ::write(fd, buf, len);
}
inline ssize_t wakeup_drain_once(int fd, void* buf, std::size_t len) {
    return ::read(fd, buf, len);
}
inline ssize_t sock_send(int fd, const char* buf, std::size_t len, int flags) {
    return ::send(fd, buf, len, flags);
}
inline ssize_t sock_recv(int fd, char* buf, std::size_t len, int flags) {
    return ::recv(fd, buf, len, flags);
}

#endif   

void set_common_socket_options(int fd) {
    int one = 1;
     
     
    const char* one_p = reinterpret_cast<const char*>(&one);
    ::setsockopt(fd_to_socket(fd), IPPROTO_TCP, TCP_NODELAY, one_p, sizeof(one));
    ::setsockopt(fd_to_socket(fd), SOL_SOCKET, SO_KEEPALIVE, one_p, sizeof(one));
#if defined(SO_NOSIGPIPE)
     
    ::setsockopt(fd_to_socket(fd), SOL_SOCKET, SO_NOSIGPIPE, one_p, sizeof(one));
#endif
}

std::string format_peer(const sockaddr* sa, socklen_t len) {
#ifndef NI_MAXHOST
#define NI_MAXHOST 1025
#endif
#ifndef NI_MAXSERV
#define NI_MAXSERV 32
#endif
    char host[NI_MAXHOST] = {0};
    char serv[NI_MAXSERV] = {0};
    if (::getnameinfo(sa, len, host, sizeof(host), serv, sizeof(serv),
                      NI_NUMERICHOST | NI_NUMERICSERV) != 0) {
        return "unknown";
    }
    return std::string(host) + ":" + serv;
}

}   

 

Connection::Connection(Reactor* reactor, int fd, std::string peer)
    : reactor_(reactor), fd_(fd), peer_(std::move(peer)) {}

Connection::~Connection() {
     
    if (!closed_.load(std::memory_order_acquire) && fd_ >= 0) {
        close_socket_fd(fd_);
    }
}

bool Connection::is_in_loop_thread() const {
    return reactor_ != nullptr && reactor_->in_loop_thread();
}

std::size_t Connection::pending_write_bytes() const {
    std::lock_guard<std::mutex> lk(write_mutex_);
    return queued_bytes_;
}

void Connection::touch() {
    last_active_ = std::chrono::steady_clock::now();
}

bool Connection::write(std::string bytes, WriteDoneHandler on_done) {
    if (closed_.load(std::memory_order_acquire)) {
        return false;
    }

    const std::size_t max_backlog = reactor_->options().max_write_queue_bytes;
    bool overflow = false;
    std::size_t backlog_snapshot = 0;
    std::size_t attempted = 0;

    {
        std::lock_guard<std::mutex> lk(write_mutex_);
        if (closed_.load(std::memory_order_relaxed)) {
            return false;
        }
         
         
         
        if (queued_bytes_ >= max_backlog) {
            overflow = true;
            backlog_snapshot = queued_bytes_;
            attempted = bytes.size();
        } else {
            OutEntry entry;
            entry.bytes = std::move(bytes);
            entry.on_done = std::move(on_done);
            queued_bytes_ += entry.bytes.size();
            out_queue_.push_back(std::move(entry));
        }
    }

    if (overflow) {
         
        std::fprintf(stderr, "[net] write backlog %zu >= %zu (msg %zu) on %s, closing\n",
                     backlog_snapshot, max_backlog, attempted, peer_.c_str());
        close();
        return false;
    }

    reactor_->schedule_flush(shared_from_this());
    return true;
}

void Connection::close() {
    if (closed_.load(std::memory_order_acquire)) {
        return;
    }
    if (is_in_loop_thread()) {
        do_close();
        return;
    }
     
    auto self = shared_from_this();
    reactor_->post([self] { self->do_close(); });
}

void Connection::do_close() {
    bool expected = false;
    if (!closed_.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        return;   
    }
    reactor_->request_close(shared_from_this());
}

void Connection::handle_readable() {
    if (closed_.load(std::memory_order_acquire)) {
        return;
    }

    char buf[64 * 1024];
    for (int burst = 0; burst < kMaxReadBurstPerEvent; ++burst) {
        const auto n = sock_recv(fd_, buf, static_cast<int>(sizeof(buf)), 0);
        if (n > 0) {
            touch();
            if (read_handler_) {
                read_handler_(shared_from_this(), buf, static_cast<std::size_t>(n));
            }
            if (closed_.load(std::memory_order_acquire)) {
                return;   
            }
            continue;
        }
        if (n == 0) {
            do_close();   
            return;
        }
        const int err = sock_err();
        if (err == kSockErrInterrupted) {
            continue;
        }
        if (err == kSockErrWouldBlock || err == kSockErrInProgress) {
            return;   
        }
        do_close();   
        return;
    }
}

void Connection::flush() {
    if (closed_.load(std::memory_order_acquire)) {
        return;
    }

    std::vector<WriteDoneHandler> completed;
    bool need_write_watch = false;
    bool fatal = false;
    bool backlog_exceeded = false;

    {
        std::lock_guard<std::mutex> lk(write_mutex_);
        while (!out_queue_.empty()) {
            OutEntry& entry = out_queue_.front();
            const char* p = entry.bytes.data() + entry.sent;
            const std::size_t left = entry.bytes.size() - entry.sent;
            const auto n = sock_send(fd_, p, static_cast<int>(left), kSendFlags);

            if (n > 0) {
                const std::size_t sent = static_cast<std::size_t>(n);
                entry.sent += sent;
                queued_bytes_ -= sent;
                if (entry.sent == entry.bytes.size()) {
                    if (entry.on_done) {
                        completed.push_back(std::move(entry.on_done));
                    }
                    out_queue_.pop_front();
                }
                continue;
            }
            const int err = sock_err();
            if (err == kSockErrInterrupted) {
                continue;
            }
            if (err == kSockErrWouldBlock || err == kSockErrInProgress) {
                need_write_watch = true;   
                break;
            }
            fatal = true;
            break;
        }

         
         
         
         
         
        if (!fatal && queued_bytes_ >= reactor_->options_.max_write_queue_bytes) {
            backlog_exceeded = true;
        }
    }

    if (!fatal && need_write_watch != want_write_registered_) {
         
        if (reactor_->poller_->control(fd_, true, need_write_watch, PollOp::kMod)) {
            want_write_registered_ = need_write_watch;
        }
    }

     
    for (auto& cb : completed) {
        cb();
    }

    if (fatal || backlog_exceeded) {
        if (backlog_exceeded) {
            std::fprintf(stderr, "[net] write backlog exceeded %zu during flush on %s, closing\n",
                         reactor_->options_.max_write_queue_bytes, peer_.c_str());
        }
        do_close();
    }
}

 

Reactor::Reactor() : Reactor(Options{}) {}

Reactor::Reactor(Options options) : options_(options) {
#if defined(_WIN32)
    ensure_winsock();
#endif
    poller_ = Poller::create();

    if (!create_wakeup_pair(wakeup_pipe_)) {
        wakeup_pipe_[0] = wakeup_pipe_[1] = -1;
        return;
    }
     
     
     
    if (!poller_->control(wakeup_pipe_[0], true, false, PollOp::kAdd)) {
        std::fprintf(stderr, "[net] wakeup fd poller registration failed\n");
    }
}

Reactor::~Reactor() {
    stop();

    for (auto& kv : connections_) {
        const int fd = kv.second->fd_;
        if (!kv.second->closed_.load(std::memory_order_acquire) && fd >= 0) {
            close_socket_fd(fd);
            kv.second->closed_.store(true, std::memory_order_release);
        }
    }
    connections_.clear();

    if (listen_fd_ >= 0) {
        close_socket_fd(listen_fd_);
        listen_fd_ = -1;
    }
    for (int i = 0; i < 2; ++i) {
        if (wakeup_pipe_[i] >= 0) {
            close_socket_fd(wakeup_pipe_[i]);
            wakeup_pipe_[i] = -1;
        }
    }
}

bool Reactor::listen(const std::string& host, std::uint16_t port, int backlog) {
    if (!poller_) {
        std::fprintf(stderr, "[net] no poller backend on this platform\n");
        return false;
    }
    if (listen_fd_ >= 0) {
        return false;
    }

    struct addrinfo hints;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    const std::string port_str = std::to_string(port);
    struct addrinfo* res = nullptr;
    const int rc = ::getaddrinfo(host.empty() ? nullptr : host.c_str(), port_str.c_str(), &hints, &res);
    if (rc != 0 || res == nullptr) {
#if defined(_WIN32)
         
        std::fprintf(stderr, "[net] getaddrinfo(%s:%s) failed: code %d\n", host.c_str(),
                     port_str.c_str(), rc);
#else
        std::fprintf(stderr, "[net] getaddrinfo(%s:%s) failed: %s\n", host.c_str(), port_str.c_str(),
                     ::gai_strerror(rc));
#endif
        return false;
    }

    int fd = -1;
    for (struct addrinfo* ai = res; ai != nullptr; ai = ai->ai_next) {
        fd = socket_to_fd(::socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol));
        if (fd < 0) {
            continue;
        }
        int one = 1;
        ::setsockopt(fd_to_socket(fd), SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&one),
                     sizeof(one));
#ifdef SO_REUSEPORT
         
         
        ::setsockopt(fd_to_socket(fd), SOL_SOCKET, SO_REUSEPORT, reinterpret_cast<const char*>(&one),
                     sizeof(one));
#endif
        if (::bind(fd_to_socket(fd), ai->ai_addr, static_cast<socklen_t>(ai->ai_addrlen)) == 0) {
            break;
        }
        close_socket_fd(fd);
        fd = -1;
    }
    ::freeaddrinfo(res);

    if (fd < 0) {
        std::fprintf(stderr, "[net] bind(%s:%s) failed: %s\n", host.c_str(), port_str.c_str(),
                     sock_err_str(sock_err()).c_str());
        return false;
    }
    if (::listen(fd_to_socket(fd), backlog) != 0) {
        std::fprintf(stderr, "[net] listen failed: %s\n", sock_err_str(sock_err()).c_str());
        close_socket_fd(fd);
        return false;
    }
    if (!set_nonblocking(fd)) {
        close_socket_fd(fd);
        return false;
    }

    struct sockaddr_storage bound;
    socklen_t bound_len = sizeof(bound);
    if (::getsockname(fd_to_socket(fd), reinterpret_cast<struct sockaddr*>(&bound), &bound_len) == 0) {
        if (bound.ss_family == AF_INET) {
            local_port_ = ntohs(reinterpret_cast<struct sockaddr_in*>(&bound)->sin_port);
        } else if (bound.ss_family == AF_INET6) {
            local_port_ = ntohs(reinterpret_cast<struct sockaddr_in6*>(&bound)->sin6_port);
        }
    }

    if (!poller_->control(fd, true, false, PollOp::kAdd)) {
        std::fprintf(stderr, "[net] poller register listen fd failed: %s\n",
                     sock_err_str(sock_err()).c_str());
        close_socket_fd(fd);
        return false;
    }

    listen_fd_ = fd;
    return true;
}

bool Reactor::in_loop_thread() const {
    return std::this_thread::get_id() == loop_thread_id_;
}

std::size_t Reactor::connection_count() const {
    return connections_.size();
}

void Reactor::run() {
    loop_thread_id_ = std::this_thread::get_id();
    running_.store(true, std::memory_order_release);

    if (options_.idle_sweep_interval_ms > 0) {
         
        run_every(options_.idle_sweep_interval_ms, [this] { sweep_idle(); });
    }

    while (!stop_requested_.load(std::memory_order_acquire)) {
        run_once(-1);
    }

     
     
     
     
     
     
     
    drain_posted();

    running_.store(false, std::memory_order_release);
}

void Reactor::run_once(int timeout_hint) {
    drain_posted();
    sweep_timers();

    if (stop_requested_.load(std::memory_order_acquire)) {
        sweep_closed();
        return;
    }

    int timeout_ms = next_timeout_ms();
    if (timeout_hint >= 0 && (timeout_ms < 0 || timeout_hint < timeout_ms)) {
        timeout_ms = timeout_hint;
    }

    if (!poller_) {
        return;
    }

    PollEvent events[kMaxEventsPerWait];
    const int n = poller_->wait(events, kMaxEventsPerWait, timeout_ms);
    if (n < 0) {
         
         
        const int err = sock_err();
        if (err != kSockErrInterrupted && err != kSockErrBadFd) {
            std::fprintf(stderr, "[net] poller wait failed: %s\n", sock_err_str(err).c_str());
        }
        sweep_closed();
        return;
    }

    for (int i = 0; i < n; ++i) {
        const int fd = events[i].fd;

        if (fd == wakeup_pipe_[0]) {
            drain_wakeup();
            continue;
        }
        if (fd == listen_fd_) {
            accept_ready();
            continue;
        }

        auto it = connections_.find(fd);
        if (it == connections_.end()) {
            continue;
        }
        const ConnectionPtr& conn = it->second;
        if (conn->closed_.load(std::memory_order_acquire)) {
            continue;
        }

        if (events[i].error) {
            conn->do_close();
            continue;
        }
        if (events[i].readable) {
            conn->handle_readable();
            if (conn->closed_.load(std::memory_order_acquire)) {
                continue;
            }
        }
        if (events[i].writable) {
            conn->flush();
        }
    }

    sweep_closed();
}

void Reactor::stop() {
    stop_requested_.store(true, std::memory_order_release);
    wakeup();
}

void Reactor::post(std::function<void()> fn) {
    if (!fn) {
        return;
    }
    {
        std::lock_guard<std::mutex> lk(posted_mutex_);
        posted_.push_back(std::move(fn));
    }
    wakeup();
}

void Reactor::wakeup() {
    if (wakeup_pipe_[1] < 0) {
        return;
    }
    const char byte = 1;
    for (;;) {
        const auto n = wakeup_notify(wakeup_pipe_[1], &byte, 1);
        if (n >= 0) {
            return;
        }
        if (sock_err() == kSockErrInterrupted) {
            continue;
        }
         
        return;
    }
}

void Reactor::drain_wakeup() {
    if (wakeup_pipe_[0] < 0) {
        return;
    }
    char buf[256];
    for (;;) {
        const auto n = wakeup_drain_once(wakeup_pipe_[0], buf, sizeof(buf));
        if (n > 0) {
            continue;
        }
        if (n < 0 && sock_err() == kSockErrInterrupted) {
            continue;
        }
        return;   
    }
}

void Reactor::drain_posted() {
    std::deque<std::function<void()>> batch;
    {
        std::lock_guard<std::mutex> lk(posted_mutex_);
        batch.swap(posted_);
    }
    for (auto& fn : batch) {
        fn();
    }
}

TimerId Reactor::run_after(int delay_ms, std::function<void()> fn) {
    TimerEntry entry;
    entry.id = next_timer_id_++;
    entry.interval_ms = 0;
    entry.fn = std::move(fn);

    const auto when = std::chrono::steady_clock::now() + std::chrono::milliseconds(delay_ms < 0 ? 0 : delay_ms);
    auto it = timers_.emplace(when, std::move(entry));
    timer_index_[it->second.id] = it;
    return it->second.id;
}

TimerId Reactor::run_every(int interval_ms, std::function<void()> fn) {
    TimerEntry entry;
    entry.id = next_timer_id_++;
    entry.interval_ms = interval_ms > 0 ? interval_ms : 1;
    entry.fn = std::move(fn);

    const auto when = std::chrono::steady_clock::now() + std::chrono::milliseconds(entry.interval_ms);
    auto it = timers_.emplace(when, std::move(entry));
    timer_index_[it->second.id] = it;
    return it->second.id;
}

void Reactor::cancel_timer(TimerId id) {
    auto idx = timer_index_.find(id);
    if (idx == timer_index_.end()) {
        return;
    }
    timers_.erase(idx->second);
    timer_index_.erase(idx);
}

void Reactor::sweep_timers() {
    const auto now = std::chrono::steady_clock::now();
    while (!timers_.empty() && timers_.begin()->first <= now) {
        auto it = timers_.begin();
        TimerEntry entry = it->second;
        timers_.erase(it);

        if (entry.interval_ms > 0) {
             
            const auto next = now + std::chrono::milliseconds(entry.interval_ms);
            auto rearmed = timers_.emplace(next, entry);
            timer_index_[entry.id] = rearmed;
        } else {
            timer_index_.erase(entry.id);
        }

        if (entry.fn) {
            entry.fn();
        }
    }
}

int Reactor::next_timeout_ms() const {
    if (timers_.empty()) {
        return -1;   
    }
    const auto delta = timers_.begin()->first - std::chrono::steady_clock::now();
    if (delta <= std::chrono::steady_clock::duration::zero()) {
        return 0;
    }
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(delta).count();
    return static_cast<int>(ms == 0 ? 1 : ms);
}

void Reactor::sweep_idle() {
    if (!options_.idle_sweep_interval_ms) {
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    for (auto& kv : connections_) {
        Connection* c = kv.second.get();
        if (c->closed_.load(std::memory_order_acquire) || c->idle_timeout_ms_ <= 0) {
            continue;
        }
        const auto idle = std::chrono::duration_cast<std::chrono::milliseconds>(now - c->last_active_).count();
        if (idle > c->idle_timeout_ms_) {
            c->do_close();
        }
    }
}

void Reactor::accept_ready() {
    for (int burst = 0; burst < kMaxAcceptBurst; ++burst) {
        struct sockaddr_storage ss;
        socklen_t ss_len = sizeof(ss);
        const int cfd = socket_to_fd(
            ::accept(fd_to_socket(listen_fd_), reinterpret_cast<struct sockaddr*>(&ss), &ss_len));
        if (cfd < 0) {
            const int err = sock_err();
            if (err == kSockErrInterrupted) {
                continue;
            }
            if (err != kSockErrWouldBlock && err != kSockErrInProgress &&
                err != kSockErrConnAborted) {
                std::fprintf(stderr, "[net] accept failed: %s\n", sock_err_str(err).c_str());
            }
            return;
        }

        if (!set_nonblocking(cfd)) {
            close_socket_fd(cfd);
            continue;
        }
        set_common_socket_options(cfd);

         
         
         
         
        Reactor* owner = this;
        if (connection_router_) {
            if (Reactor* picked = connection_router_()) {
                owner = picked;
            }
        }

        auto conn = ConnectionPtr(new Connection(owner, cfd, format_peer(reinterpret_cast<sockaddr*>(&ss), ss_len)));
        owner->adopt_connection(conn);
    }
}

void Reactor::adopt_connection(const ConnectionPtr& conn) {
    auto do_adopt = [this, conn] {
        if (conn->closed_.load(std::memory_order_acquire)) {
            return;   
        }
        if (!poller_->control(conn->fd_, true, false, PollOp::kAdd)) {
            std::fprintf(stderr, "[net] adopt: poller register failed: %s\n",
                         sock_err_str(sock_err()).c_str());
            conn->do_close();
            return;
        }
        register_connection(conn);

         
         
         
         
        if (accept_handler_) {
            accept_handler_(conn);
        } else {
            conn->do_close();
        }
    };

    if (in_loop_thread()) {
        do_adopt();
        return;
    }
     
     
    post(do_adopt);
}

void Reactor::schedule_flush(const ConnectionPtr& conn) {
    if (in_loop_thread()) {
        conn->flush();
        return;
    }
     
    post([conn] { conn->flush(); });
}

void Reactor::request_close(const ConnectionPtr& conn) {
    const int fd = conn->fd_;
    if (fd >= 0) {
        poller_->control(fd, false, false, PollOp::kDel);
        close_socket_fd(fd);
        closing_.push_back(fd);
    }

    if (!conn->close_handler_fired_) {
        conn->close_handler_fired_ = true;
        if (conn->close_handler_) {
            conn->close_handler_(conn);
        }
    }
}

void Reactor::sweep_closed() {
    if (closing_.empty()) {
        return;
    }
    for (int fd : closing_) {
        connections_.erase(fd);
    }
    closing_.clear();
}

void Reactor::register_connection(const ConnectionPtr& conn) {
    if (conn) {
        connections_[conn->fd()] = conn;
    }
}

}   
