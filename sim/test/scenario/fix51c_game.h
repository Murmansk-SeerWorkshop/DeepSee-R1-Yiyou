#pragma once
// 预期取 seer-fight-lab 真对局。
// 全部由正式阵容和动作入口开始。固定种子只为复现浮动，只检查客户端双方队伍。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>

namespace {
using Json = nlohmann::json;
struct Game {
    LocalBattleControl ctl;
    LocalBattleControl::Id battle;
    Game(unsigned seed, const std::array<fix42::Side, 2>& teams)
        : battle(fix42::open(ctl, teams, seed)) {}
    void turn(int a, int b) { fix42::submit(ctl, battle, {a, b}); }
    void replace(int side, int slot) {
        const auto r = ctl.submit(battle, side, BattleCloneAction::ChoosePet, slot);
        if (!r.primary) throw std::runtime_error(r.primary.error);
    }
    Json front(int side) const {
        const auto raw = ctl.context(battle)->getFullStateJson();
        const auto pos = raw.find(side ? "\"player1\":{\"onStage\"" : "\"player0\":{\"onStage\"");
        const auto start = raw.find('{', pos);
        const auto end = raw.find(side ? ",\"workspace\":" : ",\"player1\":{", start);
        const auto player = Json::parse(raw.substr(start, end - start));
        return player.at("party").at(player.at("onStage").get<int>());
    }
    Json pp(int side) const {
        Json values = Json::array();
        const auto pet = front(side);
        for (const auto& skill : pet.at("skills")) values.push_back(skill.at("pp"));
        return values;
    }
};
int failures = 0;
void check(const char* label, const Json& actual, const Json& expected) {
    const bool pass = actual == expected;
    std::cout << (pass ? "OK " : "FAIL ") << label << " 实际 " << actual << " 参考 " << expected << std::endl;
    if (!pass) ++failures;
}
} // namespace
