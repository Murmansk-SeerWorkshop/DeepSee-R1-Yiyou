#ifndef SBS_RAND_H
#define SBS_RAND_H

 
 
 
 
 
 
 
 
 
 
 
#include <cstdint>

class SbsRng {
public:
    explicit SbsRng(unsigned int seed = 1) noexcept;
     
     
    SbsRng(const SbsRng&) noexcept = default;
    SbsRng& operator=(const SbsRng&) noexcept;
    void seed(unsigned int seed) noexcept;
    int next() noexcept;
    std::uint64_t state() const noexcept { return state_; }
     
    std::uint64_t draw_count() const noexcept { return draw_count_; }
     
     
    std::uint64_t revision() const noexcept { return revision_; }
private:
    std::uint64_t state_;
    std::uint64_t draw_count_ = 0;
    std::uint64_t revision_ = 0;
};

 
 
int sbs_rand(void);
void sbs_srand(unsigned int seed);
std::uint64_t sbs_rand_state(void);

#endif  
