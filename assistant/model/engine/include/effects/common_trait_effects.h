#ifndef COMMON_TRAIT_EFFECTS_H
#define COMMON_TRAIT_EFFECTS_H

 
 

class BattleContext;

 







void install_common_trait_effects(BattleContext* ctx);

 













void trait_instant_kill_zero_hook(BattleContext* ctx, int attacker_id);

 










void trait_contact_poison_hook(BattleContext* ctx, int attacker_id);

 





void trait_passive_stat_drop_hook(BattleContext* ctx, int attacker_id);

 







void trait_pre_hit_stat_boost_hook(BattleContext* ctx, int actor_id);

 









void trait_survive_lethal_hook(BattleContext* ctx, int defender_id);

 








void trait_extra_damage_hook(BattleContext* ctx, int attacker_id);

#endif  
