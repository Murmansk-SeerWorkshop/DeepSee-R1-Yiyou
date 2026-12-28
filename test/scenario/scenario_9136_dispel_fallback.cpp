// 实测：未消除不补，消除后异常未生效才补。
#include <utils/sbs_rand.h>
#include <entities/pet_factory.h>
#include <entities/numerical-properties.h>
#include <fsm/battleContext.h>
#include <fsm/battleFsm.h>
#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>
#include <effects/rule_center.h>

#include "scenario_harness.h"

using namespace scenario;

namespace {
constexpr int kPaiDa = 10004;
inline int anomaly_id(AbnormalStatusId x) { return static_cast<int>(x); }
void round_skill(ScenarioBattle& b, int slot0, int slot1) {
    b.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, slot0);
    b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, slot1);
    b.drive();
}
void round_none(ScenarioBattle& b, int slot0) {
    b.submit_operation(0, BattleFsm::ActionType::SELECT_SKILL, slot0);
    b.submit_operation(1, BattleFsm::ActionType::NONE, 0);
    b.drive();
}
void round_none1(ScenarioBattle& b, int slot1) {
    b.submit_operation(0, BattleFsm::ActionType::NONE, 0);
    b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, slot1);
    b.drive();
}
void hit_all(ElfPet& p) {
    for (Skills& s : p.skills) { s.must_hit = 1; s.accuracy = 100; }
}
}

int main(int argc, char** argv) {
    if (!PetFactory::initialize_runtime_data()) return 1;

    sbs_srand(913601);
    // 1400：自身回合类效果被消除 → 100%令对手睡眠，但受概率闸门管辖（压成0则不触发）
    if (argc==1 || std::string(argv[1])=="1400") {
        ElfPet me = make_pet(0, "攻方", {26978, kPaiDa, kPaiDa, kPaiDa, kPaiDa}, 300, 10, 100000);
        ElfPet foe = make_pet(1, "守方", {16621, kPaiDa, kPaiDa, kPaiDa, kPaiDa}, 100, 50, 100000);
        hit_all(me); hit_all(foe);
        ScenarioBattle b(make_party(me), make_party(foe));
        b.start();
        b.ctx().grant_chance_gate(1, 9001, ChanceTag::AnomalyAttach, 0, -1, 0,
                                   kChanceSourceAll, 0, EffectScope::ON_STAGE);
        round_none(b, 0); // R1 26978 扇舞丹青：191/47 回合类 + 1400|[3,100,8]
        b.submit_operation(0, BattleFsm::ActionType::NONE, 0);
        b.submit_operation(1, BattleFsm::ActionType::SELECT_SKILL, 0); // R2 16621 迷踪击 [180] 断回合
        b.drive();
        CHECK(!b.ctx().has_active_abnormal_status(1, anomaly_id(AbnormalStatusId::Sleep)),
              "1400：概率被闸门压为0时不应令对手睡眠");
    }
    if (argc>1 && std::string(argv[1])=="1400") return 0;
    // 090 K1/O1 的协议I实机口径：无可消强化时首段麻痹不成立，应尝试疲惫。
    {
        auto me=make_pet(4644,"克雷弗德",{37354,kPaiDa,kPaiDa,kPaiDa,kPaiDa},300,10,100000);
        auto foe=make_pet(1,"无强化",{kPaiDa,kPaiDa,kPaiDa,kPaiDa,kPaiDa},100,10,100000);
        ScenarioBattle b(make_party(me),make_party(foe));
        b.start();
        round_none(b,0);
        CHECK(!b.ctx().has_active_abnormal_status(1,0),"无可消强化不应麻痹");
        CHECK(!b.ctx().has_active_abnormal_status(1,7),"1398 没有强化，不补疲惫");
    }
    {
        ElfPet me = make_pet(0, "攻方", {32727, kPaiDa, kPaiDa, kPaiDa, kPaiDa}, 300, 10, 100000);
        ElfPet foe = make_pet(1, "守方", {kPaiDa, kPaiDa, kPaiDa, kPaiDa, kPaiDa}, 100, 10, 100000);
        hit_all(me); hit_all(foe);
        ScenarioBattle b(make_party(me), make_party(foe));
        b.start();
        b.ctx().ability_levels[1][0] = 2; // 有强化，消强成功
        b.ctx().grant_chance_gate(1, 9002, ChanceTag::AnomalyAttach, 0, -1, 0,
                                   kChanceSourceAll, 0, EffectScope::ON_STAGE);
        round_none(b, 0); // 32727 极速穿刺 [1398,101]|[50,7,100,9]
        CHECK(!b.ctx().has_active_abnormal_status(1, anomaly_id(AbnormalStatusId::Petrify)) &&
              !b.ctx().has_active_abnormal_status(1, anomaly_id(AbnormalStatusId::Fatigue)),
              "1398：申报概率被闸门压为0，首/兜底异常都不应落地");
    }
    std::cout << "scenario_9136 PASS" << std::endl;
    return 0;
}
