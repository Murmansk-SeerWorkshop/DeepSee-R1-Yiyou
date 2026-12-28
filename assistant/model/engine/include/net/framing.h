#ifndef NET_FRAMING_H
#define NET_FRAMING_H

 
 
 
 

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace net {

class LengthPrefixedFramer {
public:
    using FrameHandler = std::function<void(const char* frame, std::size_t len)>;

     
     
    explicit LengthPrefixedFramer(std::size_t max_frame = 1u << 20, std::size_t min_frame = 10)
        : max_frame_(max_frame), min_frame_(min_frame) {}

     
     
    bool feed(const char* data, std::size_t len, const FrameHandler& on_frame) {
        if (!ok_) {
            return false;
        }
        buf_.insert(buf_.end(), data, data + len);

        for (;;) {
            const std::size_t available = buf_.size() - consumed_;
            if (available < kPrefixBytes) {
                break;
            }
            const unsigned char* p = reinterpret_cast<const unsigned char*>(buf_.data() + consumed_);
            const std::uint32_t total = (static_cast<std::uint32_t>(p[0]) << 24) |
                                        (static_cast<std::uint32_t>(p[1]) << 16) |
                                        (static_cast<std::uint32_t>(p[2]) << 8) |
                                        static_cast<std::uint32_t>(p[3]);
            if (total < min_frame_ || total > max_frame_) {
                ok_ = false;
                return false;
            }
            if (available < total) {
                break;
            }
            if (on_frame) {
                on_frame(buf_.data() + consumed_, total);
            }
            consumed_ += total;
        }

        compact();
        return ok_;
    }

    bool ok() const { return ok_; }
    std::size_t buffered() const { return buf_.size() - consumed_; }
    std::size_t max_frame() const { return max_frame_; }

    void clear() {
        buf_.clear();
        consumed_ = 0;
        ok_ = true;
    }

private:
     
    void compact() {
        if (consumed_ == 0) {
            return;
        }
        if (consumed_ == buf_.size()) {
            buf_.clear();
            consumed_ = 0;
            return;
        }
        if (consumed_ >= 64 * 1024 || consumed_ * 2 >= buf_.size()) {
            buf_.erase(buf_.begin(), buf_.begin() + static_cast<std::ptrdiff_t>(consumed_));
            consumed_ = 0;
        }
    }

    static constexpr std::size_t kPrefixBytes = 4;

    std::vector<char> buf_;
    std::size_t consumed_ = 0;
    std::size_t max_frame_ = 1u << 20;
    std::size_t min_frame_ = 10;
    bool ok_ = true;
};

}   

#endif   
