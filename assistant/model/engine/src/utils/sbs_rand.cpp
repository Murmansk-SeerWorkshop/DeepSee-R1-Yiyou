 
 
 
 
 
 
 
 
 
 
#include "utils/sbs_rand.h"

#include <cstdint>

namespace {

constexpr std::uint64_t kMod = 2147483647ULL;       
constexpr std::uint64_t kZeroFix = 123459876ULL;    

thread_local SbsRng compatibility_rng;

}  

SbsRng::SbsRng(unsigned int value) noexcept : state_(value ? value : kZeroFix) {}

SbsRng& SbsRng::operator=(const SbsRng& other) noexcept {
    if (this != &other) {
        state_ = other.state_;
        ++revision_;
    }
    return *this;
}

void SbsRng::seed(unsigned int value) noexcept {
    state_ = value ? value : kZeroFix;
    ++revision_;
}

int SbsRng::next() noexcept {
    const std::uint64_t r = (16807ULL * state_) % kMod;
    state_ = r ? r : kZeroFix;
    ++draw_count_;
    return static_cast<int>(r);
}

int sbs_rand(void) { return compatibility_rng.next(); }
void sbs_srand(unsigned int seed) { compatibility_rng.seed(seed); }
std::uint64_t sbs_rand_state(void) { return compatibility_rng.state(); }
