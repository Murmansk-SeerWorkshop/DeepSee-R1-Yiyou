// Table is local, never supplied by the feed. Negative/unknown native marks
// remain distinct even if their number collides with a client icon.
#include <plugin/core_api.h>
#include <add16_yue.h>
#include <hamo_wing_runtime.h>
#include <meiheweite_bao_runtime.h>
#include <bit>
#include <tianqi_runtime.h>
#include <moves_lib/swarm180_flower.cpp>
#include <kongyuan_runtime.h>
#include <monika_runtime.h>
#include <curse_stack.h>
#include <gaia_wudao_runtime.h>
namespace {
namespace restore_moon {
const auto* const g_core=&core_api();
#include <add06_moon.h>
}
struct Binding {
    int code, key, owner;
    std::string store,name;
    bool mark()const{return store=="mark"||store=="flag"||store=="sea";}
};
thread_local std::vector<Binding> rules;
void configure(const json& entries){
    rules.clear();
    for(auto& r:entries)
        rules.push_back({r.at("code"),r.at("key"),r.at("owner"),r.at("store"),r.at("name")});
}
const Binding* match(const Mark& m){
    for(auto& r:rules)
        if(r.mark()&&r.key==m.id&&r.name==m.name)return &r;
    return nullptr;
}
int key(const Binding& r,const BattleContext& c,int s){
    if(r.store=="poems"||r.store=="records")return r.key+s;
    if(r.store=="ghost")return r.key+4*s;
    if(r.store=="exposure")return meiheweite_bao::bao_key(s,c.on_stage[s]);
    if(r.store=="curtain"||r.store=="case_phase"||r.store=="cyber"||r.store=="lyrics")return r.key+s;
    if(r.store=="slot")return r.key+2*c.on_stage[s]+s;
    if(r.store=="stride")return r.key+16*s;
    if(r.store=="tear")return r.key+1-s;
    if(r.store=="team"||r.store=="law"||r.store=="tree")return r.key+s;
    return r.key;
}
template<class C> auto& storage(const Binding& r,C& c,int s){
    auto& e=c.seerRobot[s].elfPets[c.on_stage[s]];
    if(r.store=="horse"||r.store=="awake"||r.store=="silk")return e.on_stage_storage;
    if(r.store=="choice"||r.store=="mode")return e.soulmark_storage;
    if(r.store=="element")return c.seerRobot[s].elfPets[0].soulmark_storage;
    if(r.store=="wing"||r.store=="singularity"||r.store=="blade"||r.store=="blade_form"||r.store=="vessel")return e.soulmark_storage;
    if(r.store=="until"||r.store=="candle")return e.on_stage_storage;
    if(r.store=="soul"||r.store=="soulflag"||r.store=="tear"||r.store=="curse")return e.soulmark_storage;
    if(r.store=="stage"||r.store=="expiry")return e.on_stage_storage;
    return c.plugin_storage;
}
// #60 只接收全队、全异常、按次数的票。不能冲掉技能弹控或个体免疫。
bool team_guard(const RuleTicket& t,int s){
    return t.target==s && t.category==RuleCategory::IMMUNE &&
        t.subtype==int(ImmunityType::ANOMALY) && !t.anomaly_mask &&
        t.scope==EffectScope::TEAM && t.remaining_counts>0 && !t.anomaly_condition && !t.anomaly_roll;
}
bool single_guard(const RuleTicket& t,int s,int pid){
    // 3311 的在场次数与复活给的本体次数独立。奥菲利娅免秒杀后也会给在场次数。
    const int src=t.source_effect_id;
    const bool applies=src==100||src==2344||src==2291||
        (pid==4661&&src==2260)||(pid==4354&&src==2500);
    return applies && t.target==s && t.category==RuleCategory::IMMUNE &&
        t.subtype==int(ImmunityType::ANOMALY) && t.scope==EffectScope::ON_STAGE &&
        t.remaining_counts>0 && !t.anomaly_mask;
}
template<class C> auto host_pet(C& c,int s,int pid){
    auto& pets=c.seerRobot[s].elfPets;
    return std::ranges::find(pets,pid,&ElfPet::id);
}
int oscar_key(int s,int code){
    // 只存公开图标，未露面的奥斯卡不建假精灵。宿主出现后使用原来的位掩码。
    return 2556000+4*s+(code-209);
}
// 2552 的副位空缺键来自 add20_rong.h。只读，不替换主副位。
bool paired108(const ElfPet& e){
    return e.soulMark.id==2552 && !visible::number(e.soulmark_storage,255213);
}
// 443993479 T13–T19。己方后备的帝皇仍使之赐不能指定别的精灵，和 add20_rong.h 同一条件。
bool bench108(BattleContext* c,int s){
    for(int i=0;i<6;++i){
        auto& p=c->seerRobot[s].elfPets[i];
        if(i!=c->on_stage[s]&&p.hp>0&&!c->is_vanished(s,i)&&paired108(p))return true;
    }
    return false;
}
// 名词407。只有已公开的之赐生效，宿主已露面时仍交给原903，不能重复回血。
EffectResult gift108(BattleContext* c,const EffectArgs& a){
    const int s=a.int_args[0];
    auto& actor=c->getPet(s);
    auto& m=c->plugin_storage;
    if(!visible::number(m,1086100+s)||c->find_mark_in_roster(s,903)>=0||actor.hp<=0||
       (m.contains(1086110+s)&&visible::number(m,1086110+s)==c->roundCount))return EffectResult::kOk;
    m[1086110+s]=c->roundCount;
    // 424097164 T25、29。2584 召出的星皇在额外席，不在六槽里。
    // 帝戎使用攻击技时 add20_rong 已结算同一份之赐。属性技仍走公开图标。
    if(actor.soulMark.id==2552 && c->skill_use_seq[s]>c->ws.skill_use_seq_round_start[s] &&
       c->ws.skill_type_view[s]!=int(SkillType::Attribute)){
        for(const auto& star:c->extra_spirits[s])
            if(star.source_effect_id==2584 && star.state!=ExtraSpiritState::VANISHED)
                return EffectResult::kOk;
    }
    auto& team=c->seerRobot[s].elfPets[0].soulmark_storage;
    if(c->block_offstage_to_onstage||visible::number(team,253312)>c->roundCount||
       gaia_bench_target_locked(c,s)||c->is_immune(s,ImmunityType::HEAL_BLOCK,c->currentState)||
       ((paired108(c->getPet(1-s))||bench108(c,s))&&actor.soulMark.id!=2552))return EffectResult::kOk;
    const int amount=actor.numericalBase[NumericalPropertyIndex::HP]/8*(paired108(actor)?2:1);
    if(amount>0)core_api().heal_amount(c,s,amount);
    return EffectResult::kOk;
}
void bind_gift108(BattleContext& c,int s){
    if(c.find_mark_in_roster(s,903)>=0||!c.plugin_storage.emplace(1086120+s,true).second)return;
    for(auto st:{State::BATTLE_FIRST_AFTER_ACTION_END,State::BATTLE_SECOND_AFTER_ACTION_END,State::BATTLE_ROUND_END}){
        Effect fx(903,0,s,-1,EffectArgs(std::vector<int>{s}),gift108);
        auto node=std::make_unique<ContinuousEffect>(fx,st,s,-1,c.roundCount);
        // 公开的星皇之赐属于全队。换人不能注销，真宿主公开后由 gift108 让回原生结算。
        node->scope_=EffectScope::TEAM;
        node->source_id_=903;
        c.register_soulmark_effect(st,s,std::move(node));
    }
}
// 2215 原本由茉蕊儿的战败事件给在场者挂两个监听。中途接入时不能补发盾和体力。
EffectResult flower108(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0],slot=a.int_args[1];
    if(c->on_stage[s]!=slot)return EffectResult::kOk;
    auto& m=c->getPet(s).soulmark_storage;
    int n=visible::number(m,2215254);
    if(n<=0)return EffectResult::kOk;
    if(c->currentState==State::BATTLE_ROUND_START)
        c->grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,1,2215,false,EffectScope::ON_STAGE,0,2215);
    else{
        m[2215254]=n-1;
        if(n==1)core_api().reduce_max_hp_flat(c,s,slot,500,1);
    }
    return EffectResult::kOk;
}
void bind_flower108(BattleContext& c,int s){
    int slot=c.on_stage[s];
    for(auto st:{State::BATTLE_ROUND_START,State::BATTLE_OLD_ROUND_END_2}){
        bool present=false;
        for(auto& [state,both]:c.skills_effects.all())if(state==st)
            for(auto& [i,node]:both[s])if(node->source_id_==2215254+slot)present=true;
        if(present)continue;
        Effect fx(2215,0,s,-1,EffectArgs(std::vector<int>{s,slot}),flower108);
        auto node=std::make_unique<ContinuousEffect>(fx,st,s,-1,c.roundCount);
        node->scope_=EffectScope::TEAM;
        node->source_id_=2215254+slot;
        c.register_skill_effect(st,s,std::move(node));
    }
}
bool star_level(int n){
    // 印记表94只列出这些状态。不能把未知值当成全异常。
    return (n>=1&&n<=3)||(n>=5&&n<=12)||(n>=14&&n<=17)||
           n==20||n==21||n==23||n==24||(n>=28&&n<=33);
}
// 换人会清空 anomaly_conversion。94 跟队，2407 之后、同轮攻击之前必须恢复。
void restore_star(BattleContext& c,int s){
    auto& conv=c.anomaly_conversion[s];
    const int lv=visible::number(c.plugin_storage,1089400+s);
    if(visible::number(c.plugin_storage,1089500+s)>0){
        for(int i=0;i<=kOfficialAbnormalStatusMaxId;i++) if(i!=33)conv[i]=33;
    }else if(star_level(lv))conv[lv-1]=33;
}
void sync_star(BattleContext& c,int s,int n,int energy=0){
    auto& map=c.anomaly_conversion[s];
    auto h=host_pet(c,s,4643);
    auto& mem=c.plugin_storage;
    const int key=1089400+s;
    int old=visible::number(mem,key);
    if(mem.erase(1089500+s))
        std::erase_if(map,[](auto v){return v.second==33;});
    if(energy>0)mem[1089500+s]=energy;
    if(h!=c.seerRobot[s].elfPets.end()){
        auto& m=h->soulmark_storage;
        if(energy>0)m[223402]=energy;
        else if(n)m[223402]=-1;
        else if(visible::number(m,223402)>0)m[223402]=0;
        if(m.contains(223401))old=1+visible::number(m,223401);
        m[223401]=n-1;
    }
    if(old>0){
        auto it=map.find(old-1);
        if(it!=map.end()&&it->second==33)map.erase(it);
    }
    if(n)mem[key]=n;else mem.erase(key);
    if(!n&&!energy)return;
    restore_star(c,s);
    if(mem.try_emplace(1089420+s,true).second)
        c.event_center_.register_watcher(EventType::EVENT_ENTER_STAGE,s,c.roundCount,0,false,
            [s](BattleContext* b,const BattleEvent& ev){
                if(ev.actor==s)restore_star(*b,s);
            },WatcherScope::TEAM,0,2234,BattleCallbackCopy::Audited);
    // 中途接入缺开局宿主时，复用内核转化事件。免疫和抗性均先判。
    if(h==c.seerRobot[s].elfPets.end()&&mem.try_emplace(1089410+s,true).second)
        c.event_center_.register_watcher(EventType::EVENT_ANOMALY_CONVERTED,s,c.roundCount,0,false,
            [s,key](BattleContext* b,const BattleEvent& ev){
                if(ev.target==s&&ev.converted_to==33&&(ev.amount+1==visible::number(b->plugin_storage,key)||visible::number(b->plugin_storage,1089500+s)>0))
                    core_api().set_anomaly_rounds(b,s,33,3);
            },WatcherScope::TEAM,0,2234);
}
// 同一客户端图标对应多个原生 Mark，按官方词条编号和名称双重匹配。
constexpr const char* caseNames[]={"谋死A","谋死B","谋死C","谋死D","起","承","转","合","无人生还"};
int caseIndex(const Mark& m){
    int i=m.id-582;
    return i>=0&&i<9&&m.name==caseNames[i]?i:-1;
}
// 119 记录的是最后有效轮。正常阵亡补位时尚未推进，迟报死亡则已推进。
extern thread_local bool late;
int first_remaining_round(const BattleContext& c){
    return c.roundCount + int(!late && c.currentState==State::CHOOSE_AFTER_DEATH);
}

json signs(const BattleContext& c,int s){
    json out=json::array();
    auto& e=c.seerRobot[s].elfPets[c.on_stage[s]];
    for(auto& m:e.marks)if(m.count>=0){
        if(int i=caseIndex(m);i>=0){
            if(i<4&&m.count>0)out.push_back({{"id",223},{"lv",i+1},{"engine_mark",false}});
            continue;
        }
        auto r=match(m);
        if(r&&r->code==234){
            // 只保留最后公开的来源预告，不用未公开的对手技能推测。
            int announced=visible::number(e.on_stage_storage,2579034);
            out.push_back({{"id",234},{"lv",0},{"sp",announced*10+m.count},{"engine_mark",false}});
            continue;
        }
        if(r&&r->code==149){
            if(m.count>0)out.push_back({{"id",149},{"lv",0},{"sp",m.count},{"engine_mark",false}});
            continue;
        }
        out.push_back({{"id",r?r->code:m.id},{"lv",m.count},{"engine_mark",!r}});
    }
    for(auto& r:rules){
        if(r.mark()||(r.owner&&r.owner!=e.id&&!(r.code==100&&(e.id==4354||e.id==3311))&&!(r.code==119&&e.id==4946)))continue;
        const auto& store=storage(r,c,s);
        int k=key(r,c,s),n=0;
        if(r.store=="awake"||r.store=="silk"){
            int slot=r.code==119?k:1081500;
            if(store.contains(slot)){
                const int end=visible::number(store,slot);
                if(r.code==119 && e.id==4946){
                    if(end!=0)n=std::max(0,end)-first_remaining_round(c)+1;
                }else n=end-c.roundCount;
            }
        }else if(r.store=="dragons"){
            int i=0;
            for(auto& x:c.extra_spirits[s])if(x.source_effect_id==2447&&i++==r.code-139)
                n=x.state==ExtraSpiritState::ALIVE?1:x.state==ExtraSpiritState::DEAD?2:0;
        }else if(r.store=="pair"){
            if(visible::number(e.on_stage_storage,1081700+k)!=r.code)continue;
            if(e.soulMark.id==2511)n=visible::number(e.soulmark_storage,k);
            else n=visible::number(e.on_stage_storage,1081800+k)-c.roundCount;
        }else if(r.store=="personal"){
            int id=e.soulMark.id==922?92204:1081790+c.on_stage[s]+s*6;
            for(auto& t:c.rule_center_.entries())
                if(t.target==s&&t.immunity_alias==id&&(e.id!=3311||t.scope==EffectScope::TEAM)&&t.category==RuleCategory::IMMUNE)n+=t.remaining_counts;
        }else if(r.store=="horse"){
            n=store.contains(k)&&visible::number(store,k)==c.roundCount;
        }else if(r.store=="choice"){
            int id=visible::number(store,k);
            n=id==25803?1:id==25415?2:0;
        }else if(r.store=="mode"){
            if(int mode=visible::number(store,k))n=mode+1;
        }else if(r.store=="murder"){
            continue; // 原生 Mark 已逐个输出
        }else if(r.store=="records"){
            if(store.contains(k))if(auto mask=std::any_cast<uint64_t>(&store.at(k)))
                for(int i=0;i<=kOfficialAbnormalStatusMaxId;++i)if(*mask&(uint64_t(1)<<i))
                    out.push_back({{"id",r.code},{"lv",i+1},{"engine_mark",false}});
        }else if(r.store=="blade"){
            int left=store.contains(k)?visible::number(store,k)-c.roundCount+1:0;
            n=r.code==52?int(left<=0):left;
        }else if(r.store=="blade_form"){
            n=visible::number(store,k)==r.code+165;
        }else if(r.store=="candle"){
            if(store.contains(k))n=visible::number(store,k)?1:2;
        }else if(r.store=="ghost"){
            n=(visible::number(store,44440000+s)&(1<<(r.code-169)))&&visible::number(store,k)>c.roundCount;
        }else if(r.store=="moon"){
            n=visible::number(store,k)==s+1;
        }else if(r.store=="element"||r.store=="until"){
            if(store.contains(k))n=visible::number(store,k)-c.roundCount+(r.store=="until");
        }else if(r.store=="case_phase"||r.store=="cyber"){
            if(store.contains(k))n=visible::number(store,k)+1;
        }else if(r.store=="curtain"){
            constexpr int level[]={1,2,4,3,5};
            int color=visible::number(store,k);
            if(store.contains(k)&&color>=0&&color<5)n=level[color];
        }else if(r.store=="lyrics"){
            for(int i=0;i<4;++i){
                int copies=visible::number(store,4697010+10*s+i);
                for(int j=0;j<std::min(4,copies);++j)n=n*10+i+1;
            }
        }else if(r.store=="vessel"){
            auto h=host_pet(c,s,13311);
            if(h!=c.seerRobot[s].elfPets.end()&&h->soulMark.id==2567)
                n=(1<<std::clamp(visible::number(h->soulmark_storage,k),0,4))-1;
            else n=visible::number(c.plugin_storage,25676000+s);
        }else if(r.store=="dial"){
            n=tianqi_pub_dial(c.plugin_storage,s);
        }else if(r.store=="flower"){
            n=visible::number(e.on_stage_storage,k)-c.roundCount;
        }else if(r.store=="form"){
            n=e.soulmark_storage.contains(k)&&visible::number(e.soulmark_storage,k)==r.code-68;
        }else if(r.store=="yue"){
            if(e.hp>0&&e.on_stage_storage.contains(k))n=r.code==45?50:25;
        }else if(r.store=="light"){
            auto& m=e.soulmark_storage;
            n=100*visible::number(m,3311041)+10*visible::number(m,3311045)+visible::number(m,k);
        }else if(r.code==61){
            n=visible::number(c.plugin_storage,1086100+s);
        }else if(r.code==62){
            const auto& m=e.on_stage_storage;
            if(m.contains(1086200)){
                int delta=paired108(e)?0:std::max(0,c.roundCount-visible::number(m,1086201));
                n=visible::number(m,1086200)-delta;
            }
        }else if(r.code==94){
            auto h=host_pet(c,s,4643);
            n=visible::number(c.plugin_storage,1089400+s);
            if(h!=c.seerRobot[s].elfPets.end()&&h->soulmark_storage.contains(223402)&&
               visible::number(h->soulmark_storage,223402)>=0)n=0;
        }else if(r.code==195){
            n=core_api().get_anomaly_view_layers(&c,k,s);
        }else if(r.code==95){
            n=visible::number(c.plugin_storage,1089500+s);
        }else if(r.code==214||r.code==215){
            int icon=visible::number(e.on_stage_storage,1082150)==215?215:214;
            n=r.code==icon&&visible::number(store,k)>c.roundCount;
        }else if(r.store=="way"){
            int way=gaia_way(&c,s);
            if(gaia_traj_dao_active(&c,s)&&way>=0&&way<3)n=1<<way;
        }else if(r.store=="guard"){
            for(auto& t:c.rule_center_.entries())if(team_guard(t,s))n+=t.remaining_counts;
        }else if(r.store=="single_guard"){
            for(auto& ticket:c.rule_center_.entries())if(single_guard(ticket,s,e.id))n+=ticket.remaining_counts;
        }else if(r.store=="support"){
            auto h=host_pet(c,s,4706);
            if(h!=c.seerRobot[s].elfPets.end()&&h->id!=e.id&&h->hp>0&&h->soulMark.id==(r.code==113?2344:2291))
                n=std::max(0,(r.code==113?5:4)-visible::number(h->soulmark_storage,k));
        }else if(r.store=="xin"){
            auto h=host_pet(c,s,3788);
            if(h!=c.seerRobot[s].elfPets.end()&&h->soulmark_storage.contains(k)){
                int elapsed=c.roundCount-visible::number(h->soulmark_storage,k);
                n=std::clamp(4-elapsed,0,3);
            }
        }else if(r.store=="oscar"){
            auto h=host_pet(c,s,3425);
            int icon=oscar_key(s,r.code);
            if(h!=c.seerRobot[s].elfPets.end() && (h->soulmark_storage.contains(k)||store.contains(icon)))
                n=1+((visible::number(h->soulmark_storage,k)>>(r.code-209))&1);
            else if(store.contains(icon))n=visible::number(store,icon);
        }else if(r.store=="tree"){
            if(store.contains(k)&&visible::number(store,k)>0)
                out.push_back({{"id",r.code},{"lv",0},{"sp",visible::number(store,k)},{"engine_mark",false}});
        }else if(r.store=="remains"){
            for(auto& x:c.extra_spirits[s])if(x.source_effect_id==k&&x.state==ExtraSpiritState::DEAD)++n;
        }else if(r.store=="charm"){
            auto& v=c.pending_skill_replacement[s];
            n=v.active&&v.slot==-k;
        }else if(r.store=="retain")n=moni_bi_active_layers(&c,s);
        else if(store.contains(k)){
            if(r.store=="curse"){
                if(auto v=std::any_cast<CurseState>(&store.at(k)))n=v->stacks;
            }else n=visible::number(store,k);
            if(r.store=="expiry")n=std::max(0,n-c.roundCount);
        }
        if(n>0)out.push_back({{"id",r.code},{"lv",n},{"engine_mark",false}});
    }
    return out;
}
void apply_signs(BattleContext& c,int s,const json& incoming,const std::set<int>& fresh,bool sparse){
    // A sparse entry receipt predates effects granted by the switch itself.
    // Explicit icons (including zeroes) still take precedence.
    auto preserve=[&](int id){
        return fresh.contains(id)&&std::ranges::none_of(incoming,[&](const json& m){
            return !m.value("engine_mark",false)&&m.at("id")==id;
        });
    };
    auto& e=c.getPet(s);
    // Only reconcile observable slots. Private counters and marks sharing ID 0
    // must survive a public list containing an unrelated or unknown icon.
    std::erase_if(e.marks,[&](const Mark& m){
        const auto* r=match(m);
        return r&&!preserve(r->code);
    });
    for(auto& r:rules){
        if(r.owner&&r.owner!=e.id&&!(r.code==100&&(e.id==4354||e.id==3311))&&!(r.code==119&&e.id==4946))continue;
        auto it=std::ranges::find_if(incoming,[&](auto& v){
            return !v.value("engine_mark",false)&&v.at("id")==r.code;
        });
        if(preserve(r.code))continue;
        bool seen=it!=incoming.end();
        int n=seen?it->at("lv").get<int>():0;
        if(seen&&(r.store=="flag"||r.store=="soulflag"))n=1;
        if(seen&&(r.store=="expiry"||r.code==201||r.code==96||r.code==97||r.code==98))
            n=it->value("turns",0)>0?it->value("turns",0):n;
        if(r.mark()){
            if(seen&&r.code==234){
                int value=it->value("sp",0);
                if(value>0&&value%10<=6){
                    n=value%10;
                    e.on_stage_storage[2579034]=value/10;
                }
            }
            if(seen&&r.code==149&&it->value("sp",0)>0)n=it->value("sp",0);
            if(seen)e.marks.emplace_back(r.key,r.name,n);
            if(r.code==101){
                mistike_publish_locks(c.plugin_storage,s,n);
                mistike_publish_lock_slot(c.plugin_storage,s,seen?c.on_stage[s]:-1);
            }
            if(r.store=="sea"&&(seen||c.plugin_storage.contains(992519100+s)))
                c.plugin_storage[992519100+s]=n;
            if((r.code==105||r.code==106)&&seen&&it->value("turns",0)>0)
                e.on_stage_storage[196403]=c.roundCount+it->value("turns",0);
            continue;
        }
        auto& store=storage(r,c,s);
        int k=key(r,c,s);
        // 分层说明中的枚举与标志不共用默认 int 写法。无倒计时的图标不重开窗口。
        if(seen&&(r.store=="element"||r.store=="until"||r.code==31||r.code==53||
                  r.code==84||r.code==153||r.code==217)&&it->value("turns",0)>0)
            n=it->value("turns",0);
        // 2504 先于首发登场魂印的加层，未出现不代表2532给出的层数已消耗。
        if(!seen&&(r.code==194||r.code==195)&&c.roundCount==0)continue;
        // 不武、胜之道没有公开倒计时，省略图标不能取消原生2547的隐藏账。
        if(!seen&&(r.code==203||r.code==204))continue;
        if(r.store=="awake"){
            if(!seen)continue;
            if(n>=1&&n<=3){
                const int end=e.id==4946 ? first_remaining_round(c)+n-1 : c.roundCount+n;
                // Private expiry only. -1 means round zero, never a model value.
                store[k]=(e.id==4946 && end==0)?-1:end;
                const int duration=end-c.roundCount+1;
                c.ignore_pp[s]=true;
                c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,duration,23761,true,EffectScope::ON_STAGE,0,2376,ImmunityTier::Ancient);
                c.grant_immunity(s,ImmunityType::STAT_DROP,coverage_all(),0,duration,23762,true,EffectScope::ON_STAGE,0,2376);
            }else if(n==0&&visible::number(store,k)!=0){
                store[k]=0;c.ignore_pp[s]=false;c.revoke_immunity(s,23761);c.revoke_immunity(s,23762);
            }
        }else if(r.store=="silk"){
            if(!seen)continue;
            if(auto left=it->value("turns",0);left>0)n=left;
            if(n>0&&n<=5){
                store[1081500]=c.roundCount+n;
                c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,n,24781,false,EffectScope::ON_STAGE,0,k);
                c.grant_immunity(s,ImmunityType::STAT_DROP,coverage_all(),0,n,24782,false,EffectScope::ON_STAGE,0,k);
                c.rule_center_.grant_reflect(s,-1,k,s,n);
            }
        }else if(r.store=="dragons"){
            if(!seen||n<0||n>2)continue;
            int i=0;
            for(auto& x:c.extra_spirits[s])if(x.source_effect_id==2447&&i++==r.code-139){
                if(n)x.state=n==1?ExtraSpiritState::ALIVE:ExtraSpiritState::DEAD;
                // 0表示该龙不在本方提供能力，不能仅凭图标制造或复活额外精灵。
                else if(x.state==ExtraSpiritState::ALIVE)x.state=ExtraSpiritState::DEAD;
            }
        }else if(r.store=="pair"){
            if(!seen||n<=0||n>3)continue;
            e.on_stage_storage[1081700+k]=r.code;
            bool host=e.soulMark.id==2511;
            if(host)e.soulmark_storage[k]=n;
            else e.on_stage_storage[1081800+k]=c.roundCount+n;
            c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),1ULL<<(k==2511519?0:22),
                             host?0:n,k,false,EffectScope::ON_STAGE,0,k);
        }else if(r.store=="personal"){
            const int slot=c.on_stage[s],id=e.soulMark.id==922?92204:1081790+slot+s*6;
            if(seen&&n>0)c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,0,id,false,
                EffectScope::TEAM,n,e.soulMark.id==922?922:179,ImmunityTier::Modern,
                [s,slot](const BattleContext* b,int){return b->on_stage[s]==slot;});
            else if(id==92204||e.soulmark_storage.contains(id)){
                c.revoke_immunity(s,id);e.soulmark_storage.erase(id);
            }
            if(seen&&n>0&&id!=92204)e.soulmark_storage[id]=true;
        }else if(r.code==84){
            if(seen&&n>0){store[k]=n;bind_flower108(c,s);}
            else if(!seen)store.erase(k);
        }else if(r.store=="horse"){
            if(seen)store[k]=c.roundCount;
            else if(store.contains(k)&&visible::number(store,k)==c.roundCount)store.erase(k);
        }else if(r.store=="poems"){
            // 2175 私有存储只能经命令补足，发布槽只读，不反写假篇数。
            if(n>kongyuan::kongyuan_pub_poems(store,s)&&n<=kongyuan::kMaxPoems)
                kongyuan::kongyuan_cmd_poems_target(store,s,n);
        }else if(r.store=="choice"){
            if(n==1||n==2)store[k]=n==1?25803:25415;
        }else if(r.store=="mode"){
            if(n==2||n==3)store[k]=n-1;
            else if(!seen&&store.contains(k))store[k]=0;
        }else if(r.store=="murder"){
            if(!seen&&std::ranges::none_of(e.marks,[](const Mark& m){return caseIndex(m)>=0;}))continue;
            std::erase_if(e.marks,[](const Mark& m){int i=caseIndex(m);return i>=0&&i<4;});
            for(int i=0;i<4;++i){
                bool has=std::ranges::any_of(incoming,[&](const json& v){
                    return !v.value("engine_mark",false)&&v.at("id")==r.code&&v.at("lv")==i+1;
                });
                if(has)e.marks.emplace_back(582+i,caseNames[i],1);
            }
        }else if(r.store=="records"){
            if(!seen)continue;
            uint64_t mask=0;
            for(auto& v:incoming)if(!v.value("engine_mark",false)&&v.at("id")==r.code){
                int x=v.at("lv");
                if(x>=1&&x<=kOfficialAbnormalStatusMaxId+1)mask|=uint64_t(1)<<(x-1);
            }
            if(!mask)continue;
            store[k]=mask;
            if(e.soulMark.id==2577)for(int side:{s,1-s})
                c.grant_immunity(side,ImmunityType::ANOMALY,coverage_all(),mask,0,6040+s,true,EffectScope::ON_STAGE,0,6040+s);
        }else if(r.store=="wing"){
            if(n<=6)wing_adjust_layers(&c,s,c.on_stage[s],n-wing_layers(store));
        }else if(r.store=="singularity"){
            if(n<=3){
                store[k]=n;
                if(n)c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,0,2041,false,EffectScope::ON_STAGE,n,2041);
                else c.revoke_immunity(s,2041);
            }
        }else if(r.code==31){
            if(seen&&n>0&&n<=6){store[k]=n;store[205705]=1;}
            else if(!seen)store.erase(k);
        }else if(r.store=="blade"){
            if(!seen)continue;
            if(r.code==52)store.erase(k);
            else if(n>0&&n<=3)store[k]=c.roundCount+n-1;
        }else if(r.store=="blade_form"){
            if(seen)store[k]=r.code+165;
        }else if(r.store=="candle"){
            if(n==1||n==2)store[k]=int(n==1);
        }else if(r.code==108){
            if(seen&&n<=8){store[k]=n;if(n==8)store[4690100+s]=n;}
            else if(!seen&&!visible::number(store,4690100+s))store.erase(k);
        }else if(r.store=="cyber"){
            if(n==1||n==2)store[k]=n-1;
        }else if(r.store=="exposure"){
            if(seen)meiheweite_bao::attach_bao(&c,s,c.on_stage[s]);
            else if(store.contains(k))meiheweite_bao::clear_bao(&c,s,c.on_stage[s]);
        }else if(r.store=="lyrics"){
            int copies[4]{},count=0;
            bool valid=true;
            for(int m=n;m;m/=10){
                if(m%10<1||m%10>4||count==4){valid=false;break;}
                ++copies[m%10-1];++count;
            }
            if(valid&&(seen||store.contains(k))){
                for(int i=0;i<4;++i)store[4697010+10*s+i]=copies[i];
                store[k]=count;
            }
        }else if(r.store=="curtain"){
            constexpr int color[]={-1,0,1,3,2,4};
            if(n>=1&&n<=5)store[k]=color[n];
        }else if(r.store=="ghost"){
            int bit=1<<(r.code-169),held=visible::number(store,44440000+s);
            if(seen){
                int rounds=it->value("turns",0);
                if(rounds>0)store[k]=c.roundCount+rounds;
                else if(visible::number(store,k)<=c.roundCount)store[k]=c.roundCount+1;
                store[44440000+s]=held|bit;
            }else if(held&bit){store[44440000+s]=held&~bit;store.erase(k);}
        }else if(r.store=="moon"){
            if(seen)store[k]=s+1;
            else if(visible::number(store,k)==s+1)store.erase(k);
        }else if(r.store=="element"||r.store=="until"){
            if(seen&&n>0)store[k]=c.roundCount+n-int(r.store=="until");
            else store.erase(k);
        }else if(r.store=="vessel"){
            if(!seen || (n!=1&&n!=3&&n!=7&&n!=15))continue;
            auto& pets=c.seerRobot[s].elfPets;
            auto h=host_pet(c,s,13311);
            // 未露面只记公开位图，不给占位精灵免疫，也不推定场下存活。
            if(h==pets.end()||h->soulMark.id!=2567){
                c.plugin_storage[25676000+s]=n;
                continue;
            }
            c.plugin_storage.erase(25676000+s);
            h->soulmark_storage[k]=int(std::bit_width(unsigned(n)));
            const int mask=((n&8)?0:kPierceFixed)|((n&4)?0:kPiercePercent)|
                ((n&2)?0:kPierceStatDrop)|((n&1)?0:kPierceAnomaly);
            // 与 swarm66C_vessel 的原票同源覆盖。形态仍由真实变身事件决定。
            const int slot=int(h-pets.begin());
            c.rule_center_.grant_attach_pierce(s,2567,mask,[s,slot](BattleContext* b,int,int,bool){
                return b->on_stage[s]!=slot && b->seerRobot[s].elfPets[slot].hp>0 &&
                    !b->block_offstage_to_onstage && !gaia_bench_target_locked(b,1-s);
            });
        }else if(r.store=="dial"){
            if(seen&&n>0&&n<=12){
                auto& dial=tianqi_rt(c.plugin_storage,s);
                dial.dial=n;
                if(n==12)dial.returning=true;
                tianqi_publish(c.plugin_storage,s,n,dial.returning);
            }
        }else if(r.store=="flower"){
            if(seen&&n>0&&n<=3){
                flower180::watch(&c,s,&core_api());
                e.on_stage_storage[flower180::until]=c.roundCount+n;
            }
        }else if(r.store=="case_phase"){
            if(n>=1&&n<=5){
                store[k]=n-1;
                std::erase_if(e.marks,[](const Mark& m){return caseIndex(m)>=4;});
                e.marks.emplace_back(585+n,caseNames[n+3],1);
            }
        }else if(r.store=="form"){
            if(!seen||!n)continue;
            int form=r.code-68;
            auto& m=e.soulmark_storage;
            if(!m.contains(k)||visible::number(m,k)!=form){
                m[k]=form;
                c.revoke_immunity(s,k);
                c.grant_immunity(s,form?ImmunityType::STAT_DROP:ImmunityType::ANOMALY,
                                 coverage_all(),0,0,k,true,EffectScope::ON_STAGE,0,k);
            }
        }else if(r.store=="yue"){
            // 盾值已经由 hp() 按2595校准。只在漏掉开启动作时补监听，不能再加300。
            if(seen&&n>0&&!e.on_stage_storage.contains(k)){
                auto& bank=r.code==45?e.shield_bank_:e.hood_bank_;
                auto actual=bank;
                yue16::open(&c,s,k-2107000);
                bank=actual;
            }
            // 原文：开启后直到下场，不因破盾或中途省略图标失效。
        }else if(r.store=="light"){
            auto& m=e.soulmark_storage;
            if(seen&&n/100<=1&&n/10%10<=7&&n%10<=n/10%10){
                m[k]=n%10;
                m[3311045]=n/10%10;
                m[3311041]=n/100;
                if(n>=100)m[3311042]=1;
                c.ignore_pp[s]=n>=100;
            }else if(!seen&&m.contains(k)){
                m[k]=0;
                if(visible::number(m,3311041))c.ignore_pp[s]=false;
                m[3311041]=0;
            }
        }else if(r.code==62){
            // 刷新 903 的原句柄，避免双份；只清这个来源。换人由 ON_STAGE 清除。
            auto& m=e.on_stage_storage;
            if(seen&&n>0&&n<=3){
                // 佑从3降到更小的正数时，2552已不能冻结剩余轮次。
                if(e.soulMark.id==2552){
                    auto& h=e.soulmark_storage;
                    // 若模拟误判接管，下一帧仍为3即否定这次阵亡。反过来，首降说明发生了接管。
                    // 只更正主副位身份，不用模拟的上一条血覆盖本帧的真实血量和PP。
                    bool lost=visible::number(h,255213)!=0;
                    if(lost!=(n<3)){
                        int role=visible::number(h,255200);
                        if(role==1||role==2)h[255200]=3-role;
                        h[255213]=int(n<3);
                        if(n==3&&visible::number(h,255214)<=0){
                            h.erase(255214);
                            for(int i=0;i<5;++i)h.erase(255215+i);
                        }
                    }
                }
                m[1086200]=n;m[1086201]=c.roundCount;
                const int rounds=paired108(e)?0:n;
                c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,rounds,9031);
                c.grant_immunity(s,ImmunityType::STAT_DROP,coverage_all(),0,rounds,9032);
            }else if(!seen||n==0){
                m.erase(1086200);m.erase(1086201);
                c.revoke_immunity(s,9031);c.revoke_immunity(s,9032);
            }
        }else if(r.code==61){
            if(seen){c.plugin_storage[1086100+s]=n;bind_gift108(c,s);}
            else c.plugin_storage.erase(1086100+s);
        }else if(r.code==94){
            auto released=std::ranges::find_if(incoming,[](const json& x){
                return !x.value("engine_mark",false)&&x.at("id")==95;
            });
            if(released!=incoming.end()){
                const int energy=released->value("sp",0)>0?released->value("sp",0):released->value("lv",0);
                if(energy>0)sync_star(c,s,0,energy);
            }else if(star_level(n)||!n)sync_star(c,s,n);
        }else if(r.code==95){
            continue; // 和 94 原子切换
        }else if(r.code==195){
            if(n>=0&&n<=3)core_api().set_anomaly_view_layers(&c,k,s,n);
        }else if(r.code==217 && n>0 && !store.contains(2555742+s)){
            // 只写倒计时不会装回合开始与扣除的两个钩子。
            store.erase(k);
            restore_moon::moon06::give(&c,s,n);
        }else if(r.code==51){
            if(seen&&n>0){store[k]=n;e.soulmark_storage[4508]=1;}
            else {store.erase(k);e.soulmark_storage.erase(4508);}
        }else if(r.code==214||r.code==215){
            if(!seen&&(r.code==215||std::ranges::any_of(incoming,[](const json& v){
                return v.at("id")==215&&!v.value("engine_mark",false);
            })))continue;
            if(seen)e.on_stage_storage[1082150]=r.code;
            // lv=1 只代表图标亮，不能推定还剩两回合。只清来源 572 的免疫。
            if(!seen){
                store.erase(k);
                std::vector<int> handles;
                for(auto& v:c.rule_center_.entries())
                    if(v.target==s && v.category==RuleCategory::IMMUNE && v.source_effect_id==k)
                        handles.push_back(v.source_id);
                for(auto handle:handles)c.rule_center_.revoke(handle);
            }else if(visible::number(store,k)<=c.roundCount){
                store[k]=c.roundCount+1;
                for(auto kind:{ImmunityType::DAMAGE,ImmunityType::PINK_DAMAGE})
                    c.grant_immunity(s,kind,coverage_all(),0,1,0,true,EffectScope::ON_STAGE,0,k);
                c.ws.must_hit_grant[s]=true;
            }
        }else if(r.store=="way"){
            if(!seen)gaia_pet_set(&c,s,kGaiaActiveKey,0);
            else if(n==1||n==2||n==4){
                gaia_pet_set(&c,s,kGaiaActiveKey,1);
                // #120 正转血、邪、天。下次衍化读轨迹位置，须与公开道位一起校正。
                // 完整轮回的 PP 步数另计，不能用当前道位代替。
                const int way=n==4?2:n-1;
                gaia_pet_set(&c,s,kGaiaStanceKey,0);
                gaia_pet_set(&c,s,kGaiaWayKey,way);
                gaia_pet_set(&c,s,kGaiaTrajPosKey,way);
            }
        }else if(r.store=="guard"){
            int left=0;std::vector<int> handles;
            for(auto& t:c.rule_center_.entries())if(team_guard(t,s)){
                left+=t.remaining_counts;
                if(t.source_effect_id==r.key||t.source_effect_id==2553)handles.push_back(t.source_id);
            }
            if(n<left){
                for(int id:handles)c.rule_center_.revoke(id);
                left=0;
                for(auto& t:c.rule_center_.entries())if(team_guard(t,s))left+=t.remaining_counts;
            }
            if(n>left)c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,0,0,false,
                                       EffectScope::TEAM,n-left,r.key);
        }else if(r.store=="single_guard"){
            if(!seen&&e.id!=3311&&e.id!=4354&&e.id!=4661){
                auto& list=c.rule_center_.*reach(visible::RuleList{});
                std::erase_if(list,[&](const RuleTicket& t){
                    return t.source_effect_id==100&&single_guard(t,s,e.id);
                });
                continue;
            }
            auto& entries=c.rule_center_.*reach(visible::RuleList{});
            std::erase_if(entries,[&](const RuleTicket& t){return single_guard(t,s,e.id);});
            if(n>0)c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,0,0,false,EffectScope::ON_STAGE,n,e.id==4354?2500:e.id==4661?k:r.code);
        }else if(r.store=="support"){
            auto h=host_pet(c,s,4706);
            int limit=r.code==113?5:4;
            if(h!=c.seerRobot[s].elfPets.end()&&h->id!=e.id&&h->hp>0&&h->soulMark.id==(r.code==113?2344:2291)){
                if(seen&&n>=1&&n<=limit)h->soulmark_storage[k]=limit-n;
                // 奥菲利娅活着待在后备时图标消失＝支援用完，515808282 T20。换人的稀疏回执不全，不作数。
                else if(r.code==113&&!seen&&!sparse)h->soulmark_storage[k]=limit;
            }
        }else if(r.store=="xin"){
            auto h=host_pet(c,s,3788);
            if(h!=c.seerRobot[s].elfPets.end()){
                if(seen&&n>=1&&n<=3)h->soulmark_storage[k]=c.roundCount+n-4;
                else if(!seen)h->soulmark_storage.erase(k);
            }
        }else if(r.store=="oscar"){
            int icon=oscar_key(s,r.code);
            if(!seen){store.erase(icon);continue;}
            store[icon]=n;
            auto h=host_pet(c,s,3425);
            if(h!=c.seerRobot[s].elfPets.end()&&(n==1||n==2)){
                int mask=visible::number(h->soulmark_storage,k),bit=1<<(r.code-209);
                h->soulmark_storage[k]=n==2?mask|bit:mask&~bit;
            }
        }else if(r.store=="tree"){
            const int sp=seen?it->value("sp",0):0;
            if(sp<=0){
                store.erase(k);
                store.erase(21901110+s);
            }else{
                store[k]=sp;
                auto& team=c.seerRobot[s].elfPets;
                auto host=host_pet(c,s,3739);
                // 已见 143 只证明该侧的树海。只能绑定真实的玛洛迪斯席位。
                if(host!=team.end()&&!store.contains(21901120+s))
                    if(auto attach=EffectFactory::getInstance().find_carry_effect(2190))
                        attach(&c,s,int(host-team.begin()),2190);
            }
        }else if(r.store=="remains"){
            for(auto& x:c.extra_spirits[s])if(x.source_effect_id==k&&x.state==ExtraSpiritState::DEAD){
                if(n>0)--n;else x.state=ExtraSpiritState::VANISHED;
            }
            for(int i=0;i<n&&i<6;i++)c.extra_spirits[s].push_back({19,ExtraSpiritState::DEAD,k,s,c.on_stage[s]});
        }else if(r.store=="charm"){
            auto& v=c.pending_skill_replacement[s];
            if(seen)v={true,1-s,-k};
            else if(v.active&&v.slot==-k)v={};
        }else if(r.store=="retain"){
            if(c.pp_retain_pet[s][c.on_stage[s]]!=n){
                c.pp_retain_pet[s][c.on_stage[s]]=n;
                moni_bi_sync_pub(&c,s);
            }
        }else if(r.store=="law")moni_set_law(&c,s,n);
        else if(r.store=="curse"){
            if(seen||store.contains(k))curse_state_of_slot(&c,s,c.on_stage[s]).stacks=n;
        }else if(!seen && r.code>=48 && r.code<=50 && e.soulMark.id==2115 && c.roundCount==0 &&
                 !c.skill_use_seq[s]){
            // 2504 早于首发魂印。保留引擎已授予的龙鳞，不凭空补层。
            continue;
        }else if(seen)store[k]=r.store=="expiry"?c.roundCount+n:n;
        else store.erase(k);
    }
    for(auto& v:incoming)if(v.value("engine_mark",false)){
        int id=v.at("id");
        auto it=std::ranges::find(e.marks,id,&Mark::id);
        if(it!=e.marks.end())it->count=v.at("lv");
        else if(id>0)e.marks.emplace_back(id,"",v.at("lv"));
    }
    mistike_sync_hit_level(&c,s);
}
}
