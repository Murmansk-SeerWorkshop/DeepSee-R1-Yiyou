#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

#include <numeric>
#include <vector>

namespace {

 
 
 
 
 
 
EffectResult effect_780_onhit_pp_zero_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 780, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 780, args,
                     "780 布局=[owner,target,rounds,chance,count]（int_count>=5）");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int count = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0 && count > 0, 780, args,
                     "需要 rounds>0 且 count>0");
    limited_skill::during(ctx, owner, 780, limited_skill::kAttackedEvents, rounds,
        [owner, chance, count](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, owner, 780)) {
                return;
            }
            const int attacker = ev.actor;
            if (!roll_skill_percent(*c, 780, 0, owner, attacker, chance)) {
                return;    
            }
            if (!g_core || !g_core->pp_zero_slot) {
                return;
            }
            const int slots = static_cast<int>(c->getPet(attacker).skills.size());
            if (slots <= 0) {
                return;
            }
            std::vector<int> idx(static_cast<std::size_t>(slots));
            std::iota(idx.begin(), idx.end(), 0);
            const int n = std::min(count, slots);
            for (int i = 0; i < n; ++i) {
                const int j = choose_skill_range(*c, 780, 1, owner, attacker, i, slots - 1, ChanceSingleton::SkipDraw);
                std::swap(idx[static_cast<std::size_t>(i)],
                          idx[static_cast<std::size_t>(j)]);
                (void)g_core->pp_zero_slot(c, attacker, idx[static_cast<std::size_t>(i)],
                                           owner);
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(780, effect_780_onhit_pp_zero_window);
