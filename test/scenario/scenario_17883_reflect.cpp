// 官方 27498 的 580 是自身三回合反伤，440 的三倍 PP 在对方。
// 4187 用同门第五 34906 先断对手回合效果，本击不得再被反伤。11027 无效果，保留反伤对照。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 fix42::Side unit{R"({"party":[{"petId":4187,"skills":[27498,11027,27499,34901,34906],"oracle":true,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})",{}};
 int failures=0;
 for(int attacker:{0,1})for(int hit:{11027,34906}){
  LocalBattleControl c;
  auto id=fix42::open(c,{unit,unit},45196);
  auto shown=[&](int who){return nlohmann::json::parse(c.inspect(id)->state_json).at(who?"player1":"player0").at("pet");};
  auto turn=[&](int left,int right){
   std::array<int,2> a{left,right};if(attacker)std::swap(a[0],a[1]);
   fix42::submit(c,id,a);
   for(int s:{0,1})std::cout<<s<<" "<<shown(s).dump()<<std::endl;
  };
  turn(0,27498);
  const auto before=shown(attacker),other=shown(1-attacker);
  turn(hit,0);
  const auto now=shown(attacker);
  const bool worked=shown(1-attacker)["hp"]<other["hp"];
  const bool reflected=now["hp"]<before["hp"];
  const int slot=hit==11027?1:4;
  const int cost=before["skills"][slot]["pp"].get<int>()-now["skills"][slot]["pp"].get<int>();
  const bool ok=worked && reflected==(hit==11027) && cost==3;
  std::cout<<(ok?"OK ":"FAIL ")<<"seat="<<attacker<<" skill="<<hit<<" hp="<<before["hp"]<<" -> "<<now["hp"]<<" cost="<<cost<<std::endl;
  failures+=!ok;
 }
 return failures!=0;
}
