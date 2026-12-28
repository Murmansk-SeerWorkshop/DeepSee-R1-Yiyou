// 术语三第11行：穿过可穿盔不消耗。实测的两只与技能，
// 从满体重新开局，后续以不带穿盔的第五验证剩余次数。训练 builds.json 首配、310档。
#include "duel_68C.h"
using namespace group68c;
int main() {
    if (!PetFactory::initialize_runtime_data()) return 2;
    int failed = 0;
    for (int side : {0,1}) {
        Duel d(side,
            R"({"party":[{"petId":4706,"skills":[37835,37834,28989,28885,28886],"oracle":true,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})",
            R"({"party":[{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})");
        d.turn(2);
        int initial = d.hp(false);
        d.turn(skip,3);
        int pierced = d.hp(false);
        d.turn(skip,4);
        int ordinary = d.hp(false);
        bool ok = pierced > 0 && pierced < initial && ordinary == pierced;
        std::cout << (ok?"OK ":"FAIL ") << "奥菲利娅方=" << side
                  << " 赫星千年→日月合璧→天驳百洲禁 体力=" << initial << "→"
                  << pierced << "→" << ordinary << " 预期穿盔扣血、下一击免疫" << std::endl;
        failed += !ok;
    }
    return failed ? 1 : 0;
}
