#pragma once
#include <primitives/battle_primitives.h>

 
inline bool anomaly_triggered(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS ||
           r == ApplyAnomalyResult::REPLACED_EXISTING ||
           r == ApplyAnomalyResult::DURATION_EXTENDED;
}
