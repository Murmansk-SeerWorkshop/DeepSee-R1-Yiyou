#ifndef SHIELD_BANK_H
#define SHIELD_BANK_H

#include <algorithm>
#include <array>

 







struct Shield {
    int priority = 0;     
    int quantity = 0;     
    int source_id = 0;    
    int duration = 0;     
};

 







class ShieldBank {
public:
    static constexpr int kMaxShields = 8;

     
     
     
     
     
     
     
     
     
     
    static constexpr int kSoulShieldPriority = 1000;

     
    int absorb(int damage, int* broken_count = nullptr) {
        return absorb_impl(damage, 0, broken_count);
    }

     


    int absorb_with_bonus(int damage, int bonus_pct, int* broken_count = nullptr) {
        return absorb_impl(damage, bonus_pct, broken_count);
    }

     




    int consume(int requested, int* broken_count = nullptr) {
        int consumed = 0;
        int broken = 0;
        while (consumed < requested && count_ > 0) {
            const int best = find_highest_priority_index();
            if (best < 0) {
                break;
            }
            Shield& s = slots_[best];
            const int take = std::min(requested - consumed, s.quantity);
            s.quantity -= take;
            consumed += take;
            if (s.quantity <= 0) {
                remove_at(best);
                ++broken;
            }
        }
        if (broken_count) {
            *broken_count = broken;
        }
        return consumed;
    }

    void add(int priority, int quantity, int source_id, int duration) {
        if (count_ >= kMaxShields) {
            return;
        }
        slots_[count_++] = Shield{priority, quantity, source_id, duration};
    }

     
    void refresh_source(int source_id, int quantity) {
        for (int i = 0; i < count_; ++i) {
            if (slots_[i].source_id == source_id) {
                slots_[i].quantity = quantity;
                return;
            }
        }
    }

     
    void tick_duration() {
        for (int i = count_ - 1; i >= 0; --i) {
            if (slots_[i].duration > 0 && --slots_[i].duration == 0) {
                remove_at(i);
            }
        }
    }

     
    void erase_source(int source_id) {
        for (int i = count_ - 1; i >= 0; --i) {
            if (slots_[i].source_id == source_id) remove_at(i);
        }
    }

    void clear() {
        count_ = 0;
    }

    int total() const {
        int t = 0;
        for (int i = 0; i < count_; ++i) {
            t += slots_[i].quantity;
        }
        return t;
    }

     


    int quantity_of(int source_id) const {
        int t = 0;
        for (int i = 0; i < count_; ++i) {
            if (slots_[i].source_id == source_id) {
                t += slots_[i].quantity;
            }
        }
        return t;
    }

    bool empty() const { return count_ == 0; }
    int count() const { return count_; }
    const Shield* at_index(int i) const noexcept {
        return i >= 0 && i < count_ ? &slots_[i] : nullptr;
    }

private:
    int find_highest_priority_index() const {
        int best = -1;
        for (int i = 0; i < count_; ++i) {
            if (best < 0 || slots_[i].priority > slots_[best].priority) {
                best = i;
            }
        }
        return best;
    }

     
     
    int absorb_impl(int damage, int bonus_pct, int* broken_count) {
        int broken = 0;
        while (damage > 0 && count_ > 0) {
            const int best = find_highest_priority_index();
            if (best < 0) {
                break;
            }
            Shield& s = slots_[best];
            const long long effective =
                static_cast<long long>(s.quantity) * (100 + bonus_pct) / 100;
            if (effective > damage) {
                s.quantity -= static_cast<int>(
                    static_cast<long long>(damage) * 100 / (100 + bonus_pct));
                damage = 0;
            } else {
                damage -= static_cast<int>(effective);
                ++broken;
                remove_at(best);
            }
        }
        if (broken_count) {
            *broken_count = broken;
        }
        return damage;
    }

    void remove_at(int index) {
        for (int i = index; i < count_ - 1; ++i) {
            slots_[i] = slots_[i + 1];
        }
        --count_;
    }

    std::array<Shield, kMaxShields> slots_{};
    int count_ = 0;
};

#endif  
