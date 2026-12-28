#pragma once
#include <bit>
#include <algorithm>
#include <cstring>
#include <deque>
#include <link.h>
#include <add14_totem.h>
#include <curse_stack.h>
#include <map>
#include <optional>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <effects/display_registry.h>
#include <effects/effect.h>
#include <effects/add11_anomaly.h>
#include <effects/add18_round_start.h>
#include <entities/soul_mark_manager.h>
#include <entities/suit_manager.h>
#include <primitives/add02_skill_heal.h>
#include <tianqi_dijun_runtime.h>

// 数字使用原始单位；在网络内统一缩放。保持来源的两个 16 位字，避免 float32 舍入。
namespace visible {
constexpr int clock_col=1488, action=clock_col+90, known=action+50,
              total=known+6*55, rows=total+2, width=14;
enum Kind { Window=1, Immunity, Seal, Marked, Layers, Shielded, Charges, Rule, Cover, Moved };
using Row=std::array<int,width>;
using List=std::vector<Row>;
using Storage=std::map<int,std::any>;
inline int number(const Storage& store,int key){
    auto it=store.find(key);
    if(it!=store.end()) if(auto v=std::any_cast<int>(&it->second)) return *v;
    return 0;
}
inline Row make(int kind,int owner,int source,int turns,int count,int subtype=0){
    source=std::max(0,source);
    return {kind,owner,source&65535,owner,turns,count,subtype,0,0,0,0,0,source>>16,0};
}
// 层数未知：对手只知道有这个印记。数值取决于未公开的后备、配招或 PP。
constexpr int slotted=512; // 观察器内部用：额外值里还带着对手槽位，写出前必须换掉
constexpr int veil=256;
inline Row veiled(Row r){ r[4]=r[5]=r[6]=0; r[13]|=veil; return r; }

// 编号集合。每帧要查上百次：小编号一位一个；构建是 -O1，查询要写明内联。
struct Ids {
    std::array<unsigned long long,1024> low{};
    std::unordered_set<int> high;
    void insert(int id){ if(id>=0&&id<65536) low[id>>6]|=1ull<<(id&63); else high.insert(id); }
    [[gnu::always_inline]] bool contains(int id) const { return id>=0&&id<65536?low[id>>6]>>(id&63)&1:high.contains(id); }
    void fill(const nlohmann::json& list){ for(int id:list) insert(id); }
};

// 对局里冒出的词表外编号：落到专门的未知行，累计次数和第一次的出处，由训练日志报警。
struct Misses {
    std::map<std::string,std::pair<int,std::string>> seen;
    [[gnu::cold,gnu::noinline]] void add(const std::string& what,const std::string& where){
        ++seen.try_emplace(what,0,where).first->second.first;
    }
};
// 登记它的代码在哪个插件里。魂印和招式效果各有自己的编号表，同一个号可以是两样东西。
enum Origin { Unsure=0, SoulMade=1, MoveMade=2 };
struct Plugins {
    struct Range { const char* name; int origin; uintptr_t first=0,last=0; };
    Range list[2]={{"soul_lib/",SoulMade},{"moves_lib/",MoveMade}};
    Plugins(){
        dl_iterate_phdr([](dl_phdr_info* info,size_t,void* self){
            for(auto& r:static_cast<Plugins*>(self)->list) if(std::strstr(info->dlpi_name,r.name))
                for(int i=0;i<info->dlpi_phnum;i++) if(const auto& h=info->dlpi_phdr[i];h.p_type==PT_LOAD){
                    const uintptr_t at=info->dlpi_addr+h.p_vaddr;
                    r.first=r.first?std::min(r.first,at):at; r.last=std::max(r.last,at+h.p_memsz);
                }
            return 0;
        },this);
        for(const auto& r:list) if(!r.last) throw std::runtime_error(std::string("没找到已加载的插件 ")+r.name);
    }
    int of(const void* p) const {
        for(const auto& r:list) if(uintptr_t(p)-r.first<r.last-r.first) return r.origin;
        return Unsure;
    }
};
// 引擎存的计数，一条数据一行：存在哪、怎么解、谁看得到。见 public21.json 的 states。
struct State21 {
    enum Store { Soul, Stage, World, View } store;
    // Count 层数；Until 到期回合（不含）；Last 最后有效的回合；Bits 位图；Holder 在哪一方；Flat 形态，负数是没有；Value 形态，0 和负数也有意思；
    // Foe 指着对方哪只的哪一招（1＋槽位×5＋招），写给己方时把槽位换成亮相的次序
    enum Decode { Count, Until, Last, Bits, Holder, Flat, Value, Totem, Spent, Foe } decode;
    int id,side,slot,host,mask; bool self,other,layers,hosts,team;
    // 仅预解码固定的表项。宿主是否已出场、回执和生效时点仍在每次观察中判断。
    enum Gate : unsigned char { Normal, Star, Qi, Tree, Reserve, Link } gate=Normal;
    bool published=false;
    explicit State21(const nlohmann::json& v){
        static const std::map<std::string,Store> stores={{"soul",Soul},{"stage",Stage},{"world",World},{"view",View}};
        static const std::map<std::string,Decode> decodes={{"count",Count},{"spent",Spent},{"until",Until},{"last",Last},{"bits",Bits},
            {"holder",Holder},{"flat",Flat},{"value",Value},{"totem",Totem},{"foe",Foe}};
        id=v.at("id"); store=stores.at(v.at("store")); decode=decodes.at(v.value("decode","count"));
        side=v.value("side",0); slot=v.value("slot",0); host=v.value("host",0);
        mask=v.value("mask",-1); team=v.value("team",false); // team：队伍的账，引擎记在首位精灵身上
        const auto who=v.at("own").get<std::string>(); // 己方是否看得到：坐在这只精灵上的一方、施加它的另一方、都看得到
        if(who!="self"&&who!="other"&&who!="both"&&who!="hosts") throw std::runtime_error("states 的 own 写错："+who);
        hosts=who=="hosts"; // 双方共用的一份账，队里有宿主的一方看得到
        if(hosts!=(store==World&&!side)||(hosts&&!host)) throw std::runtime_error("全场共用的 states 要写 own=hosts 和 host");
        self=who!="other"; other=who!="self";
        const auto foe=v.at("foe").get<std::string>(); // none=对手看不到；layers=按 layers 表的口径
        if(foe!="none"&&foe!="layers") throw std::runtime_error("states 的 foe 只能是 none 或 layers");
        layers=foe=="layers";
        switch(id){
            case 223401: case 223402: gate=Star; break;
            case 25770100: gate=Qi; break;
            case 21901100: gate=Tree; break;
            case 255200: case 255213: case 255214: gate=Reserve; break;
            case 990219701: gate=Link; break;
        }
    }
};

// schema21.tables() 传来的公开口径和词表。新精灵只改数据，不改这里。
struct Tables {
    std::map<std::string,int> names;
    Ids souls,effects,felt,masked,pets,moves;
    std::map<int,int> decided; // 读代码定下来的归属：另一边从不登记任何票
    std::map<std::array<int,3>,int> origins; // 同号规则票的归属，collect32 实跑收来
    std::vector<State21> states;
    // 编号保留完整位宽；最多 300 个表项、四种存储、两席六槽。
    struct Place { int key; unsigned state:16,store:8,side:1,slot:7; };
    std::array<Place,4096> places{};
    int unknown,unknown_move,unknown_pet,moved;
    std::optional<Plugins> plugins;
    static unsigned spot(int key,int store){ return (unsigned(key)*2654435761u>>20)+unsigned(store); }
    void put(int key,int store,int state,int side,int slot){
        for(unsigned i=spot(key,store);;++i){
            auto& p=places[i&4095];
            if(p.key==key&&p.store==store+1) throw std::runtime_error("states 里键 "+std::to_string(key)+" 重复");
            if(!p.store){
                p.key=key; p.store=store+1; p.state=state; p.side=side; p.slot=slot;
                return;
            }
        }
    }
    [[gnu::always_inline]] const Place* place(int key,int store) const {
        for(unsigned i=spot(key,store);;++i){
            const auto& p=places[i&4095];
            if(!p.store) return nullptr;
            if(p.key==key&&p.store==store+1) return &p;
        }
    }
    enum { Skip=256, Unmeasured=257 }; // Skip：实测与先制无关，又没必要或没办法空跑
    std::unordered_map<int,int> touches[4],starts[4]; // 先手时点、回合开始时点的节点会动什么，preview32 实测
    [[gnu::always_inline]] int touch(int bucket,int id) const {
        if(!id) return 0; // 基础先制，引擎自带
        const auto it=touches[bucket].find(id);
        return it==touches[bucket].end()?Unmeasured:it->second;
    }
    int start(int bucket,int id) const {
        const auto it=starts[bucket].find(id);
        return it==starts[bucket].end()?Unmeasured:it->second;
    }
    std::map<int,std::vector<int>> first;
    Ids sources,shown,secret,guarded,carried; // shown=层数公开的印记；secret=先手时点会读对方未公开信息的节点
    std::vector<std::pair<int,int>> felt_by; // 先手节点和它借以生效的印记：印记挂在自己在场精灵身上就感觉得到，宿主没露面也算
    std::vector<std::pair<int,int>> hidden; // 不公开的印记和它的宿主，一个宿主一条
    explicit Tables(const nlohmann::json& j){
        names=j.at("mark_names").get<std::map<std::string,int>>();
        sources.fill(j.at("sources"));
        const auto& open=j.at("public");
        for(const auto& v:open.at("layers")){
            const auto hosts=v.value("hosts",std::vector<int>{});
            if(v.at("open").get<bool>()) shown.insert(v.at("id"));
            else for(int host:hosts) hidden.emplace_back(v.at("id"),host);
        }
        for(const auto& v:open.at("first")) first[v.at("id")]=v.at("hosts").get<std::vector<int>>();
        for(const auto& v:open.at("secret_first")) secret.insert(v.at("node"));
        for(const auto& v:open.at("first_felt")) felt_by.emplace_back(v.at("node"),v.at("mark"));
        guarded.fill(j.at("guarded")); carried.fill(j.at("carried")); // carried：名单里的招带的全部效果
        felt.fill(open.at("felt")); masked.fill(open.at("masked"));
        pets.fill(j.at("pets")); moves.fill(j.at("moves")); moves.insert(0);
        for(const auto& v:j.at("first")) touches[v.at(0).get<int>()][v.at(1)]=v.at(2);
        for(const auto& v:j.at("start")) starts[v.at(0).get<int>()][v.at(1)]=v.at(2);
        for(const auto& v:j.at("origins")) origins[{v.at(0),v.at(1),v.at(2)}]=v.at(3);
        for(const auto& v:open.at("made_by")){
            const int from=v.at("by")=="soul"?SoulMade:MoveMade;
            if(v.contains("kind")) origins[{v.at("id"),v.at("kind"),v.at("detail")}]=from;
            else decided[v.at("id")]=from;
        }
        const auto& u=j.at("unknown");
        unknown=u.at("source"); unknown_move=u.at("move"); unknown_pet=u.at("pet"); moved=u.at("moved");
        for(const auto& v:open.at("states")){
            auto& state=states.emplace_back(v);
            state.published=state.layers && shown.contains(state.id);
            const int n=int(states.size())-1;
            for(int s=0;s<(state.side?2:1);s++) for(int i=0;i<(state.slot?6:1);i++)
                put(state.id+s*state.side+i*state.slot,state.store,n,s,i);
        }
        if(states.size()>300) throw std::runtime_error("states 太多，places 要放大");
        plugins.emplace();
        for(int id:SoulMarkManager::getInstance().registered_soulmark_ids()) need(id,"引擎登记的魂印"),souls.insert(id);
        for(int id:EffectFactory::getInstance().registered_effect_ids()) need(id,"引擎登记的技能效果"),effects.insert(id);
        for(int id:SuitManager::getInstance().registered_suit_ids()) need(id,"引擎登记的套装");
    }
    [[gnu::always_inline]] bool has(int id) const { return sources.contains(id); }
    void need(int id,const std::string& where) const {
        if(id&&!has(id)) throw std::runtime_error("来源编号 "+std::to_string(id)+" 不在词表里，出处："+where);
    }
    [[gnu::always_inline]] bool open(int id) const { return shown.contains(id); }
    // 印记有编号用编号；引擎没给编号、或几种印记共用一个编号（致命印记一到五）时按名字认。
    int named(const std::string& name,int id,Misses& misses) const {
        auto it=names.find(name);
        if(it!=names.end()) return it->second;
        if(id>0) return id;
        misses.add("印记 "+name,"精灵身上的无编号印记，补进 schema21.NAMES");
        return unknown;
    }
    int pet(int id,Misses& misses,int round) const {
        if(pets.contains(id)) return id;
        misses.add("精灵 "+std::to_string(id),"第 "+std::to_string(round)+" 回合在场或在队");
        return unknown_pet;
    }
    int move(int id,Misses& misses,int pet,int round) const {
        if(moves.contains(id)) return id;
        misses.add("招式 "+std::to_string(id),"精灵 "+std::to_string(pet)+"，第 "+std::to_string(round)+" 回合");
        return unknown_move;
    }
    // 一个号只在一张表里时不用查；两张表都有时先看代码在哪个插件，再看实跑收来的归属。
    int origin(int id,const void* code,int kind,int detail,Misses& misses) const {
        const bool soul=souls.contains(id),effect=effects.contains(id);
        if(soul!=effect) return soul?SoulMade:MoveMade;
        if(!soul) return SoulMade|MoveMade;
        if(code) if(const int o=plugins->of(code)) return o;
        if(const auto v=decided.find(id);v!=decided.end()) return v->second;
        const auto it=origins.find({id,kind,detail});
        if(it!=origins.end()) return it->second;
        misses.add("归属 "+std::to_string(id)+" "+std::to_string(kind)+" "+std::to_string(detail),
            "同号的魂印和招式效果都可能登记它，collect32 没收到过；先按未公开处理");
        return Unsure;
    }
};

template<class Fn> const void* code(const Fn& f){ return f?static_cast<const void*>(&f.target_type()):nullptr; }

// 规则票的票面特征，和类别一起认归属。
inline int detail(const RuleTicket& t){
    return t.subtype+100*int(t.soul)+200*int(t.scope==EffectScope::TEAM)+400*int(t.remaining_counts>0)+800*int(t.remaining_rounds>0);
}

inline bool live(const BattleContext& c,int side,const ContinuousEffect& e,bool started=true){
    return e.isRoundEffect()&&!e.isActionOneShot()&&(!started||e.getRegisteredRound()<=c.roundCount)&&
        !e.isExpired(c.roundCount)&&(e.scope_==EffectScope::TEAM||e.valid_id_==c.round_effect_valid_id[side])&&
        (e.soul_host_slot_<0||e.soul_host_slot_==c.on_stage[side]);
}

#ifndef PREVIEW_PROBE
#define PREVIEW_PROBE(...)
#endif
// 空跑要借用引擎的私有容器再放回去。显式实例化可以点名私有成员，引擎不用改。
template<class Tag,auto Member> struct Reach { friend auto reach(Tag){ return Member; } };
#define REACH(Tag,Class,Member) struct Tag{ friend auto reach(Tag); }; template struct Reach<Tag,&Class::Member>
REACH(RuleList,RuleCenter,all_); REACH(RuleNext,RuleCenter,next_source_id_); REACH(RuleCount,RuleCenter,round_count_);
REACH(WatchList,EventCenter,watchers_); REACH(WatchType,EventCenter,by_type_); REACH(WatchNext,EventCenter,next_id_);
REACH(EventQueue,EventCenter,pending_); REACH(Dice,BattleContext,rng_); REACH(RoundCount,TimedBucket,active_round_count_);
REACH(RedList,DamagePipeline,buckets_); REACH(PinkList,PinkDamagePipeline,buckets_);
REACH(EventCount,EventCenter,emitted_); REACH(EventSource,EventCenter,last_source_); REACH(EventSink,EventCenter,sink_);
#undef REACH

inline auto lists(BattleContext& c){ // 双方零散登记，平时几乎都空
    return std::tie(c.trait_state_[0],c.trait_state_[1],c.attack_boost_grants[0],c.attack_boost_grants[1],c.hp_consume_marks,
        c.anomaly_view_layers,c.extra_spirits[0],c.extra_spirits[1],c.death_interceptors,c.anomaly_conversion,c.prev_on_stage_elem[0],c.prev_on_stage_elem[1]);
}
template<class T> struct Kept; template<class... T> struct Kept<std::tuple<T&...>>{ using type=std::tuple<T...>; };
// 先手时点的节点除了先制，有的还会记次数、发规则票、挂监听。空跑后都要还原。
// 每个节点会动哪几样由 preview32 实测，见 ids.json 的 first；没量过的不跑，记进词表外报警。
struct Undo {
    enum { World=1, Stage=2, Soul=4, Rules=8, Listen=16, Bucket=32, Body=64, Choice=128 };
    using Items=std::vector<std::pair<int,std::any>>;
    Items world,stage[2],soul[12];
    std::vector<RuleTicket> rules; int next=0; std::array<int,2> count{};
    // 双方十二只的体力、面板、印记、盾罩、招式 PP（回合开始节点会动后备，如 2175 让阵亡的后备消逝），
    // 双方异常、能力等级和零散登记，随机流和待发事件。
    struct Pet {
        std::array<int,6> base,now; std::array<int,2> element; bool locked; int speed;
        std::vector<Mark> marks; std::optional<ShieldBank> shield,hood; std::array<std::array<int,3>,5> skills;
    } pet[12];
    template<class C> static auto loose(C& c){ // 直接整块存取的数组
        return std::tie(c.ability_levels,c.abnormal_status_end_round,c.anomaly_duration_cap,c.anomaly_resist_low_penalty,c.skill_use_seq,
            c.crit_happened,c.force_execute_on_pp0,c.ignore_pp,c.pp_reverse,c.cannot_act_round,c.elf_element_view,c.elf_element_view_bound_slot,
            c.pink_reduce_pct,c.heal_mod_pct,c.anomaly_rounds_frozen,c.last_damage_actor,c.forced_expel_pending,c.deferred_switch_slot,
            c.hp_zero_converted,c.pet_death_notified,c.pp_retain_pet,c.last_landed_hit,c.pending_skill_replacement,c.prev_on_stage_slot,c.block_offstage_to_onstage,
            c.event_center_.defeat_effects_suppressed,c.effect_arg_faulted);
    }
    Kept<decltype(lists(std::declval<BattleContext&>()))>::type listed;
    // 伤害管线只会在末尾添登记（顺手清掉换人作废的）：记下每格还有效的条数，还原时把多出来的弹掉。
    template<class F> static void each_line(BattleContext& c,const F& f){
        const auto all=[&](auto& lines){ for(auto& phase:lines) for(int s:{0,1}) f(phase[s],std::ranges::count_if(phase[s],[&](const auto& e){return e.team||e.valid_id==c.pipeline_valid_id[s];})); };
        all(c.damage_pipeline_.*reach(RedList{})); all(c.pink_damage_pipeline_.*reach(PinkList{}));
    }
    std::vector<int> lines;
    std::vector<std::byte> block;
    alignas(SbsRng) std::byte dice[sizeof(SbsRng)];
    std::deque<BattleEvent> events;
    template<class F> static void each_block(BattleContext& c,const F& f){ std::apply([&](auto&... v){ ([&]{ static_assert(std::is_trivially_copyable_v<std::remove_cvref_t<decltype(v)>>); f(reinterpret_cast<std::byte*>(&v),sizeof v); }(),...); },loose(c)); }
    void keep_body(BattleContext& c){
        for(int i=0;i<12;i++){
            auto& p=c.seerRobot[i/6].elfPets[i%6]; auto& v=pet[i];
            std::copy_n(p.numericalBase.arr,6,v.base.begin()); std::copy_n(p.numericalProperties.arr,6,v.now.begin());
            v.element=p.elementalAttributes; v.locked=p.is_locked; v.speed=p.speed_priority; v.marks=p.marks; v.shield=p.shield_bank_; v.hood=p.hood_bank_;
            for(int k=0;k<5;k++) v.skills[k]={p.skills[k].pp,p.skills[k].power,p.skills[k].priority};
        }
        lines.clear(); each_line(c,[&](auto&,auto n){ lines.push_back(int(n)); });
        listed=lists(c); block.clear(); each_block(c,[&](std::byte* v,size_t n){ block.insert(block.end(),v,v+n); });
        std::memcpy(dice,static_cast<const void*>(&(c.*reach(Dice{}))),sizeof dice);
        events=c.event_center_.*reach(EventQueue{});
    }
    void put_body(BattleContext& c){
        for(int i=0;i<12;i++){
            auto& p=c.seerRobot[i/6].elfPets[i%6]; auto& v=pet[i];
            std::copy_n(v.base.begin(),6,p.numericalBase.arr); std::copy_n(v.now.begin(),6,p.numericalProperties.arr);
            p.elementalAttributes=v.element; p.is_locked=v.locked; p.speed_priority=v.speed; p.marks=v.marks; p.shield_bank_=*v.shield; p.hood_bank_=*v.hood;
            for(int k=0;k<5;k++){ p.skills[k].pp=v.skills[k][0]; p.skills[k].power=v.skills[k][1]; p.skills[k].priority=v.skills[k][2]; }
        }
        size_t at=0; each_line(c,[&](auto& v,auto n){ for(int more=int(n)-lines[at++];more>0;--more) v.pop_back(); });
        lists(c)=listed; const std::byte* from=block.data(); each_block(c,[&](std::byte* v,size_t n){ std::memcpy(v,from,n); from+=n; });
        std::memcpy(static_cast<void*>(&(c.*reach(Dice{}))),dice,sizeof dice);
        c.event_center_.*reach(EventQueue{})=events;
    }
    int saved=0,dirty=0;
    static void put_back(Storage& now,const Items& old){
        const auto same=[](const std::any& a,const std::any& b){
            if(auto x=std::any_cast<int>(&a)) if(auto y=std::any_cast<int>(&b)) return *x==*y;
            if(auto x=std::any_cast<bool>(&a)) if(auto y=std::any_cast<bool>(&b)) return *x==*y;
            return false;
        };
        auto it=now.begin();
        for(const auto& [key,value]:old){
            while(it!=now.end()&&it->first<key) it=now.erase(it);
            if(it==now.end()||it->first!=key) it=now.emplace_hint(it,key,value);
            else if(!same(it->second,value)) it->second=value;
            ++it;
        }
        now.erase(it,now.end());
    }
    // 一次观察里头一回要动时才存。
    void before(BattleContext& c,int what){
        what&=World|Stage|Soul|Rules|Body;
        dirty|=what;
        const int fresh=what&~saved; saved|=what;
        if(!fresh) return;
        if(fresh&Body) keep_body(c);
        if(fresh&World) world.assign(c.plugin_storage.begin(),c.plugin_storage.end());
        for(int s:{0,1}){
            auto& pets=c.seerRobot[s].elfPets;
            if(fresh&Stage){ auto& v=pets[c.on_stage[s]].on_stage_storage; stage[s].assign(v.begin(),v.end()); }
            if(fresh&Soul) for(int i=0;i<6;i++) soul[6*s+i].assign(pets[i].soulmark_storage.begin(),pets[i].soulmark_storage.end());
        }
        if(fresh&Rules){
            auto& r=c.rule_center_;
            rules=r.*reach(RuleList{}); next=r.*reach(RuleNext{}); std::copy_n(r.*reach(RuleCount{}),2,count.begin());
        }
    }
    void restore(BattleContext& c){
        if(dirty&World) put_back(c.plugin_storage,world);
        for(int s:{0,1}){
            auto& pets=c.seerRobot[s].elfPets;
            if(dirty&Stage) put_back(pets[c.on_stage[s]].on_stage_storage,stage[s]);
            if(dirty&Soul) for(int i=0;i<6;i++) put_back(pets[i].soulmark_storage,soul[6*s+i]);
        }
        if(dirty&Rules){
            auto& r=c.rule_center_;
            r.*reach(RuleList{})=rules; r.*reach(RuleNext{})=next; std::copy_n(count.begin(),2,r.*reach(RuleCount{}));
        }
        if(dirty&Body) put_body(c);
        dirty=0;
    }
    // 会登记新节点或监听的，运行时把真的容器换成空的，跑完换回。
    struct Shelter {
        BattleContext& c; const int what;
        std::array<TimedBucket,5> buckets;
        std::remove_cvref_t<decltype(std::declval<EventCenter&>().*reach(WatchList{}))> watchers;
        std::remove_cvref_t<decltype(std::declval<EventCenter&>().*reach(WatchType{}))> types;
        int next=0;
        std::array<TimedBucket*,5> real() const { return {&c.soul_mark_effects,&c.suit_effects,&c.skills_effects,&c.passive_effects,&c.updater_effects}; }
        void swap(){
            if(what&Bucket) for(int i=0;i<5;i++) std::swap(*real()[i],buckets[i]);
            if(what&Listen){ auto& e=c.event_center_; watchers.swap(e.*reach(WatchList{})); types.swap(e.*reach(WatchType{})); std::swap(next,e.*reach(WatchNext{})); }
        }
        Shelter(BattleContext& c,int what):c(c),what(what){
            next=c.event_center_.*reach(WatchNext{});
            for(int i=0;i<5;i++) std::copy_n((*real()[i]).*reach(RoundCount{}),2,buckets[i].*reach(RoundCount{})); // 有没有回合类效果可消，要照实答
            swap();
        }
        ~Shelter(){ swap(); }
    };
};

// 先制预告：把当前局面送进引擎自己的先手时点空跑一遍，再原样还原，不另写公式。
// 含义：如果到比较先手之前局面不变，这一招的先制（level）和必先等级（sure）是多少。
struct Preview {
    static constexpr unsigned seed=1;
    int level[2][5]{},sure[2][5]{};
    struct Step { ContinuousEffect* effect; int host,touch; uint64_t key; int age=0; };
    std::vector<Step> steps[2][4],opening[2][4]; // [哪一方][魂印、套装、技能、被动]，与引擎执行次序相同；opening=回合开始时点
    struct Pick { uint64_t key; Effect* effect; };
    std::vector<Pick> picks;
    Undo undo,early;
    // 空跑途中才登记的先手节点，和途中被消过回合的一方。opened 是回合开始时点留下的，now 是这一招的。
    struct Late {
        std::vector<Step> at[2][4]; std::vector<std::unique_ptr<ContinuousEffect>> held; bool broken[2]{};
        void clear(){ for(auto& s:at) for(auto& b:s) b.clear(); held.clear(); broken[0]=broken[1]=false; }
    } opened,now;
    std::vector<Step> merged;
    bool asks=false; // 有回合开始节点要看选了哪招（自己的看自己，对方的也会看我）
    bool real=false; // 只给检查用：选招已登记、随机流照真的走
    bool whole=false; // 只给检查用：回合开始时点每招都重跑
    const Tables* tables=nullptr;
    Misses* misses=nullptr;
    BattleWorkspace clean;
    struct Guard {
        BattleContext& c; BattleWorkspace ws; State state; int slots[2],round;
        explicit Guard(BattleContext& c):c(c),ws(c.ws),state(c.currentState),slots{c.active_soul_slot[0],c.active_soul_slot[1]},round(c.roundCount){}
        ~Guard(){ c.ws=ws; c.currentState=state; c.roundCount=round; for(int s:{0,1}) c.active_soul_slot[s]=slots[s]; }
    };
    // 与引擎回合开始时的重置和同步相同，只写 ws。
    static void prepare(BattleContext& c){
        c.ws.reset();
        for(int s:{0,1}){
            const auto& pet=c.seerRobot[s].elfPets[c.on_stage[s]];
            c.ws.battle_attrs[s]=pet.numericalProperties;
            std::copy(std::begin(c.ability_levels[s]),std::end(c.ability_levels[s]),std::begin(c.ws.view_levels[s]));
            const int* view=c.elf_element_view_bound_slot[s]==c.on_stage[s]?c.elf_element_view[s]:std::data(pet.elementalAttributes);
            std::copy(view,view+2,std::begin(c.ws.view_elementalAttributes[s]));
            c.ws.cached_speed[s]=pet.numericalProperties[NumericalPropertyIndex::SPEED];
            c.sync_damage_resist_view(s);
            c.ws.roundChoice[s][0]=c.ws.roundChoice[s][1]=-1;
        }
    }
    // 选招时引擎给哪个招式登记先制：有整招替换时是替换后的招。
    static Skills& chosen(BattleContext& c,int s,int k){
        auto& own=c.seerRobot[s].elfPets[c.on_stage[s]].skills[k];
        const auto& r=c.pending_skill_replacement[s];
        if(!r.active||r.source_owner<0||r.source_owner>1) return own;
        if(r.slot<-1){
            static thread_local std::map<int,Skills> extra;
            return extra.try_emplace(-r.slot,-r.slot).first->second;
        }
        const int slot=r.party_slot<0?c.on_stage[r.source_owner]:r.party_slot;
        return r.slot>=0&&r.slot<5&&slot<6?c.seerRobot[r.source_owner].elfPets[slot].skills[r.slot]:own;
    }
    // 没量过的节点不跑：不知道它会改什么，跑了可能弄坏正在打的局。
    static bool runs(int touch,int bucket,int id,Misses& misses){
        if(touch==Tables::Unmeasured) misses.add("先制节点 "+std::to_string(bucket)+" "+std::to_string(id),"preview32 没量过，预告里没算它");
        return touch<Tables::Skip;
    }
    static bool alive(const BattleContext& c,int s,const ContinuousEffect& e){
        return (e.scope_==EffectScope::TEAM||e.valid_id_==c.round_effect_valid_id[s])&&!e.isExpired(c.roundCount);
    }
    // 同一个来源的编号：魂印和套装的节点编号是来源号×100＋序号。
    static int from(int bucket,int id){ return bucket<2?id/100:id; }
    // viewer 知不知道 owner 的这个节点：场下来源要亮过相；携带就登记的招式节点，要用过含这条效果的招。
    template<class Seen>
    static bool known(const BattleContext& c,const Tables& t,const Seen& seen,int viewer,int owner,int bucket,int host,int id){
        if(owner==viewer) return true;
        if(host>=0&&host!=c.on_stage[owner]&&!seen[owner][host].soul){
            const auto& marks=c.seerRobot[viewer].elfPets[c.on_stage[viewer]].marks;
            return std::ranges::any_of(t.felt_by,[&](const auto& v){return v.first==id&&std::ranges::any_of(marks,[&](const Mark& m){return m.id==v.second&&m.count>0;});});
        }
        if(bucket<2) return true;
        // 招式效果的内部节点：990000000＋效果号×100＋序号，或效果号×10000＋序号。
        const int effect=id>=990000000?(id-990000000)/100:id>=10000000?id/10000:id;
        // 哪一方用过含它的招都算（我方的招也会挂到对方头上）。没用过时只看名单里有没有招带它，不看对方实际带了什么。
        for(const auto& side:seen) for(const auto& v:side) if(v.used(effect)) return true;
        return !t.carried.contains(effect);
    }
    void collect(BattleContext& c,const Tables& t,Misses& m){
        tables=&t; misses=&m; undo.saved=undo.dirty=early.saved=early.dirty=0; asks=whole; opened.clear();
        TimedBucket* all[]={&c.soul_mark_effects,&c.suit_effects,&c.skills_effects,&c.passive_effects};
        for(int b=0;b<4;b++){
            const auto& nodes=all[b]->all();
            const auto at=nodes.find(State::BATTLE_FIRST_MOVE_RIGHT),begin=nodes.find(State::BATTLE_ROUND_START);
            for(int s:{0,1}){
                auto& list=steps[s][b]; list.clear();
                if(at!=nodes.end()) for(const auto& [key,e]:at->second[s]) if(alive(c,s,*e)){
                    const int id=e->getEffectId(),touch=t.touch(b,id);
                    if(runs(touch,b,id,m)) list.push_back({e.get(),e->soul_host_slot_,touch,key});
                }
                // 回合开始时点在比较先手之前。只跑实测会左右先制的：自己写先制失效，或给同来源的先手节点做判定。
                auto& open=opening[s][b]; open.clear();
                if(begin!=nodes.end()) for(const auto& [key,e]:begin->second[s]) if(alive(c,s,*e)){
                    const int id=e->getEffectId(),touch=t.start(b,id);
                    if(touch<Tables::Skip){ open.push_back({e.get(),e->soul_host_slot_,touch,key}); asks|=(touch&Undo::Choice)!=0; }
                    else if(touch==Tables::Unmeasured)
                        m.add("回合开始节点 "+std::to_string(b)+" "+std::to_string(id),"preview32 没量过，预告里没算它");
                }
            }
        }
    }
    // 跑回合开始时点；写下的判定留着给先手时点读，两席都算完再还原。
    template<class Allowed> void begin(BattleContext& c,int viewer,int k,const Allowed& allowed){
        opened.clear();
        c.ws.roundChoice[viewer][0]=k<0?-1:1; c.ws.roundChoice[viewer][1]=k;
        c.currentState=State::BATTLE_ROUND_START;
        const int host=c.host_side,other=1-host,first=round_start_order::priority(c,other)>round_start_order::priority(c,host)?other:host;
        for(int s:{first,1-first}) for(int b=0;b<4;b++){
            std::optional<skill_heal::Scope> scope;
            if(b==2) scope.emplace(&c,s);
            for(auto& v:opening[s][b]){
                if(gone(v,s)||!allowed(s,b,v.host,v.effect->getEffectId())) continue;
                c.active_soul_slot[s]=v.host;
                run(c,s,b+4,v.effect->getEffectId(),v.touch,early,opened,[&]{ (*v.effect)(&c); });
            }
        }
        c.currentState=State::BATTLE_FIRST_MOVE_RIGHT;
        std::fill_n(c.ws.guaranteed_first,2,0); // 回合开始拿到的先制保留，与 battleFsm 一致
    }
    // 消回合只作废在场的回合类节点；空跑里不改节点本身，跑到时跳过。
    bool gone(const Step& v,int s) const {
        return v.effect->isRoundEffect()&&v.effect->scope_==EffectScope::ON_STAGE&&((v.age<1&&opened.broken[s])||(v.age<2&&now.broken[s]));
    }
    template<class Fn> void run(BattleContext& c,int s,int b,int id,int touch,Undo& undo,Late& into,const Fn& fn){
        if(touch) undo.before(c,touch);
        std::optional<Undo::Shelter> aside;
        if(touch&(Undo::Listen|Undo::Bucket)) aside.emplace(c,touch);
        // 真的随机流会把还没掷的结果提前露出来，空跑换一条固定的；没用到就照原样放回。
        auto* dice=static_cast<void*>(&(c.*reach(Dice{})));
        static const SbsRng fixed(seed);
        alignas(SbsRng) std::byte kept[sizeof(SbsRng)];
        const bool swap=(touch&Undo::Body)&&!real;
        if(swap){ std::memcpy(kept,dice,sizeof kept); std::memcpy(dice,static_cast<const void*>(&fixed),sizeof fixed); }
        const std::array valid{c.round_effect_valid_id[0],c.round_effect_valid_id[1]};
        PREVIEW_PROBE(c,s,b,id,touch,0);
        fn();
        PREVIEW_PROBE(c,s,b,id,touch,1);
        if(swap&&(c.*reach(Dice{})).draw_count()==fixed.draw_count()) std::memcpy(dice,kept,sizeof kept);
        if(!(touch&Undo::Bucket)) return;
        TimedBucket* all[]={&c.soul_mark_effects,&c.suit_effects,&c.skills_effects,&c.passive_effects};
        for(int t:{0,1}) if(c.round_effect_valid_id[t]!=valid[t]){
            c.round_effect_valid_id[t]=valid[t]; into.broken[t]=true;
            for(auto& list:into.at[t]) std::erase_if(list,[](const Step& v){return v.effect->isRoundEffect();});
        }
        for(int i=0;i<4;i++) for(int t:{0,1}) for(auto& [key,e]:all[i]->at(State::BATTLE_FIRST_MOVE_RIGHT,t)){
            const int n=e->getEffectId(),what=tables->touch(i,n);
            if(e->isExpired(c.roundCount)||!runs(what,i,n,*misses)) continue;
            into.at[t][i].push_back({e.get(),e->soul_host_slot_,what,e->source_id_>0?key:UINT32_MAX,&into==&opened?1:2});
            into.held.push_back(std::move(e));
        }
    }
    // 跑一次先手时点。viewer 选第 k 招；allowed 判断对方的节点能不能让 viewer 知道。
    template<class Allowed>
    std::pair<int,int> play(BattleContext& c,int viewer,int k,const Allowed& allowed,const int* foe=nullptr,bool* untouched=nullptr){
        // 同席相邻两个候选间，只有上一招未执行任何节点、且本招不重开回合
        // 时工作区仍等于 clean（仅选招槽不同）。回调一律按可能写入处理。
        if(!untouched || !*untouched) c.ws=clean;
        if(untouched) *untouched=true;
        now.clear();
        const int other=1-viewer;
        c.ws.roundChoice[viewer][0]=1; c.ws.roundChoice[viewer][1]=k;
        if(foe){ c.ws.roundChoice[other][0]=foe[0]; c.ws.roundChoice[other][1]=foe[1]; }
        const auto pick=[&](int s,int slot){
            picks.clear();
            auto& h=chosen(c,s,slot);
            for(auto& node:h.selection_effects_) if(node.effect.logic&&!(node.effect.left_round>=0&&opened.broken[s])&&runs(tables->touch(2,node.effect.id),2,node.effect.id,*misses)){
                const uint64_t key=(uint64_t(h.id)<<32)|uint32_t(std::max(0,node.effect.id));
                std::erase_if(picks,[&](const Pick& v){return v.key==key;});
                picks.push_back({key,&node.effect});
            }
            std::ranges::sort(picks,{},&Pick::key);
        };
        for(int s:{0,1}) for(int b=0;b<4;b++){
            size_t next=0;
            const bool mine=b==2&&!real&&s==viewer;
            if(mine) pick(s,k);
            // 每个候选都要看途中登记的新节点。完全空的桶不必建立技能自疗作用域。
            if((!mine||picks.empty()) && steps[s][b].empty() &&
               opened.at[s][b].empty() && now.at[s][b].empty()) continue;
            std::optional<skill_heal::Scope> scope;
            if(b==2) scope.emplace(&c,s);
            const auto select=[&](uint64_t until){
                for(;mine&&next<picks.size()&&picks[next].key<=until;++next){
                    auto& e=*picks[next].effect;
                    if(!allowed(s,b,-1,e.id)) continue;
                    auto& args=e.args.owned_int_args;
                    if(args.size()>=2){ args[0]=s; args[1]=1-s; }
                    e.args.refresh_views();
                    c.active_soul_slot[s]=-1;
                    if(untouched) *untouched=false;
                    run(c,s,b,e.id,tables->touch(b,e.id),undo,now,[&]{ e.logic(&c,e.args); });
                }
            };
            const auto* list=&steps[s][b];
            if(!opened.at[s][b].empty()||!now.at[s][b].empty()){ // 途中登记的按键插进去，同键顶掉旧的
                merged=*list;
                for(auto* more:{&opened.at[s][b],&now.at[s][b]}) for(auto& v:*more){
                    if(v.effect->source_id_>0) std::erase_if(merged,[&](const Step& w){return w.key==v.key;});
                    merged.push_back(v);
                }
                std::ranges::stable_sort(merged,{},&Step::key); list=&merged;
            }
            for(auto& v:*list){
                const auto key=v.key;
                if(v.effect->source_id_>0){
                    const size_t before=next;
                    select(key);
                    if(next>before&&picks[next-1].key==key) continue; // 选招登记会顶掉同键的旧节点
                }
                if(gone(v,s)||!allowed(s,b,v.host,v.effect->getEffectId())) continue;
                c.active_soul_slot[s]=v.host;
                if(untouched) *untouched=false;
                run(c,s,b,v.effect->getEffectId(),v.touch,undo,now,[&]{ (*v.effect)(&c); });
            }
            select(~0ull);
        }
        if(undo.dirty) undo.restore(c);
        int value=c.ws.preemptive_level[viewer];
        if(add11::anomaly_effect(&c,viewer,int(AbnormalStatusId::Bind))||c.ws.priority_nullified[viewer]) value=0;
        if(add11::anomaly_effect(&c,viewer,int(AbnormalStatusId::Overclock))) ++value;
        return {value,c.ws.guaranteed_first[viewer]};
    }
    template<class Seen>
    void observe(BattleContext& c,const Tables& t,const Seen& seen,Misses& m,int only=-1){
#ifdef PREVIEW_OFF
        return; // 只给检查用：对照“空跑不改对局”
#endif
        Guard guard(c);
        c.roundCount+=c.currentState==State::CHOOSE_AFTER_DEATH; // 补位后下一次比较在下一回合
        c.currentState=State::BATTLE_FIRST_MOVE_RIGHT;
        prepare(c); const auto blank=c.ws; clean=blank;
        collect(c,t,m);
        bool opens=false,hidden=false;
        for(int s:{0,1}) for(int b=0;b<4;b++) for(auto& v:opening[s][b]){ opens=true; hidden|=!known(c,t,seen,1-s,s,b,v.host,v.effect->getEffectId()); }
        for(int s:{0,1}){
            if(only>=0 && s!=only)continue;
            const auto allowed=[&](int owner,int b,int host,int id){
                return !t.secret.contains(id)&&known(c,t,seen,s,owner,b,host,id);
            };
            const auto open=[&](int k){
                if(early.dirty) early.restore(c);
                c.ws=blank; begin(c,s,k,allowed); clean=c.ws; undo.saved=0;
            };
            // 对方有没公开的来源时两席看到的不同，各跑一遍；要看自己选哪招的每招跑一遍。
            if(opens&&!asks&&(s==0||hidden||only==s)) open(-1);
            bool untouched=false;
            for(int k=0;k<5;k++){
                if(asks) open(k);
                std::tie(level[s][k],sure[s][k])=play(c,s,k,allowed,nullptr,asks||real ? nullptr : &untouched);
            }
        }
        if(early.dirty) early.restore(c);
    }
    static void write(const BattleContext& c,int s,const int* level,const int* sure,const unsigned char* mask,float* x){
        const auto& a=c.seerRobot[s].elfPets[c.on_stage[s]];
        const bool death=c.currentState==State::CHOOSE_AFTER_DEATH;
        const bool blocked=c.rule_center_.is_attack_nullified(s,c.roundCount),ban=c.rule_center_.is_skill_ban(s,c.roundCount);
        for(int k=0;k<5;k++){
            const auto& h=a.skills[k];
            const auto sel=mask[k]?SkillSelectionResult::SELECTABLE:h.query_selectable(&c,s);
            auto y=x+action+10*k;
            y[0]=level[k];
            y[1]=mask[k];
            y[2]=death; y[3]=!death&&c.forced_expel_pending[s]!=0;
            y[4]=sel==SkillSelectionResult::LOCKED;
            y[5]=sel==SkillSelectionResult::PP_EMPTY;
            y[6]=x[2]; // 可选但可能无法行动
            y[7]=h.type!=SkillType::Attribute?blocked:ban;
            y[8]=sure[k];
            y[9]=!mask[k]&&!y[2]&&!y[3]&&!y[4]&&!y[5];
        }
    }
};

struct Sight {
    std::array<int,45> clock{};
    int shield=0,cover=0,soul=0,rounds=0;
    List marks,exact;       // marks 给对手看；exact 是对手看不到层数的那几条，只给自己。
    std::vector<int> moves; // 已用过的招式的效果编号
    std::vector<int> held;  // 已亮相来源带的不公开印记
    int held_soul=-1; size_t held_moves=0;
    std::map<int,int> uses;
    bool used(int id) const { return std::find(moves.begin(),moves.end(),id)!=moves.end(); }
    bool knows(int id) const { return soul==id||used(id); }
    // from 是登记它的一侧：魂印要宿主已亮相，招式要这只精灵用过；两边都会登记同一种票时要都亮相。
    bool knows(int id,int from) const {
        if(!from) return false;
        return from==SoulMade?soul==id:from==MoveMade?used(id):soul==id||used(id);
    }
    // 不公开的层数：有宿主登记的按宿主是否亮相给「有」，不看数值；没登记的看得见但不给层数。
    void place(const Tables& t,const Row& r,int id){
        if(t.open(id)){ marks.push_back(r); return; }
        exact.push_back(r);
        if(std::ranges::none_of(t.hidden,[&](const auto& v){return v.first==id;})) marks.push_back(veiled(r));
    }
    void observe(const BattleContext& c,int s,const Tables& t,Misses& misses){
        auto& e=c.seerRobot[s].elfPets[c.on_stage[s]];
        static_assert(kOfficialAbnormalStatusSlotCount==45);
        for(int i=0;i<45;i++) clock[i]=std::max(0,c.abnormal_status_end_round[s][i]-c.roundCount);
        // 不读取对手刻印或最大血量；最后一次公开血比沿用历史块。
        shield=e.shield_bank_.total(); cover=e.hood_bank_.total(); soul=e.soulMark.id;
        marks.clear(); exact.clear();
        if(held_soul!=soul||held_moves!=moves.size()){ // 亮相的来源变了才重算
            held.clear(); held_soul=soul; held_moves=moves.size();
            for(const auto& [id,host]:t.hidden)
                if(knows(host)&&(held.empty()||held.back()!=id)) held.push_back(id);
        }
        for(int id:held) marks.push_back(veiled(make(Layers,s,id,0,0)));
        for(auto& m:e.marks) if(m.count>=0){
            const int id=t.named(m.name,m.id,misses);
            place(t,make(Marked,s,id,0,m.count),id);
        }
        for(auto& m:c.hp_consume_marks) if(m.target_side==s&&m.target_slot==c.on_stage[s])
            { int id=t.names.at("消耗全部体力"); place(t,make(Marked,s,id,0,1),id); }
        if(e.on_stage_storage.contains(241192)) place(t,make(Charges,s,2411,0,1),2411);
        for(auto& [key,value]:e.on_stage_storage){
            if(key>=990000007&&key%100==7)
                if(auto v=std::any_cast<std::pair<int,int>>(&value);v&&v->first>0)
                    place(t,make(Charges,s,(key-990000007)/100,0,v->first,v->second),990000007);
            if(key==990131400||key==990103600)
                if(int n=number(e.on_stage_storage,key);n>0) place(t,make(Charges,s,(key-990000000)/100,0,n),key);
        }
        if(c.pp_retain_pet[s][c.on_stage[s]])
            if(int n=number(c.plugin_storage,4693100+s);n>0) place(t,make(Marked,s,4693100,0,n),4693100);
    }
};
}

namespace visible {
struct Observer {
    Sight seen[2][6];
    // 仅用于本次观察。通信校准后的内部账可能仍有模拟值，不能把它当成本包已公布。
    struct Receipt {
        bool received=false;
        int qi=0,tree=0,link=0,reserve=-1,role=0;
    } receipt[2];
    // common 双方都看；private_rows 只给自己；covered 是给对手的「有、层数未知」。
    List common,private_rows[2],covered[2],scratch;
    Preview preview;
    // 批量推进时各工作线程独占一份先制临时区。只把本局结果留在观察器中。
    // 非批量入口和诊断用 Preview::observe 仍直接用实例本身。
    inline static thread_local Preview* work=nullptr;
    void priorities(BattleContext& c,const Tables& t){
        if(!work || preview.real || preview.whole){
            preview.observe(c,t,seen,misses);
            return;
        }
        auto& tmp=*work;
        // collect 会重建节点、打开时点和回滚集合。上一次选招的清回合标志
        // 属于各自观察器，不能从同一线程刚处理过的另一局继承。
        tmp.now.clear();
        std::copy_n(preview.now.broken,2,tmp.now.broken);
        tmp.observe(c,t,seen,misses);
        for(int s:{0,1}){
            std::copy_n(tmp.level[s],5,preview.level[s]);
            std::copy_n(tmp.sure[s],5,preview.sure[s]);
            preview.now.broken[s]=tmp.now.broken[s];
        }
    }
    Misses misses;
    std::vector<std::pair<int,int>> marked; // 见过带空标记的监听：标记没了就是被断了
    void used(const ElfPet& pet,int s,int slot,int id){
        if(++seen[s][slot].uses[id]>1) return;
        for(auto& r:move_of(pet,id).rawEffectRecords) seen[s][slot].moves.push_back(r.effect_id);
    }
    bool exposed(const BattleContext& c,int s,int id,int from) const {
        // 这些技能把回合窗留在对手身上。只从已公开的实发历史确认来源，换宠后也可见。
        if(from&MoveMade) switch(id){
            case 54:case 440:case 738:case 1165:case 2355:case 2403:case 2616:case 1370:case 1675:
                for(const auto& v:seen[1-s]) if(v.used(id)) return true;
        }
        return seen[s][c.on_stage[s]].knows(id,from);
    }
    // 引擎存的计数。对局和场上的存储各走一遍，查表认键。
    template<State21::Store kind>
    void store(const BattleContext& c,const Tables& t,const Storage& items,int s,int slot){
        if(items.empty())return;
        const int settled=c.roundCount+(c.currentState==State::CHOOSE_AFTER_DEATH);
        const int host=kind==State21::World?0:c.seerRobot[s].elfPets[slot].soulMark.id;
        for(const auto& [key,value]:items){
            if(!value.has_value()) continue; // 空值不必查表
            const auto* p=t.place(key,kind);
            if(!p) continue;
            const auto& d=t.states[p->state];
            const int side=kind==State21::World&&d.side?p->side:s;
            // 形态、计数只属于宿主；引擎会给别的精灵也建出 0 来。
            if(kind!=State21::World && d.host && host!=d.host) continue;
            // 星执为全队公开图标，不向观察者提供后备槽位或抗性。
            if(d.gate==State21::Star) continue;
            const auto& packet=receipt[side];
            if(d.gate==State21::Qi){
                // 天机由对方未公开的招式生成。首发及每次重新收集后，双方都要等结算。
                // 图标 #229 直接从回执发，不允许引擎在空包或换人时提前刷新。
                if(packet.received || settled<=number(c.plugin_storage,25770700+side)) continue;
            }
            int n=0,turns=0,extra=0;
            if(auto v=std::any_cast<int>(&value)) n=*v;
            else if(auto v=std::any_cast<bool>(&value)) n=*v;
            else if(auto v=std::any_cast<CurseState>(&value)) n=v->stacks;
            else if(auto v=std::any_cast<add14::Totem>(&value)) n=v->until,extra=v->active?v->blessings:-1;
            else if(auto v=std::any_cast<std::pair<int,int>>(&value)) n=v->first,extra=v->second;
            else if(auto* spec=display_reg::DisplayRegistry::instance().find_storage(key);spec&&spec->decode){
                DecodedValue out{};
                if(spec->decode(value,out)) n=std::atoi(out.text);
            }else{
                misses.add("计数 "+std::to_string(key),"存的类型 "+std::string(value.type().name())+" 解不出来");
                n=1;
            }
            switch(d.decode){
            case State21::Until: case State21::Last:
                // 这两项的截止轮含当轮。已结算但尚未补位时 FSM 还没有推进轮号。
                turns=n-((d.id==3311043||d.id==4692400)?settled:c.roundCount)+(d.decode==State21::Last);
                if(turns<=0) continue;
                n=0; break;
            case State21::Bits: n&=d.mask; if(!n) continue; extra=n; n=std::popcount(unsigned(n)); break;
            case State21::Flat: if(n<0) continue; [[fallthrough]];
            case State21::Value: extra=n; n=1; break;
            case State21::Foe: if(n<=0) continue; extra=n; n=1; break;
            case State21::Totem: if(extra<0) continue; turns=n<0?0:std::max(0,n-c.roundCount); n=1; break;
            case State21::Holder: if(n!=1&&n!=2) continue; break;
            // 两种祝福都存触发的回合号。第 0 轮有效，不能把时间戳当次数。
            case State21::Spent: extra=n==c.roundCount; n=1; break;
            case State21::Count: if(n<=0) continue;
            }
            if(kind==State21::World && d.hosts){
                const bool holder=d.decode==State21::Holder;
                for(int v:{0,1}) if(std::ranges::any_of(c.seerRobot[v].elfPets,[&](const ElfPet& e){return e.soulMark.id==d.host;}))
                    private_rows[v].push_back(make(Layers,holder?n-1:v,d.id,turns,holder?1:n));
                continue;
            }
            const int at=d.team?c.on_stage[side]:kind==State21::World?(d.slot?p->slot:c.on_stage[side]):slot;
            const bool active=at==c.on_stage[side];
            Row r=make(Layers,side,d.id,turns,n,extra);
            if(d.decode==State21::Foe) r[13]|=slotted;
            if(d.gate!=State21::Normal){
                const bool private_only=(d.gate==State21::Tree && (packet.received||!settled)) ||
                    (active && d.gate==State21::Reserve && (packet.received||!seen[side][at].rounds)) ||
                    (active && d.gate==State21::Link && (packet.received ||
                        std::ranges::none_of(seen[side],[](const Sight& x){return x.soul==2197;})));
                if(private_only){
                    if(d.self)private_rows[side].push_back(r);
                    continue;
                }
            }
            // 队伍印记不进入离场记忆；个体印记仍保留在原宿主上。
            if(d.team && d.published){common.push_back(r);continue;}
            if(d.layers&&active&&(!d.host||c.seerRobot[side].elfPets[at].soulMark.id==d.host)){
                auto& sight=seen[side][at];
                if(d.published)sight.marks.push_back(r);
                else sight.place(t,r,d.id);
                continue;
            }
            if(active&&d.other) private_rows[1-side].push_back(r);
            if(!active) r[8]=at+1; // 己方后备身上的
            if(d.self) private_rows[side].push_back(r);
        }
    }
    void place(const Tables& t,const Row& r,int id){
        if(t.open(id)){ common.push_back(r); return; }
        private_rows[r[1]].push_back(r);
        covered[r[1]].push_back(veiled(r));
    }
    void rules(const BattleContext& c,const Tables& words){
        const int round=c.roundCount;
        for(auto& t:c.rule_center_.entries()){
            if(t.source_owner<0||t.source_owner>1||t.target<0||t.target>1) continue;
            if(t.is_round_type()&&(round<t.register_round-int(t.covers_previous)||c.rule_center_.is_expired(t,round))) continue;
            if(t.source_slot>=0&&t.source_slot!=c.on_stage[t.source_owner]) continue;
            // 只发布已目击的封技能回血段。定时撤销票不是第二个状态。
            if(t.category==RuleCategory::CARRIER&&(t.source_effect_id==1370||t.source_effect_id==1675)
               &&exposed(c,t.target,t.source_effect_id,MoveMade)){
                int n=t.register_round+t.remaining_rounds-round;
                if(n>0)common.push_back(make(Window,t.target,t.source_effect_id,n,0,int(State::BATTLE_ROUND_START)));
            }
            if(t.category==RuleCategory::CARRIER||t.category==RuleCategory::OFF_FIELD_PROTECT||
               t.category==RuleCategory::LEAVE_CAUSE_RECLASS) continue;
            const int id=t.source_effect_id;
            // 宁界之律由真实道数公开。四律不是另一个限时免异常状态。
            if(id==2492 && t.category==RuleCategory::IMMUNE &&
               t.subtype==int(ImmunityType::ANOMALY) && t.scope==EffectScope::ON_STAGE &&
               t.anomaly_roll && t.remaining_rounds==0) continue;
            // 与 BattleContext::grant_immunity 的 caster 定义一致。
            const bool immune=is_immunity_category(t.category);
            const bool reverse=immune&&(t.breakable||t.subtype==int(ImmunityType::HEAL_BLOCK)||
                                       t.subtype==int(ImmunityType::STAT_DROP_LOCK));
            const int actor=reverse?1-t.source_owner:t.source_owner;
            const bool team=t.scope==EffectScope::TEAM;
            const void* made=code(t.condition);
            if(!made) made=code(t.anomaly_condition);
            if(!made) made=code(t.anomaly_roll);
            // 神耀能量的两个免疫回调定义在共享头中，技能库和魂印库都能实例化。
            // 回调落在哪个动态库取决于链接顺序。只对这对魂印票按公开表的种类和明细归属。
            if(id==866 && team && t.soul && t.category==RuleCategory::IMMUNE &&
               (t.subtype==int(ImmunityType::ANOMALY)||t.subtype==int(ImmunityType::STAT_DROP)) &&
               t.remaining_counts<=0 && t.remaining_rounds<=0)made=nullptr;
            const int from=id>0?words.origin(id,made,int(t.category),detail(t),misses):Unsure;
            const bool host=id>0 && (from&SoulMade) && seen[actor][c.on_stage[actor]].soul==id;
            bool shown=id<=0 ? !team : exposed(c,actor,id,from);
            if(!shown&&team&&(from&MoveMade)&&!t.anomaly_condition&&!t.condition&&!t.soul){
                // 下场不清的主动团队效果，查实际用招者的实发历史。
                for(const auto& v:seen[actor]) if(v.used(id)){shown=true;break;}
            }
            // TEAM 无槽条件由背包部署。只有当前宿主已亮相且条件已成立才公开。
            // 纯条件与掷骰分开；绝不执行可写回调、尝试下一招或掷点。
            if(team && (t.anomaly_condition||t.condition||t.soul)){
                shown=host && !t.condition;
            }
            // 普通在场条件可能依赖隐藏 PP；不可通过布尔回调探测。只传已公开用招的条件规则。
            if(!team && t.anomaly_condition && host){
                // 星赐、星哲为公开异常。未公开的 PP 门和其余不透明条件不求值。
                shown=c.has_active_abnormal_status(actor,int(AbnormalStatusId::StarBlessing))||
                      c.has_active_abnormal_status(actor,int(AbnormalStatusId::StarWisdom));
                shown=shown && t.subtype==int(ImmunityType::ANOMALY);
            }
            if(shown && team && t.anomaly_condition){
                // 团队无槽驻场条件按状态掩码的第一个适用项询问，不触发 roll。
                shown=t.anomaly_condition(&c,t.anomaly_mask?std::countr_zero(t.anomaly_mask):0);
            }
            int left=t.remaining_rounds;
            if(left>0&&is_pure_query_category(t.category)) left+=t.register_round-round;
            int kind=immune?Immunity:
                     (t.category==RuleCategory::SEAL||t.category==RuleCategory::SKILL_BAN||
                      t.category==RuleCategory::ATTACH_BAN||t.category==RuleCategory::SWITCH_LOCK||
                      t.category==RuleCategory::ATTACK_NULLIFY)?Seal:
                      t.remaining_counts?Charges:Rule;
            Row r=make(kind,actor,id,left,t.remaining_counts,t.subtype);
            r[3]=t.target; r[7]=int(t.category);
            for(int j=0;j<3;j++) r[9+j]=(t.anomaly_mask>>(16*j))&65535;
            r[13]=int(t.soul)+2*int(t.breakable)+4*int(team)+
                  8*int(bool(t.anomaly_condition)||bool(t.condition))+16*int(bool(t.anomaly_roll))+32*int(t.penetrable);
            if(c.max_rounds>0&&left>c.max_rounds-round){r[4]=0;r[13]|=128;}
            if(t.category==RuleCategory::CHANCE_GATE&&id>0&&words.felt.contains(id)){
                // 后备挂上的概率限制：队里有宿主或宿主已亮过相的一方知道是谁；受限的一方（登记方是被保护的一方）感觉得到，但看不到来源。
                Row blind=r; blind[2]=blind[12]=0; blind[13]|=veil;
                for(int v:{0,1}){
                    const auto is=[&](const auto& x){return x.soul==id;};
                    const auto& team=c.seerRobot[v].elfPets;
                    if(std::ranges::any_of(team,[&](const ElfPet& e){return e.soulMark.id==id;})||std::ranges::any_of(seen[1-v],is)) private_rows[v].push_back(r);
                    else if(v!=actor) private_rows[v].push_back(blind);
                }
                continue;
            }
            // #60 队伍次免。匿名公开有效次数，不能带出未登场的来源。
            // #58、614 在场的反弹及 #100 次免，图标本身已给出类型。
            if(!team && (immune || t.category==RuleCategory::REFLECT) &&
               (id==191||id==1935||id==48||id==47||id==1440||id==1258||
                (id==2260&&t.remaining_counts>0)||(id==2500&&t.remaining_counts>0)))
                shown=true;
            if(id==2272 && shown && immune && t.anomaly_condition && t.subtype==int(ImmunityType::ANOMALY)){
                // 仅天启星魂有这组条件免疫。星赐/星哲本身不是通用免控。
                const bool a=c.has_active_abnormal_status(actor,33),b=c.has_active_abnormal_status(actor,34);
                uint64_t mask=0;
                for(int k=0;k<45;++k)
                    if((a && k==7)||(b && k==6)||(a&&b&&is_control_abnormal_status(static_cast<AbnormalStatusId>(k))))
                        mask|=uint64_t(1)<<k;
                for(int j=0;j<3;j++)r[9+j]=(mask>>(16*j))&65535;
            }
            // #179 的次免虽跨换宠保留，也只能在持有者重新上场时显示。
            if(team && t.category==RuleCategory::IMMUNE && t.subtype==int(ImmunityType::ANOMALY)
               && t.remaining_counts>0 && t.anomaly_condition &&
               ((t.immunity_alias==92204 && id==922) ||
                (id==179 && t.immunity_alias==1081790+c.on_stage[actor]+actor*6)))
                shown=t.anomaly_condition(&c,0);
            if(!team && id==1935 && t.category==RuleCategory::ANOMALY_REFLECT_COUNTS) shown=true;
            if(!shown && team && t.category==RuleCategory::IMMUNE &&
               t.subtype==int(ImmunityType::ANOMALY) && !t.anomaly_mask && t.remaining_counts>0 &&
               !t.anomaly_condition && !t.anomaly_roll && !t.condition){
                auto icon=make(Immunity,t.target,0,0,t.remaining_counts,t.subtype);
                icon[7]=int(t.category); icon[13]=4;
                private_rows[1-actor].push_back(icon);
            }
            if(shown&&immune&&words.masked.contains(id)){
                // 免疫哪几种取决于持有方没公开的抗性：对方只知道有这张票。
                Row blind=r; blind[9]=blind[10]=blind[11]=0; blind[13]|=veil;
                private_rows[actor].push_back(r); private_rows[1-actor].push_back(blind);
                continue;
            }
            auto& dest=shown?common:private_rows[actor];
            // 无次数的反弹是布尔查询，完全相同的有效区间只计一次。
            if(t.category==RuleCategory::REFLECT&&!t.remaining_counts&&
               std::find(dest.begin(),dest.end(),r)!=dest.end()) continue;
            dest.push_back(r);
        }
    }
    struct WindowRef { const TimedBucket* bucket; const ContinuousEffect* effect; int side,state; bool paired; };
    std::vector<WindowRef> pending;
    // 同一次授予会挂一条空的可断标记和真正的监听，只出监听那一行。
    struct Marker { const ContinuousEffect* effect; int side,left; bool used; };
    struct Listener { int owner,id,start,left,once,scope,type; auto operator<=>(const Listener&) const=default; };
    std::vector<Marker> markers;
    std::vector<Listener> listeners;
    void windows(const BattleContext& c,const Tables& t){
        pending.clear(); markers.clear(); listeners.clear();
        for(auto bucket:{&c.skills_effects,&c.soul_mark_effects,&c.suit_effects,&c.passive_effects}){
            for(auto& [state,pair]:bucket->all()){
              for(int s:{0,1})
                for(auto& [key,e]:pair[s]){
                    int id=e->getEffectId();
                    if(id<=0) continue;
                    if(bucket==&c.skills_effects&&(id==1370||id==1675)&&state==State::BATTLE_ROUND_COMPLETION)continue;
                    if(bucket==&c.skills_effects&&state==State::BATTLE_ROUND_START&&
                       e->getEffect()->args.owned_int_args.size()==1&&e->getEffect()->args.owned_int_args[0]==s){
                        if(live(c,s,*e,false))
                            markers.push_back({e.get(),s,e->getDurationRounds()+e->getRegisteredRound()-c.roundCount,false});
                        continue;
                    }
                    if(!live(c,s,*e)) continue;
                    // 先制失效与锁切同时公开，节点挂在受限制方，不能用该方魂印查来源。
                    const int from=t.origin(id,reinterpret_cast<const void*>(e->getEffect()->logic),1000+int(state),0,misses);
                    bool announced=exposed(c,s,id,from);
                    // #830 和 #827 都是已经生效的公开窗口，中途接入也能看到。
                    if(id==1994 && bucket==&c.skills_effects && state==State::BATTLE_FIRST_MOVE_RIGHT)
                        announced=true;
                    if(id==990099401 && state==State::BATTLE_FIRST_MOVE_RIGHT){
                        const int n=number(c.plugin_storage,990099411+s);
                        const auto& a=e->getEffect()->args;
                        if(n>0 && a.int_count==2 && exposed(c,s,994,MoveMade))
                            common.push_back(make(Charges,s,994,0,n,a.int_args[1]));
                        continue;
                    }
                    if(!announced&&state==State::BATTLE_FIRST_MOVE_RIGHT)
                        for(const auto& v:c.rule_center_.entries())
                            if(v.category==RuleCategory::SWITCH_LOCK&&v.target==s&&
                               v.source_effect_id==id&&v.register_round==e->getRegisteredRound()){
                                announced=true; break;
                            }
                    const auto lead=state==State::BATTLE_FIRST_MOVE_RIGHT?t.first.find(id):t.first.end();
                    if(lead!=t.first.end()){
                        // 必先是独立的一级，不混进先制预告。
                        const auto& args=e->getEffect()->args.owned_int_args;
                        if(args.size()<3) misses.add("必先 "+std::to_string(id),"没带等级");
                        for(int host:lead->second) announced|=seen[s][c.on_stage[s]].knows(host);
                        auto r=make(Window,s,id,e->getDurationRounds()+e->getRegisteredRound()-c.roundCount,args.size()<3?0:args[2],int(state));
                        r[13]=int(e->scope_==EffectScope::TEAM);
                        (announced?common:private_rows[s]).push_back(r);
                        continue;
                    }
                    if(!announced) continue;
                    if(id==1203 && state==State::BATTLE_FIRST_MOVE_RIGHT){
                        int charges=number(c.plugin_storage,990120300+s);
                        if(charges>0) place(t,make(Charges,s,id,0,charges),id);
                        continue;
                    }
                    int phase=int(state);
                    constexpr int gap=int(State::BATTLE_SECOND_ACTION_START)-int(State::BATTLE_FIRST_ACTION_START);
                    if(phase>=int(State::BATTLE_SECOND_ACTION_START)&&phase<=int(State::BATTLE_SECOND_EXTRA_ACTION)) phase-=gap;
                    bool paired=false;
                    for(auto& w:pending){
                        if(w.bucket!=bucket||w.side!=s||w.paired||w.state==int(state)||
                           phase<int(State::BATTLE_FIRST_ACTION_START)||phase>int(State::BATTLE_FIRST_EXTRA_ACTION)||
                           std::min(w.state,int(state))!=phase||std::abs(w.state-int(state))!=gap) continue;
                        auto& a=*w.effect;
                        if(a.getEffectId()!=id||a.source_id_!=e->source_id_||a.valid_id_!=e->valid_id_||
                           a.soul_host_slot_!=e->soul_host_slot_||a.scope_!=e->scope_||a.once_!=e->once_||
                           a.getRegisteredRound()!=e->getRegisteredRound()||a.getDurationRounds()!=e->getDurationRounds()||
                           a.getEffect()->logic!=e->getEffect()->logic||a.getEffect()->owner!=e->getEffect()->owner||
                           a.getEffect()->args.extra!=e->getEffect()->args.extra||
                           a.getEffect()->args.owned_vec_sizes!=e->getEffect()->args.owned_vec_sizes||
                           a.getEffect()->args.owned_vec_offsets!=e->getEffect()->args.owned_vec_offsets||
                           a.getEffect()->args.owned_int_args!=e->getEffect()->args.owned_int_args) continue;
                        w.state=phase; w.paired=paired=true; break;
                    }
                    if(!paired) pending.push_back({bucket,e.get(),s,int(state),false});
                }
            }
        }
        for(auto& w:pending){
            auto& e=*w.effect;
            int id=e.getEffectId(),s=w.side;
            if(id==1240 && e.source_id_==0){
                int charges=number(c.plugin_storage,990124010+s);
                if(charges>0) place(t,make(Charges,s,id,0,charges),id);
                continue;
            }
            Row r=make(Window,s,id,e.getDurationRounds()+e.getRegisteredRound()-c.roundCount,0,w.state);
            r[13]=int(e.scope_==EffectScope::TEAM);
            if(w.state==int(State::BATTLE_FIRST_MOVE_RIGHT)){
                const auto& a=e.getEffect()->args;
                // 只取已公开施放时冻结的参数，不读取选择、招式槽和伤害随机数。
                if((id==843||id==1119||id==1218||id==1549||id==2098) && a.int_count>=3)
                    r[5]=a.int_args[2];
                if(id==619 && (a.int_count==3||a.int_count==4)){
                    r[3]=1-s;
                    r[5]=a.int_args[a.int_count==4?1:2];
                }
            }
            if(id==1994 && w.state==int(State::BATTLE_FIRST_MOVE_RIGHT)){
                // 1994 施放时已冻结加成。鳞片后来消失也不重算。两参节点作用于对手。
                const auto& a=e.getEffect()->args;
                if(a.int_count==3) r[5]=a.int_args[2];
                if(a.int_count==2){ r[3]=1-s; r[5]=1; }
            }
            common.push_back(r);
        }
        for(auto& [key,w]:c.event_center_.watchers()){
            if(w.owner<0||w.owner>1||w.duration_rounds<=0||w.register_round>c.roundCount||w.source_effect_id<=0) continue;
            if(w.scope_==WatcherScope::ON_STAGE&&w.valid_id_!=c.watcher_valid_id[w.owner]) continue;
            int left=w.register_round+w.duration_rounds-c.roundCount;
            if(left<=0||!exposed(c,w.owner,w.source_effect_id,
                t.origin(w.source_effect_id,code(w.fn),2000+int(w.type),0,misses))) continue;
            listeners.push_back({w.owner,w.source_effect_id,w.register_round,left,w.once,int(w.scope_),int(w.type)});
        }
        // 同一次授予按来源、起点和终点认；同类事件的多个监听是各自独立的授予。
        std::sort(listeners.begin(),listeners.end());
        for(const auto& m:markers){
            const std::pair<int,int> grant{m.side,m.effect->getEffectId()};
            if(!t.guarded.contains(grant.second)&&std::ranges::find(marked,grant)==marked.end()) marked.push_back(grant);
        }
        for(size_t i=0,end=0;i<listeners.size();i=end){
            const auto& first=listeners[i];
            const auto key=[](const Listener& w){return std::tie(w.owner,w.id,w.start,w.left,w.once,w.scope);};
            while(end<listeners.size()&&key(listeners[end])==key(first)) ++end;
            Marker* mark=nullptr;
            for(auto& m:markers) if(m.side==first.owner&&m.effect->getEffectId()==first.id&&m.left==first.left){ mark=&m; m.used=true; }
            const std::pair<int,int> grant{first.owner,first.id};
            // 真窗口带自己的清理监听时（如 761），窗口那一行已经说明。起点可能差一回合，终点必同。
            if(std::ranges::any_of(pending,[&](const WindowRef& w){
                const auto& e=*w.effect;
                return w.side==first.owner&&e.getEffectId()==first.id&&
                       e.getDurationRounds()+e.getRegisteredRound()-c.roundCount==first.left;
            })) continue;
            // 标记被断后监听只等下次事件注销，已经不起作用。
            if(!mark&&(first.id==2355||first.id==2403||first.id==738||first.id==1165||first.id==2040)) continue;
            if(!mark&&(t.guarded.contains(first.id)||std::ranges::find(marked,grant)!=marked.end())) continue;
            int shown=0;
            for(size_t k=i,next=i;k<end;k=next){
                while(next<end&&listeners[next].type==listeners[k].type) ++next;
                for(;shown<int(next-k);++shown){
                    auto r=make(Window,first.owner,first.id,first.left,first.once,listeners[k].type);
                    r[13]=64;
                    common.push_back(r);
                }
            }
        }
        for(auto& m:markers){
            auto& e=*m.effect;
            if(m.used||!live(c,m.side,e)||!exposed(c,m.side,e.getEffectId(),t.origin(e.getEffectId(),
                reinterpret_cast<const void*>(e.getEffect()->logic),1000+int(State::BATTLE_ROUND_START),0,misses))) continue;
            auto r=make(Window,m.side,e.getEffectId(),m.left,0,int(State::BATTLE_ROUND_START));
            r[13]=int(e.scope_==EffectScope::TEAM);
            common.push_back(r);
        }
    }
    void observe(const BattleContext& c,const Tables& t,bool with_priority=true){
        common.clear();
        for(int s:{0,1}){ private_rows[s].clear(); covered[s].clear(); }
        for(int s:{0,1}){
            auto& v=seen[s][c.on_stage[s]];
            v.observe(c,s,t,misses);
            // 94 只发布生效中的单项转化，95 只发布已解放的能量。
            const auto& current=c.seerRobot[s].elfPets[c.on_stage[s]];
            if(current.soulMark.id==1581 && current.hp*2>current.numericalBase[NumericalPropertyIndex::HP]){
                // 神启的半血条件以公开血条为准。
                common.push_back(make(Layers,s,1581,0,1));
            }
            if(current.soulMark.id==2471){
                int n=0,left=0;
                for(int key:{4865182,4865183})if(current.soulmark_storage.contains(key)){
                    const int age=c.roundCount-number(current.soulmark_storage,key);
                    if(age>0 && age<=2){++n;left=std::max(left,3-age);}
                }
                if(n)common.push_back(make(Window,s,2471,left,n,int(State::BATTLE_FIRST_MOVE_RIGHT)));
            }
            const auto& packet=receipt[s];
            if(packet.received){
                if(packet.qi>0)common.push_back(make(Layers,s,25770100,0,packet.qi));
                if(packet.tree>0)private_rows[1-s].push_back(make(Layers,s,21901100,0,packet.tree));
                if(packet.link>0)private_rows[1-s].push_back(make(Layers,s,990219701,0,packet.link));
                if(current.id==4950 && packet.reserve>=0){
                    if(packet.role)private_rows[1-s].push_back(make(Layers,s,255200,0,1,packet.role));
                    private_rows[1-s].push_back(packet.reserve?make(Layers,s,255214,0,packet.reserve):make(Layers,s,255213,0,1));
                }
            }else if(current.soulMark.id==2552 && current.hp>0 && !number(current.soulmark_storage,255213)
                && !current.soulmark_storage.contains(255214) && v.rounds>0){
                // 自博弈的本体与副位用同一初始面板，结算后才显示未交换过的副位。
                common.push_back(make(Layers,s,255214,0,current.numericalBase[NumericalPropertyIndex::HP]));
            }
            if(current.soulMark.id==2553 && number(current.on_stage_storage,572)>c.roundCount)
                private_rows[1-s].push_back(make(Layers,s,572,0,1));
            if(current.soulMark.id==2004){
                int n=0;
                for(const auto& x:c.extra_spirits[s])
                    if(x.source_effect_id==2526 && x.state==ExtraSpiritState::DEAD)++n;
                if(n)common.push_back(make(Layers,s,2526,0,n));
            }
            // 死亡、剩余轮次和三色加护失效位是队伍图标。绝不输出宿主所在槽。
            int guard=0;
            for(const auto& host:c.seerRobot[s].elfPets){
                const auto& m=host.soulmark_storage;
                if(host.soulMark.id==1357 && m.contains(135701)){
                    int elapsed=c.roundCount-number(m,135701);
                    if(elapsed>0 && elapsed<=3)common.push_back(make(Layers,s,135701,4-elapsed,0));
                }
                if(host.id==3425)guard|=number(m,255603)&7;
            }
            // 三色加护占三个连续键，含缺项时同样只遍历实际存在的值。
            const int first=2556000+4*s;
            for(auto it=c.plugin_storage.lower_bound(first);
                it!=c.plugin_storage.end()&&it->first<first+3;++it)
                if(auto v=std::any_cast<int>(&it->second);v&&*v==2)guard|=1<<(it->first-first);
            if(guard)common.push_back(make(Layers,s,255603,0,std::popcount(unsigned(guard)),guard));
            int star=-1,converted=0;
            for(auto [from,to]:c.anomaly_conversion[s]) if(to==33 && from!=33){
                star=from; ++converted;
            }
            if(converted==1) common.push_back(make(Layers,s,223401,0,1,star));
            if(converted>1){
                int energy=number(c.plugin_storage,1089500+s);
                for(const auto& host:c.seerRobot[s].elfPets)
                    if(host.soulMark.id==2234 && host.soulmark_storage.contains(223402))
                        energy=number(host.soulmark_storage,223402);
                if(energy>0) common.push_back(make(Layers,s,223402,0,energy));
            }
            for(int i=0;i<6;i++) store<State21::Soul>(c,t,c.seerRobot[s].elfPets[i].soulmark_storage,s,i);
            store<State21::Stage>(c,t,c.seerRobot[s].elfPets[c.on_stage[s]].on_stage_storage,s,c.on_stage[s]);
            const auto& pet=c.seerRobot[s].elfPets[c.on_stage[s]];
            for(auto [kind,bank]:{std::pair{Shielded,&pet.shield_bank_},{Cover,&pet.hood_bank_}})
                for(int i=0;i<bank->count();i++) if(auto& sh=*bank->at_index(i);sh.quantity>0)
                    common.push_back(make(kind,s,sh.source_id,sh.duration,sh.quantity,sh.priority));
        }
        store<State21::World>(c,t,c.plugin_storage,0,0);
        // 在场的虚拟异常按来源和受方读，换下的计数仍走宠物自己的持久存储。
        for(const auto& v:c.anomaly_view_layers){
            if(v.layers<=0) continue;
            const auto* entry=t.place(v.effect_id,State21::View);
            if(!entry) continue;
            const auto& d=t.states[entry->state];
            const Row row=make(Layers,v.side,v.effect_id,0,v.layers);
            if(d.self) private_rows[v.side].push_back(row);
            if(d.other) private_rows[1-v.side].push_back(row);
        }
        for(int s:{0,1}){
            auto& v=seen[s][c.on_stage[s]];
            for(auto& r:v.marks) (r[13]&veil?covered[s]:common).push_back(r);
            private_rows[s].insert(private_rows[s].end(),v.exact.begin(),v.exact.end());
        }
        rules(c,t);
        windows(c,t);
        // 词表外的来源改成未知行。换下的精灵的印记在场时已查过。
        const auto check=[&](Row& r){
            const int id=r[2]+(r[12]<<16);
            if(!id||t.has(id)) return;
            misses.add("来源 "+std::to_string(id),"第 "+std::to_string(c.roundCount)+" 回合，"+std::to_string(r[1])+" 号席在场精灵 "+
                std::to_string(c.seerRobot[r[1]].elfPets[c.on_stage[r[1]]].id)+"，效果类别 "+std::to_string(r[0]));
            r[2]=t.unknown&65535; r[12]=t.unknown>>16;
        };
        for(auto list:{&common,&private_rows[0],&private_rows[1],&covered[0],&covered[1]}) for(auto& r:*list) check(r);
        for(int s:{0,1}) for(auto& r:seen[s][c.on_stage[s]].marks) check(r);
        if(with_priority)priorities(const_cast<BattleContext&>(c),t); // 只借用 ws，用完还原
    }
    void write(const BattleContext& c,int me,const Tables& t,const PublicMemory& memory,
               const std::vector<int> (&used)[2][6],const unsigned char* mask,float* x,int limit) {
        int foe=1-me,round=c.roundCount;
        auto& effects=scratch;
        effects.clear();
        const auto count=common.size()+private_rows[me].size()+covered[foe].size();
        if(count>effects.capacity())effects.reserve(std::max(count,effects.capacity()*2));
        for(const List* list:{&common,&private_rows[me],&covered[foe]})
            if(!list->empty())effects.insert(effects.end(),list->begin(),list->end());
        for(int s:{me,foe}){
            auto& v=seen[s][c.on_stage[s]];
            std::copy(v.clock.begin(),v.clock.end(),x+clock_col+45*(s!=me));
        }
        for(int i=0;i<int(memory.known[foe].size());i++){
            auto& item=memory.known[foe][i];
            auto& v=seen[foe][item.slot];
            auto y=x+known+i*55;
            y[0]=1; y[1]=item.fraction; y[2]=v.shield; y[3]=v.cover;
            std::copy(v.clock.begin(),v.clock.end(),y+4);
            int j=0;
            for(int id:used[foe][item.slot]){
                // 固定列放先亮出的五招；替换、变形带来的更多招式各出一行。
                if(j<5) y[49+j++]=v.uses.at(id);
                else{
                    auto r=make(Moved,foe,t.moved+t.move(id,misses,c.seerRobot[foe].elfPets[item.slot].id,round),0,v.uses.at(id));
                    r[8]=i+1; effects.push_back(r);
                }
            }
            y[54]=v.soul;
            if(item.slot!=c.on_stage[foe]) for(auto row:v.marks){
                row[8]=i+1;
                effects.push_back(row);
            }
        }
        Preview::write(c,me,preview.level[me],preview.sure[me],mask,x);
        // 先保留在场效果，再按类别、剩余时间和完整行稳定排序。无散列表次序依赖。
        for(auto& r:effects){
            if(r[13]&slotted){ // 对手的槽位不公开，换成它是第几只亮相的
                const int at=(r[6]-1)/5,skill=(r[6]-1)%5; r[13]&=~slotted; r[6]=0;
                for(int i=0;i<int(memory.known[foe].size());i++) if(memory.known[foe][i].slot==at) r[6]=1+i*5+skill;
            }
            r[1]=r[1]!=me; r[3]=r[3]!=me;
            if(c.max_rounds>0&&r[4]>c.max_rounds-round){r[4]=0;r[13]|=128;}
        }
        std::sort(effects.begin(),effects.end(),[](const Row& a,const Row& b){
            if(a[8]!=b[8])return a[8]<b[8];
            if(a[0]!=b[0])return a[0]<b[0];
            if(a[4]!=b[4])return a[4]<b[4];
            return a<b;
        });
        x[total]=effects.size(); x[total+1]=std::max(0,int(effects.size())-limit);
        for(int i=0;i<std::min(limit,int(effects.size()));i++)
            std::copy(effects[i].begin(),effects[i].end(),x+rows+i*width);
    }
};
}
