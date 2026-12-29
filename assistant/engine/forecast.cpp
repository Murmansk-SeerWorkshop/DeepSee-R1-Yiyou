// Construct a branch from the current HUD. Never copy an engine, opponent slot,
// opponent pending action, random cursor, watcher or opening from the real match.
#pragma GCC visibility push(default)
#include <effects/display_registry.h>
#pragma GCC visibility pop
#include "bridge.cpp"
#include <qiling_runtime.h>
#include <random>
#define API extern "C" __declspec(dllexport)
namespace {
thread_local std::string message_forecast;
const ElfPet& active_forecast(const Game& g,int s){
    auto& c=g.ctx();return c.seerRobot[s].elfPets.at(c.on_stage[s]);
}
json exposed_forecast(const Game& g,int s) {
    auto& c=g.ctx();auto& p=active_forecast(g,s);
    json a={{"pet_id",p.id},{"hp",std::max(0,p.hp)},
            {"shield",p.shield_bank_.total()},{"const_shield",p.hood_bank_.total()},
            {"statuses",json::array()}};
    // 刚阵亡还在场的那只，引擎可能把上限写成 0；不写，恢复时按抽到的配装算，血量仍为 0。
    if(p.numericalBase.arr[5]>0)a["max_hp"]=p.numericalBase.arr[5];
    for(int j=0;j<6;++j)a["stages"][stats[j]]=c.ability_levels[s][j];
    auto& clocks=g.observer.seen[s][c.on_stage[s]].clock;
    for(int k=0;k<45;++k)if(clocks[k]>0)a["statuses"].push_back({{"id",k},{"turns",clocks[k]}});
    return a;
}
}
// The engine records only the two on-stage HP bars on this tape.
// Never publish samples produced after an unrevealed switch.
API int observe_forecast(Batch* b,int r,int me,int* caps) {
    try {
        auto& g=*b->games.at(r);
        auto& c=const_cast<BattleContext&>(g.ctx());
        auto& tape=c.tape_;
        c.enable_tape(true);
        if(g.submitted.size()!=g.published||g.second)return 0;
        int o=1-me;
        std::map<int,int> last;
        for(auto& q:tape.samples())
            if(q.pet_id[o]>0&&q.max_hp[o]>0)last[q.pet_id[o]]=q.max_hp[o];
        auto& live=active_forecast(g,o);
        // 阵亡时引擎可能把上限写成 0，不能盖掉已公开过的上限（g2 第 2 局 40～48 手因此回退）。
        if(live.numericalBase.arr[5]>0)last[live.id]=live.numericalBase.arr[5];
        tape.clear_delivered();
        int n=0;
        for(auto [pid,cap]:last){
            if(n>=6)return -1;
            caps[n*2]=pid;caps[n*2+1]=cap;++n;
        }
        return n;
    }catch(...){return -1;}
}
static bool only_mine_forecast(const Game& g,int me){
    return g.submitted.size()==g.published ||
        (g.first_replacement==me && g.submitted.size()==g.published+1);
}
// Before the opposing replacement, the acting player's view is already
// frozen by Game::before_entry. No call to this API accepts a target slot.
API int pending_forecast(Batch* b,int r,int me,float* x,unsigned char* m){
    try {
        auto& g=*b->games.at(r);
        if(g.second||g.actor==me||!g.pending||!only_mine_forecast(g,me))return 0;
        auto& w=*g.pending;
        if(w.selected[1-me]>=0)return 0;
        auto* f=w.selected[me]<0?w.replacement[me].get():nullptr;
        if(!f){
            const int k=w.selected[me]>=0?w.selected[me]:w.original[me];
            f=w.move[me][k].get();
        }
        if(!f)return 0;
        std::copy(f->x.begin(),f->x.end(),x);
        std::copy(f->mask.begin(),f->mask.end(),m);
        return 1;
    }catch(...){return -1;}
}
API const char* read_forecast(Batch* b,int r,int me,int hud){
    try{
        auto& g=*b->games.at(r);auto& c=g.ctx();int foe=1-me;
        if(!hud && (g.second || !only_mine_forecast(g,me)))
            throw std::runtime_error("unpublished window");
        json a={{"turn",c.roundCount},{"me",me},{"own",json::array()},{"seen",json::array()},
                {"current",{exposed_forecast(g,0),exposed_forecast(g,1)}}};
        for(int s:{0,1}){
            auto gear=std::ranges::find(b->cat.gear,g.suit[s],&Equipment::id);
            if(gear==b->cat.gear.end())throw std::runtime_error("unknown suit");
            json stock=json::array();
            for(auto [id,v]:c.seerRobot[s].medicines)stock.push_back(v);
            a["equipment"].push_back({{"suit",int(gear-b->cat.gear.begin())},{"lens",g.glasses[s]},{"stock",stock}});
        }
        a["slot"]=c.on_stage[me];
        for(int k=0;k<6;k++)a["own"].push_back({{"id",c.seerRobot[me].elfPets[k].id},{"index",g.build[me][k]}});
        for(auto& item:g.memory.known[foe]){
            // The display records identities in order of appearance, not bench order.
            auto& p=c.seerRobot[foe].elfPets[item.slot];
            json v={{"id",p.id},{"fraction",item.fraction},{"moves",g.used[foe][item.slot]}};
            if(hud){
                // HUD is the public-only reconstruction. No raw enemy pet is used here.
                v["hp"]=std::max(0,p.hp);v["max_hp"]=p.numericalBase.arr[5];
                for(auto& h:p.skills)if(h.id>0)v["pp"][std::to_string(h.id)]=h.pp;
            }
            a["seen"].push_back(v);
        }
        message_forecast=a.dump();
    }catch(const std::exception& e){message_forecast=json{{"error",e.what()}}.dump();}
    return message_forecast.c_str();
}
namespace {
// The HUD already classified persistent effects. Select only entries disclosed
// to this viewer. A hidden origin or charge count is never recovered by lookup.
struct Public_forecast {
    visible::List rows;
    std::vector<Effect> listeners;
    explicit Public_forecast(const Game& src,int me,const json& data) {
        auto& o=src.observer;
        for(auto list:{&o.common,&o.private_rows[me]})
            for(auto& r:*list)if(!(r[13]&visible::veil))rows.push_back(r);
        // live85::publish displays these windows, but does not arm their
        // EVENT_SKILL_USED handlers. Re-register from the recognized, public
        // durations and arguments. 712 is displayed on the opposing side.
        if(data.contains("buffs"))for(int s:{0,1}){
            const auto& pet=data.at("buffs").at(sides[s]);
            if(!pet.contains("buffs"))continue;
            auto& buffs=pet.at("buffs");
            auto arm=[&](int id,int owner,std::vector<int> args){
                args.insert(args.begin(),{owner,1-owner});
                auto e=EffectFactory::getInstance().getEffect(id,EffectArgs(std::move(args)));
                if(!e.logic)throw std::runtime_error("缺少公开效果实现 "+std::to_string(id));
                listeners.push_back(std::move(e));
            };
            if(auto it=buffs.find("154");it!=buffs.end()&&it->at(0)>0){
                auto& tail=it->at(1);
                if(tail.is_array()&&tail.size()==2)
                    arm(663,s,{it->at(0),tail.at(0),tail.at(1)});
                else std::fprintf(stderr,"推演保留未识别效果 154 方 %d 参数不全\n",s);
            }
            if(auto it=buffs.find("712");it!=buffs.end()&&it->at(0)>0){
                if(it->at(1).is_number_integer())
                    arm(1165,1-s,{it->at(0),it->at(1)});
                else std::fprintf(stderr,"推演保留未识别效果 712 方 %d 参数不全\n",s);
            }
        }
        // Observer::windows uses flag 64 for an announced event listener.
        // Only these handlers have no cast-time side effects beyond installing
        // their window. Rebuild from a unique *revealed* move's official args.
        auto& db=official_data::OfficialDataStore::instance().repository();
        for(auto& r:rows){
            if(r[0]!=visible::Window||r[13]!=64||r[4]<=0)continue;
            int id=r[2]+(r[12]<<16),s=r[1];
            if(id!=1269&&id!=2238&&id!=2528)continue;
            std::set<std::vector<int>> params;
            for(int move:src.used[s][src.ctx().on_stage[s]]){
                auto record=db.load_skill(move);
                if(!record)continue;
                for(auto& rec:record->effects)if(rec.effect_id==id&&rec.args.size()==2){
                    auto args=rec.args;
                    // 1269/2238 take duration first. 2528 takes divisor and
                    // percentage and its one-shot defeat listener has no duration argument.
                    if(id!=2528)args.front()=r[4];
                    params.insert(args);
                }
            }
            if(params.size()!=1){
                std::fprintf(stderr,"推演未还原监听 %d 方 %d 无唯一公开参数\n",id,s);
                continue;
            }
            auto& args=*params.begin();
            EffectArgs payload(std::vector<int>{s,1-s,args[0],args[1]});
            auto effect=EffectFactory::getInstance().getEffect(id,std::move(payload));
            if(effect.logic)listeners.push_back(std::move(effect));
            else std::fprintf(stderr,"推演缺少监听实现 %d 方 %d\n",id,s);
        }
    }
    bool window(int side,int id,int left)const{
        return std::ranges::any_of(rows,[&](auto& r){
            return r[0]==visible::Window && r[1]==side && id==r[2]+(r[12]<<16) && r[4]==left;
        });
    }
    // Use native effect templates, never transfer captured callbacks, pointers
    // to a prior battle, pending actions, opaque storage or unannounced spells.
    void timers(BattleContext& dst,const BattleContext& src,const TimedBucket& from,
                TimedBucket& to)const{
        for(auto& [st,both]:from.all())for(int s:{0,1})for(auto& [key,p]:both[s]){
            int id=p->getEffectId(),begin=p->getRegisteredRound(),length=p->getDurationRounds();
            int left=begin+length-src.roundCount;
            if(!p->isRoundEffect()||p->isActionOneShot()||!visible::live(src,s,*p,false)
                ||!window(s,id,left)||p->getEffect()->args.extra||p->soul_host_slot_>=0)continue;
            auto& target=to.at(st,s);
            if(std::ranges::any_of(target,[&](auto& item){
                auto& q=item.second;
                return q->getEffectId()==id && q->source_id_==p->source_id_ &&
                       q->getRegisteredRound()+q->getDurationRounds()==begin+length &&
                       q->getEffect()->args.owned_int_args==p->getEffect()->args.owned_int_args &&
                       visible::live(dst,s,*q,false);
            }))continue;
            auto q=std::make_unique<ContinuousEffect>(*p->getEffect(),st,s,length,begin);
            q->kind_=p->kind_;q->scope_=p->scope_;q->once_=p->once_;q->source_id_=p->source_id_;
            to.register_effect(st,s,std::move(q),dst.round_effect_valid_id[s]);
        }
    }
    void install(BattleContext& c,const BattleContext& src)const{
        for(auto& e:listeners){
            const auto& a=e.args.owned_int_args;
            // An existing public window has already started. Never postpone it
            // using a synthetic opening's move order.
            if(e.id!=2528&&c.round_effect_start_round(a[0],a[2])!=c.roundCount)continue;
            if(e.logic(&c,e.args)!=EffectResult::kOk)
                throw std::runtime_error("公开监听登记失败 "+std::to_string(e.id));
        }
        timers(c,src,src.skills_effects,c.skills_effects);
        timers(c,src,src.soul_mark_effects,c.soul_mark_effects);
        timers(c,src,src.suit_effects,c.suit_effects);
        timers(c,src,src.passive_effects,c.passive_effects);
        auto& rules=c.rule_center_;
        // Lookup only unconditional, fully disclosed rule tickets. Timed rules
        // use either an absolute start or a ticking counter, as in Observer::rules.
        for(auto& r:rows){
            using R=RuleCategory;
            int s=r[1],id=r[2]+(r[12]<<16),target=r[3],n=r[4],count=r[5];
            if(!id||(!n&&!count)||(r[0]!=visible::Seal&&r[0]!=visible::Immunity&&
                r[0]!=visible::Charges&&r[0]!=visible::Rule))continue;
            auto same=[&](const RuleTicket& t){
                return t.category==R(r[7])&&t.source_effect_id==id&&t.source_owner==s&&
                       t.target==target&&t.subtype==r[6];
            };
            auto it=std::ranges::find_if(src.rule_center_.entries(),[&](const RuleTicket& t){
                if(!same(t)||t.condition||t.anomaly_condition||t.anomaly_roll||t.pool_mod||
                   t.remaining_counts!=count||t.breakable||t.covers_previous)return false;
                if(t.source_slot>=0&&src.on_stage[s]!=t.source_slot)return false;
                int left=t.remaining_rounds;
                if(left&&is_pure_query_category(t.category))left+=t.register_round-src.roundCount;
                return left==n;
            });
            if(it==src.rule_center_.entries().end())continue;
            auto& t=*it;int slot=t.source_slot<0?t.source_slot:c.on_stage[s];
            int epoch=t.source_valid_id?c.round_effect_valid_id[s]:0;
            auto prior=std::ranges::find_if(rules.entries(),same);
            if(prior!=rules.entries().end())continue; // authoritative live correction wins
            switch(t.category){
            case R::SEAL:
                rules.grant_seal(s,slot,id,target,SealKind(t.subtype),count,t.remaining_rounds,
                       t.penetrable,t.scope,nullptr,epoch,t.consumed_when_pierced,t.register_round);break;
            case R::IMMUNE:
                if(!(r[13]&visible::veil)&&s==target)
                    rules.grant_immune(s,t.subtype,t.coverage,t.anomaly_mask,t.remaining_rounds,
                       t.register_round,t.immunity_alias,t.soul,t.scope,slot,count,id,t.tier);
                break;
            case R::REFLECT:
                rules.grant_reflect(s,slot,id,target,t.remaining_rounds,t.scope,epoch,t.register_round);break;
            case R::ANOMALY_REFLECT_COUNTS:
                rules.grant_reflect_counts(s,slot,id,count,t.scope);break;
            case R::SWITCH_LOCK:
                rules.grant_switch_lock(s,id,target,t.remaining_rounds,t.register_round,t.scope,epoch,t.switch_lock_on_source);break;
            default:break;
            }
        }
    }
};

// Each distinct sampled build gets its own temporary catalog entry. Install
// known moves before Game construction so carry/entry effects see real skills.
// The draw is shared between alternatives of the same sampled world.
struct Reveals_forecast {
    Entries_live& entries;
    size_t start;
    std::map<std::pair<int,unsigned>,int> prepared;
    std::map<std::pair<int,int>,bool> fifth;
    std::map<int,Skills> learned;
    explicit Reveals_forecast(Catalog& cat):entries(cat.entries),start(entries.size()){}
    ~Reveals_forecast(){while(entries.size()>start)entries.pop_back();}
    int complete(int index,unsigned seed,const std::vector<int>& known){
        auto key=std::pair{index,seed};
        if(prepared.contains(key))return prepared.at(key);
        Entry entry=entries.at(index);
        auto& pet=entry.pet;
        auto& skills=pet.skills;
        std::mt19937 gen(seed);
        auto fixed=[&](int id){return std::ranges::find(known,id)!=known.end();};
        auto learn=[&](int id)->const Skills&{
            try{
                return learned.try_emplace(id,id).first->second;
            }catch(const std::exception& ex){
                throw std::runtime_error("引擎未实现招式 "+std::to_string(id)+" "+ex.what());
            }
        };
        auto fifth_slot=[&](int id){
            auto key=std::pair{pet.id,id};
            if(!fifth.contains(key))fifth.emplace(key,official_fifth(pet.id,id));
            return fifth.at(key);
        };
        for(int id:known){
            if(std::ranges::find(skills,id,&Skills::id)!=skills.end())continue;
            bool last=fifth_slot(id);
            std::vector<int> free;
            for(int k=0;k<int(skills.size());++k)
                if(!fixed(skills[k].id)&&((k+1==int(skills.size()))==last))free.push_back(k);
            if(free.empty()){
                // A sampled template conflicts with the revealed slots.
                // Drop only this pet's hidden choices. Use the same empty
                // slots and order of disclosure as bridge.cpp's public pet.
                std::fprintf(stderr,"推演丢弃该只配招抽样 精灵 %d 招 %d 与已亮格冲突\n",pet.id,id);
                for(auto& h:skills)h=Skills(Skills::EmptyPetTag{});
                for(int move:known){
                    auto it=std::ranges::find(skills,-1,&Skills::id);
                    if(it==skills.end())
                        throw std::runtime_error("公开招超过引擎格数 "+std::to_string(move));
                    if(skills.back().id==-1&&fifth_slot(move))it=std::prev(skills.end());
                    *it=learn(move);
                }
                break;
            }
            int k=free.at(std::uniform_int_distribution<int>(0,int(free.size())-1)(gen));
            skills[k]=learn(id);
        }
        int built=int(entries.size());entries.push_back(std::move(entry));
        prepared.emplace(key,built);
        return built;
    }
};

void restore_forecast(Game& g,const Game& source,int me,const json& data,unsigned seed,const Public_forecast& view){
    auto& c=const_cast<BattleContext&>(g.ctx());auto& origin=source.ctx();
    int foe=1-me;
    const auto& seen=data.at("seen");
    c.seed_rng(seed);c.uuid=g.game_seed=seed;
    for(auto& stream:g.advice)stream=SbsRng(seed);
    json state={{"round",data.at("turn")}};
    for(int s:{0,1}){
        const auto& snap=data.at("current").at(s);
        if(active_forecast(g,s).id!=snap.at("pet_id")){
            auto& pets=c.seerRobot[s].elfPets;
            auto it=std::ranges::find(pets,snap.at("pet_id").get<int>(),&ElfPet::id);
            if(it==pets.end())throw std::runtime_error("active missing in sample");
            int previous[]={c.on_stage[0],c.on_stage[1]};
            observed_switch(c,s,int(it-pets.begin()),active_forecast(g,s).hp<=0);
            g.consume(previous);
            if(active_forecast(g,s).id!=snap.at("pet_id"))throw std::runtime_error("realignment failed");
        }
        state[sides[s]]=snap;
        if(data.contains("buffs")){
            const auto& hud=data.at("buffs").at(sides[s]);
            if(hud.at("pet_id")!=snap.at("pet_id"))throw std::runtime_error("公开效果与在场精灵不符");
            // No panel estimate, hidden skills or EV enter the branch.
            for(auto field:{"signs","visible_buff_ids","life119","published_reserve","round_drain",
                            "public_lei_lit","public_lei_clear","public_lei_paralysis","public_loki_layers"})
                if(hud.contains(field))state[sides[s]][field]=hud.at(field);
        }
        g.damage[s]=source.damage[s];g.last[s]=source.last[s];
        g.memory.used_med[s]=source.memory.used_med[s];
        g.profiles[s]=source.profiles[s];
        g.own_stats[s]=source.own_stats[s];
        for(int t=0;t<4;++t)g.memory.turns[t][s]=source.memory.turns[t][s];
        g.memory.known[s].clear();g.memory.appeared[s]=0;
    }
    auto& mine=c.seerRobot[me].elfPets;
    auto& other=c.seerRobot[foe].elfPets;
    for(int j=0;j<6;++j){
        int k=data.at("order").at(j);
        mine[j]=origin.seerRobot[me].elfPets.at(k);
        g.used[me][j]=source.used[me][k];g.survived[me][j]=source.survived[me][k];
        g.observer.seen[me][j]=source.observer.seen[me][k];
        if(source.memory.appeared[me]&(1<<k))g.memory.reveal(c,me,j);
        c.pet_death_notified[me][j]=mine[j].hp<=0;
    }
    c.pending_skill_replacement[me]=origin.pending_skill_replacement[me];
    c.forced_expel_pending[me]=origin.forced_expel_pending[me];
    std::mt19937 draw(seed);
    for(auto& v:seen){
        int pid=v.at("id");auto i=std::ranges::find(other,pid,&ElfPet::id);
        if(i==other.end())throw std::runtime_error("missing revealed pet");
        int k=int(i-other.begin());hp(*i,v);
        c.pet_death_notified[foe][k]=i->hp<=0;
        auto& shown=g.used[foe][k];
        shown=v.at("moves").get<std::vector<int>>();
        for(int id:shown){
            if(std::ranges::none_of(i->skills,[&](auto& h){return h.id==id;}))
                throw std::runtime_error("revealed move absent in sample "+std::to_string(id));
            g.observer.used(*i,foe,k,id);
        }
        for(auto& h:i->skills){
            auto name=std::to_string(h.id);
            if(v.contains("pp") && v.at("pp").contains(name))h.pp=v.at("pp").at(name);
            else {
                // Skills::skill_usable treats -1 as unlimited. A zero-cap move
                // can be available through IgnorePP, never draw a negative PP.
                if(h.maxPP==-1 || h.maxPP==0)continue;
                int upper=h.maxPP-int(std::ranges::find(shown,h.id)!=shown.end());
                if(upper<0)throw std::runtime_error("invalid sampled PP");
                if(data.at("turn").get<int>()>0)h.pp=std::uniform_int_distribution<int>(0,upper)(draw);
            }
        }
        auto& dst=g.memory.reveal(c,foe,k);
        for(const auto& past:source.memory.known[foe]){
            if(origin.seerRobot[foe].elfPets[past.slot].id!=pid)continue;
            dst.lost=past.lost;dst.dealt=past.dealt;dst.hits=past.hits;
            auto& public_seen=source.observer.seen[foe][past.slot];
            auto& sampled=g.observer.seen[foe][k];
            sampled.clock=public_seen.clock;sampled.shield=public_seen.shield;
            sampled.cover=public_seen.cover;sampled.soul=public_seen.soul;
            sampled.marks=public_seen.marks;
            for(int id:shown)if(public_seen.uses.contains(id))sampled.uses[id]=public_seen.uses.at(id);
            break;
        }
    }
    correct(g,state,true);
    if(data.contains("buffs"))live85::correct(g,data.at("buffs"),c.currentState==State::CHOOSE_AFTER_DEATH);
    view.install(c,origin);
    // All draws used to sample a world are separate from its future battle.
    int exiled=0;for(int j=0;j<6;++j)if(mine[j].is_locked)exiled|=1<<j;
    qiling::publish_exile_mask(c.plugin_storage,me,exiled);
    c.seed_rng(seed);g.cached=g.second=false;
}
}
API const char* branches_forecast(Batch* dst,Batch* root,int row,int count,const char* payload,const int* plan,
                           const unsigned* worlds,const unsigned* future,float* x,unsigned char* m,int* info){
    try{
        auto a=json::parse(payload);int me=a.at("me");
        dst->games.resize(count);dst->errors.assign(count,{});
        const auto& src=*root->games.at(row);
        const Public_forecast view(src,me,a);
        json icons=json::array();
        if(a.contains("buffs"))
            for(auto side:sides)icons.push_back(a.at("buffs").at(side).value("buffs",json::object()));
        std::vector<Binding> bindings;
        if(a.contains("bindings")){
            auto original=std::move(rules);
            try{configure(a.at("bindings"));bindings=std::move(rules);}
            catch(...){rules=std::move(original);throw;}
            rules=std::move(original);
        }
        Reveals_forecast extras(dst->cat);
        std::vector<int> plans(plan,plan+count*210);
        // Same reserve order as restore_forecast. Use the original pre-suit slots
        // for construction. restore_forecast then copies current on-stage effects.
        int immunity[6];
        for(int i=0;i<6;++i){
            int k=a.at("order").at(i);
            if(k<0 || k>=6)throw std::runtime_error("invalid own order");
            auto p=src.opening.data()+105*me+k*P;
            immunity[i]=src.ctx().seerRobot[me].elfPets.at(k).resistance.getCompleteImmunity();
            for(int j=0;j<count;++j)
                std::copy_n(p+4,12,plans.data()+210*j+105*me+i*P+4);
        }
        for(auto& v:a.at("seen"))if(v.contains("fill")){
            int k=v.at("fill");
            if(k<0||k>=6)throw std::runtime_error("公开招席位越界");
            auto known=v.at("moves").get<std::vector<int>>();
            for(int j=0;j<count;j++){
                int& idx=plans.at(j*210+(1-me)*105+k*P);
                idx=extras.complete(idx,worlds[j],known);
            }
        }
        for(int j=0;j<count;j++){
            try{
                auto& ptr=dst->games[j];ptr.reset();
                ptr=std::make_unique<Game>(dst->cat,plans.data()+j*210,worlds[j],immunity,me);
                // team() copied the completed moves into each pet. Later
                // snapshots need only the original immutable cultivation
                // message. The temporary catalog indices expire on return.
                for(int k=0;k<6;++k)
                    ptr->opening[(1-me)*105+k*P]=ptr->build[1-me][k]=plan[j*210+(1-me)*105+k*P];
                // bridge.cpp owns per-thread sync state. Each sampled world
                // starts empty, including on the caller's OpenMP thread.
                struct SyncScope {
                    ViewState151 local;
                    SyncScope(){local.exchange();}
                    ~SyncScope(){local.exchange();}
                } scope;
                rules=bindings;
                restore_forecast(*ptr,src,me,a,worlds[j],view);
                auto& c=const_cast<BattleContext&>(ptr->ctx());
                c.seed_rng(future[j]);c.uuid=ptr->game_seed=future[j];
                for(auto& stream:ptr->advice)stream=SbsRng(future[j]);
                ptr->write(x+D*j,m+A*j,info+M*j);
                if(a.contains("buffs")&&info[M*j]==0&&ptr->actor==me){
                    // Game::write observed the world. Publish the same recognized
                    // icons as advisor(view=True) before scoring the first move.
                    live85::publish(*ptr,icons);
                    Frame f;ptr->snapshot(me,f,late);
                    std::copy(f.x.begin(),f.x.end(),x+D*j);
                }
            }catch(const std::exception& e){dst->errors[j]=e.what();}
        }
        for(auto& err:dst->errors)if(!err.empty())throw std::runtime_error(err);
        return nullptr;
    }catch(const std::exception& e){message_forecast=e.what();return message_forecast.c_str();}
}
// UI legality applies only to the first choice, including a blind switch.
API const char* legal_forecast(Batch* b,int me,int count,const int* rows,const unsigned char* mask){
    try{
        for(int j=0;j<count;++j){
            auto& g=*b->games.at(rows[j]);
            if(g.actor!=me)throw std::runtime_error("未轮到我方");
            auto& c=const_cast<BattleContext&>(g.ctx());
            if(mask[5+c.on_stage[me]])throw std::runtime_error("实况允许换成自己");
            for(int k=0;k<6;k++)if(mask[5+k])c.seerRobot[me].elfPets[k].is_locked=false;
            // Same as bridge::play: a live non-pass option contradicts a
            // simulated expulsion lock. Death replacement has its own rules.
            if(c.currentState==State::OPERATION_CHOOSE_SKILL_MEDICAMENT &&
               std::any_of(mask,mask+A-1,[](unsigned char on){return on!=0;}))
                c.forced_expel_pending[me]=0;
            std::copy_n(mask,A,g.at_submit.begin());
        }
        return nullptr;
    }catch(const std::exception& e){message_forecast=e.what();return message_forecast.c_str();}
}
// 对方先提交时，读双方交招前已冻结的我方当回合公开帧（与 290 的 other_first290 同法，席位改参数）。
API int frozen_forecast(Batch* b,int r,int me,float* x,unsigned char* m){
    try{
        auto& g=*b->games.at(r);
        if(!g.cached || g.frozen.info[1]!=me || g.frozen.info[5])return 0;
        std::copy(g.frozen.x.begin(),g.frozen.x.end(),x);
        std::copy(g.frozen.mask.begin(),g.frozen.mask.end(),m);
        return 1;
    }catch(...){return -1;}
}
// 只给终局统计用：双方还站着几只。不进推演、不进预测。
API int alive_forecast(Batch* b,int r,int* out){
    try{auto& c=b->games.at(r)->ctx();for(int s:{0,1})out[s]=c.settlement_alive_count(s);return 1;}catch(...){return -1;}
}
