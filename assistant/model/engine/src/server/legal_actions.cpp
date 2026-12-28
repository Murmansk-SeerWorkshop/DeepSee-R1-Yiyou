#include <server/legal_actions.h>

#include <db/official_data_repository.h>
#include <entities/seer-robot.h>
#include <entities/skills.h>
#include <fsm/battleContext.h>
#include <fsm/switch_rules.h>

namespace server {
namespace {

const char* selection_reason(SkillSelectionResult r) {
    switch (r) {
        case SkillSelectionResult::SELECTABLE: return "";
        case SkillSelectionResult::PP_EMPTY: return "pp_empty";
        case SkillSelectionResult::LOCKED: return "locked";
    }
    return "unknown";
}

}   

bool player_must_switch_pet(const BattleContext& ctx, int player) {
    if (player < 0 || player > 1) {
        return false;
    }
    if (ctx.currentState != State::CHOOSE_AFTER_DEATH) {
        return false;
    }
     
    if (ctx.deferred_switch_slot[player] >= 0) return false;
    const int slot = ctx.on_stage[player];
    if (slot < 0 || slot >= 6) {
        return false;
    }
    return ctx.seerRobot[player].elfPets[slot].hp <= 0;
}

bool has_any_legal_action(const LegalActions& legal) {
    if (!legal.can_act) {
        return false;
    }
     
     
     
    if (legal.expel_locked) {
        return legal.can_skip;
    }
     
     
    for (const auto& p : legal.pets) {
        if (p.usable) {
            return true;
        }
    }
    if (legal.must_choose_pet) {
        return false;
    }
    for (const auto& s : legal.skills) {
        if (s.usable) {
            return true;
        }
    }
    for (const auto& m : legal.medicines) {
        if (m.usable) {
            return true;
        }
    }
    return false;
}

LegalActions compute_legal_actions(const BattleContext& ctx, int player) {
    LegalActions out;
    if (player < 0 || player > 1) {
        out.reason = "bad_player";
        return out;
    }

     
    const bool waiting = ctx.is_empty
        && (ctx.currentState == State::OPERATION_CHOOSE_SKILL_MEDICAMENT
            || ctx.currentState == State::CHOOSE_AFTER_DEATH);

     
     
     
    bool prospective = false;
    if (!waiting) {
        prospective = true;
    } else if (ctx.currentState == State::CHOOSE_AFTER_DEATH) {
         
         
        if (!player_must_switch_pet(ctx, player)) {
            out.reason = "your_on_stage_pet_is_alive";
            return out;
        }
    } else if (ctx.current_player_id_ != player) {
        prospective = true;
    }

    const int slot = ctx.on_stage[player];
    if (slot < 0 || slot >= 6) {
        out.reason = "no_on_stage_pet";
        return out;
    }
    const ElfPet& pet = ctx.seerRobot[player].elfPets[slot];

    out.can_act = !prospective;
    out.prospective = prospective;
    out.reason = prospective ? "prospective" : "";
    out.must_choose_pet = !prospective && (ctx.currentState == State::CHOOSE_AFTER_DEATH);
     
     
     
     
    out.expel_locked = !prospective && !out.must_choose_pet
                       && ctx.forced_expel_pending[player] != 0;
     
     
    out.can_skip = !out.must_choose_pet;

     
     
     
     
     
     
     
    for (int i = 0; i < 5; ++i) {
        const Skills& sk = pet.skills[i];
        LegalSkill s;
        s.index = i;
        s.id = sk.id;
        s.name = sk.name;
        s.pp = sk.pp;
        s.max_pp = sk.maxPP;

        if (out.must_choose_pet) {
            s.usable = false;
            s.reason = "must_choose_pet";
        } else if (out.expel_locked) {
            s.usable = false;
            s.reason = "expel_locked";
        } else if (!sk.skill_usable(&ctx, player)) {
            s.usable = false;
            s.reason = "unusable";
        } else {
            const SkillSelectionResult sel = sk.query_selectable(&ctx, player);
            s.usable = (sel == SkillSelectionResult::SELECTABLE);
            s.reason = selection_reason(sel);
        }
        out.skills.push_back(std::move(s));
    }

     
     
    const bool switch_blocked = !out.must_choose_pet && is_active_switch_blocked(&ctx, player);
    for (int i = 0; i < 6; ++i) {
        const ElfPet& p = ctx.seerRobot[player].elfPets[i];
        LegalPet lp;
        lp.slot = i;
        lp.id = p.id;
        lp.name = p.name;
        lp.hp = p.hp;
        lp.max_hp = p.numericalBase[NumericalPropertyIndex::HP];
        lp.on_stage = (i == slot);
        if (p.hp <= 0) {
            lp.usable = false;
            lp.reason = "fainted";
        } else if (out.expel_locked) {
             
             
            lp.usable = false;
            lp.reason = "expel_locked";
        } else if (switch_blocked || (!out.must_choose_pet && p.is_locked)) {
            lp.usable = false;
            lp.reason = "locked";
        } else {
            lp.usable = true;
        }
        out.pets.push_back(std::move(lp));
    }

     
     
     
    const SeerRobot& robot = ctx.seerRobot[player];
    int medicine_index = 0;
    for (const auto& [item_id, count] : robot.medicines) {
        LegalMedicine lm;
        lm.index = medicine_index++;
        lm.item_id = item_id;
        if (auto item = official_data::OfficialDataStore::instance().repository()
                             .load_battle_item(item_id)) {
            lm.name = item->name;
             
            lm.usable = !out.must_choose_pet && !out.expel_locked && count > 0 && pet.hp > 0
                        && !ctx.is_death_registered(player, slot);
        }
        lm.count = count;
        out.medicines.push_back(std::move(lm));
    }

    return out;
}

}   
