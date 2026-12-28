 

#include <ade_b37e2c67_light.h>

namespace {
void correct_life119(BattleContext& c,int side,ElfPet& e,const json& p,int played){
    if(!p.contains("life119")||e.hp<=0)return;
    auto& in=p.at("life119");
    if(!in.is_object()||!in.contains("spent")||!in["spent"].is_boolean())return;
    const bool spent=in["spent"].get<bool>();
    auto& m=e.soulmark_storage;
    auto once=[&](int key,int value){
        if(spent)m[key]=value;else m.erase(key);
    };
    switch(e.soulMark.id){
    case 2552:{
        int hp=in.value("reserve",-1),role=in.value("role",0);
        if(hp<0||hp>=100000||spent!=(hp==0)||(role!=1&&role!=2))return;
         
        if(!spent&&visible::number(m,255213))
            for(int i=0;i<5;++i)m.erase(255215+i);
        m[255200]=role;
        m[255214]=hp;
        m[255213]=int(spent);
        if(spent)e.on_stage_storage.erase(255203);
        break;
    }
     
    case 1171:once(117101,c.roundCount-1);break;
     
     
    case 1164:
        if(!spent&&visible::number(m,990116402)==c.roundCount-1&&m.contains(990116402)
           &&played==e.hp&&e.hp<resolve_pet_max_hp(e))m[119000002]=true;
        if(!m.contains(119000002))once(990116402,c.roundCount-1);
        break;
    case 922:
        once(light04::revived,1);
        if(!spent)m.erase(light04::boostUntil);
        break;
    case 1315:once(13150100,1);break;
    case 2236:if(spent)m[223601]=true;else m.erase(223601);break;
    case 2520:
        c.plugin_storage[1025200001+16*side]=int(!spent);
        c.plugin_storage[1025200002+16*side]=int(spent);
        break;
    case 2519:
        std::erase_if(e.marks,[](const Mark& v){return v.name=="渐烬·耗尽";});
        if(spent)e.marks.emplace_back(2519,"渐烬·耗尽",1);
        break;
     
    case 2175:case 1038:case 1067:m[119000001]=spent;break;
    }
}
}
