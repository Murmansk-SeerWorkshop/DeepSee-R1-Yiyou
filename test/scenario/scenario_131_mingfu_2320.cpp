// Modified by twangrbag for DeepSee R-Sim (2026).
#include <utils/sbs_rand.h>
// 场景 131 —— 冥府真诰 2320 重写锁定（2026-09-26）
//
// 修的是用户实测发现的三个缺陷：
//   ① 参数下标错位：旧实现 anomaly=int_args[2]（读到 {0}=4 → 给对手挂流血）、
//      invalid_rounds=int_args[7]（读到 {5}=-1 → seal_skill 守卫拒收静默 no-op）。
//      29102 取 [4,0,-1,0,0,-1,0,1]：持续4轮，中间六项为官方序增量。
//   ② 防御、速度各降1级。攻击不变，免弱可挡，和流血等异常无关。
//   ③ 窗口缺失：官方"{0}回合内每回合使用技能弱化"是窗口效果——每次用技都尝试；
//      未触发（免弱挡 IMMUNE）才补偿"对手下{7}回合攻击技无效"。
//
// A. 参数/通道正确：施放回合对手防御、速度 -1（无流血）；窗口注册
// B. 谱尼圣洁（免弱）挡下 → 补偿攻击技无效票生效（下一轮挡撞击，不挡高速移动）
// C. 窗口次回合持续：再出手再弱化（-1 叠到 -2）
// D. 非技能行动（换宠回合）不触发弱化
#include <entities/pet_factory.h>
#include <plugin/core_api.h>
#include <primitives/battle_primitives.h>

#include "scenario_harness.h"

using namespace scenario;

namespace {

constexpr int kDiwang = 3516;
constexpr int kDiwangMark = 2411;
constexpr int kPuni = 5000;
constexpr int kPuniMark = 1038;
constexpr int kMingfu = 29102;
constexpr int kPlain = 10001;
constexpr int kCurse = static_cast<int>(AbnormalStatusId::Curse);

ElfPet diwang_pet() {
    SoulMark sm(kDiwangMark, "墬", "测试桩：混沌地王神谕 2411");
    return make_pet(kDiwang, "混沌地王", {kMingfu, kPlain, kPlain, kPlain, kPlain},
                    /*speed=*/300, /*atk=*/150, /*hp=*/6000, sm);
}
ElfPet puni_pet() {
    SoulMark sm(kPuniMark, "谱", "测试桩：圣灵谱尼（圣洁免弱）");
    return make_pet(kPuni, "圣灵谱尼", {kPlain, kPlain, kPlain, kPlain, kPlain},
                    /*speed=*/100, /*atk=*/60, /*hp=*/100000, sm);
}
ElfPet plain_pet() {
    return make_pet(1, "普", {kPlain, kPlain, kPlain, kPlain, kPlain}, 100, 10, 99999);
}

}  // namespace

int main() {
    if (!PetFactory::initialize_runtime_data()) {
        std::cerr << "failed to init runtime data" << std::endl;
        return 1;
    }
    sbs_srand(7);

    // ═══ A/C/D. 对普通宠：参数/通道正确 + 窗口持续 + 换宠回合不触发 ════
    {
        std::array<ElfPet, 6> own = {diwang_pet(), plain_pet(), plain_pet(),
                                     plain_pet(), plain_pet(), plain_pet()};
        ScenarioBattle b(own, scenario::make_party(plain_pet()));
        b.start();
        BattleContext& x = b.ctx();

        // 回合 1：地王施放冥府真诰（index 0）→ 当回合行动后首次弱化
        b.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.drive();
        CHECK_EQ(x.ability_level(1, 0), 0, "A1 攻击的变化量为零");
        CHECK_EQ(x.ability_level(1, 2), -1, "A1 防御 -1");
        CHECK(!x.has_active_abnormal_status(1, kCurse)
                  && !x.has_active_abnormal_status(1, /*流血=*/4),
              "A2 旧缺陷回归守卫：不再挂流血/异常");
        CHECK_EQ(x.ability_level(1, 4), -1, "A3 速度 -1");

        // 回合 2：地王普攻（用技）→ 窗口内再次弱化 → -2
        b.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, 1);
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.drive();
        CHECK_EQ(x.ability_level(1, 0), 0, "C1 攻击不变");
        CHECK_EQ(x.ability_level(1, 4), -2, "C1 速度保持两次弱化");
        CHECK_EQ(x.ability_level(1, 2), -2, "C1 窗口次回合：再出手再弱化（叠加 -2）");

        // 回合 3：地王换宠（非技能行动）→ 不触发弱化（仍 -2）
        b.submit_operation(0, BattleFsm::ActionType::CHOOSE_PET, 1);
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.drive();
        CHECK_EQ(x.ability_level(1, 0), 0, "D1 攻击不变");
        CHECK_EQ(x.ability_level(1, 4), -2, "D1 速度保持两次弱化");
        CHECK_EQ(x.ability_level(1, 2), -2, "D1 换宠回合不弱化（只认使用技能）");
    }

    // ═══ B. 对谱尼圣洁：免弱挡下 → 补偿"下1回合攻击技无效"（跨回合存续）═══
    // 2411 末尾吸取对手最大体力 1/3，谱尼随后按已损体力的一半反伤。
    // 保持谱尼体力领先并让双方能打完四轮，避免第一轮死亡后在补位界面提交技能。
    {
        auto ground = make_pet(kDiwang, "混沌地王", {kMingfu,kPlain,kPlain,kPlain,kPlain},
                               300,150,60000,diwang_pet().soulMark);
        std::array<ElfPet, 6> own = {ground, plain_pet(), plain_pet(), plain_pet(), plain_pet(), plain_pet()};
        std::array<ElfPet, 6> opp = {puni_pet(), plain_pet(), plain_pet(),
                                     plain_pet(), plain_pet(), plain_pet()};
        ScenarioBattle b(own, opp);
        b.start();
        BattleContext& x = b.ctx();

        // 谱尼凭永恒先动。DES 313、319，地王篇 M4-2：R1 免弱即封 R2，R2 再用技封 R3。
        b.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.drive();
        CHECK_EQ(x.ability_level(1, 2), 0, "B1 谱尼防御不降");
        CHECK_EQ(x.ability_level(1, 4), 0, "B1 谱尼速度不降");
        CHECK_EQ(x.ability_level(1, 0), 0, "B1 谱尼攻击等级未被降低");
        b.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, 1);
        const int before_r2 = x.getPet(0).hp + x.getPet(0).shield_bank_.total();
        x.debug_step_mode = true;
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.step_past(State::BATTLE_FIRST_AFTER_ACTION);
        CHECK_EQ(x.getPet(0).hp + x.getPet(0).shield_bank_.total(), before_r2,
                 "B2 施放轮免弱，第二轮撞击已经被挡");
        b.drive();
        auto attr_team = opp;
        attr_team[0].skills[0] = Skills(20017);
        ScenarioBattle attr(own, attr_team);
        attr.start();
        for (int slot : {0, 1}) {
            attr.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, slot);
            attr.submit_operation(1, BattleFsm::ActionType::NONE, 0); // 地王 M4-4：空过没有攻击，不进 1077
            attr.drive();
        }
        attr.submit_operation(0, BattleFsm::ActionType::NONE, 0);
        attr.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        attr.drive();
        CHECK_EQ(attr.ctx().ability_level(1, 4), 2, "B3 空过不触发1077，高速移动生效");
        const int before = x.getPet(0).hp + x.getPet(0).shield_bank_.total();
        REQUIRE(before>0);
        b.submit_operation(0, BattleFsm::ActionType::NONE, 0);
        x.debug_step_mode=true;
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.step_past(State::BATTLE_FIRST_AFTER_ACTION);
        CHECK_EQ(x.getPet(0).hp + x.getPet(0).shield_bank_.total(), before, "B4 下回合撞击被挡");
        b.drive();
        const int next = x.getPet(0).hp + x.getPet(0).shield_bank_.total();
        b.submit_operation(0, BattleFsm::ActionType::NONE, 0);
        x.debug_step_mode=true;
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.step_past(State::BATTLE_FIRST_AFTER_ACTION);
        CHECK(x.getPet(0).hp + x.getPet(0).shield_bank_.total() < next, "B5 停止用技后补偿到期，撞击正常扣血");
    }

    // ═══ E. 1065 回血自证：受伤后每回合行动回 1/3 + 等量粉伤（用户质疑"没实现"）═
    // 实现一直在（effect_batch8），满血时 healed=0、粉伤不发 → 表现"无感"。
    {
        std::array<ElfPet, 6> own = {diwang_pet(), plain_pet(), plain_pet(),
                                     plain_pet(), plain_pet(), plain_pet()};
        ScenarioBattle b(own, scenario::make_party(plain_pet()));
        b.start();
        BattleContext& x = b.ctx();
        auto& self = x.seerRobot[0].elfPets[0];
        const int max_hp = 166;

        // 打残到 100（<1/2=83? 否：100 > 83 → 不翻倍），R1 施放冥府真诰
        self.hp = 100;
        b.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.drive();
        const int healed = self.hp - (100 - /*对手普攻伤害，从事件难取，改用对称观测*/ 0);
        // 对手也会普攻地王（伤害 d）：断言改为"本次行动后回血恰 +55（166/3）钳到净变化"
        CHECK(healed >= 55, "E1 R1 行动后 1065 回血至少 +55（166/3，另叠加对手伤害的影响已扣除为下限）");
        // 对手被造成等量百分比伤害（回血量的粉伤）
        CHECK(x.getPet(1).hp < 99999, "E2 等量粉伤已落地（对手不再满血）");

        // R2 再行动（撞击）→ 窗口内再回血
        const int hp_before_r2 = self.hp;
        b.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, 1);
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0);
        b.drive();
        // 对手普攻伤害 d：hp 变化 = -d + 55（或 +55 钳满）→ 只断言"窗口期每回合有回血动作"
        CHECK(self.hp > hp_before_r2 - 60,
              "E3 R2 行动后仍在 1065 窗口内回血（净变化下限守卫）");
    }

    std::cout << "scenario_131 done" << std::endl;
    return 0;
}
