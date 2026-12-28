#include "add02_paths.h"
using namespace add02;
namespace {
int fail = 0;
void ck(int e, int a, int b) {
    std::cerr << "BRANCH " << e << " actual=" << a << " expected=" << b << (a == b ? " OK" : " FAIL")
              << std::endl;
    fail += a != b;
}
ElfPet p(int id, std::array<int, 5> bar, int off = 0) {
    BattlePetMessage x;
    x.pet_id = id;
    x.oracle_on = true;
    x.chosen_skills_id = bar;
    x.numerical_base = {300, 300, 300, 300, 500, 6000};
    x.disabled_effects.soul_marks = {2527, 2298, 2533, 2425, 2427};
    if (off) x.disabled_effects.skill_effects = {off};
    return PetFactory::create_pet(x);
}
int invalid(Match &m) {
    for (auto &v : m.ctx().tape_.samples())
        for (auto &e : v.events)
            if (e.type == EventType::EVENT_SKILL_INVALID && e.actor == 1) return 1;
    return 0;
}
int red(Match &m) {
    int n = 0;
    for (auto &v : m.ctx().tape_.samples())
        for (auto &e : v.events)
            if (e.type == EventType::EVENT_TAKE_DAMAGE && e.target == 1 && e.damage_kind == 0) n += e.amount;
    return n;
}
} // namespace
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    auto dragon = p(4921, {38450, 29390, 29391, 38451, 38452});
    auto armor = p(4930, {38483, 29419, 29420, 38484, 38485});
    auto cat = p(4808, {38053, 29127, 29128, 38054, 38055});
    auto king = p(3524, {31565, 38074, 38075, 29142, 38076});
    auto q = make_pet(2, "对手", {10004, 20017, 20002, 28858, 31568}, 100, 100, 30000);
    for (bool first : {false, true})
        for (bool immune : {false, true}) {
            auto r = make_pet(2, "对照", {10004, 20017, 20002, 28858, 31568}, first ? 100 : 2000, 100, 30000);
            if (immune) r.resistance.setCompleteImmunity(100);
            Match m(dragon, r);
            m.ctx().enable_tape(true);
            trace_turn(m, 4, 1);
            ck(1799, m.status(1, 10), !first && !immune);
            if (first || immune) {
                trace_turn(m, pass, 0);
                // 社区总账 Wave D 第253行，四场实机均是后手才判异常与补偿。
                ck(1799, invalid(m), !first && immune);
                trace_turn(m, pass, 0);
                ck(1799, invalid(m), 0);
            }
        }
    int hit[2][2],chain[2][2];
    for (int strip : {0, 1}) {
        auto wing = p(4697, {37683, 28906, 28907, 37684, 37685}, strip ? 1179 : 0);
        // 1449 改绑受术方后，连续折芒会反复断掉自己挂给对手的禁疗。
        // 用无断回合的攻击测 1179 只加下一击，另保留连出折芒的对照。
        Match repeated(wing,q);
        repeated.ctx().enable_tape(true);
        trace_turn(repeated,pass,4);
        trace_turn(repeated,0,pass);
        for(int k=0;k<2;++k){
            trace_turn(repeated,0,pass);
            chain[strip][k]=red(repeated);
        }
        Match m(wing, q);
        m.ctx().enable_tape(true);
        trace_turn(m, pass, 4);
        trace_turn(m, 0, pass);
        for (int k = 0; k < 2; k++) {
            trace_turn(m, 3, pass);
            hit[strip][k] = red(m);
        }
        auto z = p(4697, {37683, 28906, 28907, 37684, 37685}, strip ? 1472 : 0);
        Match h(z, make_pet(2, "抢先", {38262, 20017, 20002, 28858, 31568}, 2000, 100, 30000));
        h.ctx().enable_tape(true);
        trace_turn(h, 2, pass);
        trace_turn(h, 3, 0);
        ck(1472, h.first(), 1);
        std::cerr << "LATE1472 strip=" << strip << " red=" << red(h) << std::endl;
    }
    for(int k=0;k<2;++k)ck(1179,chain[0][k],2*chain[1][k]);
    ck(1179, hit[0][0] > hit[1][0], 1);
    ck(1179, hit[0][1], hit[1][1]);
    {
        Match m(armor, q);
        m.ctx().enable_tape(true);
        trace_turn(m, pass, 2);
        trace_turn(m, 0, 3);
        ck(1700, m.status(0, 1), 0);
        trace_turn(m, pass, 3);
        ck(1700, m.status(0, 1), 1);
    }
    for (int id : {4930, 3524}) {
        auto r = q;
        r.resistance.setCompleteImmunity(100);
        Match m(id == 4930 ? armor : king, r);
        m.ctx().enable_tape(true);
        trace_turn(m, pass, 3);
        trace_turn(m, id == 4930 ? 0 : 4, pass);
        if (id == 4930)
            ck(2530, m.status(0, 1), 0);
        else
            for (int k = 0; k < 6; k++)
                ck(1837, m.level(0, k), -1);
    }
    for (int id : {4930, 3524}) {
        auto a = id == 4930 ? armor : king;
        a.hp = 1000;
        Match m(a, q);
        m.ctx().enable_tape(true);
        trace_turn(m, pass, 2);
        trace_turn(m, pass, 1);
        trace_turn(m, id == 4930 ? 3 : 1, pass);
        ck(2171, dealt(m, 1, DamageKind::FIXED, id == 4930 ? 120 : 90), 1);
    }
    {
        Match m(cat, q);
        m.ctx().enable_tape(true);
        trace_turn(m, pass, 2);
        trace_turn(m, 3, 1);
        ck(1056, invalid(m), 1);
        trace_turn(m, pass, 1);
        ck(1056, invalid(m), 1);
        trace_turn(m, pass, 1);
        ck(1056, invalid(m), 0);
    }
    {
        Match m(cat, q);
        m.ctx().enable_tape(true);
        for (int i = 0; i < 5; i++) {
            trace_turn(m, i ? pass : 1, 2);
            ck(47, m.level(0, 0), i == 4 ? -1 : 0);
        }
    }
    REQUIRE(fail == 0);
}
