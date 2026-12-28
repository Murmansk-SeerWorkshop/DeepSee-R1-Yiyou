// 实测：未消除不补，消除后异常未生效才补。
// 时点一览 §6、§7：战斗阶段结束 → 回合结束后①（1226、1294）→ 净世新生时点（2068）→ 回合数扣减。
// 先后次序由双方实血和 PP 分辨，不查时点桶。
#include "mistike_wuxiang_19.h"
using namespace souls19;
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    {   // 659 在战斗阶段末先回 200：150+200=350，1226 再吸满 300。
        auto a = make_pet(2, "波克尔", {25635, 20017, 10004, 10037, 20027}, 500, 100, 3000);
        auto b = make_pet(3, "波克尔", {23515, 20017, 10004, 10037, 20027}, 100, 100, 3000);
        a.hp = 500;
        b.hp = 150;
        Match m(a, b);
        m.play(0, 0);
        eq(13711, false, "1226 晚于战斗阶段末的恢复，对手余血", 50, m.hp(1));
        eq(13711, false, "1226 吸取 300", 800, m.hp(0));
    }
    {   // 1294 无可消除，原有 50 体力被沉默扣尽。
        auto a = sure(make_pet(2, "波克尔", {31614, 20017, 10004, 10037, 20027}, 500, 100, 800));
        a.hp = 50;
        Match m(a, plain(3, 100, 50, 3000));
        m.ctx().apply_abnormal_status_for_rounds(0, int(AbnormalStatusId::Silence), 3);
        m.play(0, kPass);
        eq(13711, false, "1294 不吸，沉默扣尽", 0, m.hp(0));
    }
    {   // 2068 害怕／冻伤被异常免疫挡下，净世新生时点先断 1655，本轮不再增减 PP。
        auto a = sure(make_pet(2, "波克尔", {28149, 20017, 10004, 10037, 20027}, 500, 100, 3000));
        auto b = sure(make_pet(3, "波克尔", {28945, 20017, 10004, 10037, 20027}, 100, 100, 3000));
        Match m(a, b);
        m.ctx().getPet(0).skills[2].pp = 3;
        m.play(0, 1);
        eq(13711, false, "1655 当轮回 1 点", 4, m.front(0).at("skills").at(2).at("pp"));
        m.ctx().getPet(1).skills[2].pp = 9;
        m.play(1, 0);
        eq(13711, false, "2068 断掉后本方不再回 PP", 4, m.front(0).at("skills").at(2).at("pp"));
        eq(13711, false, "2068 断掉后对手不再被扣 PP", 9, m.front(1).at("skills").at(2).at("pp"));
    }
    return finish();
}
