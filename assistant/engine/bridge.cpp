// One live session per Arena. Keep the training Game, RNG, recorder and observer.
#include <nlohmann/json.hpp>
#include <effects/event_center.h>
static thread_local nlohmann::json trace;
static void tap(const BattleEvent& e){
    using T=EventType;
    const char* kind=e.type==T::EVENT_TAKE_DAMAGE?"damage":
        e.type==T::EVENT_HEAL_RESTORED?"heal":e.type==T::EVENT_SKILL_USED?"skill":
        e.type==T::EVENT_STAT_CHANGED?"stage":e.type==T::EVENT_ANOMALY_APPLIED?"status":
        e.type==T::EVENT_ENTER_STAGE?"enter":nullptr;
    if(kind) trace.push_back({{"kind",kind},{"actor",e.actor},{"target",e.target},
        {"amount",e.amount},{"fsm",e.state},{"damage_kind",e.damage_kind},
        {"skill",e.skill_id},{"stat",e.stat_index},{"delta",e.level_delta}});
}
#define EVENT_PROBE(game,event) tap(event)
#include "cache_readonly.h"
#include "arena.cpp"
#include <functional>
extern thread_local std::function<void(int,const BattleWorkspace&,int)> observe_speed;
#include <fsm/battle_mutate.h>
#include <mistike_runtime.h>
#include <qiling_runtime.h>
#include <gaia_wudao_runtime.h>
#include <leichen_runtime.h>
#include <sqlite3.h>
#include <set>
#include <effects/duel_defeat.h>
#include "marks85.h"
#include "soul_lib/add02_water.h"
#include "buffs85.h"
#include "life119.h"
#include <xuan_public_pp.h>
void observed_switch(BattleContext&,int,int,bool);

// This versioned DB never changes in place. Avoid a Windows file lock round trip
// per read transaction. Do not affect other SQLite clients or writable databases.
extern "C" int __real_sqlite3_open_v2(const char*,sqlite3**,int,const char*);
extern "C" int __wrap_sqlite3_open_v2(const char* file,sqlite3** db,int flags,const char* vfs){
    if(flags!=SQLITE_OPEN_READONLY||!std::string_view(file).ends_with("seer_unity.sqlite"))
        return __real_sqlite3_open_v2(file,db,flags,vfs);
    auto uri=std::string("file:")+file+"?immutable=1";
    int rc=__real_sqlite3_open_v2(uri.c_str(),db,flags|SQLITE_OPEN_URI,vfs);
    if(rc==SQLITE_OK)rc=sqlite3_exec(*db,"PRAGMA cache_size=-65536",nullptr,nullptr,nullptr);
    return rc;
}

namespace {
const char* sides[]={"player","enemy"};
const char* stats[]={"atk","sp_atk","def","sp_def","spd","acc"};
void require_ok(bool b,const char* reason){if(!b)throw std::runtime_error(reason);}

thread_local json battle_titles;
void apply_title(BattlePetMessage& msg,int side){
    if(!battle_titles.is_array() || !battle_titles.at(side).is_array())return;
    const auto& title=battle_titles.at(side);
    int target=title.at(1);
    if(msg.cultivate_cfg.cultivate && (!target||target==msg.pet_id))
        msg.cultivate_cfg.title_id=title.at(0);
}
// [阵营,精灵] 两侧各自保留已公开的版本，不能以对面的同种精灵覆盖本方。
thread_local std::map<std::pair<int,int>,int> default_souls;
void set_soul(ElfPet& pet,int side,int requested){
    auto& soul=pet.soulMark;
    default_souls.try_emplace({side,pet.id},soul.id);
    if(requested<=0||requested==soul.id)return;
    auto rows=official_data::OfficialDataStore::instance().repository().load_soul_mark_displays_by_monster(pet.id);
    auto it=std::ranges::find(rows,requested,&official_data::SoulMarkDisplayRecord::effect_id);
    // 使用该精灵自己的行参、标签和程序。找不到对应行也不能悄悄升级。
    if(it==rows.end()){
        soul=SoulMark{};
        soul.id=requested;
    }else{
        soul=SoulMark(requested,pet.name+"魂印",it->tips_plain,EffectArgs(it->args));
        soul.kind_tags=it->kind_tags;
    }
    soul.monster_id=pet.id;
}
json soul_report(const BattleContext& c){
    static const auto ids=SoulMarkManager::getInstance().registered_soulmark_ids();
    json used=json::array();
    for(int s:{0,1})for(auto& pet:c.seerRobot[s].elfPets)if(pet.id>0){
        auto it=default_souls.find({s,pet.id});
        if(it==default_souls.end())continue;
        auto& soul=pet.soulMark;
        bool supported=std::ranges::find(ids,soul.id)!=ids.end()&&(soul.has_program_||soul.effect);
        used.push_back({s,pet.id,soul.id,it->second,supported});
    }
    return used;
}
// 保留真实身份和系别。同一个估计模板可能对应多只精灵，绝不能据此合并槽位。
thread_local std::map<int,std::set<int>> shown151;
void identity151(ElfPet& e,int id,int side){
    if(id<=0||id==e.id)return;
    auto mon=official_data::OfficialDataStore::instance().repository().load_monster(id);
    if(mon){
        e.name=mon->name;
        e.elementalAttributes={mon->type,mon->secondary_type};
    }
    e.id=id;
    default_souls[{side,id}]=e.soulMark.id;
    if(side)shown151.try_emplace(id);
}
Entry public_pet(const Catalog& cat,int idx,int soul,const json& ev,int real,int revealed_trait){
    // 库坦没有模型档位。保留模型的未知精灵编码，用官方种族值和已公开的血条，不虚构技能。
    if(idx==-4503){
        auto& repo=official_data::OfficialDataStore::instance().repository();
        auto mon=repo.load_monster(-idx);
        require_ok(bool(mon),"monster");
        auto rows=repo.load_soul_mark_displays_by_monster(mon->id);
        require_ok(!rows.empty(),"soul");
        auto e=PetFactory::create_empty_pet();
        e.id=mon->id;e.name=mon->name;e.elementalAttributes={mon->type,mon->secondary_type};
        int base[]={mon->atk,mon->sp_atk,mon->def,mon->sp_def,mon->spd,mon->hp};
        // 与 PetFactory::create_numerical_base 的竞技满级、未公开培养部分同口径。
        // 种族值不是满级面板。天赋31，非体力项再加5，体力项再加110。
        // 不臆测学习力、性格、刻印或配招。登场包的实测体力和上限优先。
        bool known=ev.is_array()&&ev.size()==6;
        int total=0;
        if(known)for(auto& v:ev){
            if(!v.is_number_integer()||v<0||v>255){known=false;break;}
            total+=v.get<int>();
        }
        known=known&&total<=510;
        for(int i=0;i<6;++i){
            int training=known?ev[i].get<int>()/4:0;
            e.numericalBase.arr[i]=base[i]*2+training+31+(i==5?110:5);
        }
        BattlePetMessage msg;msg.pet_id=e.id;
        if(revealed_trait>0){
            auto row=repo.load_common_trait(revealed_trait);
            require_ok(bool(row),"public trait");
            e.commonTrait={row->id,row->effect_id,row->description,row->star_level,row->intro,row->args};
            msg.common_trait_id=row->id;
        }
        msg.cultivate_cfg.cultivate=true;
        apply_title(msg,1);
        if(msg.cultivate_cfg.title_id>0){
            auto title=repo.load_title(msg.cultivate_cfg.title_id);
            if(title&&(!title->target_monster||title->target_monster==e.id))
                for(int i=0;i<6;++i)e.numericalBase.arr[i]+=title->stats[i];
        }
        e.numericalProperties=e.numericalBase;e.hp=e.numericalBase.arr[5];
        default_souls[{1,e.id}]=rows.back().effect_id;
        set_soul(e,1,soul>0?soul:rows.back().effect_id);
        return {msg,std::move(e)};
    }
    // 已露面种类用 280 档估算，不装模板的特性、抗性或配招。
    auto msg=cat.entries.at(idx).msg;
    apply_title(msg,1);
    msg.common_trait_id=revealed_trait;  // 只收已亮相者明确公开的档位。
    msg.cultivate_cfg.resist={};
    auto e=PetFactory::create_pet(msg);
    if(real>0&&real!=e.id){
        identity151(e,real,1);
        return {msg,std::move(e)};
    }
    set_soul(e,1,soul);
    for(auto& h:e.skills) h=Skills(Skills::EmptyPetTag{});
    // 2510 只对未公开的技能格抽取匿名 PP，不从模板读技能或 PP 上限。
    if(e.soulMark.id==2510)e.soulmark_storage[992510040]=true;
    msg.chosen_skills_id={};
    e.has_hp_consume_kit=false;
    return {msg,std::move(e)};
}

// A death first observed *after* the FSM finished the round requires the
// normal replacement mask, but must not run the round completion again.
thread_local bool late=false;
// Keep only the delta of the actual incoming slot. Never carry the last
// occupant's icons forward. This state travels with the foreground/shadow view.
struct EntryIcons {
    int slot=-1;
    std::set<int> fresh;
};
thread_local std::array<EntryIcons,2> entry_icons;
// Only a previous settlement for the same recipient can certify the old cap.
thread_local std::array<std::map<int,int>,2> settled_caps;
std::set<int> slot_icons(BattleContext& c,int s,int slot){
    // signs() reads the current slot. Restore the index even if decoding fails.
    struct Restore { int& index; int saved; ~Restore(){index=saved;} } restore{c.on_stage[s],c.on_stage[s]};
    c.on_stage[s]=slot;
    std::set<int> ids;
    for(const auto& m:signs(c,s))if(!m.value("engine_mark",false))ids.insert(m.at("id").get<int>());
    return ids;
}
void record_entry(BattleContext& c,int s,int slot,const std::set<int>& prior,const json& action){
    if(c.on_stage[s]!=slot)return;
    auto& delta=entry_icons[s];
    delta={slot,slot_icons(c,s,slot)};
    for(int i:prior)delta.fresh.erase(i);
    // 2407 may already include the temporary cap. If it still reports the
    // known pre-blessing cap, retain the grant so expiry removes it only once.
    if(delta.fresh.contains(84)&&action.contains("arrival")&&action.at("arrival").contains("max_hp")){
        const int reported=action.at("arrival").at("max_hp");
        const auto prior_cap=settled_caps[s].find(c.getPet(s).id);
        if(prior_cap==settled_caps[s].end()||reported!=prior_cap->second)
            c.getPet(s).numericalBase.arr[5]=reported;
    }
}
// 对面换下后只保留最后一次真服确认的血量，不能把模拟的后备阵亡当作事实。
thread_local std::map<int,int> last_visible_hp;

Skills observed_move(int id){
    try{return Skills(id);}
    catch(const std::runtime_error&){
        Skills h(Skills::EmptyPetTag{});
        h.id=id; // keep its physical slot, mask it in policy.py
        return h;
    }
}

// Only five base stats can change on observation. Preserve temporary modifiers,
// max-HP effects and the actual HP reference. A later entrant skips ctor gear.
thread_local std::map<int,std::array<int,5>> installed;
void panel123(ElfPet& pet,const json& values,bool fresh){
    if(!values.is_array()||values.size()!=6)return;
    for(auto& v:values)if(!v.is_number_integer()||v<=0||v>=10000)return;
    auto [it,first]=installed.try_emplace(pet.id);
    for(int i=0;i<5;i++){
        int value=values.at(i);
        int delta=value-(first?pet.numericalBase.arr[i]:it->second[i]);
        pet.numericalBase.arr[i]+=delta;
        pet.numericalProperties.arr[i]+=delta;
        it->second[i]=value;
    }
    if(fresh)pet.hp=pet.numericalBase.arr[5]=values.at(5).get<int>();
}

// 对方公开招式永久替换未公开的估计格。不能让模板占满五格后挤掉实际出招。
void reveal151(ElfPet& e,int id){
    auto known=shown151.find(e.id);
    if(known==shown151.end()||id<=0||known->second.contains(id))return;
    auto it=std::ranges::find(e.skills,id,&Skills::id);
    if(it==e.skills.end()){
        it=std::ranges::find_if(e.skills,[&](const auto& h){return !known->second.contains(h.id);});
        if(it==e.skills.end())return;
        *it=observed_move(id);
    }
    known->second.insert(id);
}

// Layout is p[4..15] then this pet's complete immunity. Validate before
// mutating the plan. The opponent never has an input here.
int resist_own(int* p,const json& row){
    require_ok(row.is_array() && row.size()==13,"resistance width");
    for(int j=0;j<13;++j){
        require_ok(row.at(j).is_number_integer(),"resistance value");
        int v=row.at(j);
        require_ok(j<12 && !(j%2) ? is_valid_abnormal_status_id(v) : v>=0 && v<=100,"resistance range");
        if(j<12)p[4+j]=v;
    }
    return row.at(12).get<int>();
}

void start(Batch& b,const json& in){
    entry_icons={};
    settled_caps={};
    installed.clear();
    shown151.clear();
    late=false;
    last_visible_hp.clear();
    default_souls.clear();
    battle_titles=in.value("titles",json::array({nullptr,nullptr}));
    configure(in.at("bindings"));
    b.games[0].reset();
    auto& entries=b.cat.entries;
    const auto count=entries.size();
    int plan[210]{};
    for(int s:{0,1}){
        int* row=plan+105*s;
        row[96]=in.at("suit").at(s);
        row[97]=in.at("glasses").at(s);
        for(int k=0;k<6;++k)row[99+k]=in.at("stock").at(s).at(k);
    }
    const auto& own=in.at("own");
    require_ok(own.size()==6,"party");
    int immunity[6];
    for(int i=0;i<6;++i){
        plan[i*16]=own.at(i);
        immunity[i]=resist_own(plan+i*16,in.at("own_resist").at(i));
    }
    try{
        for(int i=0;i<6;++i){
            auto copy=entries.at(plan[i*16]);
            if(in.contains("panels")&&!in.at("panels").at(i).is_null()){
                auto& panel=in.at("panels").at(i);
                copy.msg.cultivate_cfg={};
                for(int j=0;j<6;++j)copy.msg.numerical_base[j]=panel.at(j);
            }else apply_title(copy.msg,0);
            if(in.contains("own_traits") && !in.at("own_traits").at(i).is_null())
                copy.msg.common_trait_id=in.at("own_traits").at(i).get<int>();
            copy.pet=PetFactory::create_pet(copy.msg);
            if(in.contains("own_real")&&in.at("own_real").at(i)!=copy.pet.id)
                identity151(copy.pet,in.at("own_real").at(i),0);
            else if(in.contains("souls"))set_soul(copy.pet,0,in.at("souls").at(i));
            const auto& slots=in.at("skills").at(i);
            for(int j=0;j<5;++j){
                if(j>=int(slots.size())){
                    copy.pet.skills[j]=Skills(Skills::EmptyPetTag{});
                    continue;
                }
                int id=slots.at(j);
                if(copy.pet.skills[j].id!=id)copy.pet.skills[j]=observed_move(id);
            }
            entries.push_back(std::move(copy));
            plan[i*16]=int(entries.size()-1);
        }
        plan[105]=int(entries.size());
        entries.push_back(public_pet(b.cat,in.at("foe"),in.value("lead_soul",0),in.value("lead_ev",json{}),in.value("real_lead",0),in.value("revealed_trait",0)));
        if(in.contains("lead_panel")){
            panel123(entries.back().pet,in.at("lead_panel"),true);
            // lead_panel is pre-equipment. Subsequent observations are fully dressed.
            auto& base=installed[entries.back().pet.id];
            for(int i=0;i<5;i++)base[i]=in.at("lead_dressed").at(i);
        }
        auto unknown=PetFactory::create_empty_pet();
        // Only encode roster occupancy for the FSM's allive() predicate. No species,
        // moves, soul, damage, actual HP or HP estimate for an unrevealed reserve.
        for(int i=1;i<6;++i){
            unknown.hp=int(i<in.at("size").get<int>());
            plan[105+i*16]=int(entries.size());
            entries.push_back({{},unknown});
        }
        b.games[0]=std::make_unique<Game>(b.cat,plan,in.at("seed").get<unsigned>(),immunity);
    }catch(...){while(entries.size()>count)entries.pop_back();throw;}
    // No reference to a temporary entry may outlive this constructor.
    auto& live=*b.games[0];
    for(int i=0;i<6;++i){
        live.opening[16*i]=live.build[0][i]=own.at(i);
        live.opening[105+16*i]=live.build[1][i]=i?-1:in.at("foe").get<int>();
    }
    while(entries.size()>count)entries.pop_back();
    trace=json::array();
}

json read_state(const Game& g){
    auto& c=g.ctx();
    json out={{"finished",c.currentState==State::FINISHED},{"round",c.roundCount},
              {"max_rounds",c.max_rounds},
              {"events",trace},{"replace",json::array()}};
    for(int s:{0,1}){
        int i=c.on_stage[s];
        auto& e=c.seerRobot[s].elfPets[i];
        auto& p=out[sides[s]];
        p={{"pet_id",e.id},{"hp",e.hp},{"max_hp",e.numericalBase.arr[5]},
           {"stages",json::object()},{"statuses",json::array()},{"signs",json::array()},
           {"skills",json::array()},{"soul",e.soulMark.id}};
        for(int k=0;k<6;++k)p["stages"][stats[k]]=c.ability_levels[s][k];
        for(int k=0;k<45;++k){
            int turns=c.abnormal_status_end_round[s][k]-c.roundCount;
            if(turns>0)p["statuses"].push_back({{"id",k},{"turns",turns}});
        }
        // 五门必杀的控制绑在受术方。读取仍有效的窗口，不把所有臣服当硬控。
        if(!s && !p["statuses"].empty()){
            for(const auto& [st,both]:c.skills_effects.all()){
                if(st!=State::BATTLE_FIRST_ACTION_START)continue;
                for(const auto& [key,node]:both[s]){
                    if(node->getEffectId()!=2529 || node->isExpired(c.roundCount) ||
                       node->getRegisteredRound()>c.roundCount ||
                       node->valid_id_!=c.round_effect_valid_id[s])continue;
                    const auto& args=node->getEffect()->args;
                    if(args.int_count<3)continue;
                    for(const auto& status:p["statuses"])
                        if(status.at("id")==args.int_args[2])p["action_locked"]=true;
                }
            }
        }
        const auto& foe=c.seerRobot[1].elfPets[c.on_stage[1]];
        if(!s && e.hp>0 && foe.hp>0){
            // 决斗中，或带落败对上艾欧丽娅，只能出第五招。最后一只不受落败限制。
            const bool duel=add19::count(e,"骑士决斗");
            const auto& team=c.seerRobot[0].elfPets;
            const bool others=std::count_if(team.begin(),team.end(),[](const auto& q){return q.hp>0;})>1;
            if(duel || (add19::count(e,"骑士决斗·落败") && foe.id==4911 && others)){
                if(!add19::fifth_ready(&c,0))p["duel_locked"]=e.skills[4].id>0?"empty":"none";
                else if(duel && e.on_stage_storage.contains(2516))p["duel_fifth"]=e.skills[4].id;
            }
        }
        p["signs"]=signs(c,s);
        auto& res=e.damage_resist;
        p["damage_resist"]={res.crit_pct,res.fixed_pct,res.percent_pct};
        p["shield"]=e.shield_bank_.total();
        p["const_shield"]=e.hood_bank_.total();
        for(auto& h:e.skills)if(!s||h.id>0){
            json effects=json::array();
            for(auto& r:h.rawEffectRecords)effects.push_back(r.effect_id);
            p["skills"].push_back({{"id",h.id},{"pp",h.pp},{"effects",effects}});
        }
        if(c.currentState==State::CHOOSE_AFTER_DEATH&&server::player_must_switch_pet(c,s))
            out["replace"].push_back(sides[s]);
        if(!s){
            p["bench_hp"]=json::array();
            for(auto& a:c.seerRobot[s].elfPets)
                p["bench_hp"].push_back({{"pet_id",a.id},{"hp",a.hp},{"max_hp",a.numericalBase.arr[5]}});
            // 场下六只的剩余次数。真包只给在场那只，场下沿用引擎记录。
            p["bench_pp"]=json::array();
            for(auto& a:c.seerRobot[s].elfPets){
                json row={{"pet_id",a.id},{"lost",add19::count(a,"骑士决斗·落败")>0},{"pp",json::array()}};
                for(auto& h:a.skills)row["pp"].push_back(h.id>0?h.pp:0);
                p["bench_pp"].push_back(std::move(row));
            }
            p["can_use"]=std::any_of(e.skills.begin(),e.skills.end(),[&](const auto& h){
                return h.id>0&&h.query_selectable(&c,s)==SkillSelectionResult::SELECTABLE;});
        }
    }
    return out;
}

void hp(ElfPet& e,const json& data){
    if(data.contains("damage_resist")){
        const auto& values=data.at("damage_resist");
        require_ok(values.size()==3,"damage resist");
        for(auto& v:values)require_ok(v.is_number_integer()&&v>=0&&v<=35,"damage resist");
        e.damage_resist={values[0].get<int>(),values[1].get<int>(),values[2].get<int>()};
    }
    // 2595 是合计值。不动总数吻合的来源和时长。少了只补差额，多了按原消耗顺序扣。
    auto align_bank=[&](ShieldBank& bank,const char* name){
        if(!data.contains(name))return;
        int amount=data.at(name);
        require_ok(amount>=0&&amount<100000,"shield");
        int missing=amount-bank.total();
        if(missing<0)bank.consume(-missing);
        if(missing>0)bank.add(0,missing,0,0);
    };
    align_bank(e.shield_bank_,"shield");
    align_bank(e.hood_bank_,"const_shield");
    if(e.id==3788&&data.contains("xin_hp")){
        int count=data.at("xin_hp");
        auto it=std::ranges::find(e.marks,403,&Mark::id);
        if(it!=e.marks.end())it->count=count;
        else e.marks.emplace_back(403,"辛",count);
    }
    if(data.contains("max_hp")){
        int maximum=data.at("max_hp");
        require_ok(maximum>0&&maximum<100000,"max hp");
        e.numericalBase.arr[5]=maximum;
    }
    if(data.contains("hp")){
        int value=data.at("hp");
        require_ok(value>=0&&value<100000,"hp");
        e.hp=value;
    }
}
int action(Game&,int,const json&);
void align(Game& g,int s,const json& p,bool death){
    auto& c=const_cast<BattleContext&>(g.ctx());
    int next=action(g,s,p)-5;
    require_ok(next>=0&&next<6,"switch slot");
    int active[]={c.on_stage[0],c.on_stage[1]};
    std::set<int> prior;
    if(death)prior=slot_icons(c,s,next);
    // 2476 只在正常死亡补位时由 entry_window 再顺延一轮。
    // 模拟已结束上轮、实包才纠正死亡时，当前轮就是补位后第一轮。
    // 保留 DEATH 成因，只在这次补登场期间恢复已到达的选招阶段。
    // 迟到的阵亡已推进轮次，所有按登场轮计时的效果都从本轮开始。
    if (late && death && c.currentState==State::CHOOSE_AFTER_DEATH) {
        struct Restore {
            BattleContext& context;
            State state;
            ~Restore() { context.currentState=state; }
        } restore{c,c.currentState};
        c.currentState=State::OPERATION_CHOOSE_SKILL_MEDICAMENT;
        observed_switch(c,s,next,death);
    } else {
        observed_switch(c,s,next,death);
    }
    if(death)record_entry(c,s,next,prior,p);
    g.consume(active);
    g.memory.reveal(c,s,next);
}

void resume(BattleContext& c){
    c.finish_flag=false;
    c.currentState=State::OPERATION_CHOOSE_SKILL_MEDICAMENT;
    c.reset_operation_collection();
    c.set_current_player(0);
    c.m_buffer.clear();
    c.is_empty=true;
    late=false;
}
// 1930 神羽。开场已有宿主走原生 2346。未公开的后备不能填入宠物槽，
// 只在收到公开印记后补队伍结算。与 k415_2346_feather_tick 同时点。
constexpr int featherKey(int s){return 1023460005+16*s;}
constexpr int supportKey(int s){return 1023460009+16*s;}
EffectResult support155(BattleContext* c,const EffectArgs& args){
    const int s=args.int_args[0];
    auto& pet=c->getPet(s);
    auto& store=c->plugin_storage;
    const int left=visible::number(store,featherKey(s));
    const int cap=resolve_pet_max_hp(pet);
    if(left<=0 || pet.id==4732 || pet.hp<=0 || pet.hp*2>=cap)return EffectResult::kOk;
    const auto& pets=c->seerRobot[s].elfPets;
    const auto host=std::ranges::find(pets,4732,&ElfPet::id);
    const int target=host==pets.end()?visible::number(store,supportKey(s)):host->hp;
    if(target>pet.hp && !gaia_bench_target_locked(c,s)){
    // DES 552：场下神羽指定在场队友时先判水之掩藏，取消后不耗羽。
        if (add02_water_blocks(c, s, s)) return EffectResult::kOk;
        store[featherKey(s)]=left-1;
        pet.hp=std::min(cap,target);
    }
    return EffectResult::kOk;
}
void observe155(BattleContext& c,int s,const json& p){
    if(!p.contains("feather_hp") || visible::number(c.plugin_storage,featherKey(s))<=0)return;
    int estimate=p.at("feather_hp");
    if(estimate<=0 || estimate>=100000)return;
    auto& pets=c.seerRobot[s].elfPets;
    if(std::ranges::find(pets,4732,&ElfPet::id)!=pets.end())return;
    if(!c.plugin_storage.insert_or_assign(supportKey(s),estimate).second)return;
    constexpr State when=State::BATTLE_OLD_ROUND_END_2;
    Effect e(2346,0,s,-1,EffectArgs(std::vector<int>{s}),support155);
    auto node=std::make_unique<ContinuousEffect>(std::move(e),when,s,-1,c.roundCount);
    node->scope_=EffectScope::TEAM;
    c.register_soulmark_effect(when,s,std::move(node));
}

// 魂印 1919、1663：击败对手后，对手下只登场精灵失神且随机 N 招次数归零。
// 宿主可能一直没露面。只由调用者凭公开证据登记，不往宠物槽填这只精灵。
// row 是官方魂印参数行：第 3 格失神概率，第 4 格招数。空行表示宿主已倒下，停用。
// due 表示这次击败已公开发生，模拟漏判阵亡时由调用者补上。
void next_entry_loss(BattleContext& c,int s,const std::vector<int>& row,bool due){
    const int key=1019190+2*s,pending=key+1;
    if(due)c.plugin_storage[pending]=true;
    const bool known=c.plugin_storage.contains(key);
    c.plugin_storage[key]=row;
    if(row.empty() || known)return;
    require_ok(row.size()==8 && row[3]>0 && row[3]<=5,"entry loss row");
    c.event_center_.register_watcher(EventType::EVENT_DEATH,s,c.roundCount,0,false,
        [s,pending](BattleContext* b,const BattleEvent& e){
            if(e.actor==s && e.target==1-s)b->plugin_storage[pending]=true;
        },WatcherScope::TEAM,0,1919,BattleCallbackCopy::Audited);
    c.event_center_.register_watcher(EventType::EVENT_ENTER_STAGE,s,c.roundCount,0,false,
        [s,key,pending](BattleContext* b,const BattleEvent& e){
            if(e.actor!=1-s || !b->plugin_storage.erase(pending))return;
            const auto row=std::any_cast<std::vector<int>>(b->plugin_storage.at(key));
            if(row.empty())return;
            const auto& pet=b->getPet(1-s);
            std::vector<int> open;
            for(int i=0;i<5;++i)if(pet.skills[i].id>0 && pet.skills[i].pp>0)open.push_back(i);
            for(int i=0;i<row[3] && i<int(open.size());++i){
                std::swap(open[i],open[choose_soul_range(*b,1919,0,s,1-s,i,int(open.size())-1,ChanceSingleton::SkipDraw)]);
                g_core->pp_zero_slot(b,1-s,open[i],s);
            }
            g_core->apply_anomaly_checked(b,1-s,int(AbnormalStatusId::Distraction),
                random_anomaly_duration(),s,row[2],ChanceSource::SoulMark);
        },WatcherScope::TEAM,0,1919,BattleCallbackCopy::Audited);
}

// 魂印 2378 的击败奖励直接写入六项数值，校准血量和印记不会还原其余五项。
// 只在同次结算明确推翻本次所有击败时撤回。单次增量取实际变化，保留此前奖励。
struct Reward2378 {
    int slot, kills, cap;
    std::array<int,5> base;
};
thread_local std::optional<Reward2378> reward2378[2];
constexpr int killKey2378=2378*100+92; // zha_liumeng_curse.cpp kZhaStatBoostKey
void remember2378(const BattleContext& c,int side){
    reward2378[side].reset();
    const auto& pet=c.seerRobot[side].elfPets[c.on_stage[side]];
    if(pet.soulMark.id!=2378 || pet.hp<=0)return;
    Reward2378 r{c.on_stage[side],visible::number(pet.soulmark_storage,killKey2378),
                 pet.numericalBase.arr[5],{}};
    std::copy_n(pet.numericalBase.arr,5,r.base.begin());
    reward2378[side]=r;
}
void reconcile2378(BattleContext& c,int side,const json& state){
    auto pending=std::exchange(reward2378[side],std::nullopt);
    if(!pending || !state.contains(sides[side]) || !state.contains(sides[1-side]))return;
    auto& r=*pending;
    auto& pet=c.getPet(side);
    const auto& own=state.at(sides[side]);
    const auto& other=state.at(sides[1-side]);
    if(c.on_stage[side]!=r.slot || pet.soulMark.id!=2378 || pet.hp<=0 ||
       !own.contains("max_hp") || own.at("max_hp")!=r.cap || own.at("pet_id")!=pet.id ||
       !other.contains("hp") || other.at("hp")<=0 || other.at("pet_id")!=c.getPet(1-side).id ||
       c.getPet(1-side).hp>0)return;
    const int delta=pet.numericalBase.arr[5]-r.cap;
    if(delta<=0 || visible::number(pet.soulmark_storage,killKey2378)<=r.kills)return;
    for(int i=0;i<5;++i)if(pet.numericalBase.arr[i]-r.base[i]!=delta)return;
    for(int i=0;i<5;++i){
        pet.numericalBase.arr[i]=r.base[i];
        pet.numericalProperties.arr[i]-=delta;
        c.ws.battle_attrs[side].arr[i]-=delta;
    }
    if(r.kills)pet.soulmark_storage[killKey2378]=r.kills;
    else pet.soulmark_storage.erase(killKey2378);
}

// 神殇当回合放逐了谁，以真服给的可换名单为准。锁位和 33894 读的位图一起改，下回合仍由魂印重掷。
void publish_exile(Game& g,const std::vector<int>& free){
    auto& c=const_cast<BattleContext&>(g.ctx());
    auto& pets=c.seerRobot[0].elfPets;
    int mask=0;
    for(int k=0;k<6;++k){
        auto& e=pets[k];
        e.is_locked=k!=c.on_stage[0]&&e.hp>0&&std::ranges::find(free,e.id)==free.end();
        if(e.is_locked)mask|=1<<k;
    }
    qiling::publish_exile_mask(c.plugin_storage,0,mask);
}

void correct(Game& g,const json& state,bool live){
    auto& c=const_cast<BattleContext&>(g.ctx());
    if(!live)for(int side:{0,1})reconcile2378(c,side,state);
    if(state.contains("round")){
        resume(c);
        c.roundCount=state.at("round");
    }
    for(int s:{0,1}){
        if(!state.contains(sides[s]))continue;
        auto& p=state.at(sides[s]);
        auto& pets=c.seerRobot[s].elfPets;
        if(p.contains("align")&&c.getPet(s).id!=p.at("pet_id"))
            align(g,s,p.at("align"),c.getPet(s).hp<=0);
        auto& e=pets.at(c.on_stage[s]);
        require_ok(p.at("pet_id")==e.id,"active");
        // A real KO missed by the simulation bypasses BATTLE_AFTER_DEFEATED.
        // Recover only the blessing on that transition, before the dying
        // pet's core is cleared. Native 2215 owns the handoff and duration.
        const bool missed_flower=!live && e.soulMark.id==2215 && e.hp>0 &&
            p.contains("hp") && p.at("hp")==0 && !c.pet_death_notified[s][c.on_stage[s]];
        // A sparse 2407 replacement describes the entrant before its new tree.
        // Retain the native grant only if both reported numbers are pre-grant.
        const auto& incoming=entry_icons[s];
        const int tree=live && e.id==3739 && incoming.slot==c.on_stage[s] &&
            incoming.fresh.contains(143) && !p.contains("statuses")
            ? visible::number(c.plugin_storage,21901100+s) : 0;
        const int entered_hp=e.hp;
        const int entered_cap=e.numericalBase.arr[5];
        const bool keep_tree=tree>0 && p.contains("hp") && p.contains("max_hp") &&
            p.at("hp")==entered_hp-tree && p.at("max_hp")==entered_cap-tree &&
            p.at("hp")>0;

        if(p.contains("bench_hp"))for(auto& v:p.at("bench_hp")){
            auto it=std::ranges::find(pets,v.at("pet_id").get<int>(),&ElfPet::id);
            if(it==pets.end()||it->id<=0)continue;
            hp(*it,v);
        }
        if(s&&p.contains("panel123"))panel123(e,p.at("panel123"),false);
        // 无为觉者首发时，开战改写用的是估算培养。第一次实报的上限
        // 才是六项共同值。此后换人、回血、体力上限改变都不能重置五维。
        if(e.soulMark.id==2260 && p.contains("max_hp") && !live &&
           c.roundCount==0 && !e.soulmark_storage.contains(2260021)){
            const int value=p.at("max_hp");
            if(value>0){
                for(int i=0;i<5;++i)e.numericalProperties.arr[i]=value;
                e.soulmark_storage[2260021]=true;
            }
        }
        const int played=e.hp;
        if(live && e.soulMark.id==2215 && e.hp==0 && p.contains("hp") && p.at("hp")==0){
            // A phase packet can show the new double shield under the old id
            // before the replacement is public. It does not belong to the KO.
            auto fallen=p;
            fallen.erase("shield");
            fallen.erase("const_shield");
            hp(e,fallen);
        }else hp(e,p);
        if(keep_tree){
            e.hp=entered_hp;
            e.numericalBase.arr[5]=entered_cap;
        }
        if(missed_flower && !c.event_center_.defeat_effects_suppressed[s] &&
           !duel_defeat::lost_duel(&c,s,c.on_stage[s])){
            struct Restore { State& state; State saved; ~Restore(){state=saved;} } restore{c.currentState,c.currentState};
            c.currentState=State::BATTLE_AFTER_DEFEATED;
            c.soul_mark_effects.execute_at(c.currentState,s,&c);
        }
        if(s&&p.contains("shown_pp")){
            for(auto& sk:p.at("shown_pp")){
                reveal151(e,sk.at("id"));
                auto it=std::ranges::find(e.skills,sk.at("id").get<int>(),&Skills::id);
                if(it!=e.skills.end())it->pp=sk.at("pp");
            }
        }
        if(s)xuan_public_pp::observe(e);
        if(live && s && e.id==4946 && e.soulMark.id==2548){
            // 只由已结束回合提供证据。技能格仍只交给 reveal151 更新。
            if(p.contains("public_lei_paralysis") && p.at("public_lei_paralysis")==true)
                e.soulmark_storage[kPublicLeiParalysis]=1;
            else e.soulmark_storage.erase(kPublicLeiParalysis);
        }
        if(live && p.contains("public_loki_layers")){
            // 场下洛基的层数不进快照，按已结束回合的公开记录校准。
            auto it=std::ranges::find(pets,4361,&ElfPet::id);
            if(it!=pets.end() && it->soulMark.id==2476){
                const int n=p.at("public_loki_layers");
                require_ok(n>=0&&n<=3,"loki layers");
                std::erase_if(it->marks,[](const Mark& m){return m.id==459;});
                if(n)it->marks.emplace_back(459,"堕恶神祇",n);
            }
        }
        if(s==1&&p.contains("hp"))last_visible_hp[e.id]=e.hp;
        if(p.contains("stages"))for(int i=0;i<6;++i)if(p.at("stages").contains(stats[i])){
            int v=p.at("stages").at(stats[i]);
            require_ok(v>=-6&&v<=6&&battle_mutate::set_level(c,s,i,v).ok,"stage");
        }
        if(p.contains("statuses")){
            c.abnormal_status_end_round[s].fill(0);
            for(auto& a:p.at("statuses")){
                int n=a.at("turns");
                require_ok(n>0&&n<10000&&battle_mutate::apply_anomaly(c,s,a.at("id"),n).ok,"status");
            }
        }
        auto& packet=g.observer.receipt[s];
        packet={};
        packet.received=true;
        if(p.contains("signs")){
            for(const auto& mark:p.at("signs")){
                if(mark.value("engine_mark",false))continue;
                int id=mark.at("id"),lv=mark.at("lv");
                if(id==229&&lv>0&&lv<=7)packet.qi=lv;
                if(id==79&&lv>0&&lv<=3)packet.link=lv;
                if(id==143&&mark.value("sp",0)>0)packet.tree=mark.at("sp");
            }
            const auto& entry=entry_icons[s];
            const bool sparse=live && !p.contains("statuses") && entry.slot==c.on_stage[s];
            apply_signs(c,s,p.at("signs"),sparse?entry.fresh:std::set<int>{},sparse);
            if(e.id==4946 && e.soulMark.id==2548){
                // A complete, pre-choice board can arrive after the last
                // public awakening turn but before OLD_ROUND_END_2 retires
                // the native window. Never extend guaranteed crit by a turn.
                if(live && !sparse && p.value("public_lei_clear",false) &&
                   c.roundCount>0 && leichen_awaken_end_of(e)==c.roundCount){
                    leichen_set_awaken_end(e,0);
                    leichen_set_state(e,kLeiChenResetState);
                    c.ignore_pp[s]=false;
                    c.revoke_immunity(s,23761);
                    c.revoke_immunity(s,23762);
                }
                if(p.contains("public_lei_lit") && leichen_awaken_active(e,c.roundCount))
                    e.on_stage_storage[kPublicLeiLit]=p.at("public_lei_lit").get<int>();
                else if(!sparse) e.on_stage_storage.erase(kPublicLeiLit);
                // 觉醒前后都以公开的雷辰印记为准；觉醒期内仍走上面的颗数。
                if(p.contains("public_lei_order") && !leichen_awaken_active(e,c.roundCount)){
                    const auto& order=p.at("public_lei_order");
                    int lit=kLeiChenResetState;
                    for(const auto& slot:order)lit=leichen_light_slot(lit,slot.get<int>());
                    if(!order.empty() || !sparse)leichen_set_state(e,lit);
                }
            }
        }
        if(e.id==4950&&p.contains("published_reserve")){
            const auto& r=p.at("published_reserve");
            int hp=r.value("hp",-1),role=r.value("role",0);
            if(hp>=0&&hp<100000)packet.reserve=hp;
            if(role==1||role==2)packet.role=role;
        }
        if(!live && p.contains("max_hp"))settled_caps[s][e.id]=p.at("max_hp").get<int>();
        entry_icons[s]={};
        observe155(c,s,p);
        live85::remove_missing(c,s,p);
        correct_life119(c,s,e,p,played);
        if(e.soulMark.id==2175 && p.contains("life119")){
            const auto& life=p.at("life119");
            if(life.contains("spent") && life.at("spent").is_boolean())
                g.survived[s][c.on_stage[s]]=life.at("spent").get<bool>();
        }
        if(live && p.contains("round_drain")){
            // 只补由于此前回合未结算而缺失的 971，已有窗口不重放。
            bool present=false;
            for(auto& [st,both]:c.skills_effects.all())
                for(auto& [key,node]:both[s])
                    if(node->isRoundEffect() && node->getEffectId()==971 &&
                       node->scope_==EffectScope::ON_STAGE)present=true;
            if(!present){
                auto v=p.at("round_drain").get<std::vector<int>>();
                require_ok(v.size()==3 && std::ranges::all_of(v,[](int x){return x>0 && x<=1000;}),"drain");
                EffectArgs args(std::vector<int>{s,1-s,v[0],v[1],v[2]});
                auto drain=e.skills[0].clone_effect(971,args);
                require_ok(drain.logic && drain.logic(&c,args)==EffectResult::kOk,"drain window");
            }
        }
        if(!s&&p.contains("skills")){
            int pos=0;
            for(auto& a:p.at("skills")){
                auto& h=e.skills.at(pos++);
                int id=a.at("id");
                // 入魅的显示技能不是原技能。只覆盖 PP，解除后仍保留原五格。
                const auto& replace=c.pending_skill_replacement[s];
                if(h.id!=id && !(replace.active && replace.slot==-id))h=observed_move(id);
                if(a.contains("pp"))h.pp=a.at("pp");
            }
        }
        for(int k=0;k<6;++k)
            if(pets[k].hp>0)c.pet_death_notified[s][k]=false;
        g.memory.reveal(c,s,c.on_stage[s]);
    }
    if(!state.contains("enemy")||!state.contains("player"))return;

    if(live&&c.currentState==State::FINISHED)resume(c);
    const int fallen=c.getPet(0).hp<=0?0:(c.getPet(1).hp<=0?1:-1);
    if(fallen>=0&&c.currentState!=State::FINISHED){
        if(c.currentState!=State::CHOOSE_AFTER_DEATH){
            late=true;
            c.currentState=State::CHOOSE_AFTER_DEATH;
        }
        c.set_current_player(fallen);
        c.pet_death_notified[fallen][c.on_stage[fallen]]=true;
    }else if(c.currentState==State::CHOOSE_AFTER_DEATH){
        if(late){resume(c);return;}
        // The engine parked before finishing this turn. Its own cancelled-replacement
        // path handles a living fighter. Do not submit a made-up switch or pass.
        int active[]={c.on_stage[0],c.on_stage[1]};
        c.m_fsm->run(&c);
        g.consume(active);
        require_ok(c.currentState!=State::CHOOSE_AFTER_DEATH,"unresolved replacement");
        correct(g,state,live);
    }
}

// 官库 extra_moves 和 sp_extra_moves 分列普通、觉醒第五。只对已公开的招式查归属，不按威力猜槽。
// 对方决斗首招必转第五。官库只有一个第五招时补进空格，已公开的第五招不动。
int sole_fifth(int pet){
    auto mon=official_data::OfficialDataStore::instance().repository().load_monster(pet);
    require_ok(bool(mon),"fifth move owner");
    return mon->hidden_moves.size()==1?mon->hidden_moves.front():0;
}
// 决斗已挂上未转，或本手操作完才挂：首发、中切的艾欧丽娅待判定，我方本手换上她。
void fill_fifth(BattleContext& c,const json& mine){
    auto& foe=c.seerRobot[1].elfPets[c.on_stage[1]];
    if(foe.skills.back().id!=-1)return;
    bool due=add19::count(foe,"骑士决斗")&&foe.on_stage_storage.contains(2516);
    for(int s:{0,1})due|=c.seerRobot[s].elfPets[c.on_stage[s]].on_stage_storage.contains(add19::pendingDuel);
    due|=mine.at("action_type")=="switch"&&mine.at("to_pet_id")==4911;
    if(due)if(const int fifth=sole_fifth(foe.id))foe.skills.back()=Skills(fifth);
}
bool official_fifth(int pet,int skill){
    const auto& path=official_data::OfficialDataStore::instance().repository().db_path();
    sqlite3* raw=nullptr;
    int rc=sqlite3_open_v2(path.c_str(),&raw,SQLITE_OPEN_READONLY,nullptr);
    std::unique_ptr<sqlite3,decltype(&sqlite3_close)> db(raw,sqlite3_close);
    require_ok(rc==SQLITE_OK,"fifth move database");
    sqlite3_stmt* query=nullptr;
    rc=sqlite3_prepare_v2(raw,
        "SELECT 1 FROM monsters m WHERE m.id=?1 AND ("
        "EXISTS (SELECT 1 FROM json_each(m.raw_json,'$.extra_moves.move') x "
        "WHERE json_extract(x.value,'$.id')=?2) OR "
        "EXISTS (SELECT 1 FROM json_each(m.raw_json,'$.sp_extra_moves.move') x "
        "WHERE json_extract(x.value,'$.id')=?2))",-1,&query,nullptr);
    std::unique_ptr<sqlite3_stmt,decltype(&sqlite3_finalize)> stmt(query,sqlite3_finalize);
    require_ok(rc==SQLITE_OK && sqlite3_bind_int(query,1,pet)==SQLITE_OK &&
               sqlite3_bind_int(query,2,skill)==SQLITE_OK,"fifth move query");
    rc=sqlite3_step(query);
    require_ok(rc==SQLITE_ROW || rc==SQLITE_DONE,"fifth move lookup");
    return rc==SQLITE_ROW;
}

int action(Game& g,int s,const json& a){
    auto& c=const_cast<BattleContext&>(g.ctx());
    auto& pets=c.seerRobot[s].elfPets;
    auto& e=pets[c.on_stage[s]];
    auto kind=a.at("action_type");
    if(kind=="pass"||a.value("unmodelled",false))return 17;
    if(kind=="switch"){
        int id=a.at("to_pet_id");
        auto it=std::ranges::find(pets,id,&ElfPet::id);
        if(s&&it==pets.end()){
            it=std::ranges::find(pets,-1,&ElfPet::id);
            require_ok(it!=pets.end(),"reserve overflow");
            auto entry=public_pet(g.cat,a.at("entry"),a.value("soul_id",0),a.value("ev",json{}),id,a.value("revealed_trait",0));
            require_ok(entry.pet.id==id,"reserve mismatch");
            const int slot=int(it-pets.begin());
            g.opening[105+16*slot]=g.build[1][slot]=a.at("entry").get<int>();
            *it=std::move(entry.pet);
            // 对手首次公开时，开局名册已处理完。只补当时不知道的宿主，
            // 在换上之前用原入口绑定槽位，不重放 STAGE、early 或 on_enter。
            if(it->soulMark.has_roster_nodes()){
                auto initial=it->soulMark;
                initial.hooks_={};
                for(auto& n:initial.program_)
                    n.early=!n.early && n.scope==SoulScope::ROSTER &&
                            n.trigger_state==State::OPERATION_ENTER_EXIT_STAGE;
                initial.retrigger_entrance(&c,s,int(it-pets.begin()));
            }
            if(a.contains("panel123"))panel123(*it,a.at("panel123"),true);
        }
        require_ok(it!=pets.end(),"switch");
        // 首次亮相才有对应的2503版本，先装再处理入场。
        if(s&&!shown151.contains(id)&&a.contains("soul_id"))set_soul(*it,s,a.at("soul_id"));
        if(s&&a.contains("panel123"))panel123(*it,a.at("panel123"),false);
        if(s && it->soulMark.id==2456 && a.contains("entry_skill")){
            // 朝曦这次实际使用的就是一号位，保留已公开技能的 PP。
            int skill=a.at("entry_skill");
            reveal151(*it,skill);
            auto slot=std::ranges::find(it->skills,skill,&Skills::id);
            if(slot==it->skills.end()){
                slot=std::ranges::find(it->skills,-1,&Skills::id);
                require_ok(slot!=it->skills.end(),"entry skill overflow");
                *slot=Skills(skill);
            }
            std::iter_swap(it->skills.begin(),slot);
        }
        if(a.contains("arrival"))hp(*it,a.at("arrival"));
        if(s==1&&it->hp<=0&&last_visible_hp.contains(id)&&last_visible_hp.at(id)>0){
            it->hp=last_visible_hp.at(id);
            c.pet_death_notified[s][it-pets.begin()]=false;
        }
        return 5+int(it-pets.begin());
    }
    if(kind=="item"){
        int k=11;
        for(auto& [id,count]:c.seerRobot[s].medicines){
            if(id==a.at("item_id"))return k;
            ++k;
        }
    }
    if(kind=="skill"){
        int id=a.at("skill_id");
        // 只有显示号时无法从五个相同图标猜出点选槽，交给调用者按实况恢复。
        // 2405/2505 保留原技能号时按原格交，效果由引擎自身的入魅替换。
        if(s)reveal151(e,id);
        auto it=std::ranges::find(e.skills,id,&Skills::id);
        if(s&&it==e.skills.end()){
            if(e.skills.back().id==-1 && official_fifth(e.id,id))
                it=std::prev(e.skills.end());
            else
                it=std::ranges::find(e.skills,-1,&Skills::id);
            require_ok(it!=e.skills.end(),"move overflow");
            *it=Skills(id);
            xuan_public_pp::reveal(e,int(it-e.skills.begin()));
            // 未公开招式在开战时是空槽。836 按队幂等，只在选择该招且体力更高时生效。
            for(const auto& [effect,arm]:it->carryEffects)
                if(effect==836 || (effect==2190 && id==29211 && e.id==3739 && c.roundCount==0))
                    arm(&c,s,int(it-e.skills.begin()),effect);
        }
        require_ok(it!=e.skills.end(),"skill");
        return int(it-e.skills.begin());
    }
    throw std::runtime_error("unknown action");
}

void play(Game& g,const json& a){
    auto& c=g.ctx();
    bool replacement=c.currentState==State::CHOOSE_AFTER_DEATH;
    require_ok(replacement||c.currentState==State::OPERATION_CHOOSE_SKILL_MEDICAMENT,"not waiting");
    trace=json::array();
    if(replacement&&late){
        int s=c.current_player_id_;
        auto& ctx=const_cast<BattleContext&>(c);
        align(g,s,a.at(sides[s]),true);
        if(ctx.getPet(1-s).hp<=0)ctx.set_current_player(1-s);
        else resume(ctx);
        return;
    }
    if(!replacement){
        entry_icons={};
        // 实况两边已行动，才能纠正由上回合误判「辛」耗尽带来的驱逐。
        // 空过可能真被驱逐，补位预测也不在这里改。
        if(a.contains("player")&&a.contains("enemy")){
            auto& ctx=const_cast<BattleContext&>(c);
            for(int side:{0,1})
                if(a.at(sides[side]).at("action_type")!="pass")
                    ctx.forced_expel_pending[side]=0;
        }
        g.memory.begin(c);
    }
    int enemy_slot=c.on_stage[1],used=-1;
    for(int i=0;i<(replacement?1:2);++i){
        int s=c.current_player_id_;
        if(replacement&&!server::player_must_switch_pet(c,s))s=1-s;
        const auto& choice=a.at(sides[s]);
        if(!replacement && choice.value("unmodelled",false) && choice.at("action_type")=="item"){
            // 真服用药包是一次已经发生的操作，不向推荐池或库存增加常备选项。
            int item=choice.at("item_id");
            auto& stock=const_cast<BattleContext&>(c).seerRobot[s].medicines;
            if(!stock.contains(item) && official_data::OfficialDataStore::instance().repository().load_battle_item(item)){
                auto it=stock.emplace(item,1).first;
                int pos=int(std::distance(stock.begin(),it));
                try{
                    int active[]={c.on_stage[0],c.on_stage[1]};
                    auto res=g.ctl.submit(g.id,s,Action::UseMedicine,pos);
                    require_ok(bool(res.primary),"observed medicine");
                    g.consume(active);
                    if(i==1){
                        g.memory.complete(c);
                        for(int side:{0,1})++g.observer.seen[side][c.on_stage[side]].rounds;
                    }
                }catch(...){stock.erase(item);throw;}
                stock.erase(item);
                continue;
            }
        }
        int k=action(g,s,choice);
        if(s==1&&k>=0&&k<5)used=k;
        if(!replacement&&s==1&&k>=0&&k<5)fill_fifth(const_cast<BattleContext&>(c),a.at("player"));
        // Real receipts may include a failed click. Apply 105 only to recommendations.
        Mask m{};g.legal_mask(s,m,false);
        if(!m.at(k))throw std::runtime_error(std::string(sides[s])+
            (replacement?" replacement ":" ")+choice.at("action_type").get<std::string>()+" unavailable");
        auto& ctx=const_cast<BattleContext&>(c);
        std::set<int> prior;
        if(replacement&&k>=5&&k<11)prior=slot_icons(ctx,s,k-5);
        g.actor=s;g.second=i==1;g.advance(k);
        if(replacement&&k>=5&&k<11)record_entry(ctx,s,k-5,prior,choice);
    }
    auto& foes=const_cast<BattleContext&>(c).seerRobot[1].elfPets;
    if(used>=0){
        int id=foes[enemy_slot].skills[used].id;
        bool fired=false;
        for(const auto& event:trace)if(event.at("kind")=="skill"&&event.at("actor")==1&&event.at("skill")==id)
            fired=true;
        if(!fired||c.pp_reverse[1])used=-1;
    }
    for(int i=0;i<6;++i)xuan_public_pp::observe(foes[i],i==enemy_slot?used:-1);
}

// 背景副本追到上一手后可交回前台。只交换该副本的同步记录，退出时恢复原记录。
// 两份 Game、观察、随机状态和动作缓存始终由各自的 Batch 持有。
struct ViewState151 {
    decltype(settled_caps) caps;
    decltype(entry_icons) entries;
    decltype(trace) events;
    decltype(battle_titles) titles;
    decltype(default_souls) souls;
    decltype(shown151) shown;
    decltype(last_visible_hp) hp;
    decltype(installed) panels;
    decltype(rules) bindings;
    bool pending=false;
    void exchange() noexcept {
        caps.swap(settled_caps);
        entries.swap(entry_icons);
        events.swap(trace);
        titles.swap(battle_titles);
        souls.swap(default_souls);
        shown.swap(shown151);
        hp.swap(last_visible_hp);
        panels.swap(installed);
        bindings.swap(rules);
        std::swap(pending,late);
    }
};
static thread_local bool private_view151=false;
// Re-evaluate the training prior at a public key outside the finite training set.
// The weighted sum includes every hidden variant of the species, never a selected build.
static void profiles_live(Game& g,const json& rows){
    window_lookup::Scope window_scope(official_data::OfficialDataStore::instance().repository());
    for(auto& r:rows.at("own"))
        g.own_stats[0][r.at(0).get<int>()]={r.at(1).get<int>(),r.at(2).get<int>()};
    for(auto& r:rows.at("shown")){
        int id=r.at("id");
        auto& pets=g.ctx().seerRobot[1].elfPets;
        if(std::ranges::none_of(g.memory.known[1],[&](auto& k){return pets[k.slot].id==id;}))continue;
        Public_live pub{{},r.at("ev").get<std::array<int,6>>(),r.at("level"),r.at("dv"),
                       r.at("nature"),r.at("trait"),r.at("star")};
        auto prior=g.profiles[1].find(id);
        if(prior!=g.profiles[1].end()){
            auto& prev=prior->second;
            if(prev.dv==pub.dv&&prev.level==pub.level&&prev.nature==pub.nature&&prev.ev==pub.ev){
                prev.trait=pub.trait;prev.star=pub.star;continue;
            }
        }
        // Only the cultivation fields below enter the trained numerical base.
        // Keep the exact training order of every multiply and add, including
        // duplicate move and talent variants. Build each distinct panel once.
        auto species=g.cat.by_species.find(id);
        auto exact=g.cat.prior.find({id,pub.level,pub.dv,pub.nature,pub.ev});
        if(exact!=g.cat.prior.end()){
            pub.estimate=exact->second;
        }else if(species==g.cat.by_species.end()){
            pub.estimate=r.at("public_estimate").get<std::array<float,6>>();
        }else{
            auto panel_key=[](const Entry& e){
                const auto& msg=e.msg;
                const auto& cv=msg.cultivate_cfg;
                return std::tuple{msg.oracle_on,e.pet.soulMark.id,msg.numerical_base,cv.cultivate,
                    cv.inscriptions,cv.hp_cap20,cv.guild_boost,cv.annual_bonus,cv.panel_effects,cv.title_id};
            };
            std::map<decltype(panel_key(g.cat.entries.at(0))),std::array<int,6>> panels;
            std::array<double,6> sum{};
            double mass=0;
            for(auto [idx,weight]:species->second){
                const auto& e=g.cat.entries.at(idx);
                auto [it,first]=panels.try_emplace(panel_key(e));
                if(first){
                    auto msg=e.msg;
                    auto& cv=msg.cultivate_cfg;
                    cv.level=pub.level;cv.dv=pub.dv;cv.nature_id=pub.nature;cv.ev=pub.ev;
                    const auto base=PetFactory::create_pet(msg).numericalBase;
                    for(int k=0;k<6;k++)it->second[k]=base.arr[k];
                    if(cv.cultivate && cv.hp_cap20 && g.cat.extra_hp.contains(id))
                        it->second[5]+=g.cat.extra_hp.at(id);
                }
                for(int k=0;k<6;k++)sum[k]+=weight*it->second[k];
                mass+=weight;
            }
            if(mass>0)for(int k=0;k<6;k++)pub.estimate[k]=float(sum[k]/mass);
        }
        g.profiles[1][id]=pub;
    }
}
extern "C" void* make_view151(){return new(std::nothrow) ViewState151;}
extern "C" void release_view151(ViewState151* state){delete state;}

extern "C" const char* advisor(Batch* b,const char* raw,float* x,unsigned char* mask){
    static thread_local std::string result;
    try{
        json a=json::parse(raw);
        if(a.contains("start")){
            for(auto& pending:reward2378)pending.reset();
            start(*b,a.at("start"));
        }
        require_ok(b&&b->games.at(0),"no battle");
        auto& g=*b->games[0];
        // A newly disclosed reserve must be updated BEFORE play/switch,
        // so entry effects (including suit 476) see the packet values.
        if(a.contains("arrival_own")){
            auto& c=const_cast<BattleContext&>(g.ctx());
            for(auto& change:a.at("arrival_own")){
                int i=change.at(0);
                require_ok(i>=0 && i<6,"reserve index");
                auto& pet=c.seerRobot[0].elfPets.at(i);
                require_ok(pet.id==change.at(1).get<int>(),"reserve identity");
                int* p=g.opening.data()+16*i;
                int immune=resist_own(p,change.at(2));
                for(int j=0;j<3;++j){
                    pet.resistance.setControlSlot(j,p[4+j*2],p[5+j*2]);
                    pet.resistance.setUncontrolSlot(j,p[10+j*2],p[11+j*2]);
                }
                pet.resistance.setCompleteImmunity(immune);
            }
        }
        json comparisons;
        if(a.contains("entry_loss"))
            next_entry_loss(const_cast<BattleContext&>(g.ctx()),1,a.at("entry_loss").get<std::vector<int>>(),a.value("entry_due",false));
        if(a.contains("play")){
            struct ResetObserver {
                ~ResetObserver(){observe_speed=nullptr;}
            } reset;
            int mine;
            const int pid=g.ctx().seerRobot[1].elfPets[g.ctx().on_stage[1]].id;
            if(a.contains("speed_candidates") && installed.contains(pid)){
                const int estimate=installed.at(pid)[int(NumericalPropertyIndex::SPEED)];
                observe_speed=[&,estimate](int side,const BattleWorkspace& ws,int effective){
                    if(side==0){mine=effective;return;}
                    constexpr auto speed=NumericalPropertyIndex::SPEED;
                    // Reuse the engine's truncation and post-level additions. Never
                    // mutate the live workspace to evaluate an alternative build.
                    BattleWorkspace sample{};
                    sample.view_levels[1][int(speed)]=ws.view_levels[1][int(speed)];
                    sample.flat_after_level[1][int(speed)]=ws.flat_after_level[1][int(speed)];
                    comparisons=json::array();
                    for(const auto& candidate:a.at("speed_candidates")){
                        const int v=candidate.get<int>();
                        sample.battle_attrs[1][speed]=ws.battle_attrs[1][speed]+v-estimate;
                        int foe=sample.getTempAbilityValue(1,speed)-ws.speed_ignore_points[1];
                        comparisons.push_back({v,mine-foe});
                    }
                };
            }
            for(auto& p:g.observer.receipt){p={};p.received=true;}
            for(int side:{0,1})remember2378(g.ctx(),side);
            if(a.contains("switchable"))publish_exile(g,a.at("switchable"));
            play(g,a.at("play"));
        }
        if(a.contains("state"))correct(g,a.at("state"),a.value("live",false));
        if(a.value("live",false)&&a.contains("state")){
            // 迟到的阵亡是推进后补报，不再走 ROUND_COMPLETION。
            const bool pending=!late && g.ctx().currentState==State::CHOOSE_AFTER_DEATH;
            live85::correct(g,a.at("state"),pending);
            const auto& own=a.at("state").at(sides[0]);
            if(own.contains("switchable"))publish_exile(g,own.at("switchable"));
        }
        if(a.contains("view")){
            auto& c=g.ctx();
            require_ok(c.currentState==State::OPERATION_CHOOSE_SKILL_MEDICAMENT||
                (c.currentState==State::CHOOSE_AFTER_DEATH&&(server::player_must_switch_pet(c,0)||
                 (a.value("pending_enemy",false)&&server::player_must_switch_pet(c,1)))),"phase");
            g.memory.begin(c);
            g.observer.observe(c,g.cat.tables);
            if(a.contains("visible_buffs"))live85::publish(g,a.at("visible_buffs"));
            if(a.contains("profiles_live"))profiles_live(g,a.at("profiles_live"));
            if(a.contains("used_live"))g.memory.used_med[1]=a.at("used_live").get<std::array<int,6>>();
            Frame f;g.snapshot(0,f,late);
            std::copy(f.x.begin(),f.x.end(),x);
            std::copy(f.mask.begin(),f.mask.end(),mask);
        }
        auto out=read_state(g);
        if(comparisons.is_array())out["speed_comparisons"]=std::move(comparisons);
        if(a.value("live",false)||a.contains("start"))out["souls"]=soul_report(g.ctx());
        if(a.contains("view")){
            const auto& replace=g.ctx().pending_skill_replacement[0];
            if(replace.active && replace.slot < -1)
                for(auto& h:out["player"]["skills"])h["id"]=-replace.slot;
        }
        result=out.dump();
        return result.c_str();
    }catch(const std::exception& e){if(!private_view151)error=e.what();return nullptr;}
}

extern "C" const char* view151(ViewState151* state,Batch* b,const char* raw,float* x,unsigned char* mask){
    struct Guard {
        ViewState151* state;
        explicit Guard(ViewState151* p):state(p){state->exchange();private_view151=true;}
        ~Guard(){private_view151=false;state->exchange();}
    } guard(state);
    return advisor(b,raw,x,mask);
}
}
