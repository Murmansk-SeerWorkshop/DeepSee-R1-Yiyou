 
 
 
 
 
 
 
 
 
 

#include <cstdint>
#include <net/poller.h>

#include <cerrno>
#include <cstring>
#include <chrono>
#include <thread>
#include <unordered_map>
#include <vector>

#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
#define NET_POLLER_KQUEUE 1
#include <sys/event.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#elif defined(__linux__)
#define NET_POLLER_EPOLL 1
#include <sys/epoll.h>
#include <unistd.h>
#elif defined(_WIN32)
#define NET_POLLER_WSAPOLL 1
 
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
#else
#define NET_POLLER_NONE 1
#endif

namespace net {
namespace {

#if defined(NET_POLLER_KQUEUE)

constexpr uint8_t kWantRead = 1u << 0;
constexpr uint8_t kWantWrite = 1u << 1;

class KqueuePoller final : public Poller {
public:
    KqueuePoller() {
        kq_ = ::kqueue();
    }

    ~KqueuePoller() override {
        if (kq_ >= 0) {
            ::close(kq_);
        }
    }

    bool control(int fd, bool want_read, bool want_write, PollOp op) override {
        if (kq_ < 0) {
            errno = EBADF;
            return false;
        }
        changes_.push_back(Change{fd, want_read, want_write, op});
        return true;
    }

    int wait(PollEvent* out, int max_events, int timeout_ms) override {
        if (kq_ < 0) {
            errno = EBADF;
            return -1;
        }
        if (max_events <= 0) {
            return 0;
        }

        if (!apply_changes()) {
            return -1;
        }
         
         
        if (max_events > kMaxEvents) {
            max_events = kMaxEvents;
        }
        struct kevent events[kMaxEvents];

        struct timespec ts;
        struct timespec* ts_ptr = nullptr;
        if (timeout_ms >= 0) {
            ts.tv_sec = timeout_ms / 1000;
            ts.tv_nsec = static_cast<long>(timeout_ms % 1000) * 1000000L;
            ts_ptr = &ts;
        }

        int n = 0;
        do {
            n = ::kevent(kq_, nullptr, 0, events, max_events, ts_ptr);
        } while (n < 0 && errno == EINTR);

        if (n < 0) {
            return -1;
        }

        int produced = 0;
        for (int i = 0; i < n; ++i) {
            const struct kevent& ev = events[i];
            const int fd = static_cast<int>(ev.ident);

            if (ev.flags & EV_ERROR) {
                out[produced++] = PollEvent{fd, false, false, true};
                continue;
            }
            if (ev.filter == EVFILT_READ) {
                 
                out[produced++] = PollEvent{fd, true, false, false};
            } else if (ev.filter == EVFILT_WRITE) {
                 
                const bool peer_gone = (ev.flags & EV_EOF) != 0;
                out[produced++] = PollEvent{fd, false, !peer_gone, peer_gone};
            }
        }
        return produced;
    }

private:
     
    static constexpr int kMaxEvents = 256;

    struct Change {
        int fd;
        bool read;
        bool write;
        PollOp op;
    };

    bool apply_changes() {
        if (changes_.empty()) {
            return true;
        }

        std::vector<struct kevent> kevs;
        kevs.reserve(changes_.size() * 2);

        for (const Change& c : changes_) {
            const uint8_t prev = registered_.count(c.fd) ? registered_[c.fd] : 0u;
            const bool had_read = (prev & kWantRead) != 0;
            const bool had_write = (prev & kWantWrite) != 0;

            const bool want_read = (c.op == PollOp::kDel) ? false : c.read;
            const bool want_write = (c.op == PollOp::kDel) ? false : c.write;

            auto push = [&kevs](int fd, int16_t filter, uint16_t flags) {
                struct kevent ev;
                EV_SET(&ev, static_cast<uintptr_t>(fd), filter, flags, 0, 0, nullptr);
                kevs.push_back(ev);
            };

             
            if (want_read && !had_read) {
                push(c.fd, EVFILT_READ, EV_ADD | EV_ENABLE);
            } else if (!want_read && had_read) {
                push(c.fd, EVFILT_READ, EV_DELETE);
            }
            if (want_write && !had_write) {
                push(c.fd, EVFILT_WRITE, EV_ADD | EV_ENABLE);
            } else if (!want_write && had_write) {
                push(c.fd, EVFILT_WRITE, EV_DELETE);
            }

            if (c.op == PollOp::kDel) {
                registered_.erase(c.fd);
            } else {
                uint8_t next = 0;
                if (want_read) next |= kWantRead;
                if (want_write) next |= kWantWrite;
                if (next == 0) {
                    registered_.erase(c.fd);
                } else {
                    registered_[c.fd] = next;
                }
            }
        }

        changes_.clear();
        if (kevs.empty()) {
            return true;
        }

         
         
         
         
         
         
         
         
         
        if (kevs.size() > kMaxChanges) {
            return false;   
        }
        std::vector<struct kevent> errors(kevs.size());
        int rc = 0;
        do {
            rc = ::kevent(kq_, kevs.data(), static_cast<int>(kevs.size()), errors.data(),
                          static_cast<int>(errors.size()), nullptr);
        } while (rc < 0 && errno == EINTR);

        if (rc < 0) {
            return false;
        }
        for (int i = 0; i < rc; ++i) {
            if (errors[i].flags & EV_ERROR) {
                const int err = static_cast<int>(errors[i].data);
                if (err != ENOENT && err != EBADF) {
                    errno = err;
                    return false;
                }
                 
            }
        }
        return true;
    }

    int kq_ = -1;
    std::vector<Change> changes_;
    std::unordered_map<int, uint8_t> registered_;
    static constexpr std::size_t kMaxChanges = 4096;
};

#elif defined(NET_POLLER_EPOLL)

constexpr uint32_t kWantRead = EPOLLIN;
constexpr uint32_t kWantWrite = EPOLLOUT;

class EpollPoller final : public Poller {
public:
    EpollPoller() {
        ep_ = ::epoll_create1(EPOLL_CLOEXEC);
    }

    ~EpollPoller() override {
        if (ep_ >= 0) {
            ::close(ep_);
        }
    }

    bool control(int fd, bool want_read, bool want_write, PollOp op) override {
        if (ep_ < 0) {
            errno = EBADF;
            return false;
        }
        changes_.push_back(Change{fd, want_read, want_write, op});
        return true;
    }

    int wait(PollEvent* out, int max_events, int timeout_ms) override {
        if (ep_ < 0) {
            errno = EBADF;
            return -1;
        }
        if (max_events <= 0) {
            return 0;
        }
        if (!apply_changes()) {
            return -1;
        }
        if (max_events > kMaxEvents) {
            max_events = kMaxEvents;
        }
        struct epoll_event events[kMaxEvents];

        int n = 0;
        do {
            n = ::epoll_wait(ep_, events, max_events, timeout_ms);
        } while (n < 0 && errno == EINTR);

        if (n < 0) {
            return -1;
        }

        int produced = 0;
        for (int i = 0; i < n; ++i) {
            const struct epoll_event& ev = events[i];
            const int fd = ev.data.fd;
            const uint32_t mask = ev.events;

            const bool error = (mask & (EPOLLERR | EPOLLHUP)) != 0;
            const bool readable = (mask & (EPOLLIN | EPOLLRDHUP)) != 0;
            const bool writable = (mask & EPOLLOUT) != 0;

             
            out[produced++] = PollEvent{fd, readable, writable, error};
        }
        return produced;
    }

private:
    static constexpr int kMaxEvents = 256;

    struct Change {
        int fd;
        bool read;
        bool write;
        PollOp op;
    };

    bool apply_changes() {
        if (changes_.empty()) {
            return true;
        }

        bool ok = true;
        for (const Change& c : changes_) {
            if (c.op == PollOp::kDel) {
                if (registered_.erase(c.fd) > 0) {
                    if (::epoll_ctl(ep_, EPOLL_CTL_DEL, c.fd, nullptr) < 0 && errno != ENOENT &&
                        errno != EBADF) {
                        ok = false;
                    }
                }
                continue;
            }

            uint32_t mask = 0;
            if (c.read) mask |= kWantRead;
            if (c.write) mask |= kWantWrite;

            const bool exists = registered_.count(c.fd) > 0;
            if (mask == 0) {
                if (exists) {
                    registered_.erase(c.fd);
                    if (::epoll_ctl(ep_, EPOLL_CTL_DEL, c.fd, nullptr) < 0 && errno != ENOENT &&
                        errno != EBADF) {
                        ok = false;
                    }
                }
                continue;
            }

            struct epoll_event ev;
            std::memset(&ev, 0, sizeof(ev));
            ev.events = mask;
            ev.data.fd = c.fd;

            const int op = exists ? EPOLL_CTL_MOD : EPOLL_CTL_ADD;
            if (::epoll_ctl(ep_, op, c.fd, &ev) < 0) {
                if (errno != ENOENT && errno != EBADF) {
                    ok = false;
                }
            } else {
                registered_[c.fd] = mask;
            }
        }
        changes_.clear();
        return ok;
    }

    int ep_ = -1;
    std::vector<Change> changes_;
    std::unordered_map<int, uint32_t> registered_;
};

#elif defined(NET_POLLER_WSAPOLL)

constexpr uint8_t kWantRead = 1u << 0;
constexpr uint8_t kWantWrite = 1u << 1;

 
 
 
 
 
 
 
 
 
 
class WsaPollPoller final : public Poller {
public:
    bool control(int fd, bool want_read, bool want_write, PollOp op) override {
        if (fd < 0) {
            return false;
        }
        if (op == PollOp::kDel || (!want_read && !want_write)) {
            registered_.erase(fd);
            return true;
        }
        uint8_t bits = 0;
        if (want_read) bits |= kWantRead;
        if (want_write) bits |= kWantWrite;
        registered_[fd] = bits;
        return true;
    }

    int wait(PollEvent* out, int max_events, int timeout_ms) override {
        if (max_events <= 0) {
            return 0;
        }
        if (registered_.empty()) {
             
             
             
            const int nap = (timeout_ms < 0 || timeout_ms > 1000) ? 1000 : timeout_ms;
            std::this_thread::sleep_for(std::chrono::milliseconds(nap));
            return 0;
        }

        std::vector<WSAPOLLFD> fds;
        fds.reserve(registered_.size());
        for (const auto& kv : registered_) {
            WSAPOLLFD p;
            p.fd = static_cast<SOCKET>(kv.first);
            p.events = 0;
            if (kv.second & kWantRead) {
                p.events |= POLLIN;
            }
            if (kv.second & kWantWrite) {
                p.events |= POLLOUT;
            }
            p.revents = 0;
            fds.push_back(p);
        }

        int n = 0;
        do {
            n = ::WSAPoll(fds.data(), static_cast<ULONG>(fds.size()), timeout_ms);
        } while (n < 0 && ::WSAGetLastError() == WSAEINTR);

        if (n < 0) {
            return -1;   
        }

        int produced = 0;
        for (const WSAPOLLFD& p : fds) {
            if (produced >= max_events) {
                break;   
            }
            if (p.revents == 0) {
                continue;
            }
            const int fd = static_cast<int>(p.fd);
             
             
            const bool error = (p.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0;
            const bool readable = (p.revents & POLLIN) != 0;
            const bool writable = (p.revents & POLLOUT) != 0;
            out[produced++] = PollEvent{fd, readable, writable, error};
        }
        return produced;
    }

private:
    std::unordered_map<int, uint8_t> registered_;
};

#endif   

}   

std::unique_ptr<Poller> Poller::create() {
#if defined(NET_POLLER_KQUEUE)
    return std::unique_ptr<Poller>(new KqueuePoller());
#elif defined(NET_POLLER_EPOLL)
    return std::unique_ptr<Poller>(new EpollPoller());
#elif defined(NET_POLLER_WSAPOLL)
    return std::unique_ptr<Poller>(new WsaPollPoller());
#else
    return nullptr;
#endif
}

const char* Poller::backend_name() {
#if defined(NET_POLLER_KQUEUE)
    return "kqueue";
#elif defined(NET_POLLER_EPOLL)
    return "epoll";
#elif defined(NET_POLLER_WSAPOLL)
    return "wsapoll";
#else
    return "none";
#endif
}

}   
