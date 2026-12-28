#pragma once
#include "mistike_wuxiang_19.h"
namespace add04 {
using namespace souls19;
using Bar=std::array<int,5>;
inline ElfPet hero(int id,Bar bar,int skip=0,int hp=9000,int speed=500,int attack=250){
 BattlePetMessage a;a.pet_id=id;a.oracle_on=true;a.chosen_skills_id=bar;
 a.numerical_base={attack,attack,100,100,speed,hp};
 if(skip)a.disabled_effects.skill_effects={skip};
 return PetFactory::create_pet(a);
}
inline ElfPet foe(int speed=200,int hp=60000){
 return make_pet(2,"对手",{10004,20017,20050,28858,30466},speed,100,hp);
}
struct Pair {
 Match on,off;
 Pair(int id,Bar bar,int effect,ElfPet enemy,int hp=9000,int start=9000,int speed=500,int atk=250,int seed=807313)
 : on(sethp(hero(id,bar,0,hp,speed,atk),start),enemy,seed),
   off(sethp(hero(id,bar,effect,hp,speed,atk),start),enemy,seed){
   std::cerr<<"PAIR "<<id<<" omit="<<effect<<" seed="<<seed<<'\n';
 }
 static ElfPet sethp(ElfPet p,int h){p.hp=h;return p;}
 void play(int a,int b){on.play(a,b);off.play(a,b);}
 int delta(int side){return on.hp(side)-off.hp(side);}
};
}
