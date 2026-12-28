#ifndef RESISTANCE_SYSTEM_H
#define RESISTANCE_SYSTEM_H

#include <utility>
#include <vector>
#include <abnormal-system/abnormal-types.h>

 











 
constexpr int kResistanceSlotCount = 3;

class ResistanceSystem {
public:
    ResistanceSystem() {
        for (int i = 0; i < kResistanceSlotCount; ++i) {
            control[i] = {0, 0};
            uncontrol[i] = {0, 0};
        }
        complete_immunity = 0;
    }

     

     






    bool setControlResistance(const std::pair<int, int> newControl[kResistanceSlotCount]) {
        int total = 0;
        for (int i = 0; i < kResistanceSlotCount; ++i) {
            int anomaly_id = newControl[i].first;
            int percent = newControl[i].second;
            if (percent < 0 || percent > 100) return false;
            if (!is_valid_abnormal_status_id(anomaly_id)) return false;
            total += percent;
            if (total > 100) return false;
            control[i] = newControl[i];
        }
        return true;
    }

     


    bool setControlSlot(int slot, int anomaly_id, int percent) {
        if (slot < 0 || slot >= kResistanceSlotCount) return false;
        if (percent < 0 || percent > 100) return false;
        if (!is_valid_abnormal_status_id(anomaly_id)) return false;
        control[slot] = {anomaly_id, percent};
        return true;
    }

     

    bool setUncontrolResistance(const std::pair<int, int> newUncontrol[kResistanceSlotCount]) {
        int total = 0;
        for (int i = 0; i < kResistanceSlotCount; ++i) {
            int anomaly_id = newUncontrol[i].first;
            int percent = newUncontrol[i].second;
            if (percent < 0 || percent > 100) return false;
            if (!is_valid_abnormal_status_id(anomaly_id)) return false;
            total += percent;
            if (total > 100) return false;
            uncontrol[i] = newUncontrol[i];
        }
        return true;
    }

    bool setUncontrolSlot(int slot, int anomaly_id, int percent) {
        if (slot < 0 || slot >= kResistanceSlotCount) return false;
        if (percent < 0 || percent > 100) return false;
        if (!is_valid_abnormal_status_id(anomaly_id)) return false;
        uncontrol[slot] = {anomaly_id, percent};
        return true;
    }

     

    void setCompleteImmunity(int percent) {
        if (percent < 0 || percent > 100) return;
        complete_immunity = percent;
    }

    int getCompleteImmunity() const { return complete_immunity; }

     

    enum class Trial { CompleteImmunity, SpecificResistance };

     















    template <typename Roll>
    bool isResistantTo(int anomaly_id, Roll&& roll, int low_pct_penalty = 0) const {
        if (!is_valid_abnormal_status_id(anomaly_id)) return false;
        const int complete_eff = low_pct_penalty > 0 && complete_immunity > 0
                                     && complete_immunity <= 50
                                     ? complete_immunity - low_pct_penalty
                                     : complete_immunity;
         
        if (complete_eff > 0 && roll(anomaly_id, Trial::CompleteImmunity, complete_eff)) {
            return true;
        }

        AbnormalStatusId id = static_cast<AbnormalStatusId>(anomaly_id);
        bool is_control = is_control_abnormal_status(id);

        const auto& slots = is_control ? control : uncontrol;
        for (int i = 0; i < kResistanceSlotCount; ++i) {
            if (slots[i].first == anomaly_id && slots[i].second > 0) {
                const int eff = low_pct_penalty > 0 && slots[i].second <= 50
                                    ? slots[i].second - low_pct_penalty
                                    : slots[i].second;
                if (eff <= 0) {
                    return false;    
                }
                return roll(anomaly_id, Trial::SpecificResistance, eff);
            }
        }

        return false;
    }

     





    template <typename Roll>
    std::vector<int> checkResistedAnomalies(const std::vector<int>& active_anomaly_ids,
                                           Roll&& roll) const {
        std::vector<int> resisted;
        for (int aid : active_anomaly_ids) {
            if (isResistantTo(aid, roll)) {
                resisted.push_back(aid);
            }
        }
        return resisted;
    }

     

    std::pair<int, int> getControlSlot(int slot) const {
        if (slot < 0 || slot >= kResistanceSlotCount) return {0, 0};
        return control[slot];
    }

    std::pair<int, int> getUncontrolSlot(int slot) const {
        if (slot < 0 || slot >= kResistanceSlotCount) return {0, 0};
        return uncontrol[slot];
    }

private:
    std::pair<int, int> control[kResistanceSlotCount];      
    std::pair<int, int> uncontrol[kResistanceSlotCount];    
    int complete_immunity;                                   
};

#endif  
