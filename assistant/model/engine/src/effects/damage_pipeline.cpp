#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <effects/damage_pipeline.h>
#include <effects/ade_c1f66584_anomaly.h>

#include <entities/elf-pet.h>
#include <fsm/battleContext.h>

void DamagePipeline::run(BattleContext* ctx, int attacker, int defender, uint32_t phase_mask) {
    if (!ctx) {
        return;
    }
    for (DamagePhase phase : kOrder) {
        if ((phase_mask & phase_bit(phase)) == 0) {
            continue;    
        }
         
         
         
        if (phase == DamagePhase::COUNTER_REWRITE && phase_mask == kAllPhases &&
            (ctx->rule_center_.is_attack_nullified(attacker, ctx->roundCount) ||
             ctx->rule_center_.has_carrier(attacker, 1867, ctx->roundCount) ||
             ade_c1f66584::anomaly_effect(ctx, attacker, static_cast<int>(AbnormalStatusId::Submission)))) {
            ctx->resolvedDamage.final = 0;
        }
         
         
        const bool additive = phase == DamagePhase::AMP;
        DamageSnapshot& damage = ctx->resolvedDamage;
        const int64_t amp_base = damage.final;
        if (phase == DamagePhase::REDUCE_PCT) {
            damage.begin_reduction();
        }
        int64_t amp_pct = 0;
        int64_t amp_flat = 0;
         
        const int owners[2] = {attacker, defender};
        for (int owner : owners) {
            ElfPet& pet = ctx->getPet(owner);
            auto& list = buckets_[static_cast<int>(phase)][owner];
            for (auto& effect : list) {
                 
                if (!effect.team && effect.valid_id != ctx->pipeline_valid_id[owner]) {
                    continue;
                }
                const int cat_bit = 1 << static_cast<int>(effect.category);
                 
                const bool offensive_detection = owner == attacker && effect.category == DamageEffectCategory::DETECT;
                if (!offensive_detection && (pet.damage_suppress_mask & cat_bit)) {
                    continue;   
                }
                if (!effect.fn) {
                    continue;
                }
                if (!additive) {
                    effect.fn(ctx, owner);
                    continue;
                }
                const int64_t before = damage.final;
                const int64_t pct_before = damage.addPct;
                effect.fn(ctx, owner);
                const int64_t own_pct = damage.addPct - pct_before;
                if (own_pct == 0 && damage.final == before) {
                    continue;
                }
                if (damage.final != before) {
                    amp_flat += damage.final - before * (100 + own_pct) / 100;
                }
                amp_pct += own_pct;
                const int64_t total =
                    amp_base * std::max<int64_t>(0, 100 + amp_pct) / 100 + amp_flat;
                if (total > std::numeric_limits<int>::max()) {
                    throw std::overflow_error("通用增伤相加后超出 int 范围");
                }
                damage.final = static_cast<int>(std::max<int64_t>(0, total));
            }
        }
    }
}
