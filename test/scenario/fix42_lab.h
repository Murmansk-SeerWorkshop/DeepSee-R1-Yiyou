#pragma once
// 1421x 共用：从阵容入口开真对局，双方正式交行动，只看行动后双方的体力。
// 预期体力是 seer-fight-lab 同配置、同行动、伤害浮动取最大（255/255）、不出概率效果时的输出，
// 各用例以固定种子复现。
#include <algorithm>
#include <array>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include <entities/pet_factory.h>
#include <fsm/battleContext.h>
#include <fsm/local_battle_control.h>
#include <server/battle_init.h>

#include "../../src/server/battle_init.cpp"

namespace fix42 {

struct Side {
    std::string party;       // 阵容入口的 JSON
    std::vector<int> parts;  // 套装和目镜
};
struct Turn {
    std::array<int, 2> move;     // 双方技能号；0 = 用体力药
    std::array<int, 2> want_hp;  // 这一回合打完，参考给出的双方体力；{-1, -1} = 这回合不看体力，伤害浮动随意
    std::array<int, 2> status{0, -1};  // {哪边, 异常号}：没挂上的种子（被抗性挡掉）换下一个；-1 = 不看
    bool miss = false;  // 参考那一局这回合没打中：打中的种子换下一个
    std::array<int, 3> level{0, 0, -99};  // {哪边, 第几项能力, 参考给出的等级}；-99 = 不看。那一方这回合得打中
    std::array<int, 2> gain{0, -9999};  // {哪边, 参考里这回合体力比上回合多多少}；-9999 = 不看。前面几次出手浮动随意时用
};
struct Case {
    std::string name;
    std::array<Side, 2> sides;
    std::vector<Turn> turns;
};

inline SeerRobot robot(const Side& side) {
    std::array<BattlePetMessage, 6> party;
    std::string err;
    if (!server::decode_party_json(side.party, party, err)) throw std::runtime_error("阵容没收下：" + err);
    return SeerRobotFactory::create_robot(party, MedicineStock{{300656, 50}, {300018, 50}}, side.parts);
}

inline const ElfPet& on_field(const BattleContext& ctx, int side) {
    return ctx.seerRobot[side].elfPets[ctx.on_stage[side]];
}

// 双方把这一回合的行动正式交上去。
inline void submit(LocalBattleControl& control, LocalBattleControl::Id battle, const std::array<int, 2>& move) {
    for (int i = 0; i < 2; ++i) {
        const auto& ctx = *control.context(battle);
        const int s = ctx.current_player_id_, id = move[static_cast<std::size_t>(s)];
        BattleCloneAction op = BattleCloneAction::UseMedicine;
        int index = -1;
        if (id) {
            op = BattleCloneAction::SelectSkill;
            const auto& skills = on_field(ctx, s).skills;
            for (int k = 0; k < 5; ++k)
                if (skills[static_cast<std::size_t>(k)].id == id) index = k;
        } else {
            const auto& stock = ctx.seerRobot[s].medicines;
            index = static_cast<int>(std::distance(stock.begin(), stock.find(300656)));
        }
        const auto r = control.submit(battle, s, op, index);
        if (!r.primary) throw std::runtime_error("行动没收下：" + r.primary.error);
    }
}

inline LocalBattleControl::Id open(LocalBattleControl& control, const std::array<Side, 2>& sides, unsigned seed) {
    const auto opened =
        control.start({robot(sides[0]), robot(sides[1])}, seed, 50, true, true, BattleFsm::LogMode::Quiet);
    if (!opened) throw std::runtime_error(opened.error);
    return opened.id;
}

// 场上那只还剩几回合异常；0 = 没有。
inline int status_left(const BattleContext& ctx, int side, int id) {
    return ctx.has_active_abnormal_status(side, id) ? ctx.get_abnormal_status_end_round(side, id) - ctx.roundCount : 0;
}

// 真对局的伤害浮动和概率都由种子定：挑每次出手都打出最大浮动、没有暴击、该挂的异常都挂上的种子，
// 凑够三个，个个都要对上。
inline bool run(const Case& c) {
    int matched = 0;
    bool differed = false;
    std::string got;
    for (unsigned seed = 1; seed <= 20000 && matched < 3; ++seed) {
        LocalBattleControl control;
        const auto battle = open(control, c.sides, seed);
        bool plain = true, same = true;
        got.clear();
        for (const Turn& t : c.turns) {
            const int before = on_field(*control.context(battle), t.gain[0]).hp;
            submit(control, battle, t.move);
            const auto& ctx = *control.context(battle);
            for (int s = 0; s < 2; ++s) {
                const int want = t.want_hp[static_cast<std::size_t>(s)];
                if (want >= 0 && ctx.ws.red_damage_roll_max[s] >= 0 &&
                    ctx.ws.raw_attack_damage[s] != ctx.ws.red_damage_roll_max[s]) plain = false;
                if (t.miss && ctx.ws.red_damage_roll_max[s] >= 0) plain = false;
                const int hp = on_field(ctx, s).hp;
                got += " " + std::to_string(hp);
                same = same && (want < 0 || hp == want);
            }
            if (ctx.resolvedDamage.isCrit) plain = false;
            if (t.status[1] >= 0 && !status_left(ctx, t.status[0], t.status[1])) plain = false;
            const auto [side, index, level] = t.level;
            if (level != -99) {
                if (ctx.ws.red_damage_roll_max[side] < 0) plain = false;
                const int now = ctx.ability_levels[side][index];
                got += " 等级" + std::to_string(now);
                same = same && now == level;
            }
            if (t.gain[1] != -9999) {
                const int change = on_field(ctx, t.gain[0]).hp - before;
                got += " 体力变化" + std::to_string(change);
                same = same && change == t.gain[1];
            }
            if (!plain) break;
        }
        if (!plain) continue;
        if (!same) {
            differed = true;
            break;
        }
        ++matched;
    }
    if (matched < 3 && !differed)
        got = "（两万个种子里只有 " + std::to_string(matched) + " 个走出要的局面：该挂的异常没挂上或该打中的没打中）";
    std::cout << (matched == 3 ? "OK   " : "FAIL ") << c.name << " 得" << got << " 要";
    for (const Turn& t : c.turns) std::cout << " " << t.want_hp[0] << " " << t.want_hp[1];
    std::cout << std::endl;
    return matched == 3;
}

inline int run_all(const std::vector<Case>& cases) {
    if (!PetFactory::initialize_runtime_data()) return 2;
    int failed = 0;
    for (const Case& c : cases) {
        try {
            failed += !run(c);
        } catch (const std::exception& e) {  // 行动被引擎拒收：这一条算没过，后面的照跑
            std::cout << "FAIL " << c.name << " " << e.what() << std::endl;
            ++failed;
        }
    }
    std::cout << (failed ? "FAIL" : "PASS") << std::endl;
    return failed ? 1 : 0;
}

}  // namespace fix42
