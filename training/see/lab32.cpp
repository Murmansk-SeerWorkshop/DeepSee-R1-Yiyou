// 检查用库：正式观察器原样编进来，另加两样东西。
// 1. collect：实跑收集来源、招式、归属和空标记监听（collect32.py 用）。
// 2. 先制审计：在引擎真正的先手时点前后各看一眼（preview32.py 用）。
#include <any>
#include <malloc.h>
#include <sstream>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <optional>
#include <variant>
#include <thread>
#include <random>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <chrono>
#include <atomic>
#include <future>
#include <regex>
#include <list>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <set>
#define private public
#define protected public
namespace lab { template<class C> void probe(C&,int,int,int,int,int); }
#define PREVIEW_PROBE(c,...) lab::probe(c,__VA_ARGS__)
struct BattleEvent;
namespace lab { void heard(const void*,const BattleEvent&); }
#define EVENT_PROBE(g,e) lab::heard(g,e)
#include <tudie_runtime.h>
#include <numeric>
#include "arena.cpp"

namespace lab {
using Parts=std::vector<std::pair<std::string,uint64_t>>;
struct Hash { uint64_t v=1469598103934665603ull;
    template<class T> Hash& add(const T& x){ static_assert(std::is_trivially_copyable_v<T>);
        const auto* p=reinterpret_cast<const unsigned char*>(&x); for(size_t i=0;i<sizeof(T);i++){v^=p[i];v*=1099511628211ull;} return *this; }
    Hash& text(const std::string& x){ for(unsigned char p:x){v^=p;v*=1099511628211ull;} return *this; } };
// 结构体值看不出类型，按内存逐字节比。放不进 std::any 自带 8 字节的才在堆上。
bool malloc_usable_size_ok(const std::any& x){
    const auto p=reinterpret_cast<uintptr_t>(x._M_storage._M_ptr);
    // 自带存放时管理函数会把地址指回对象内部。
    std::any::_Arg a; x._M_manager(std::any::_Op_access,&x,&a);
    return reinterpret_cast<uintptr_t>(a._M_obj)==p;
}
thread_local bool shallow=false; // 结构体只比类型：查还原时用，拷回来的结构体空隙字节不定
void item(Hash& h,int key,const std::any& x){
    h.add(key).text(x.type().name());
    if(auto v=std::any_cast<int>(&x)) h.add(*v);
    else if(auto v=std::any_cast<bool>(&x)) h.add(*v);
    else if(auto v=std::any_cast<CurseState>(&x)) h.add(v->stacks);
    else if(auto v=std::any_cast<std::pair<int,int>>(&x)) h.add(v->first).add(v->second);
    else if(auto* s=display_reg::DisplayRegistry::instance().find_storage(key);s&&s->decode){ DecodedValue o{}; if(s->decode(x,o)) h.text(o.text); }
    else if(shallow) return;
    else if(auto* p=x._M_storage._M_ptr;x.has_value()&&malloc_usable_size_ok(x)) for(size_t i=0,n=malloc_usable_size(p);i<n;i++) h.add(static_cast<unsigned char*>(p)[i]);
    else h.add(p);
}
template<class S> uint64_t items(const S& s){ Hash h; for(auto& [k,v]:s) item(h,k,v); return h.v; }
// 本回合选招刚登记的先手时点节点：来源是在场这只能选的某一招，效果是那招的选招效果。
bool fresh(BattleContext& c,int s,State st,const ContinuousEffect& e){
    if(st!=State::BATTLE_FIRST_MOVE_RIGHT||e.source_id_<=0) return false;
    for(int k=0;k<5;k++){
        auto& h=visible::Preview::chosen(c,s,k);
        if(h.id==e.source_id_) for(auto& n:h.selection_effects_) if(n.effect.id==e.effect_.id) return true;
    }
    return false;
}
// selected=false 时不算这一回合选招刚登记的节点。
Parts state(BattleContext& c,bool selected){
    Parts out;
    auto put=[&](const std::string& n,uint64_t v){out.emplace_back(n,v);};
    for(int s:{0,1}) for(int i=0;i<6;i++){
        auto& p=c.seerRobot[s].elfPets[i]; const auto n=std::to_string(s)+std::to_string(i)+" ";
        put(n+"血",Hash().add(p.hp).v); 
        put(n+"面板",Hash().add(p.numericalBase.arr).add(p.numericalProperties.arr).add(p.elementalAttributes[0]).add(p.elementalAttributes[1]).add(p.is_locked).add(p.id).add(p.soulMark.id).add(p.speed_priority).v);
        { Hash h; for(auto& m:p.marks) h.add(m.id).add(m.count).text(m.name); put(n+"印记",h.v); }
        for(auto* b:{&p.shield_bank_,&p.hood_bank_}){ Hash h; for(int j=0;j<b->count();j++) h.add(*b->at_index(j)); put(n+"盾罩",h.v); }
        { Hash h; for(auto& k:p.skills) h.add(k.id).add(k.pp).add(k.power).add(k.priority).add(k.selection_effects_.size()); put(n+"招",h.v); }
        for(auto& [k,v]:p.soulmark_storage){Hash h;item(h,k,v);put(n+"魂印存 "+std::to_string(k),h.v);}
        for(auto& [k,v]:p.on_stage_storage){Hash h;item(h,k,v);put(n+"在场存 "+std::to_string(k),h.v);}
    }
    for(auto& [k,v]:c.plugin_storage){Hash h;item(h,k,v);put("全场存 "+std::to_string(k),h.v);}
    put("在场",Hash().add(c.on_stage).v); put("能力",Hash().add(c.ability_levels).v);
    put("异常",Hash().add(c.abnormal_status_end_round).v);
    put("回合失效号",Hash().add(c.round_effect_valid_id).v); put("切换失效号",Hash().add(c.watcher_valid_id).add(c.pipeline_valid_id).v);
    put("杂",Hash().add(c.skill_use_seq).add(c.crit_happened).add(c.ignore_pp).add(c.pp_reverse).add(c.cannot_act_round)
        .add(c.elf_element_view).add(c.pink_reduce_pct).add(c.heal_mod_pct).add(c.forced_expel_pending).add(c.deferred_switch_slot)
        .add(c.anomaly_rounds_frozen).add(c.prev_round_preemptive_right).add(c.effect_arg_faults.size())
        .add(c.hp_zero_converted).add(c.pet_death_notified).add(c.pp_retain_pet).add(c.prev_on_stage_slot).add(c.block_offstage_to_onstage)
        .add(c.anomaly_duration_cap).add(c.anomaly_resist_low_penalty).add(c.force_execute_on_pp0).add(c.last_damage_actor).add(c.event_center_.defeat_effects_suppressed)
        .add(c.trait_state_[0].copies.size()).add(c.trait_state_[0].suppressions.size()).add(c.trait_state_[1].copies.size()).add(c.trait_state_[1].suppressions.size())
        .add(c.anomaly_view_layers.size()).add(c.hp_consume_marks.size()).add(c.extra_spirits[0].size()).add(c.extra_spirits[1].size())
        .add(c.death_interceptors.size()).add(c.anomaly_conversion[0].size()).add(c.anomaly_conversion[1].size()).v);
    { Hash h; for(auto& v:c.attack_boost_grants){ h.add(v.size()); for(auto& g:v) h.add(g.remaining); } visible::Undo::each_line(c,[&](auto&,auto n){h.add(int(n));}); put("管线",h.v); }
    { Hash h; for(auto& r:c.pending_skill_replacement) h.add(r.active).add(r.source_owner).add(r.slot).add(r.party_slot); put("替招",h.v); }
    { Hash h; for(auto& t:c.rule_center_.entries()) h.add(t.source_owner).add(t.source_slot).add(t.source_effect_id).add(t.category).add(t.subtype)
        .add(t.remaining_counts).add(t.remaining_rounds).add(t.register_round).add(t.target).add(t.anomaly_mask); put("规则票",h.v); }
    { Hash h; h.add(c.event_center_.watchers().size()); for(auto& [k,w]:c.event_center_.watchers()) h.add(w.owner).add(w.type).add(w.source_effect_id).add(w.register_round).add(w.duration_rounds); put("监听",h.v); }
    put("事件",Hash().add(c.event_center_.pending_.size()).v);
    put("随机",Hash().add(c.rng_.state()).add(c.rng_.draw_count()).add(c.rng_.revision()).v);
    const char* names[]={"桶魂印","桶套装","桶技能","桶被动","桶更新"}; int b=0;
    for(auto* bucket:{&c.soul_mark_effects,&c.suit_effects,&c.skills_effects,&c.passive_effects,&c.updater_effects}){
        std::map<int,Hash> each;
        for(auto& [st,pair]:bucket->all()) for(int s:{0,1}) for(auto& [k,e]:pair[s]){
            if(e->isExpired(c.roundCount)||(!selected&&bucket==&c.skills_effects&&fresh(c,s,st,*e))) continue;
            auto& h=each[int(st)]; h.add(s).add(k).add(e->registered_round_).add(e->duration_rounds_).add(e->valid_id_).add(e->once_).add(e->effect_.id);
            for(int v:e->effect_.args.owned_int_args) h.add(v);
        }
        for(auto& [st,h]:each) put(std::string(names[b])+std::to_string(st),h.v);
        ++b;
    }
    return out;
}
std::vector<std::string> changed(const Parts& a,const Parts& b){
    std::map<std::string,uint64_t> x,y;
    int n=0; for(auto& [k,v]:a) x[k+"#"+std::to_string(k.find("盾罩")!=std::string::npos?n++%2:0)]=v;
    n=0; for(auto& [k,v]:b) y[k+"#"+std::to_string(k.find("盾罩")!=std::string::npos?n++%2:0)]=v;
    std::vector<std::string> out;
    for(auto& [k,v]:x) if(auto it=y.find(k);it==y.end()||it->second!=v) out.push_back(k);
    for(auto& [k,v]:y) if(!x.contains(k)) out.push_back(k);
    return out;
}
std::mutex lock;
// 每个先手时点节点实测：跑过几次、几次改了先制或必先、改了本回合工作区以外的什么。键＝"桶 编号"。
struct Node { int runs=0,first=0,touch=0,linked=0,choice=0; std::map<std::string,int> writes; };
std::map<std::string,Node> nodes;
std::atomic<bool> auditing=false;
thread_local bool quiet=false;
thread_local Parts before;
thread_local std::array<int,6> rank;
std::array<int,6> ranks(const BattleContext& c){ return {c.ws.preemptive_level[0],c.ws.preemptive_level[1],c.ws.guaranteed_first[0],c.ws.guaranteed_first[1],
    c.ws.priority_nullified[0],c.ws.priority_nullified[1]}; }
thread_local std::vector<std::string> traces[2]; // 空跑、真跑各节点改先制的经过
void note(int k,const std::string& name,const std::array<int,6>& a,const std::array<int,6>& b){
    if(a==b) return;
    std::string t=name; for(int x:a) t+=" "+std::to_string(x); t+=" →"; for(int x:b) t+=" "+std::to_string(x);
    traces[k].push_back(t);
}
// 每个回合开始节点改了什么、改成多少。只记它自己动过的：还原时拷回来的结构体空隙字节、内部地址都会变，整局比会把无关的也算上。
thread_local std::vector<std::pair<std::string,Parts>>* log=nullptr;
thread_local Parts start;
Parts digest(BattleContext& c){
    auto out=state(c,true); auto& w=c.ws; // 工作区只取会左右先制的
    out.emplace_back("先制",Hash().add(w.priority_nullified).add(w.preemptive_level).add(w.guaranteed_first).v);
    return out;
}
template<class C> void probe(C& c,int s,int b,int id,int touch,int after){
    if(log&&!after) start=digest(c);
    if(log&&after){
        auto now=digest(c); const auto kinds=changed(start,now); Parts own;
        for(auto& [k,v]:now) if(std::ranges::any_of(kinds,[&](auto& x){return x.substr(0,x.rfind('#'))==k;})) own.emplace_back(k,v);
        for(auto& x:kinds) own.emplace_back("动 "+x,0); // 删掉的键在 now 里没有
        log->emplace_back("r"+std::to_string(b-4)+" "+std::to_string(id),std::move(own));
    }
    if(!auditing||quiet) return;
    if(!after){ before=state(c,true); rank=ranks(c); return; }
    const auto kinds=changed(before,state(c,true));
    std::lock_guard g(lock);
    auto& n=nodes[(b<4?"P"+std::to_string(b):"R"+std::to_string(b-4))+" "+std::to_string(id)]; // 空跑的，只用来查掩码够不够
    note(0,std::to_string(b)+" "+std::to_string(id),rank,ranks(c));
    n.touch=touch; ++n.runs; n.first+=rank!=ranks(c);
    for(auto& k:kinds) ++n.writes[isdigit(k[0])?k.substr(3):k];
}
// 真跑时把每个节点的函数换成下面这个，量它写了什么、改没改先制。
thread_local std::map<const EffectArgs*,std::pair<EffectFn,std::string>> real;
thread_local State when; thread_local std::string prefix;
template<class F> void each(BattleContext* c,State st,const F& fn);
void wrap(BattleContext* c);
EffectResult tramp(BattleContext* c,const EffectArgs& a){
    const auto it=real.find(&a);
    if(it==real.end()) throw std::logic_error("回合开始时点的节点对不上");
    const auto [fn,name]=it->second;
    const auto was=state(*c,true); const auto rank0=ranks(*c);
    const auto out=fn(c,a);
    const auto kinds=changed(was,state(*c,true));
    std::lock_guard g(lock); note(1,name,rank0,ranks(*c)); auto& n=nodes[name];
    if(prefix.empty()&&std::ranges::any_of(kinds,[](auto& k){return k.find("随机")!=k.npos;})){ std::string t="掷随机 "+name; for(auto& k:kinds) t+=" "+k; traces[1].push_back(t); } ++n.runs; n.first+=rank0!=ranks(*c);
    for(auto& k:kinds) ++n.writes[isdigit(k[0])?k.substr(3):k];
    wrap(c); // 途中登记到同一时点的也要量
    return out;
}
template<class F> void each(BattleContext* c,State st,const F& fn){
    TimedBucket* all[]={&c->soul_mark_effects,&c->suit_effects,&c->skills_effects,&c->passive_effects};
    for(int b=0;b<4;b++) if(auto it=all[b]->all().find(st);it!=all[b]->all().end())
        for(int s:{0,1}) for(auto& [k,e]:it->second[s]) fn(b,const_cast<ContinuousEffect&>(*e));
}
EffectResult tramp(BattleContext* c,const EffectArgs& a);
void wrap(BattleContext* c){
    each(c,when,[&](int b,auto& e){ if(e.effect_.logic&&e.effect_.logic!=&tramp){ real[&e.effect_.args]={e.effect_.logic,prefix+std::to_string(b)+" "+std::to_string(e.effect_.id)}; e.effect_.logic=&tramp; } });
}
// 引擎真跑这个时点时逐个节点量。
template<class F> void measured(BattleContext* c,State st,const std::string& mark,const F& handle){
    real.clear(); when=st; prefix=mark;
    if(auditing) wrap(c);
    handle();
    if(auditing) each(c,st,[&](int,auto& e){ if(e.effect_.logic==&tramp) e.effect_.logic=real.at(&e.effect_.args).first; });
}
struct Early : BattleFsm {
    void run(BattleContext* c){
        measured(c,State::BATTLE_ROUND_START,"r",[&]{ handle_BattleRoundStart(c); });
        if(!auditing) return;
        // 同一个来源在两个时点都有节点：前一个判定、后一个加先制。
        const auto from=[](int b,int id){ return std::pair(b,visible::Preview::from(b,id)); };
        std::set<std::pair<int,int>> ids; each(c,State::BATTLE_FIRST_MOVE_RIGHT,[&](int b,auto& e){ ids.insert(from(b,e.effect_.id)); });
        std::lock_guard g(lock);
        for(auto& [a,v]:real) if(ids.contains(from(v.second[1]-'0',std::stoi(v.second.substr(3))))) ++nodes[v.second].linked;
    }
};
struct Record { unsigned seed; int round,side,slot,pet,skill,p1,g1,p2,g2,actual,actual_first; bool replaced; std::vector<std::string> diff; int why=0; };
std::vector<Record> records;
struct Plan { Parts at,own[2][5]; const visible::Observer* observer; const visible::Tables* tables; unsigned seed; int level[2][5],sure[2][5],full[2][5],certain[2][5],round=-1; }; // full、certain：不屏蔽 secret_first 时的预告
std::map<const BattleContext*,Plan> plans;
std::map<std::string,int> leaks; // 空跑以后没还原的东西，必须为空
struct Hook : BattleFsm {
    void run(BattleContext* c){
        Plan plan; bool have=false;
        { std::lock_guard g(lock); if(auto it=plans.find(c);it!=plans.end()){plan=it->second;have=true;} }
        int p[2][2]{},why[2]{}; Parts now; std::vector<std::string> dry[2]; traces[1].clear();
        if(have&&auditing){
            now=state(*c,false); std::erase_if(now,[](auto& x){return x.first=="事件";});
            visible::Preview v; v.real=true;
            visible::Preview::Guard guard(*c);
            v.clean=c->ws; std::fill_n(v.clean.guaranteed_first,2,0); // 与 battleFsm 一致：回合开始拿到的先制保留
            for(auto& r:v.clean.roundChoice) r[0]=r[1]=-1;
            visible::Misses none; v.collect(*c,*plan.tables,none);
            const auto choice=guard.ws; int foe[2][2]{{choice.roundChoice[0][0],choice.roundChoice[0][1]},{choice.roundChoice[1][0],choice.roundChoice[1][1]}};
            for(int s:{0,1}) if(foe[s][0]==1&&foe[s][1]>=0&&foe[s][1]<5){
                traces[0].clear();
                const auto r=v.play(*c,s,foe[s][1],[](int,int,int,int){return true;},foe[1-s]); dry[s]=traces[0];
                p[s][0]=r.first; p[s][1]=r.second;
                // 同一时刻、只少知道对手选了什么。
                auto& theirs=v.steps[1-s][2]; const auto all=theirs;
                std::erase_if(theirs,[&](auto& x){return fresh(*c,1-s,State::BATTLE_FIRST_MOVE_RIGHT,*x.effect);});
                const auto blind=v.play(*c,s,foe[s][1],[](int,int,int,int){return true;}); theirs=all;
                why[s]=int(blind!=r);
                const auto& seen=plan.observer->seen;
                const auto shy=v.play(*c,s,foe[s][1],[&](int owner,int b,int host,int id){return visible::Preview::known(*c,*plan.tables,seen,s,owner,b,host,id);},foe[1-s]);
                why[s]+=2*int(shy!=r);
            }
        }
        measured(c,State::BATTLE_FIRST_MOVE_RIGHT,"",[&]{ handle_BattleFirstMoveRight(c); });
        if(have&&auditing) for(int s:{0,1}) if(c->ws.roundChoice[s][0]==1&&c->ws.roundChoice[s][1]>=0&&c->ws.roundChoice[s][1]<5){
            const int k=c->ws.roundChoice[s][1];
            const auto& pet=c->seerRobot[s].elfPets[c->on_stage[s]];
            Record r{plan.seed,c->roundCount,s,k,pet.id,pet.skills[k].id,plan.level[s][k],plan.sure[s][k],p[s][0],p[s][1],
                c->ws.preemptive_level[s],c->ws.guaranteed_first[s],c->pending_skill_replacement[s].active,{}};
            if(plan.round==c->roundCount) { r.diff=changed(plan.own[s][k].empty()?plan.at:plan.own[s][k],now); r.why=why[s]; } else r.diff={"没有本回合的预告"};
            // 预告按规定不算要靠对手没公开的东西才知道的先制。只有把那几条加回去就等于引擎真值时，才归这一类。
            if((r.p1!=r.actual||r.g1!=r.actual_first)&&plan.full[s][k]==r.actual&&plan.certain[s][k]==r.actual_first) r.why|=8;
            if(r.diff.empty()&&(r.p1!=r.actual||r.g1!=r.actual_first)){
                const int o=1-s; r.diff.push_back("对手 "+std::to_string(c->seerRobot[o].elfPets[c->on_stage[o]].id)+" 选 "+std::to_string(c->ws.roundChoice[o][0])+" "+std::to_string(c->ws.roundChoice[o][1])
                    +" 失效 "+std::to_string(c->ws.priority_nullified[s])+" 束缚 "+std::to_string(add11::anomaly_effect(c,s,int(AbnormalStatusId::Bind)))); r.why|=4;
                for(auto& t:traces[1]) r.diff.push_back(t);
            }
            if(r.p2!=r.actual||r.g2!=r.actual_first){
                r.diff.push_back("空跑："); for(auto& t:dry[s]) r.diff.push_back(t); r.diff.push_back("真跑："); for(auto& t:traces[1]) r.diff.push_back(t);
                r.diff.push_back("束缚 "+std::to_string(add11::anomaly_effect(c,s,int(AbnormalStatusId::Bind)))+" 超频 "+std::to_string(add11::anomaly_effect(c,s,int(AbnormalStatusId::Overclock)))+" 失效 "+std::to_string(c->ws.priority_nullified[s]));
            }
            std::lock_guard g(lock); records.push_back(std::move(r));
        }
    }
};
// 收集
std::set<int> sources,moves,pets,guarded;
std::map<std::array<int,3>,int> origins;
std::map<std::string,int> unsettled,keys;
void take(int id,int kind,int detail,const BattleContext& c,const visible::Tables& t){
    if(id<=0) return;
    sources.insert(id);
    if(kind<0||!t.souls.contains(id)||!t.effects.contains(id)) return;
    bool soul=false,effect=false;
    for(auto& r:c.seerRobot) for(auto& p:r.elfPets){
        soul|=p.soulMark.id==id;
        for(auto& k:p.skills) for(auto& e:k.rawEffectRecords) effect|=e.effect_id==id;
    }
    auto& known=origins[{id,kind,detail}];
    if(soul!=effect) known|=soul?visible::SoulMade:visible::MoveMade;
    else ++unsettled[std::to_string(id)+" "+std::to_string(kind)+" "+std::to_string(detail)+(soul?" 两边都有":" 两边都没有")];
}
void collect(Game& g){
    auto& c=const_cast<BattleContext&>(g.ctx()); const auto& t=g.cat.tables;
    std::lock_guard guard(lock);
    for(int s:{0,1}) for(auto& p:c.seerRobot[s].elfPets){
        pets.insert(p.id);
        for(auto& k:p.skills) if(k.id>0) moves.insert(k.id);
        for(auto& m:p.marks) if(m.id>0) sources.insert(m.id);
        for(auto* b:{&p.shield_bank_,&p.hood_bank_}) for(int i=0;i<b->count();i++) if(int id=b->at_index(i)->source_id;id>0) sources.insert(id);
        for(auto& [k,v]:p.soulmark_storage) ++keys["soul "+std::to_string(k)+" "+v.type().name()+" "+std::to_string(p.id)];
        for(auto& [k,v]:p.on_stage_storage) ++keys["stage "+std::to_string(k)+" "+v.type().name()+" "+std::to_string(p.id)];
    }
    for(auto& [k,v]:c.plugin_storage) ++keys["world "+std::to_string(k)+" "+v.type().name()+" 0"];
    for(auto& u:g.used) for(auto& v:u) for(int id:v) moves.insert(id);
    for(auto& r:c.pending_skill_replacement) if(r.active&&r.slot<-1) moves.insert(-r.slot);
    for(auto& r:c.rule_center_.entries()){
        const bool made=visible::code(r.condition)||visible::code(r.anomaly_condition)||visible::code(r.anomaly_roll);
        take(r.source_effect_id,made?-1:int(r.category),visible::detail(r),c,t);
    }
    for(auto* bucket:{&c.skills_effects,&c.soul_mark_effects,&c.suit_effects,&c.passive_effects})
        for(auto& [st,pair]:bucket->all()) for(int s:{0,1}) for(auto& [k,e]:pair[s])
            take(e->getEffectId(),t.plugins->of(reinterpret_cast<const void*>(e->effect_.logic))?-1:1000+int(st),0,c,t);
    for(auto& [k,w]:c.event_center_.watchers())
        take(w.source_effect_id,w.fn&&t.plugins->of(visible::code(w.fn))?-1:2000+int(w.type),0,c,t);
    for(auto& [side,id]:g.observer.marked) guarded.insert(id);
}
}
extern "C" {
void lab_collect(Batch* b){
#pragma omp parallel for num_threads(b->threads)
    for(size_t i=0;i<b->games.size();i++) if(b->games[i]&&b->games[i]->ctx().currentState!=State::FINISHED) lab::collect(*b->games[i]);
}
void lab_audit(int on){ lab::auditing=on; }
// 每次观察后调用：记下此刻的局面和两席的预告，并把先手时点换成带前后检查的版本。
void lab_plan(Batch* b){
#pragma omp parallel for num_threads(b->threads)
    for(size_t i=0;i<b->games.size();i++) if(auto& g=b->games[i];g&&g->ctx().currentState==State::OPERATION_CHOOSE_SKILL_MEDICAMENT&&!g->second){
        auto& c=const_cast<BattleContext&>(g->ctx());
        int whole[20];
        // 再空跑一遍，前后局面必须一样。
        { struct Loose{ Loose(){lab::shallow=true;} ~Loose(){lab::shallow=false;} } loose; const auto was=lab::state(c,true); g->observer.preview.observe(c,g->cat.tables,g->observer.seen,g->observer.misses);
          { auto& v=g->observer.preview; const auto all=[&]{ std::vector<int> x(&v.level[0][0],&v.level[0][0]+10); x.insert(x.end(),&v.sure[0][0],&v.sure[0][0]+10); return x; }; const auto was=all(); // 只对登记过的节点逐招重跑，和全部逐招重跑，结果必须一样
            v.whole=true; v.observe(c,g->cat.tables,g->observer.seen,g->observer.misses); v.whole=false;
            if(was!=all()){ std::lock_guard guard(lab::lock); ++lab::leaks["少重跑先制不同"]; }
            static const auto bare=[&]{ auto t=g->cat.tables; t.secret={}; return t; }();
            v.observe(c,bare,g->observer.seen,g->observer.misses); std::ranges::copy(all(),whole);
            std::copy_n(was.begin(),10,&v.level[0][0]); std::copy_n(was.begin()+10,10,&v.sure[0][0]); } // 后面审计的仍是正式的那份
          const auto left=lab::changed(was,lab::state(c,true)); std::lock_guard guard(lab::lock); for(auto& k:left) ++lab::leaks[k]; }
        lab::Plan p;
        // 对照的是预告自己跑完回合开始时点之后的局面；待发事件引擎随后就发掉，不比。
        { auto& v=g->observer.preview; visible::Preview::Guard guard(c); visible::Misses none; c.currentState=State::BATTLE_FIRST_MOVE_RIGHT;
          v.prepare(c); const auto blank=c.ws; v.collect(c,g->cat.tables,none); lab::quiet=true;
          const auto open=[&](int s,int k){ c.ws=blank; v.begin(c,s,k,[](int,int,int,int){return true;}); auto at=lab::state(c,false);
            std::erase_if(at,[](auto& x){return x.first=="事件";}); if(v.early.dirty) v.early.restore(c); return at; };
          p.at=open(0,-1);
          for(int s:{0,1}) if(v.asks) for(int k=0;k<5;k++) p.own[s][k]=open(s,k);
          // 换一招选，哪个回合开始节点的结果跟着变。
          for(int s:{0,1}){
            std::vector<std::pair<std::string,lab::Parts>> logs[5];
            for(int k=0;k<5;k++){ lab::log=&logs[k]; open(s,k); } lab::log=nullptr;
            for(int k=1;k<5;k++) for(size_t i=0;i<std::min(logs[0].size(),logs[k].size());i++) if(logs[0][i]!=logs[k][i]){
              std::lock_guard g(lab::lock); ++lab::nodes[logs[k][i].first].choice; break; }
          }
          lab::quiet=false; } p.tables=&g->cat.tables; p.observer=&g->observer; p.seed=g->game_seed; p.round=c.roundCount;
        std::copy_n(&g->observer.preview.level[0][0],10,&p.level[0][0]); std::copy_n(&g->observer.preview.sure[0][0],10,&p.sure[0][0]);
        std::copy_n(whole,10,&p.full[0][0]); std::copy_n(whole+10,10,&p.certain[0][0]);
        c.m_fsm->stateHandlerMap[State::BATTLE_ROUND_START]=static_cast<BattleFsm::HandlerType>(&lab::Early::run);
        c.m_fsm->stateHandlerMap[State::BATTLE_FIRST_MOVE_RIGHT]=static_cast<BattleFsm::HandlerType>(&lab::Hook::run);
        std::lock_guard guard(lab::lock); lab::plans[&c]=std::move(p);
    }
}
const char* lab_dump(){
    static std::string text;
    json j;
    j["sources"]=lab::sources; j["moves"]=lab::moves; j["pets"]=lab::pets; j["guarded"]=lab::guarded;
    j["origins"]=json::array(); for(auto& [k,v]:lab::origins) if(v) j["origins"].push_back({k[0],k[1],k[2],v});
    j["unsettled"]=lab::unsettled; j["keys"]=lab::keys; 
    j["nodes"]=json::object(); for(auto& [k,n]:lab::nodes) j["nodes"][k]={{"runs",n.runs},{"first",n.first},{"touch",n.touch},{"linked",n.linked},{"choice",n.choice},{"writes",n.writes}};
    j["leaks"]=lab::leaks; j["records"]=json::array();
    for(auto& r:lab::records) j["records"].push_back({r.seed,r.round,r.side,r.slot,r.pet,r.skill,r.p1,r.g1,r.p2,r.g2,r.actual,r.actual_first,r.replaced,r.diff,r.why});
    text=j.dump(); lab::records.clear(); lab::plans.clear();
    return text.c_str();
}
}

// 隔离检查（isolate32.py）：一名玩家到此刻为止看得到的一切。两局这些全同，观察和掩码就必须全同。
namespace lab {
std::mutex ears; std::unordered_map<const void*,std::vector<int>> heardby;
bool hearing=false;
void heard(const void* g,const BattleEvent& e){
    if(!hearing) return;
    switch(e.type){ // 客户端会演出来的
    case EventType::EVENT_ENTER_STAGE: case EventType::EVENT_DEATH: case EventType::EVENT_BREAK: case EventType::EVENT_SKILL_USED:
    case EventType::EVENT_TAKE_DAMAGE: case EventType::EVENT_HEAL_RESTORED: case EventType::EVENT_STAT_CHANGED:
    case EventType::EVENT_ANOMALY_APPLIED: case EventType::EVENT_ANOMALY_EXPIRED: case EventType::EVENT_ANOMALY_RESISTED:
    case EventType::EVENT_ANOMALY_IMMUNED: case EventType::EVENT_SHIELD_BROKEN: case EventType::EVENT_VANISH: break;
    default: return;
    }
    std::lock_guard g_(ears);
    auto& v=heardby[g]; for(int x:{int(e.type),e.actor,e.target,e.amount,e.skill_id,e.level_after,e.stat_index}) v.push_back(x);
}
// 名目＋数值，方便说出第一处不同在哪。
std::vector<std::pair<std::string,std::vector<int>>> visible_to(const Game& g,int me){
    std::vector<std::pair<std::string,std::vector<int>>> out;
    const auto& c=g.ctx();
    { std::lock_guard l(ears); out.push_back({"事件",heardby[&g]}); }
    for(int s:{0,1}){
        const auto& p=c.seerRobot[s].elfPets[c.on_stage[s]];
        const std::string who=s==me?"己":"敌";
        const int top=std::max(1,p.numericalBase.arr[5]),d=std::max(1,std::gcd(p.hp,top));
        out.push_back({who+"在场",{p.id}}); out.push_back({who+"血比",{p.hp/d,top/d}});
        out.push_back({who+"属性",{p.elementalAttributes[0],p.elementalAttributes[1],c.elf_element_view_bound_slot[s]==c.on_stage[s]?c.elf_element_view[s][0]:-1,c.elf_element_view_bound_slot[s]==c.on_stage[s]?c.elf_element_view[s][1]:-1}});
        out.push_back({who+"盾罩",{p.shield_bank_.total(),p.hood_bank_.total()}});
        std::vector<int> v; for(int k=0;k<45;k++) v.push_back(std::max(0,c.abnormal_status_end_round[s][k]-c.roundCount));
        out.push_back({who+"异常余时",v});
        out.push_back({who+"能力",{std::begin(c.ability_levels[s]),std::end(c.ability_levels[s])}});
        v.clear(); for(auto& m:p.marks){ v.push_back(m.id); if(s==me||g.cat.tables.open(m.id)) v.push_back(m.count); for(unsigned char x:m.name) v.push_back(x); }
        out.push_back({who+"印记",v});
        out.push_back({who+"幕布",{tudie::curtain_color(c.plugin_storage,s)}});
        out.push_back({who+"存活",{c.seerRobot[s].allive()}});
    }
    out.push_back({"上回合先手方",{int(c.ws.preemptive_right)}});
    std::vector<int> v;
    for(const auto& p:c.seerRobot[me].elfPets){
        v.push_back(p.id); v.push_back(p.hp); v.insert(v.end(),std::begin(p.numericalBase.arr),std::end(p.numericalBase.arr));
        v.insert(v.end(),std::begin(p.numericalProperties.arr),std::end(p.numericalProperties.arr));
        for(auto& k:p.skills) for(int x:{k.id,k.pp,k.power,k.priority}) v.push_back(x);
        for(auto* b:{&p.shield_bank_,&p.hood_bank_}) for(int i=0;i<b->count();i++){ auto* x=b->at_index(i); v.push_back(x->quantity); v.push_back(x->duration); }
    }
    out.push_back({"己方全队面板",v});
    v.clear(); for(auto [k,n]:c.seerRobot[me].medicines) v.push_back(n);
    out.push_back({"己方药",v});
    return out;
}
}
extern "C" {
void lab_hear(int on){ lab::hearing=on; std::lock_guard g(lab::ears); lab::heardby.clear(); }
// 前一半和后一半两两对照，同=0；不同给出第一处名目的序号＋1，名目见 lab_part。
void lab_pair(Batch* b,int me,int* out){
    const int n=int(b->games.size())/2;
#pragma omp parallel for num_threads(b->threads)
    for(int i=0;i<n;i++){
        const auto x=lab::visible_to(*b->games[i],me),y=lab::visible_to(*b->games[i+n],me);
        out[i]=0; for(size_t k=0;k<x.size()&&!out[i];k++) if(x[k]!=y[k]) out[i]=int(k)+1;
    }
}
const char* lab_part(Batch* b,int k){ static std::string t; t=lab::visible_to(*b->games[0],0).at(k-1).first; return t.c_str(); }
// 说明一处差异用：这一局此刻的票、回合类节点、监听、存的数。
const char* lab_look(Batch* b,int i){
    static std::string text; const auto& c=b->games[i]->ctx(); json j;
    for(auto& t:c.rule_center_.entries()) if(!c.rule_center_.is_expired(t,c.roundCount))
        j["票"].push_back({t.source_effect_id,t.target,int(t.category),t.subtype,t.remaining_rounds,t.remaining_counts,t.source_owner,t.source_slot,t.register_round,int(t.soul)});
    for(auto* q:{&c.skills_effects,&c.soul_mark_effects,&c.suit_effects,&c.passive_effects})
        for(auto& [st,group]:q->all()) for(int s:{0,1}) for(auto& [k,e]:group[s]) if(visible::live(c,s,*e,false))
            j["节点"].push_back({s,e->getEffectId(),int(st),e->duration_rounds_,e->registered_round_,e->soul_host_slot_});
    for(auto& [k,w]:c.event_center_.watchers()) if(w.duration_rounds>0)
        j["监听"].push_back({w.owner,w.source_effect_id,int(w.type),w.register_round,w.duration_rounds,int(w.once)});
    auto put=[&](const std::string& name,const auto& s){ for(auto& [k,v]:s) if(auto n=std::any_cast<int>(&v);n&&*n) j[name][std::to_string(k)]=*n; };
    put("全场",c.plugin_storage);
    for(int s:{0,1}){ auto& p=c.seerRobot[s].elfPets[c.on_stage[s]]; put("魂"+std::to_string(s),p.soulmark_storage); put("场"+std::to_string(s),p.on_stage_storage); }
    for(int s:{0,1}){ auto& p=c.seerRobot[s].elfPets[c.on_stage[s]]; j["盾罩"].push_back({p.shield_bank_.total(),p.hood_bank_.total()}); }
    for(int s:{0,1}){ auto& p=c.seerRobot[s].elfPets[c.on_stage[s]]; auto& v=j["在场"]; v.push_back({p.soulMark.id}); for(auto& h:p.skills) v.back().push_back(h.id); }
    j["回合"]=c.roundCount; for(int s:{0,1}) for(auto& p:c.seerRobot[s].elfPets) j["队"+std::to_string(s)].push_back(p.id);
    text=j.dump(); return text.c_str();
}
}
