#pragma once
#include <numerical-calculation/calculation.h>
#include <array>
#include <algorithm>
#include <map>
#include <vector>

// 亮出的招的资料。整招替换和变形后，招式不在这只精灵的五招里，查官方模板。
inline const Skills& move_of(const ElfPet& pet,int id){
    for(const auto& h:pet.skills) if(h.id==id) return h;
    static thread_local std::map<int,Skills> extra;
    if(auto it=extra.find(id);it!=extra.end()) return it->second;
    // 引擎临时编的招（如 12344）官方库里没有，只公开编号，资料留空。
    const bool official=official_data::OfficialDataStore::instance().repository().load_skill(id).has_value();
    return extra.emplace(id,official?Skills(id):Skills(Skills::EmptyPetTag{})).first->second;
}
// 仅在双方提交结束后公布。药品、空过和换人来自实际动作，技能只认公开使用事件。
struct PublicMemory {
    using Record=std::array<float,10>;
    struct Seen {
        int slot;
        float fraction;
        int lost=0, dealt=0, hits=0;
        int last_hp=0; // 只在公开时记下，后排变化不能更新它
    };
    std::vector<Seen> known[2];
    std::array<Record,2> turns[4]{},pending{};
    std::array<std::array<int,6>,2> pending_med{},used_med{};
    int before[2]{},target[2]{},flags[2]{},appeared[2]{};
    bool switched[2]{},threat[2]{};

    Seen& reveal(const BattleContext& c,int s,int i){
        auto& pet=c.seerRobot[s].elfPets[i];
        auto& v=known[s];
        auto it=std::find_if(v.begin(),v.end(),[i](auto& item){return item.slot==i;});
        if(it==v.end()){
            v.push_back({i,0.f});
            it=std::prev(v.end());
        }
        appeared[s]|=1<<i;
        it->last_hp=pet.hp;
        it->fraction=float(std::max(0,pet.hp))/std::max(1,pet.numericalBase.arr[5]);
        return *it;
    }
    // 同一候选的先制、预览和实帧反复查相同的公开系别。只记纯查表结果，
    // 两端四个系别都要匹配，变形、替招、空位都按当时的完整键重新查。
    static float rate(const int* a,const int* b){
        struct Cell { std::array<int,4> key; float value; bool valid; };
        static thread_local std::array<Cell,1024> cache{};
        const std::array key{a[0],a[1],b[0],b[1]};
        const unsigned index=(((unsigned(a[0])*31+a[1])*31+b[0])*31+b[1])%cache.size();
        auto& hit=cache[index];
        if(!hit.valid||hit.key!=key)
            hit={key,float(Calculation::calculateRestraintMultiples(a,b)),true};
        return hit.value;
    }
    static float rate(const ElfPet& a,const ElfPet& b){
        return rate(a.elementalAttributes.data(),b.elementalAttributes.data());
    }
    void begin(const BattleContext& c){
        pending={};
        pending_med={};
        for(int s=0;s<2;s++){
            target[s]=before[s]=c.on_stage[s];
            reveal(c,s,before[s]);
            switched[s]=false;
            threat[s]=rate(c.seerRobot[1-s].elfPets[c.on_stage[1-s]],c.seerRobot[s].elfPets[before[s]])>1;
        }
    }
    void choice(const BattleContext& c,int s,int action){
        auto& r=pending[s];
        if(action>=5 && action<11 && action-5!=before[s]){
            switched[s]=true;
            target[s]=action-5;
            r[1]=1;
            r[5]=c.seerRobot[s].elfPets[target[s]].id/5000.f;
        }else if(action>=11 && action<17){
            r[2]=1;
            r[6]=(action-10)/6.f;
            ++pending_med[s][action-11];
        }else if(action>=5){
            r[3]=1;
        }
    }
    void record(const BattleContext& c,const BattleEvent& event,const int* active){
        int a=event.actor,b=event.target;
        if(event.type==EventType::EVENT_SKILL_USED && a>=0 && a<2 && event.skill_id>0){
            pending[a][0]=1;
            pending[a][4]=event.skill_id/40000.f;
        }
        if(event.type==EventType::EVENT_TAKE_DAMAGE && b>=0 && b<2){
            reveal(c,b,active[b]).lost+=event.amount;
            pending[b][7]+=event.amount/1000.f;
            if(a==1-b){
                auto& src=reveal(c,a,active[a]);
                src.dealt+=event.amount;
                ++src.hits;
                pending[a][8]+=event.amount/1000.f;
                pending[a][9]+=1.f/10;
            }
        }
    }
    void complete(const BattleContext& c){
        for(int s=0;s<2;s++){
            for(int k=0;k<6;k++) used_med[s][k]+=pending_med[s][k];
            auto& a=c.seerRobot[s].elfPets[target[s]];
            auto& b=c.seerRobot[1-s].elfPets[target[1-s]];
            if(switched[s]) flags[s]=2*int(threat[s])+int(rate(b,a)>1);
            reveal(c,s,target[s]);
            reveal(c,s,c.on_stage[s]);
        }
        for(int k=3;k>0;--k) turns[k]=turns[k-1];
        turns[0]=pending;
    }
    int public_dead(int side) const {
        int n=0;
        for(const auto& item:known[side]) if(item.last_hp<=0) ++n;
        return n;
    }
    // names 把词表外的精灵、招式编号换成未知编号。
    template<class Names>
    void view(const BattleContext& c,int s,const std::vector<int> (&used)[2][6],float* x,const Names& names) const {
        const int other=1-s;
        auto& b=c.seerRobot[other].elfPets[c.on_stage[other]];
        int offset=1088;
        for(auto& item:known[other]){
            auto& e=c.seerRobot[other].elfPets[item.slot];
            auto* y=x+offset;
            y[0]=names.pet(e.id)/5000.f;
            y[1]=e.elementalAttributes[0]/150.f;
            y[2]=e.elementalAttributes[1]/150.f;
            y[3]=item.slot==c.on_stage[other];
            y[4]=item.fraction;
            y[5]=item.lost/5000.f;
            y[6]=item.dealt/5000.f;
            y[7]=item.hits?item.dealt/(1000.f*item.hits):0;
            int k=8;
            for(int id:used[other][item.slot]){
                if(k>=48) break; // 第六招起由观察器出行
                y[k]=names.move(id,e.id)/40000.f;
                {
                    const auto& h=move_of(e,id);
                    y[k+1]=h.power/200.f;
                    y[k+2]=h.element[0]/150.f;
                    y[k+3]=h.priority/5.f;
                    y[k+4]=h.maxPP/40.f;
                    y[k+5]=int(h.type)/2.f;
                    y[k+6]=h.element[1]/150.f;
                    if(!h.rawEffectRecords.empty()) y[k+7]=h.rawEffectRecords[0].effect_id/3000.f;
                }
                k+=8;
            }
            offset+=48;
        }
        for(int k=0;k<4;k++) for(int j=0;j<2;j++){
            auto& r=turns[k][j?other:s];
            std::copy(r.begin(),r.end(),x+1376+20*k+10*j);
        }
        for(int i=0;i<6;i++){
            auto& a=c.seerRobot[s].elfPets[i];
            x[1456+2*i]=rate(b,a);
            x[1457+2*i]=rate(a,b);
            x[1473+i]=float(std::max(0,a.hp))/std::max(1,a.numericalBase.arr[5]);
            if(i==c.on_stage[s]) for(int k=0;k<5;k++)
                x[1468+k]=rate(a.skills[k].element,b.elementalAttributes.data());
        }
    }
};
