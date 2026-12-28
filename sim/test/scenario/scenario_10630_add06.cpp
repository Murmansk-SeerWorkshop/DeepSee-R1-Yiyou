// 实测：未消除不补，消除后异常未生效才补。
// 1959 按蓓丽安特 M5-1，断回合成功才判异常或翻倍。
// 断超速闪身后100%臣服；摘除1959后两组面板只应相差该条。
// 2578 用实战减免得镜，实测：施放当轮就扣一轮。三镜能让月跨过转移轮和换人轮。
#include "add06_cases.h"
namespace {
void submit(bool window) {
    auto rec = official_data::OfficialDataStore::instance().repository().load_monster(4903);
    REQUIRE(rec.has_value());
    int red[2] = {};
    for (int off : {0, 1}) {
        auto a = host(4903, 2509, 38391, 500, 80);
        DisabledEffects skip;
        if (off)
            skip.skill_effects.push_back(1959);
        a.skills[0] = Skills(38391, *rec, {}, skip);
        auto b = make_pet(2, "对照", {28469, 20010, 10037, 20027, 20064}, 200, 100, 6000);
        std::vector<BattleEvent> tape;
        Match m(a, b, 10630);
        m.ctx().event_center_.set_delivery_sink(&tape);
        m.play(pass, window ? 0 : pass);
        tape.clear();
        m.play(0, pass);
        bool state = false, broken = false;
        for (auto &e : tape) {
            state |= e.type == EventType::EVENT_ANOMALY_APPLIED && e.target == 1 && e.amount == 31;
            broken |= e.type == EventType::EVENT_BREAK && e.target == 1;
            if (e.type == EventType::EVENT_TAKE_DAMAGE && e.target == 1 &&
                e.damage_kind == int(DamageKind::NORMAL))
                red[off] += e.amount;
        }
        check(1959, window, "成功断窗", window && !off, broken);
        check(1959, window, "成功臣服", window && !off, state);
    }
    std::cerr << "SUBMIT window=" << window << " on=" << red[0] << " off=" << red[1] << "\n";
    REQUIRE(red[0] > 0 && red[1] > 0);
    if (!window)
        check(1959, false, "没有窗口时不翻倍", red[1], red[0]);
}
void transfer(bool take) {
    auto a = make_pet(3432, "柯尔霍德", {38551, 29465, 10037, 20017, 38553}, 500, 150, 3500,
                      official_mark(3432, 2555));
    auto b = make_pet(2, "对照", {10140, 20010, 10037, 20027, 20064}, 200, 2800, 6000);
    Match m(a, b, 807313);
    m.play(pass, 0);
    m.play(0, pass);
    m.play(take ? 1 : pass, pass);
    // 574：3+1 轮，施放、转月、换人各扣一轮，余一轮。换人避开本体的高血自净。
    if (take) check(1001, take, "转移前对手有魇昧，强化翻倍", 2, m.level(0, 0));
    check(2578, take, "转移立即解除原方魇昧", !take, m.status(1, 44));
    m.play(11, pass);
    check(2578, take, "转移后己方接替者得月", take, m.status(0, 44));
    check(2578, take, "未转移时仍在对方", !take, m.status(1, 44));
    m.play(pass, pass);
    for (int side : {0, 1})
        check(2578, take, "月到期两边都无魇昧", 0, m.status(side, 44));
}
} // namespace
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    for (bool b : {false, true}) {
        submit(b);
        transfer(b);
    }
    REQUIRE(failures == 0);
}
