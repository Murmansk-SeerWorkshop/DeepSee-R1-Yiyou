// 参考《术语一览》章节与行号 08:57-61、官方1012。星光·花草能量把速度拉满再吸高速移动，目标丢失强化但自己不能拿成功盾。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match d(s,4647,12);
    for(int i=0;i<3;++i)d.turn(28735,300656);
    d.turn(pass,20017);
    int from=d.lv(1),to=d.lv(0);
    auto shield=d.full(0).at("shield");
    d.turn(37375,300656);
    check(from==2&&to==6&&d.lv(1)==0&&d.lv(0)==6&&d.full(0).at("shield")==shield,s,
          "满档吸强不应再授300盾，敌前/敌后/己前/己后/盾前/盾后",from,d.lv(1),to,d.lv(0),shield,d.full(0).at("shield"));
});}
