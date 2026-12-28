#pragma once
#include "mistike_wuxiang_19.h"
namespace add12 {
using namespace souls19;
using Bar=std::array<int,5>;
inline ElfPet build(int id,Bar bar){
 BattlePetMessage b;
 b.pet_id=id;
 b.oracle_on=true;
 b.chosen_skills_id=bar;
 b.cultivate_cfg.cultivate=true;
 return PetFactory::create_pet(b);
}
inline void exercise(int id,Bar bar,int slot){
 for(bool bench:{false,true}){
  auto host=build(id,bar);
  auto o=plain(2,100,100);
  Match m(bench?team(plain(3),host):team(host,plain(3)),lineup(o));
  if(bench)m.play(11,kPass);
  auto before=m.front(0);
  std::cerr<<"MOVE "<<id<<" "<<bar[slot]<<" bench="<<bench<<" start="<<before.at("hp")<<" pp="<<before.at("skills")[slot]["pp"]<<std::endl;
  m.play(slot,kPass);
  auto after=m.front(0);
  int pp=after["skills"][slot]["pp"];
  std::cerr<<"END "<<bar[slot]<<" pp="<<pp<<std::endl;
  if(bar[slot]!=33651 && bar[slot]!=33652)
    // 37807 用 2263 耗光自己的护盾，扣 PP 时已无盾，2343 不消耗（lab《怒涛·沧岚》S2-2：行动后扣 PP 节点）。
    eq(bar[slot],bench,"技能消耗一点PP",before["skills"][slot]["pp"].get<int>()-(bar[slot]==37807?0:1),pp);
 }
}
}
