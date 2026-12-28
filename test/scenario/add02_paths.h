#pragma once
#include "add02_actions.h"
#include "../../src/server/legal_actions.cpp"
namespace add02 {
inline void trace_turn(Match &m, int a, int b) {
    m.ctx().tape_.clear_delivered();
    m.play(a, b);
    std::cerr << "RESULT first="
              << (m.dump().find("\"preemptiveRight\":\"none\"") != std::string::npos ? -1 : m.first());
    for (auto &sample : m.ctx().tape_.samples())
        for (auto &e : sample.events) {
            switch (e.type) {
            case EventType::EVENT_SKILL_USED:
                std::cerr << " U" << e.actor << "/" << e.skill_id;
                break;
            case EventType::EVENT_TAKE_DAMAGE:
                std::cerr << " D" << e.target << "/" << e.damage_kind << "/" << e.amount;
                break;
            case EventType::EVENT_HEAL_RESTORED:
                std::cerr << " H" << e.target << "/" << e.amount;
                break;
            case EventType::EVENT_ANOMALY_APPLIED:
                std::cerr << " A" << e.target << "/" << e.amount;
                break;
            case EventType::EVENT_BREAK:
                std::cerr << " B" << e.target;
                break;
            case EventType::EVENT_SKILL_INVALID:
                std::cerr << " I" << e.actor;
                break;
            case EventType::EVENT_ATTACK_BLOCKED:
                std::cerr << " C" << e.target;
                break;
            default:
                break;
            }
        }
    std::cerr << " pp=";
    for (auto &k : m.front(0).at("skills").get<std::vector<Json>>())
        std::cerr << k.at("pp") << ",";
    std::cerr << std::endl;
}
inline int dealt(Match &m, int target, DamageKind kind, int amount) {
    int n = 0;
    for (auto &v : m.ctx().tape_.samples())
        for (auto &e : v.events)
            if (e.type == EventType::EVENT_TAKE_DAMAGE && e.target == target && e.damage_kind == int(kind) &&
                e.amount == amount)
                n++;
    return n;
}
inline bool broke(Match &m, int target) {
    for (auto &v : m.ctx().tape_.samples())
        for (auto &e : v.events)
            if (e.type == EventType::EVENT_BREAK && e.target == target) return true;
    return false;
}
inline void paths(int id, std::array<int, 5> bar, int slot) {
    int used = 0;
    for (int path = 0; path < 9; path++) {
        auto p = pet(id, bar, 500, 1200);
        if (path == 4) p.hp = 375;
        auto q = make_pet(2, "对照", {20017, 20002, 20050, 10026, 10004}, path == 4 ? 1100 : 120, 130, 6000);
        if (path == 4) q = make_pet(2, "毒粉", {20020, 20002, 20050, 10026, 10004}, 1100, 130, 6000);
        if (path == 7) q = pet(4921, {38450, 29390, 29391, 38451, 38452}, 120, 2400);
        if (path == 5) q.hp = 1;
        Match m(p, q, 8100 + path);
        m.ctx().enable_tape(true);
        std::cerr << "PATH " << bar[slot] << " " << path << std::endl;
        if (path < 5) trace_turn(m, pass, path % 4);
        if (m.state() != State::OPERATION_CHOOSE_SKILL_MEDICAMENT) continue;
        trace_turn(m, slot, path == 5 || path == 8 ? pass : path == 6 ? 1 : path == 7 ? 0 : 4);
        for (auto &sample : m.ctx().tape_.samples())
            for (auto &e : sample.events)
                if (e.type == EventType::EVENT_SKILL_USED && e.actor == 0 && e.skill_id == bar[slot]) ++used;
        if (m.state() == State::CHOOSE_AFTER_DEATH) {
            int a = server::player_must_switch_pet(m.ctx(), 0) ? 11 : -1;
            int b = server::player_must_switch_pet(m.ctx(), 1) ? 11 : -1;
            trace_turn(m, a, b);
        }
        if (path == 8) {
            for (int j : {1, 0}) {
                if (m.state() != State::OPERATION_CHOOSE_SKILL_MEDICAMENT) break;
                auto a = server::compute_legal_actions(m.ctx(), 0),
                     b = server::compute_legal_actions(m.ctx(), 1);
                if (a.pets.at(j).usable && b.pets.at(j).usable) trace_turn(m, 10 + j, 10 + j);
            }
        } else {
            for (int round = 0;
                 round < (path == 6 ? 6 : 1) && m.state() == State::OPERATION_CHOOSE_SKILL_MEDICAMENT;
                 round++) {
                auto a = server::compute_legal_actions(m.ctx(), 0),
                     b = server::compute_legal_actions(m.ctx(), 1);
                int probe = path == 7 ? 3 : round % 2 ? 1 : 4;
                trace_turn(m, a.skills.at(0).usable && path != 6 ? 0 : pass,
                           b.skills.at(probe).usable ? probe : pass);
            }
        }
    }
    REQUIRE(used > 0);
}
} // namespace add02
