#include <effects/pink_damage_pipeline.h>

#include <fsm/battleContext.h>

void PinkDamagePipeline::run(BattleContext* ctx, int actor, int target) {
    if (!ctx || target < 0 || target > 1) {
        return;
    }
    for (PinkDamagePhase phase : kOrder) {
         
         
         
        const int owners[2] = {actor, target};
        for (int i = 0; i < 2; ++i) {
            const int owner = owners[i];
            if (owner < 0 || owner > 1) {
                continue;
            }
            if (i == 1 && owner == actor) {
                continue;   
            }
            for (auto& e : buckets_[static_cast<int>(phase)][owner]) {
                 
                if (!e.team && e.valid_id != ctx->pipeline_valid_id[owner]) {
                    continue;
                }
                if (e.fn) {
                    e.fn(ctx, owner);
                }
            }
        }
    }
}
