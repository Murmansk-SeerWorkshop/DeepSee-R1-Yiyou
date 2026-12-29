#include <fsm/battleContext.h>
#include <fsm/switch_rules.h>
#include <fsm/local_battle_control.h>
#include <server/battle_init.h>
#include <server/legal_actions.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
#include "history.h"
#ifdef SEER_FIGHTLAB
#include "../lab/public.h"
#endif
#include "public21.h"
#include <wuji_shengwu_runtime.h>
#include <soul_lib/common.h>
#include <add04_light.h>
#include <add19_state.h>
#include <add18_star.h>
#include <monika_runtime.h>
#include <mistike_runtime.h>
#include <leichen_runtime.h>
#ifndef EVENT_PROBE
#define EVENT_PROBE(...)
#endif

namespace {
// Internal-linkage FSM predicate. Extracted verbatim and compared at build/preflight.
#include "control100.inc"
constexpr std::array rescue_items{300749,300750,300751};
using json=nlohmann::json;
using Action=BattleCloneAction;
constexpr int row_limit=48;
constexpr int BOARD=visible::rows+visible::width*row_limit;
constexpr int EXTRA=BOARD+19, OWN_CONFIG=EXTRA+9, FOE_CONFIG=OWN_CONFIG+6*6;
constexpr int EXTRA_COLS=9+6*6+6*17;
constexpr int D=EXTRA+EXTRA_COLS+1, A=18, M=20, P=16;
using View=std::array<float,D>;
using Mask=std::array<unsigned char,A>;
using Info=std::array<int,M>;
struct Entry {
    BattlePetMessage msg;
    ElfPet pet;
    std::array<float,6> estimate{};
};
struct Equipment {int id; std::vector<int> parts;};
// Frozen training rows may be read by several arenas. Temporary roster
// rows always belong to one arena and can never enter a peer's index space.
struct Entries_live {
    std::shared_ptr<const std::vector<Entry>> base;
    std::vector<Entry> extra;
    Entries_live()=default;
    Entries_live(const Entries_live& x):base(x.base){}
    size_t size() const {return (base?base->size():0)+extra.size();}
    const Entry& at(size_t n) const{
        if(!base)return extra.at(n);
        return n<base->size()?base->at(n):extra.at(n-base->size());
    }
    Entry& back(){return extra.back();}
    void push_back(Entry x){extra.push_back(std::move(x));}
    void pop_back(){extra.pop_back();}
    void freeze(){base=std::make_shared<const std::vector<Entry>>(std::move(extra));}
};
struct Catalog {
    Entries_live entries;
    using Key=std::tuple<int,int,int,int,std::array<int,6>>;
    std::map<Key,std::array<float,6>> prior;
    std::map<int,std::vector<std::pair<int,double>>> by_species;
    std::map<int,int> extra_hp;
    std::vector<Equipment> gear;
    // Condition on the publicly revealed suit. Average glasses over the training
    // distribution. Cache the expectation, never the opponent's actual glasses.
    struct GearEstimate { std::array<double,6> flat{},pct{}; };
    std::map<int,GearEstimate> visible_gear;
    MedicineStock stock;
    int rounds;
    bool reveal;
    visible::Tables tables;
    explicit Catalog(const json& j,const Catalog* parent=nullptr) : rounds(j.at("rounds")),reveal(j.at("revealSuit")),tables(j) {
        // Marginalize hidden marks and titles once per public cultivation key.
        // Never select an estimate by the opponent's actual tier, gear or moves.
#ifdef SEER_WINDOW_DB_lookup
        window_lookup::Scope window_scope(official_data::OfficialDataStore::instance().repository());
#endif
        entries.extra.reserve(j.at("entries").size());
        auto key=[](const BattlePetMessage& m){
            const auto& v=m.cultivate_cfg;
            return Key{m.pet_id,v.level,v.dv,v.nature_id,v.ev};
        };
        std::map<Key,std::array<double,7>> totals;
        for(const auto& v:j.at("entries")){
            std::array<BattlePetMessage,6> team;
            std::string error;
            if(!server::decode_party_json(json{{"party",v}}.dump(),team,error)) throw std::runtime_error(error);
            auto pet=PetFactory::create_pet(team[0]);
            const auto& cv=team[0].cultivate_cfg;
            // 297 lookup123: shared HP cap of special training and consumables.
            if(cv.cultivate && cv.hp_cap20 && j.contains("extraHpAtCap")){
                const auto& caps=j.at("extraHpAtCap");
                if(auto it=caps.find(std::to_string(pet.id));it!=caps.end()){
                    const int extra=it->get<int>();
                    pet.numericalBase[NumericalPropertyIndex::HP]+=extra;
                    pet.hp+=extra;
                }
            }
            if(pet.commonTrait.id!=team[0].common_trait_id) throw std::runtime_error("trait missing");
            auto& t=totals[key(team[0])];
            const double mass=v.at("prior315").get<double>();
            for(int k=0;k<6;++k)t[k]+=mass*pet.numericalBase.arr[k];
            t[6]+=mass;
            if(mass>0)by_species[pet.id].emplace_back(int(entries.size()),mass);
            if(j.contains("extraHpAtCap")){
                const auto& caps=j.at("extraHpAtCap");
                if(auto it=caps.find(std::to_string(pet.id));it!=caps.end())extra_hp[pet.id]=it->get<int>();
            }
            entries.push_back({team[0],std::move(pet)});
        }
        for(auto& entry:entries.extra){
            if(parent){entry.estimate=parent->prior.at(key(entry.msg));continue;}
            const auto& t=totals.at(key(entry.msg));
            if(!(t[6]>0)) throw std::runtime_error("no public panel candidates");
            for(int k=0;k<6;++k)entry.estimate[k]=float(t[k]/t[6]);
            prior.try_emplace(key(entry.msg),entry.estimate);
        }
        entries.freeze();
        for(const auto& g:j.at("suits")) gear.push_back({g.at("id"),g.at("parts").get<std::vector<int>>()});
        const auto& goggles=j.at("goggles");
        double total=0;
        for(const auto& [id,weight]:goggles.items())total+=weight.get<double>();
        if(!(total>0))throw std::runtime_error("invalid goggles distribution");
        for(const auto& outfit:gear){
            auto& expected=visible_gear[outfit.id];
            auto add=[&](int item,double weight){
                auto& db=official_data::OfficialDataStore::instance().repository();
                for(const auto& stat:db.load_equip_stats(item)){
                    if(!stat.pvp||stat.target_monster!=0)continue;
                    (stat.add_way ? expected.pct:expected.flat).at(stat.stat_index)+=weight*stat.amount;
                }
            };
            for(int part:outfit.parts)add(part,1.);
            // Same exclusive full suit rule as Pool.deal.
            if(outfit.id!=387)for(const auto& [id,weight]:goggles.items())
                add(std::stoi(id),weight.get<double>()/total);
        }
        for(auto& [id,count]:j.at("medicines").items()){
            if(!official_data::OfficialDataStore::instance().repository().load_battle_item(std::stoi(id)))
                throw std::runtime_error("medicine missing "+id);
            stock.emplace(std::stoi(id),count);
        }
        if(stock.size()!=6) throw std::runtime_error("expected six medicines");
    }
};
struct Frame {
    View x{};
    Mask mask{};
    Info info{};
#ifdef SEER_FIGHTLAB
    std::shared_ptr<std::array<int,LabPublic::width>> packet;
#endif
};
// 只在补位至下一次双方选招之间持有。键只用本席的选择。
struct BeforeEntry {
    std::unique_ptr<Frame> replacement[2], move[2][6];
    int selected[2]{-1,-1};
    int original[2]{};
    size_t start=0;
};
// Only live, publicly identified pets can override a sampled profile.
// The key contains no item, title, hidden move or slot from the opponent.
struct Public_live {
    std::array<float,6> estimate;
    std::array<int,6> ev;
    int level,dv,nature,trait,star;
};
struct Game {
    std::map<int,Public_live> profiles[2];
    std::map<int,std::pair<int,int>> own_stats[2];
    const Catalog& cat;
    std::vector<BattleEvent> events;
    LocalBattleControl ctl;
    LocalBattleControl::Id id;
    int build[2][6]{}, suit[2]{}, glasses[2]{}, damage[2]{};
    std::vector<int> used[2][6];
    int last[2]{},actor=-1;
    PublicMemory memory;
    // 之渎保存在插件私有类型中。只记本局本槽真正拦下的致死，不用诗章、
    // 上限或残血猜次数。2175 是开局注册的 ROSTER 节点；重新开局自然归零。
    bool survived[2][6]{};
    // 只从已公布的战报更新。帝皇之戎首发为钺，后备为御，38568 命中时换位。
    // 不读对方 255200、255213、247807 等私有槽。
    bool swapped[2][6]{}, takeover[2][6]{};
    int entry_round[2]{}, blocked_round[2]{-2,-2};
    bool attribute[2]{};
    void public_event(const BattleEvent& e,const int active[2]){
        const int u=e.actor,t=e.target;
        if(e.type==EventType::EVENT_ENTER_STAGE && u>=0 && u<2)
            entry_round[u]=ctx().roundCount;
        if(e.type==EventType::EVENT_SKILL_USED && u>=0 && u<2) attribute[u]=e.used_attribute;
        if(e.type==EventType::EVENT_HIT && u>=0 && u<2 && last[u]==38568)
            swapped[u][active[u]]=!swapped[u][active[u]];
        if(t>=0 && t<2){
            if(e.type==EventType::EVENT_HP_EXHAUSTED ||
               (e.type==EventType::EVENT_HP_TO_ZERO && !e.blocked))
                takeover[t][active[t]]=true;
            if(e.type==EventType::EVENT_SKILL_ARMOR_RESOLVED && e.blocked && !attribute[t])
                blocked_round[t]=ctx().roundCount-1;
        }
        if(e.type==EventType::EVENT_DAMAGE_IMMUNED && u>=0 && u<2 && e.damage_kind==int(DamageKind::NORMAL))
            blocked_round[u]=ctx().roundCount-1;
    }
    void record_survival(BattleContext& c){
        for(auto& ic:c.death_interceptors){
            if(ic.source_effect_id!=2175 || !ic.fn) continue;
            ic.fn=[this,apply=std::move(ic.fn)](BattleContext* b,int s,int k,int actor,DefeatCause cause){
                const bool saved=apply(b,s,k,actor,cause);
                if(saved && b->seerRobot[s].elfPets[k].hp>0) survived[s][k]=true;
                return saved;
            };
        }
    }
    visible::Observer observer;
    unsigned game_seed;
    std::array<int,2*(6*P+9)> opening;
    std::vector<unsigned char> submitted;
    int random_ticket=0;
    Frame frozen;
    std::unique_ptr<BeforeEntry> pending;
#ifdef SEER_FIGHTLAB
    std::unique_ptr<LabPublic> lab;
#endif
    Mask at_submit{};
    bool cached=false,second=false;
    // 两席各自沿用原种子的序列。只在双方交完招后对齐已经公开的决策数。
    SbsRng advice[2];
    size_t published=0,move_base=0;
    int first_replacement=-1;
    int ticket(int side,bool replacement){
        auto& stream=advice[side];
        const size_t index=replacement ? published+(side!=first_replacement) : move_base+side;
        while(stream.draw_count()<index) stream.next();
        return stream.next(); // 本席连倒只消耗自己的序列，重选沿用原票
    }
    const BattleContext& ctx()const {return *ctl.context(id);}
    // 词表外的精灵、招式编号换成未知编号，记进 observer.misses。
    // 正常词号直接写原编号。只有词表外诊断才需要通过控制器重新取回合号。
    int pet(int id) {
        return cat.tables.pets.contains(id)?id:cat.tables.pet(id,observer.misses,ctx().roundCount);
    }
    int move(int id,int pet) {
        return cat.tables.moves.contains(id)?id:cat.tables.move(id,observer.misses,pet,ctx().roundCount);
    }
    SeerRobot team(int s,const int* plan,const int* individual=nullptr) {
        auto pet=[&](int n){
            const int* p=plan+n*P;
            build[s][n]=p[0];
            ElfPet e(cat.entries.at(p[0]).pet);
            e.damage_resist={p[1],p[2],p[3]};
            for(int k=0;k<3;++k){
                if(!e.resistance.setControlSlot(k,p[4+2*k],p[5+2*k]) ||
                   !e.resistance.setUncontrolSlot(k,p[10+2*k],p[11+2*k]))
                    throw std::runtime_error("invalid resistance");
            }
            return e;
        };
        SeerRobot r({pet(0),pet(1),pet(2),pet(3),pet(4),pet(5)},cat.stock);
        const int* q=plan+6*P;
        if(q[0]>=0){
            const auto& g=cat.gear.at(q[0]);
            suit[s]=g.id;
            r.equip_item_ids=g.parts;
        }
        if((glasses[s]=q[1])>0) r.equip_item_ids.push_back(q[1]);
        // The training plan has one shared percentage. Live packets are per pet.
        for(int i=0;i<6;++i)
            r.elfPets[i].resistance.setCompleteImmunity(individual?individual[i]:q[2]);
        int k=0;
        for(auto& [item,count]:r.medicines) count=q[3+k++];
        for(int id:rescue_items)
            if(r.medicines.at(id)<0 || r.medicines.at(id)>cat.stock.at(id))
                throw std::runtime_error("rescue stock out of range");
        return r;
    }
    Game(const Catalog& c,const int* plan,unsigned seed,const int* individual=nullptr,int owner=0):cat(c),advice{SbsRng(seed),SbsRng(seed)}{
        auto opened=ctl.start({team(0,plan,owner==0?individual:nullptr),team(1,plan+6*P+9,owner==1?individual:nullptr)},seed,c.rounds,true,true,BattleFsm::LogMode::Quiet);
        if(!opened) throw std::runtime_error(opened.error);
        id=opened.id; game_seed=seed;
        std::copy_n(plan,opening.size(),opening.begin());
        // 控制器只借出 const 指针。底层分支可写，仅挂接引擎自带的事件抄送口。
        auto& context=const_cast<BattleContext&>(ctx());
        context.event_center_.set_delivery_sink(&events);
        record_survival(context);
    }
    void consume(int active[2]){
        auto& c=ctx();
        for(auto& e:events){
            if(e.type==EventType::EVENT_ENTER_STAGE && e.actor>=0 && e.actor<2)
                active[e.actor]=c.on_stage[e.actor];
            public_event(e,active);
            memory.record(c,e,active);
#ifdef SEER_FIGHTLAB
            if(lab) lab->event(c,e,active);
#endif
            EVENT_PROBE(this,e);
            if(e.type==EventType::EVENT_SKILL_USED && e.actor>=0 && e.actor<2 && e.skill_id>0){
                observer.used(c.seerRobot[e.actor].elfPets[active[e.actor]],e.actor,active[e.actor],e.skill_id);
                auto& seen=used[e.actor][active[e.actor]];
                if(std::find(seen.begin(),seen.end(),e.skill_id)==seen.end()) seen.push_back(e.skill_id);
                last[e.actor]=e.skill_id;
            }else if(e.type==EventType::EVENT_TAKE_DAMAGE && e.target>=0 && e.target<2)
                damage[e.target]+=e.amount;
        }
        events.clear();
    }
    // 只排除公开上确定不能出招的对手。盲补位时新上场者仍可先攻。
    // 对手能否打穿血线取决于未选动作、暴击及附伤，不能用已见最高威力作上限。
    bool possible_attack(int foe)const{
        const auto& c=ctx();
        const auto& b=c.seerRobot[foe].elfPets[c.on_stage[foe]];
        if(b.hp<=0) return c.seerRobot[foe].allive()>0;
        if(c.forced_expel_pending[foe]) return false;
        if(!has_blocking_control_status(&c,foe)) return true;
        switch(b.soulMark.id){
        case 2175: case 2231: case 2375: case 2098: case 2509: case 2500: return true;
        case 2376: return c.has_active_abnormal_status(foe,int(AbnormalStatusId::Paralysis));
        }
        return false;
    }
    bool switch_cleanse(int s)const{
        const auto& c=ctx();
        const int foe=1-s,slot=c.on_stage[foe];
        const auto& b=c.seerRobot[foe].elfPets[slot];
        if(b.hp>0 && is_active_switch_blocked(&c,foe)) return false;
        for(const auto& seen:memory.known[foe]){
            const int i=seen.slot;
            if(seen.fraction<=0 || i==slot) continue;
            const auto& p=c.seerRobot[foe].elfPets[i];
            switch(p.soulMark.id){
            case 2552:
                if(!takeover[foe][i] && ((i==0)!=swapped[foe][i])) return true;
                break;
            case 2577: // 黄月英：前一轮攻击被免疫时改为封攻击
                if(blocked_round[foe]!=c.roundCount-1) return true;
                break;
            case 2516: // 只判断公开的决斗、落败标记是否存在
                if(!add19::duel(p) && !add19::duel(c.seerRobot[s].elfPets[c.on_stage[s]])) return true;
                break;
            }
        }
        return false;
    }
    bool earlier_cleanse(int s)const{
        const auto& c=ctx();
        const int foe=1-s,slot=c.on_stage[foe];
        const auto& b=c.seerRobot[foe].elfPets[slot];
        const auto& a=c.seerRobot[s].elfPets[c.on_stage[s]];
        if(!possible_attack(foe)) return false;
        if(a.soulMark.id==922 && !visible::number(a.soulmark_storage,light04::revived)){
            // 致死时携带 2610 会先加层，再由 922 复活解控。
            if(visible::number(a.soulmark_storage,light04::layers)>0) return true;
            for(const auto& move:a.skills) if(light04::has(move,2610)) return true;
        }
        if(b.hp<=0) return false;
        // 杰洛恩只需任一满 PP 命中，未展示的格和余量不可见。
        if(b.soulMark.id==2298) return true;
        for(int id:used[foe][slot]){
            switch(id){
            case 29055: case 37300: // 2173、2165 吸走目标异常
            case 29193: case 29346: // 2367
            case 38284: case 38450: case 38473: // 2419、2226、2548
                return true;
            case 38275: // 2410：最早三轮后转态，重施控制可能被抵抗
                if(c.roundCount-entry_round[foe]>=3) return true;
                break;
            }
        }
        return false;
    }
    bool selection_benefit(int s,const Skills& h)const{
        const auto& c=ctx();
        const auto& a=c.seerRobot[s].elfPets[c.on_stage[s]];
        const auto& b=c.seerRobot[1-s].elfPets[c.on_stage[1-s]];
        // These effects explicitly test selection before the skill-use gate.
        if(a.soulMark.id==2231 || a.soulMark.id==2427 || a.soulMark.id==1116 ||
           a.soulMark.id==1201) return true;
        if(a.soulMark.id==2175){
            if(&h==&a.skills[2]) return true; // 乂, DES 360
            if(!survived[s][c.on_stage[s]] && possible_attack(1-s)) return true;
        }
        if(c.has_active_abnormal_status(s,int(AbnormalStatusId::Overclock)) &&
           h.pp>=0 && h.pp<h.maxPP) return true;
        if(b.hp>0){
            if(b.soulMark.id==2215) return true; // 芯数不向本席公开，不能偷看是否已满
            if(b.soulMark.id==2148) return true; // prevent the no-selection immunity
            if(b.soulMark.id==2492 && moni_pub_get(c.plugin_storage,kMoniPubLv+1-s)>0) return true;
            if(b.soulMark.id==kMistikeMarkId && mistike_pub_locks(c.plugin_storage,s)<kMistikeLockCap)
                for(const auto& ticket:c.rule_center_.entries())
                    if(ticket.target==s && ticket.source_effect_id==kMistikeMarkId && ticket.register_round==c.roundCount)
                        return true;
        }
        // A round-start cleanse can occur before either side acts.
        if(a.soulMark.id==2375){
            if(is_active_switch_blocked(&c,s) ||
               c.has_active_abnormal_status(s,int(AbnormalStatusId::Overclock))) return true;
            // First critical hit can cleanse before our move. The coupled stat-drop
            // immunity is revoked by the same event that consumes the guard.
            for(const auto& ticket:c.rule_center_.entries())
                if(ticket.source_owner==s && ticket.source_effect_id==a.soulMark.id &&
                   ticket.category==RuleCategory::IMMUNE && ticket.subtype==int(ImmunityType::STAT_DROP))
                    return true;
        }
        if(a.soulMark.id==1317) return true; // survives lethal while afflicted and cleanses
        if(a.soulMark.id==2519 && std::ranges::any_of(a.marks,[](const auto& mark){
            return mark.name=="渐烬" && mark.count>0;
        })) return true;
        if(switch_cleanse(s) || earlier_cleanse(s)) return true;
        if(a.soulMark.id==2509 && 2*a.hp>resolve_pet_max_hp(a)) return true;
        if(a.soulMark.id==2500 && 2*a.hp<resolve_pet_max_hp(a)) return true;
        if(a.soulMark.id==2098){
            auto it=a.on_stage_storage.find(209804); // add15_frigg.cpp: scheduled clean round
            if(it!=a.on_stage_storage.end() && any_int_or(it->second,-1)==c.roundCount) return true;
        }
        for(const auto& eff:h.rawEffectRecords) if(eff.effect_id==2346 ||
                (eff.effect_id==2347 && c.rule_center_.has_round_type(s))){
            int owner=c.find_pet_with_soulmark(s,kWujiMarkId);
            if(owner<0) break;
            const auto& store=c.seerRobot[s].elfPets[owner].soulmark_storage;
            auto it=store.find(kWujiYaoltKey);
            if(it!=store.end() && any_int_or(it->second)>=3) return true;
        }
        // All simultaneous blockers must be removable. Sleep may break on an earlier
        // attack. Lei removes paralysis at round start. Do not consult a hidden choice.
        for(int i=0;i<=kOfficialAbnormalStatusMaxId;++i){
            auto st=AbnormalStatusId(i);
            if(!is_control_abnormal_status(st)||!c.has_active_abnormal_status(s,i)||
               st==AbnormalStatusId::ParasitizeOpponent||st==AbnormalStatusId::Sleep||
               (st==AbnormalStatusId::Paralysis && a.soulMark.id==2376)||
               (a.soulMark.id==1940 && 2*a.hp<resolve_pet_max_hp(a) && (i==6||i==7) && possible_attack(1-s))||
               (st==AbnormalStatusId::Fanaticism && (b.hp<=0||!c.opponent_is_faith_target(s)||
                 (c.seerRobot[1-s].allive()>1 && !is_active_switch_blocked(&c,1-s))))) continue;
            return false;
        }
        return true;
    }
    bool control_blocks(int s)const{
        const auto& c=ctx();
        return has_blocking_control_status(&c,s);
    }
    void legal_mask(int s, Mask& m,bool recommend=true) const {
        const auto& c=ctx();
        const auto& r=c.seerRobot[s];
        const bool death=c.currentState==State::CHOOSE_AFTER_DEATH;
        const int slot=c.on_stage[s];
        const auto& a=r.elfPets[slot];
        const bool expel=!death && c.forced_expel_pending[s]!=0;
        const bool blocked=is_active_switch_blocked(&c,s);
        m[17]=!death;
        auto item=r.medicines.begin();
        for(int z=11;z<17;++z){
            m[z]=item!=r.medicines.end()&&!death&&!expel&&item->second>0&&a.hp>0&&!c.is_death_registered(s,slot);
            if(item!=r.medicines.end()) ++item;
        }
        for(int i=0;i<6;i++){
            const auto& e=r.elfPets[i];
            m[5+i]=e.hp>0 && (death ? (i!=slot && a.hp<=0) : (!blocked&&!expel&&!e.is_locked));
        }
        const bool controlled=recommend && !death && !expel && control_blocks(s);
        for(int k=0;k<5;k++){
            const auto& h=a.skills[k];
            m[k]=!death&&!expel&&(!controlled||selection_benefit(s,h))&&h.skill_usable(&c,s)&&
                 h.query_selectable(&c,s)==SkillSelectionResult::SELECTABLE;
        }
    }
// Included inside Game. No enemy move, pending choice, roll or condition callback is read.
bool seal101_extra(const ElfPet& a,const Skills& h) const {
    // Conservative candidate lists from list101.py. Do not narrow a command
    // when a selection/use trigger or a conditional bypass has not been resolved.
    static constexpr int souls[]={685,736,866,903,1011,1029,1035,1038,1067,1083,1113,1116,1128,1164,1191,1201,1249,1284,1287,1299,1316,1317,1375,1383,1715,1737,1753,1780,1814,1845,1874,1935,1940,1950,1963,1964,2025,2041,2057,2077,2098,2107,2124,2126,2136,2138,2148,2157,2174,2177,2198,2215,2216,2231,2235,2236,2237,2238,2257,2260,2268,2272,2298,2343,2347,2375,2376,2377,2425,2427,2436,2456,2470,2471,2492,2500,2507,2510,2511,2513,2519,2520,2522,2532,2545,2547,2548,2553,2567};
    static constexpr int moves[]={539,668,694,696,699,747,758,777,779,827,881,954,1002,1070,1412,1431,1443,1484,1487,1491,1508,1532,1640,1774,1782,1794,1803,1848,1860,1861,1887,1889,1894,1899,1904,1926,1956,1964,2000,2006,2020,2025,2028,2030,2043,2058,2072,2083,2115,2126,2142,2143,2175,2192,2242,2247,2269,2280,2298,2302,2304,2306,2322,2331,2339,2345,2346,2347,2349,2359,2365,2370,2380,2382,2394,2418,2476,2484,2488,2489,2490,2491,2501,2504,2570,2593,2603,2610,2626};
    if(std::ranges::binary_search(souls,a.soulMark.id))return true;
    for(auto& r:h.rawEffectRecords) if(std::ranges::binary_search(moves,r.effect_id))return true;
    for(auto kind:{SkillExecResult::SKILL_INVALID,SkillExecResult::INHERENT}){
        auto it=h.effectBranches.find(kind);
        if(it!=h.effectBranches.end()&&!it->second.empty())return true;
    }
    return false;
}
void seals101(int s,Frame& f)const{
    using R=RuleCategory;
    const auto& c=ctx();
    const int t=1-s,now=c.roundCount;
    const auto& a=c.seerRobot[s].elfPets[c.on_stage[s]];
    const auto& b=c.seerRobot[t].elfPets[c.on_stage[t]];
    if(f.info[5] || a.hp<=0 || b.hp<=0 || !f.mask[17])return;
    const auto& rules=c.rule_center_;
    const bool ban=rules.is_skill_ban(s,now);
    // 2268 + effect_des 277. On exit the lock takes over from the entry window.
    // On return the entry window takes over. A lock alone on stage is not a ban.
    const bool lock=mistike_pub_lock_slot(c.plugin_storage,s)==c.on_stage[s] &&
                    mistike_pub_locks(c.plugin_storage,s)>0;
    bool locked=false;
    if(lock&&ban) for(auto& r:rules.entries()){
        if(r.category!=R::SKILL_BAN||r.target!=s||r.source_owner!=t)continue;
        if(r.is_round_type() && (now<r.register_round||rules.is_expired(r,now)))continue;
        if(r.source_effect_id==kMistikeMarkId*10+1 ||
           (r.source_effect_id==kMistikeMarkId && r.register_round<now))locked=true;
    }
    // 1164: the public >280 red-damage proc follows the target slot even if
    // the attacker switches. Read the paired round/slot, never a hidden bench.
    const int parity=2*t+(now&1);
    const bool bound=now>0 && visible::number(c.plugin_storage,990116421+parity)==now &&
                      visible::number(c.plugin_storage,990116431+parity)==c.on_stage[s];
    const bool through=rules.query_penetrate(s,R::PENETRATE_ATTACK,now).ignore_attack_immunity;
    bool suppress=false;
    for(const auto& r:rules.entries())if(r.category==R::ARMOR_SUPPRESS&&r.target==t)suppress=true;
    const bool force=a.soulMark.id==2198 || leichen_awaken_active(a,now) ||
                     (a.soulMark.id==2553&&a.on_stage_storage.contains(572));
    // Only identify already disclosed sources. A naked id in the enemy's build
    // is never evidence. The permanent Oscar carry is public by competition rule.
    auto known=[&](int id){
        if(id==b.soulMark.id)return true;
        for(auto& v:observer.seen[t])if(v.used(id))return true;
        for(auto& v:observer.seen[s])if(v.used(id))return true;
        return false;
    };
    // skill (or explicit marker) has been announced. Pure rule checks do not
    // consume charges, invoke random predicates, or inspect committed actions.
    bool attrSeal=false,atkSeal=false,attrAbsolute=ban,atkAbsolute=rules.is_attack_nullified(s,now);
    bool ppSeal=false;
    for(const auto& r:rules.entries()){
        if(r.is_round_type()&&(now<r.register_round-int(r.covers_previous)||rules.is_expired(r,now)))continue;
        if(r.source_slot>=0 && r.source_owner>=0 && r.source_owner<=1 &&
           r.scope==EffectScope::ON_STAGE && c.on_stage[r.source_owner]!=r.source_slot)continue;
        if(r.category==R::SEAL && r.target==s && r.source_effect_id==41251 && b.soulMark.id==2470)
            ppSeal=r.remaining_counts>0;
        if(r.condition||r.anomaly_condition||r.anomaly_roll)continue;
        // HIT_INVALID is consumed by defender index, SEAL by skill user.
        if(is_hit_invalid_category(r.category)&&r.target==t){
            if(r.category==R::HIT_INVALID_ATTRIBUTE)attrAbsolute=true;
            else atkAbsolute=true;
        }
        if(r.category!=R::SEAL||r.target!=s)continue;
        if(!known(r.source_effect_id) && r.source_owner!=s)continue;
        if(r.responds_to(true))(r.penetrable?attrSeal:attrAbsolute)=true;
        if(r.responds_to(false))(r.penetrable?atkSeal:atkAbsolute)=true;
    }
    // foe_bound::seal emits a ticket only when the move begins.
    for(auto st:{State::BATTLE_ROUND_START,State::BATTLE_FIRST_BEFORE_SKILL_HIT}){
        for(auto& [key,e]:c.skills_effects.at(st,s)){
            if(!visible::live(c,s,*e))continue;
            const auto& v=e->getEffect()->args.owned_int_args;
            if(v.size()!=5||v[0]!=t||v[1]!=e->getEffectId()||v[4]>now||!known(v[1]))continue;
            auto kind=SealKind(v[2]);
            if(st==State::BATTLE_ROUND_START&&(kind==SealKind::SEAL_ATTRIBUTE||kind==SealKind::SEAL_ATTRIBUTE_HIT))
                (v[3]?attrSeal:attrAbsolute)=true;
            if(st!=State::BATTLE_ROUND_START&&kind==SealKind::SEAL_ATTACK)
                (v[3]?atkSeal:atkAbsolute)=true;
        }
    }
    // 1328+2125, 1164, the visible sea mark (269), and public dial return.
    attrSeal|=b.id==3425||bound;
    attrAbsolute|=std::ranges::any_of(a.marks,[](auto& m){return m.id==269&&m.count>0;});
    atkSeal|=b.soulMark.id==2272 && visible::number(c.plugin_storage,4677100+t)>0;
    // 2306: an already public attack shield can be renewed until collapse.
    // Do not derive the threshold from reserve team HP.
    if(b.soulMark.id==2306 && !visible::number(b.soulmark_storage,23060001))
        for(const auto& r:rules.entries())if(r.category==R::SEAL && r.source_effect_id==2306 &&
            r.source_owner==t && r.target==s && r.remaining_counts>0)atkSeal=true;
    const bool star=b.soulMark.id==1029 && visible::number(b.soulmark_storage,1029002)==now &&
                    b.soulmark_storage.contains(1029003);
    
    for(int k=0;k<5;k++){
        const auto& h=a.skills[k];
        auto out=f.x.data()+visible::action+10*k;
        const bool attr=h.type==SkillType::Attribute;
        const bool pierce=through||h.penetration_flags.ignore_attack_immunity;
        const bool bypass=force || h.penetration_flags.force_execute || (c.force_execute_on_pp0[s]&&h.pp==0);
        const bool fixed=attr && (locked || (bound&&!pierce&&!suppress));
        
        const bool pp=ppSeal && std::ranges::any_of(a.skills,[&](auto& other){
            return other.pp==1&&other.type==h.type;
        });
        const bool subtype=star && !attr && int(h.type)==visible::number(b.soulmark_storage,1029003);
        const bool unpierced=!pierce&&!suppress;
        const bool warning=!bypass&&((attr?attrAbsolute:atkAbsolute)||
                    (unpierced&&(pp||subtype||(attr?attrSeal:atkSeal))));
        out[7] = warning;

        if(!fixed||!f.mask[k]||bypass)continue;
        // A choice can deny the other side a bonus even if its hit is sealed.
        const bool benefit=seal101_extra(a,h) || b.soulMark.id==2215 || b.soulMark.id==2492 ||
             b.soulMark.id==2148 || (control_blocks(s)&&selection_benefit(s,h)) ||
             c.has_active_abnormal_status(s,int(AbnormalStatusId::Overclock));
        const bool certain=!benefit;
        if (certain){
            f.mask[k]=0;
            out[1]=0;
            out[7]=1;
            out[9]=1;
        }
    }
}
    void snapshot(int s, Frame& f) {
        // 训练在回合结算之前补位。实况桥若已推进再收到阵亡包，须显式告知。
        snapshot(s, f, false);
    }
    void snapshot(int s, Frame& f, bool round_already_advanced) {
        const auto& c=ctx();
        auto& x=f.x;
        auto& m=f.mask;
        auto& t=f.info;
        bool death=c.currentState==State::CHOOSE_AFTER_DEATH;
        int slot=c.on_stage[s],enemy=1-s;
        const auto& r=c.seerRobot[s];
        const auto& a=r.elfPets[slot];
        const auto& b=c.seerRobot[enemy].elfPets[c.on_stage[enemy]];
        legal_mask(s,m);
        for(int j:{0,1}) t[15+j]=memory.appeared[j];
#ifdef SEER_FIGHTLAB
        if(lab && lab->side==s){
            // 设备计时留在桥内。采样不能把任何未轮到该席的中间包写给调用方。
            f.packet=std::make_shared<std::array<int,LabPublic::width>>();
            auto local=*lab;
            local.out=f.packet->data();
            local.freeze(*this,death);
        }
#endif
        const auto alive=r.allive();
        t[1]=s; t[3]=c.roundCount; t[5]=death; t[7]=alive-c.seerRobot[enemy].allive(); t[8]=slot;
        x[0]=float(c.roundCount)/cat.rounds; x[1]=death; x[3]=slot/5.f;
        x[4]=suit[s]/500.f; x[5]=cat.reveal?suit[enemy]/500.f:0;
        x[6]=(glasses[s]%10000)/2000.f; x[7]=s;
        x[8]=a.hp/1000.f; x[9]=pet(b.id)/5000.f;
        x[10]=b.elementalAttributes[0]/150.f; x[11]=b.elementalAttributes[1]/150.f;
        x[12]=float(std::max(0,b.hp))/std::max(1,b.numericalBase.arr[5]);
        x[13]=b.shield_bank_.total()/500.f; x[14]=b.hood_bank_.total()/500.f; x[15]=alive/6.f;
        const int cap_rounds=c.max_rounds>0?c.max_rounds:49;
        const int foe_dead=memory.public_dead(enemy);
        // 真服补位属于下一手，与随后出招显示同一余量。原有列 0 仍按引擎轮次。
        const int played=c.roundCount+int(death && !round_already_advanced);
        x[EXTRA+0]=float(std::max(0,cap_rounds-played))/49.f;
        x[EXTRA+1]=foe_dead/6.f;
        x[EXTRA+2]=float(alive-(6-foe_dead))/6.f;
        for(int k=0;k<6;k++) x[EXTRA+3+k]=memory.used_med[enemy][k]/50.f;
        for(int k=0;k<2;k++){
            int p=k?enemy:s;
            x[16+k]=damage[p]/5000.f; x[18+k]=last[p]/40000.f;
            for(int i=0;i<6;i++) x[20+6*k+i]=c.ability_levels[p][i]/6.f;
            for(int i=0;i<kOfficialAbnormalStatusSlotCount;i++){
                bool active=observer.seen[p][c.on_stage[p]].clock[i]>0;
                x[32+45*k+i]=active;
                if(k==0 && active && is_control_abnormal_status(static_cast<AbnormalStatusId>(i))){
                    t[6]=1;
                    t[18]=std::max(t[18],observer.seen[s][slot].clock[i]);
                }
            }
        }
        x[2]=t[6];
        // 统计专用，绝不拼入 x。合法性在真正提交时用同一冻结掩码或重新选择掩码判断。
        if(t[6]&&!death){
            const int owner=c.find_pet_with_soulmark(s,kWujiMarkId);
            int layers=0;
            if(owner>=0){
                const auto& store=r.elfPets[owner].soulmark_storage;
                auto it=store.find(kWujiYaoltKey);
                if(it!=store.end()) if(auto level=std::any_cast<int>(&it->second)) layers=*level;
            }
            for(int j=0;j<5;j++) for(auto& eff:a.skills[j].rawEffectRecords){
                int id=eff.effect_id;
                if(id==2145 || id==2322 || (id==2346 && layers>=3)) t[19]|=1<<j;
            }
        }
        int z=0;
        for(auto [item,n]:r.medicines){
            x[122+z++]=n/50.f;
        }
        for(int i=0;i<6;i++){
            auto& e=r.elfPets[i];
            auto& msg=cat.entries.at(build[s][i]).msg;
            auto& v=msg.cultivate_cfg;
            auto* own=x.data()+OWN_CONFIG+6*i;
            own[0]=v.dv/31.f;
            own[1]=e.commonTrait.star_level/5.f;
            if(auto v=own_stats[s].find(e.id);v!=own_stats[s].end()){
                own[0]=v->second.first/31.f;
                own[1]=v->second.second/5.f;
            }
            for(int j=0;j<4;j++){
                int id=e.skills[j].gem.id;
                own[2+j]=id ? (id-1800000)/315.f : 0.f;
            }
            float* y=x.data()+128+144*i;
            y[0]=pet(e.id)/5000.f; y[1]=e.elementalAttributes[0]/150.f; y[2]=e.elementalAttributes[1]/150.f;
            y[3]=i==slot; y[4]=e.hp/1000.f; y[5]=e.shield_bank_.total()/500.f; y[6]=e.hood_bank_.total()/500.f;
            y[7]=e.soulMark.id/3000.f; y[8]=e.commonTrait.id/5000.f;
            y[9]=v.nature_id/25.f; y[10]=v.title_id/1000.f; y[11]=msg.oracle_on;
            for(int k=0;k<6;k++){
                y[12+k]=e.numericalBase.arr[k]/1000.f; y[18+k]=v.ev[k]/255.f;
            }
            for(int k=0;k<3;k++){
                y[24+k]=v.inscriptions[k]/50000.f;
                auto [u,w]=e.resistance.getControlSlot(k);
                auto [d,h]=e.resistance.getUncontrolSlot(k);
                y[27+4*k]=u/45.f; y[28+4*k]=w/100.f; y[29+4*k]=d/45.f; y[30+4*k]=h/100.f;
            }
            y[39]=e.resistance.getCompleteImmunity()/100.f;
            y[40]=e.damage_resist.crit_pct/35.f; y[41]=e.damage_resist.fixed_pct/35.f;
            y[42]=e.damage_resist.percent_pct/35.f; y[43]=v.hp_cap20; y[44]=v.guild_boost; y[45]=v.annual_bonus;
            for(int k=0;k<5;k++){
                auto& h=e.skills[k];
                float* q=y+48+18*k;
                q[0]=move(h.id,e.id)/40000.f; q[1]=h.power/200.f; q[2]=h.pp/40.f; q[3]=h.maxPP/40.f;
                q[4]=h.priority/5.f; q[5]=h.element[0]/150.f; q[6]=h.element[1]/150.f;
                q[7]=int(h.type)/2.f; q[8]=h.accuracy/100.f; q[9]=h.must_hit;
                int n=0;
                for(const auto& eff:h.rawEffectRecords) {
                    if(n==8) break;
                    q[10+n++]=eff.effect_id/3000.f;
                }
            }
        }
        // 只写实发事件中的技能，按首次暴露的顺序，不泄漏原槽位、剩余 PP 和未登场队员。
        int p=992;
        for(int id:used[enemy][c.on_stage[enemy]]){
            if(p+8>1088) break;
            x[p]=move(id,b.id)/40000.f;
            {
                const auto& h=move_of(b,id);
                x[p+1]=h.power/200.f; x[p+2]=h.element[0]/150.f; x[p+3]=h.priority/5.f;
                x[p+4]=h.maxPP/40.f; x[p+5]=int(h.type)/2.f;
                for(size_t j=0;j<std::min<size_t>(2,h.rawEffectRecords.size());++j)
                    x[p+6+j]=h.rawEffectRecords[j].effect_id/3000.f;
            }
            p+=8;
        }
        struct Names { Game& g; int pet(int id)const{return g.pet(id);} int move(int id,int e)const{return g.move(id,e);} };
        memory.view(c,s,used,x.data(),Names{*this});
        const auto bonus=cat.visible_gear.find(cat.reveal ? suit[enemy] : 0);
        // Exactly the order used by PublicMemory::view, including revealed reserves.
        for(int i=0;i<6;++i){
            float* cfg=x.data()+FOE_CONFIG+17*i;
            std::fill_n(cfg,17,0.f);
            if(i>=int(memory.known[enemy].size())){cfg[0]=1.f;continue;}
            int slot=memory.known[enemy][i].slot;
            const int visible_id=c.seerRobot[enemy].elfPets[slot].id;
            auto hit=profiles[enemy].find(visible_id);
            const auto* pub=hit==profiles[enemy].end()?nullptr:&hit->second;
            if(!pub && build[enemy][slot]<0){cfg[0]=1.f;continue;}
            const auto* shown=pub?nullptr:&cat.entries.at(build[enemy][slot]);

            for(int k=0;k<6;k++){
                double mean=pub?pub->estimate[k]:shown->estimate[k];
                if(bonus!=cat.visible_gear.end())
                    mean=(mean+bonus->second.flat[k])*(1.+bonus->second.pct[k]/100.);
                cfg[1+k]=float(mean/1000.);
                cfg[7+k]=(pub?pub->ev[k]:shown->msg.cultivate_cfg.ev[k])/255.f;
            }
            cfg[13]=(pub?pub->nature:shown->msg.cultivate_cfg.nature_id)/25.f;
            cfg[14]=(pub?pub->trait:shown->pet.commonTrait.id)/5000.f;
            cfg[15]=(pub?pub->dv:shown->msg.cultivate_cfg.dv)/31.f;
            cfg[16]=(pub?pub->star:shown->pet.commonTrait.star_level)/5.f;
        }
        observer.write(c,s,cat.tables,memory,used,m.data(),x.data(),row_limit);
        seals101(s,f);
#ifdef BROKEN_VISIBILITY
        for(int k=0;k<5;k++) x[D-1-k]=b.skills[k].id;
#endif
        int best=-1;
        for(int k=0;k<5;k++) if(m[k] && (best<0||a.skills[k].power>a.skills[best].power)) best=k;
        if(best<0) for(int k=5;k<11;k++) if(m[k]&&k!=5+slot){best=k; break;}
        t[10]=best<0?17:best;
    }
    // 只投影已确定的离场，不派发登场事件，不借用补位后的真实状态。
    // 回合扣减和异常衍化在补位前已经执行过，不能再 tick 一次。
    struct Leaving {
        BattleContext& c;
        visible::Undo undo;
        int rounds[2],watchers[2],pipelines[2];
        bool ignore[2], locked[2][6][5];
        SkillReplaceSource replacement[2];
        explicit Leaving(BattleContext& context):c(context){
            undo.before(c,visible::Undo::Rules);
            for(int s:{0,1}){
                rounds[s]=c.round_effect_valid_id[s];
                watchers[s]=c.watcher_valid_id[s];
                pipelines[s]=c.pipeline_valid_id[s];
                ignore[s]=c.ignore_pp[s];
                replacement[s]=c.pending_skill_replacement[s];
                for(int k=0;k<6;++k) for(int j=0;j<5;++j)
                    locked[s][k][j]=c.seerRobot[s].elfPets[k].skills[j].is_locked;
            }
        }
        void leave(int s){
            // 与 invalidate_on_stage_effects 的离场顺序相同。只暂时切换有效期，
            // 不销毁原件；TEAM 传承仍生效。否则旧魂印会把候选的参数当成自己的。
            ++c.round_effect_valid_id[s];
            ++c.watcher_valid_id[s];
            ++c.pipeline_valid_id[s];
            c.rule_center_.clear_on_stage(s,c.on_stage[s]);
            c.ignore_pp[s]=false;
            c.pending_skill_replacement[s]={};
            auto& old=c.getPet(s);
            // 引擎的解析绑定在离场者身上，目标可能是后备。只解除绑定的那一招。
            if(old.soulmark_storage.contains(star18::parsed)){
                undo.before(c,visible::Undo::Soul);
                star18::release(&c,s,old);
            }
        }
        ~Leaving(){
            undo.restore(c);
            for(int s:{0,1}){
                c.round_effect_valid_id[s]=rounds[s];
                c.watcher_valid_id[s]=watchers[s];
                c.pipeline_valid_id[s]=pipelines[s];
                c.ignore_pp[s]=ignore[s];
                c.pending_skill_replacement[s]=replacement[s];
                for(int k=0;k<6;++k) for(int j=0;j<5;++j)
                    c.seerRobot[s].elfPets[k].skills[j].is_locked=locked[s][k][j];
            }
        }
    };
    // 重新生成下一回合的异常时钟、规则窗口和先制预告。真实观察记忆另存。
    void preview_move(BattleContext& c,int side,Frame& frame){
        auto prior=std::move(observer);
        observer=visible::Observer{};
        for(int j:{0,1}) std::copy_n(prior.seen[j],6,observer.seen[j]);
        observer.marked=prior.marked;
        observer.observe(c,cat.tables);
        snapshot(side,frame);
        for(const auto& [key,v]:observer.misses.seen)
            prior.misses.seen.try_emplace(key,0,v.second).first->second.first+=v.first;
        observer=std::move(prior);
    }
    // 对手还没有选人时生成整帧。正常单倒只需生成一张存活方的出招帧。
    // 同倒时分别预览自己可选的每个后备，不执行登场效果，也不触碰结算随机流。
    // 和先制预告一样，借用视角字段，到作用域末全部复原。
    void before_entry(int first){
        auto& c=const_cast<BattleContext&>(ctx());
        pending=std::make_unique<BeforeEntry>();
        pending->start=submitted.size();
        int other=1-first;
        bool both=server::player_must_switch_pet(c,other);
        if(both){
            auto& wait=pending->replacement[other];
            wait=std::make_unique<Frame>();
            snapshot(other,*wait);
        }
        first_replacement=first;
        move_base=published+1+both; // 双倒需要两次公开可知的补位
        visible::Preview::Guard phase(c);
        Leaving leaving(c);
        leaving.leave(first);
        if(both) leaving.leave(other);
        c.currentState=State::OPERATION_CHOOSE_SKILL_MEDICAMENT;
        ++c.roundCount;
        for(int side:{0,1}){
            if(!both && side==first) continue;
            const int original=c.on_stage[side];
            pending->original[side]=original;
            for(int k=0;k<6;k++){
                if(!both && k!=original) continue;
                if(both && c.seerRobot[side].elfPets[k].hp<=0) continue;
                auto& frame=pending->move[side][k];
                frame=std::make_unique<Frame>();
                if(!both){
                    preview_move(c,side,*frame);
                    continue;
                }
                // 不能用上一只的能力等级或异常。每个假定槽从同一份公开记忆开始。
                struct Restore {
                    BattleContext& c; int s,slot;
                    std::array<int,BattleContext::kAbilityLevelSlotCount> levels;
                    std::array<int,kOfficialAbnormalStatusSlotCount> status;
                    ~Restore(){
                        c.on_stage[s]=slot;
                        c.abnormal_status_end_round[s]=status;
                        std::copy(levels.begin(),levels.end(),c.ability_levels[s]);
                    }
                } restore{c,side,original,{},c.abnormal_status_end_round[side]};
                std::copy_n(c.ability_levels[side],restore.levels.size(),restore.levels.begin());
                c.on_stage[side]=k;
                c.abnormal_status_end_round[side].fill(0);
                std::fill_n(c.ability_levels[side],restore.levels.size(),0);
                preview_move(c,side,*frame);
                frame->info[15+side]|=1<<k;
            }
        }
    }
    // 登场时又有人倒下。只把本席已经倒下的槽更新到第一次补位前的局面。
    // 控制器带事件抄送口时不允许 clone，稀有的连倒以原种子和已交动作重放。
    void repeated_entry(int side,Frame& frame){
        if(pending->selected[1-side]<0){
            observer.observe(ctx(),cat.tables);
            snapshot(side,frame);
            return;
        }
        int individual[6];
        for(int i=0;i<6;++i)
            individual[i]=ctx().seerRobot[0].elfPets.at(i).resistance.getCompleteImmunity();
        auto replay=std::make_unique<Game>(cat,opening.data(),game_seed,individual);
#ifdef SEER_FIGHTLAB
        std::array<int,LabPublic::width> scratch{};
        if(lab) replay->lab=std::make_unique<LabPublic>(lab->side,scratch.data());
#endif
        Frame tmp;
        for(size_t j=0;j<pending->start;++j){
            replay->write(tmp.x.data(),tmp.mask.data(),tmp.info.data());
            replay->advance(submitted[j]);
        }
        auto& c=const_cast<BattleContext&>(replay->ctx());
        // 再补位重放也会先借用不同的本方槽位，再生成上一轮的观察。
        Leaving prior(c);
        if(c.on_stage[side]!=ctx().on_stage[side])prior.leave(side);
        c.on_stage[side]=ctx().on_stage[side];
        for(int k=0;k<6;++k)
            if(ctx().seerRobot[side].elfPets[k].hp<=0) c.seerRobot[side].elfPets[k].hp=0;
        replay->observer.observe(c,cat.tables);
        replay->snapshot(side,frame);
        replay->before_entry(side);
        for(int k=0;k<6;++k){
            pending->move[side][k]=std::move(replay->pending->move[side][k]);
            // 原先单倒，登场又击倒了对手，原补位席现在也需要一张盲选帧。
            if(!pending->move[1-side][k])
                pending->move[1-side][k]=std::move(replay->pending->move[1-side][k]);
        }
    }
    void decision(int side,Frame& frame){
        if(pending && pending->selected[1-side]>=0){
            int k=pending->selected[side];
            if(k<0) k=pending->original[side];
            auto& saved=pending->move[side][k];
            if(!saved) throw std::runtime_error("missing pre-entry observation");
            frame=*saved;
        }else snapshot(side,frame);
    }
    void write(float* out,unsigned char* mask,int* meta){
        auto& c=ctx();
        for(auto& r:c.seerRobot) for(auto& e:r.elfPets)
            if(e.id==4661 && e.hp>e.numericalBase.arr[5]){meta[0]=2;meta[4]=3;return;}
        if(c.effect_arg_faulted) throw std::runtime_error("effect argument fault");
        std::fill_n(meta,M,0);
        if(c.currentState==State::FINISHED){
            if(!c.finish_flag) throw std::runtime_error("missing settlement");
            int a=c.settlement_alive_count(0),b=c.settlement_alive_count(1);
            bool cap=c.max_rounds>0 && c.roundCount>=c.max_rounds;
            meta[0]=1; meta[11]=cap; meta[3]=c.roundCount+!cap;
            meta[2]=cap?(a==b?-1:a>b?0:1):(a&&!b?0:b&&!a?1:-1);
            return;
        }
        int s=c.current_player_id_;
        // 第二席直接读已经冻结的帧，避免再初始化和复制整张观察。
        std::optional<Frame> fresh;
        // 补位期按服务器判据找真正倒下的一侧。只通过 submit 传入该玩家。
        bool changed=c.currentState==State::CHOOSE_AFTER_DEATH &&
            !server::player_must_switch_pet(c,s) && server::player_must_switch_pet(c,1-s);
        if(changed){
            auto& living=c.seerRobot[s].elfPets[c.on_stage[s]];
            auto& fallen=c.seerRobot[1-s].elfPets[c.on_stage[1-s]];
            std::fprintf(stderr,"REASSIGN seed=%u round=%d stale=%d id=%d hp=%d actual=%d id=%d hp=%d\n",
                game_seed,c.roundCount,s,living.id,living.hp,1-s,fallen.id,fallen.hp);
            s=1-s;
        }
        if(cached && s==frozen.info[1] && c.currentState==State::OPERATION_CHOOSE_SKILL_MEDICAMENT
           && c.roundCount==frozen.info[3]){
            cached=false; second=true;
        }else{
            auto& f=fresh.emplace();
            cached=false; second=false;
            if(c.currentState==State::CHOOSE_AFTER_DEATH){
                if(!pending){
                    observer.observe(c,cat.tables);
                    snapshot(s,f);
                    before_entry(s);
                }else{
                    auto& wait=pending->replacement[s];
                    if(wait && pending->selected[s]<0) f=*wait;
                    else repeated_entry(s,f);
                }
            }else{
                memory.begin(c);
#ifdef SEER_FIGHTLAB
                if(lab) lab->begin(c);
#endif
                observer.observe(c,cat.tables);
                decision(s,f);
                frozen=Frame{}; decision(1-s,frozen); cached=true;
                pending.reset();
            }
        }
        auto& f=fresh?*fresh:frozen;
        // 真实合法集只用于提交校验。连随机陪练的建议也必须从玩家看见的集合抽。
        Mask legal{};
        // A hidden entry or the other seat's just-submitted switch must not retroactively
        // invalidate an offered skill. The FSM still resolves actual control at action time.
        legal_mask(s,legal,false);
        if(!f.info[5]) for(int k=0;k<5;++k) if(!f.mask[k])
            legal[k]=0;
        at_submit=legal; actor=s;
        int choices[A],n=0;
        if(f.mask[17]) choices[n++]=17;
        for(int i=0;i<17;i++) if(f.mask[i]) choices[n++]=i;
        if(!n){
            meta[0]=2;meta[4]=1;
            int slot=c.on_stage[s];
            auto& pet=c.seerRobot[s].elfPets[slot];
            std::fprintf(stderr,"NO_LEGAL round=%d death=%d side=%d slot=%d id=%d hp=%d alive=%d\n",
                         c.roundCount,f.info[5],s,slot,pet.id,pet.hp,c.seerRobot[s].allive());
            return;
        }
        f.info[17]=changed;
        random_ticket=ticket(s,f.info[5]);
        f.info[9]=choices[random_ticket%n];
#ifdef SEER_FIGHTLAB
        if(lab && s==lab->side) std::copy(f.packet->begin(),f.packet->end(),lab->out);
#endif
        std::copy(f.x.begin(),f.x.end(),out);
        std::copy(f.mask.begin(),f.mask.end(),mask);
        std::copy(f.info.begin(),f.info.end(),meta);
    }
    // 只返回变更后的合法集。没有新提交，不推进引擎或随机流。
    void retry(float* x,unsigned char* mask,int* t) const {
        std::copy(at_submit.begin(),at_submit.end(),mask);
        for(int k=0;k<5;k++){
            auto y=x+visible::action+10*k;
            y[9]=!at_submit[k]&&y[1];
            y[1]=at_submit[k];
        }
        t[12]=1;
        // 已交过一次后沿用原有重选机制，不提前用实际掩码更新随机对手。
        int choices[A],n=0;
        if(at_submit[17]) choices[n++]=17;
        for(int i=0;i<17;i++) if(at_submit[i]) choices[n++]=i;
        if(!n) throw std::runtime_error("no valid reselection");
        t[9]=choices[random_ticket%n];
        t[13]=t[14]=t[17]=0;
        int best=-1;
        auto& pet=ctx().seerRobot[actor].elfPets[ctx().on_stage[actor]];
        for(int k=0;k<5;k++)
            if(at_submit[k] && (best<0 || pet.skills[k].power>pet.skills[best].power)) best=k;
        if(best<0) for(int k=5;k<11;k++) if(at_submit[k] && k!=t[8]+5){best=k;break;}
        t[10]=best<0?17:best;
    }
    void advance(int a){
        const bool death=ctx().currentState==State::CHOOSE_AFTER_DEATH;
        int active[]={ctx().on_stage[0],ctx().on_stage[1]};
        memory.flags[0]=memory.flags[1]=0;
        submitted.push_back(a);
        if(death){if(pending) pending->selected[actor]=a-5;}
        else {
            memory.choice(ctx(),actor,a);
#ifdef SEER_FIGHTLAB
            if(lab) lab->choice(ctx(),actor,a);
#endif
        }
        Action op=a<5?Action::SelectSkill:a<11?Action::ChoosePet:a<17?Action::UseMedicine:Action::Skip;
        int k=a<5?a:a<11?a-5:a<17?a-11:-1;
        auto res=ctl.submit(id,actor,op,k);
        if(!res.primary) throw std::runtime_error(res.primary.error);
        consume(active);
        if(second){
            published=move_base=submitted.size();
            memory.complete(ctx());
#ifdef SEER_FIGHTLAB
            if(lab) lab->complete(ctx(),memory);
#endif
            for(int s:{0,1}) ++observer.seen[s][ctx().on_stage[s]].rounds;
        }
        if(death) memory.reveal(ctx(),actor,ctx().on_stage[actor]);
    }
};
struct Batch {
#ifdef SEER_FIGHTLAB
    const int* lab_sides=nullptr;
    int* lab_out=nullptr;
#endif
    int threads;
    Catalog cat;
    std::vector<std::unique_ptr<Game>> games;
    std::vector<std::string> errors;
    visible::Misses unknown;
    std::string unknown_text;
    Batch(const Batch& b,int n,int workers):threads(workers),cat(b.cat),games(n),errors(n){}
    Batch(const json& j,int n,int workers,const Catalog* parent=nullptr):threads(workers),cat(j,parent),games(n),errors(n){}
};
struct Discard:std::streambuf {
    int_type overflow(int_type ch)override{return traits_type::not_eof(ch);}
    std::streamsize xsputn(const char*,std::streamsize n)override{return n;}
};
std::string error;
}
extern "C" {
#ifdef SEER_FIGHTLAB
void arena_lab(Batch* b,const int* sides,int* out){b->lab_sides=sides;b->lab_out=out;}
int arena_lab_width(){return LabPublic::width;}
#endif
int arena_width(){return D;}
const char* arena_error(){return error.c_str();}
Batch* arena_new(const char* json_text,int n,int threads){
    try{
        static Discard* mute=new Discard;
        std::cout.rdbuf(mute);
        static bool ready=PetFactory::initialize_runtime_data();
        if(!ready) throw std::runtime_error("missing runtime data");
        return new Batch(json::parse(json_text),n,threads);
    }catch(const std::exception& e){error=e.what();return nullptr;}
}
Batch* peer_live(const Batch* b,const char* rows,int n,int threads){
    try{
        if(rows)return new Batch(json::parse(rows),n,threads,&b->cat);
        return new Batch(*b,n,threads);
    }catch(const std::exception& e){error=e.what();return nullptr;}
}
void arena_delete(Batch* b){delete b;}
int arena_run(Batch* b,const int* plan,const unsigned* seeds,const int* actions,float* x,unsigned char* mask,int* info){
    const int n=b->games.size();
#pragma omp parallel for num_threads(b->threads) schedule(static)
    for(int i=0;i<n;i++){
        auto t=info+i*M;
        if(!plan && t[0]) continue;
        try{
            auto& g=b->games[i];
            if(plan){
                b->errors[i].clear(); g.reset();
                g=std::make_unique<Game>(b->cat,plan+i*2*(6*P+9),seeds[i]);
#ifdef SEER_FIGHTLAB
                if(b->lab_sides && b->lab_sides[i]>=0)
                    g->lab=std::make_unique<LabPublic>(b->lab_sides[i],b->lab_out+i*LabPublic::width);
#endif
            }else{
                int a=actions[i];
                if(a<0||a>=A) throw std::runtime_error("illegal action");
                if(!g->at_submit[a]){
                    if(mask[i*A+a] && !t[5]){g->retry(x+i*D,mask+i*A,t);continue;}
                    throw std::runtime_error("illegal action");
                }
                if(!mask[i*A+a]) throw std::runtime_error("outside frozen policy mask");
                g->advance(actions[i]);
            }
            g->write(x+i*D,mask+i*A,t);
            for(int j=0;j<2;++j){
                t[13+j]=g->memory.flags[j];
                if(t[0]) t[15+j]=g->memory.appeared[j];
            }
        }catch(const EventCenter::Limit& e){
            // 和无合法动作等弃局共用 info。不要走整批失败的 errors[]。
            const unsigned seed=plan?seeds[i]:b->games[i]->game_seed;
            std::fprintf(stderr,"game=%d seed=%u %s\n",i,seed,e.what());
            std::fill_n(t,M,0);
            t[0]=2; t[2]=-1; t[4]=4;
            b->games[i].reset();
        }catch(const std::exception& e){
            t[0]=2;t[4]=2;b->errors[i]=e.what();
        }
    }
    for(auto& g:b->games) if(g&&!g->observer.misses.seen.empty()){
        for(auto& [what,v]:g->observer.misses.seen) b->unknown.seen.try_emplace(what,0,v.second).first->second.first+=v.first;
        g->observer.misses.seen.clear();
    }
    for(int i=0;i<n;i++) if(!b->errors[i].empty()){
        error="game="+std::to_string(i)+" "+b->errors[i];return -1;
    }
    return 0;
}
// 上次取走之后新出现的词表外编号：{"种类 编号":[次数,出处]}；没有就是空指针。
const char* arena_unknown(Batch* b){
    if(b->unknown.seen.empty()) return nullptr;
    json out;
    for(auto& [what,v]:b->unknown.seen) out[what]={v.first,v.second};
    b->unknown.seen.clear();
    b->unknown_text=out.dump();
    return b->unknown_text.c_str();
}
}
