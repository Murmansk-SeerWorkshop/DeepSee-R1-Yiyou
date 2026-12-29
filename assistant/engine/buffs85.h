#pragma once
#include <soul_lib/published_book.hpp>
#include <moves_lib/foe_bound.h>
#include <primitives/battle_primitives.h>
#include <damage_amp.h>
#include <add04_light.h>
#include <drone4258.h>
#include <monika_runtime.h>
#include <gelaorui_runtime.h>

// 只在选招快照上覆盖。先对齐两边出战位，避免第二个入场把刚校正的状态冲掉。
// 图标不是词条号。只处理已核的类别、归属、来源组合，保留隐藏和常驻机制。
namespace live85 {
namespace lightning {
const auto* const g_core=&core_api();
#include <thunder151.h>
}
extern "C" int live_hardness_pct(int star){return trait_hardness_pct(star);}
using Cat=RuleCategory;
using Kind=SealKind;
constexpr auto stage=EffectScope::ON_STAGE;
struct List {
    const json& pet;
    bool known(int id)const{
        if(!pet.contains("buffs"))return false;
        for(auto& u:pet.at("unmapped"))if(u==id)return false;
        return true;
    }
    int left(int id)const{
        const auto k=std::to_string(id);
        if(!known(id)||!pet.at("buffs").contains(k))return 0;
        return pet.at("buffs").at(k).at(0);
    }
    int amount(int id)const{return pet.at("buffs").at(std::to_string(id)).at(1);}
};

// 只移除这一族已映射的条目。反弹没有单独的 revoke 句柄，用发布观察器的同一容器访问器。
// 2505 结算与 2595 选招校正共用。只撤明确由公开图标承载的本方在场效果。
// 缺表、残表、同号未知来源均保留，不能靠效果类型猜测隐藏状态。
inline void remove_missing(BattleContext& c,int s,const json& p){
    auto ids=p.find("visible_buff_ids");
    if(ids==p.end()||!ids->is_array())return;
    auto absent=[&](int code){return std::find(ids->begin(),ids->end(),code)==ids->end();};
    // The 1240 rider is armed by the native move, but an authoritative
    // receipt without its charge icon supersedes that prediction.
    if(c.getPet(s).id==5000 && absent(406))
        c.plugin_storage.erase(990124010+s); // d5_D29.cpp k1240ChargesKeyBase

    // 多维一心的接力监听跟受术席跨换人。阵亡结算已没有 #847 时，
    // 不能把模拟多续出的束缚传给补位者。仍有图标时保留原生接力。
    if(c.getPet(1-s).id==4865 && p.contains("hp") && p.at("hp")==0 && absent(847)){
        auto& center=c.event_center_;
        for(const auto& [id,w]:center.watchers()){
            if(w.owner==s && w.type==EventType::EVENT_ENTER_STAGE &&
               w.scope_==WatcherScope::TEAM && w.source_effect_id==2403){
                center.remove_watcher(id);
                break;
            }
        }
    }
    if(absent(85)){
        auto& tickets=c.rule_center_.*reach(visible::RuleList{});
        std::erase_if(tickets,[s](const RuleTicket& t){
            if(t.category!=Cat::SEAL||t.subtype!=int(Kind::SEAL_ATTRIBUTE)||
               t.scope!=stage||t.soul||t.source_owner!=s||t.target!=1-s)return false;
            switch(t.source_effect_id){
            case 736:case 781:case 985:case 1438:return true;
            default:return false;
            }
        });
    }
    // 964434856 T19 天地尽灭清掉魂劫骇咒的 645，双方先后手都不能再吸取。
    // 只有完整的公开图标列表才允许撤销，保留其它来源和一次性事件。
    if(absent(645)){
        for(auto& [st,both]:c.skills_effects.all()){
            if(st!=State::BATTLE_FIRST_SKILL_EFFECT&&st!=State::BATTLE_SECOND_SKILL_EFFECT)continue;
            for(auto& [key,e]:both[s])
                if(e->getEffectId()==2076 && e->scope_==stage && e->isRoundEffect() && !e->isActionOneShot())
                    e->force_expire(c.roundCount);
        }
    }
    if(absent(180)){
        for(auto& [st,both]:c.skills_effects.all()){
            if(st!=State::BATTLE_FIRST_AFTER_ACTION&&st!=State::BATTLE_SECOND_AFTER_ACTION)continue;
            for(auto& [key,e]:both[s])
                if(e->getEffectId()==717 && e->scope_==stage && e->isRoundEffect() && !e->isActionOneShot())
                    e->force_expire(c.roundCount);
        }
    }
}

inline int icon(const RuleTicket& t){
    if(t.scope!=stage||t.soul)return 0;
    const int id=t.source_effect_id;
    if(t.category==Cat::SEAL){
        if(t.subtype==int(Kind::SEAL_ATTRIBUTE))return id==478||id==872?85:0;
        if(t.subtype!=int(Kind::SEAL_ATTACK))return 0;
        switch(id){case 2226:return 743;case 1128:return 582;case 2269:return 800;case 2301:return 813;case 2334:return 822;}
    }
    if(t.category==Cat::ATTACK_NULLIFY && id==1776 && t.target==t.source_owner)return 570;
    if(t.category==Cat::SWITCH_LOCK){
        if(id==1994)return 827;
        if(id==1478||id==2351||id==2332)return 829;
    }
    if(t.category==Cat::CARRIER){
        if(id==1449)return 482;
        if(id==2291)return 810;
        if(id==679||id==797||id==905||id==1199)return 163;
    }
    if(t.category==Cat::ANOMALY_REFLECT_COUNTS&&id==1935)return 614;
    if(t.category==Cat::REFLECT&&id==191)return 58;
    if(t.category==Cat::IMMUNE){
        if(t.subtype==int(ImmunityType::STAT_DROP)&&id==47)return 5;
        if(t.subtype==int(ImmunityType::DAMAGE)&&id==794)return 218;
        if(t.subtype==int(ImmunityType::ANOMALY)){
            switch(id){case 48:return 6;case 191:return 58;case 1440:return 347;case 1258:return 398;}
        }
    }
    return 0;
}

inline EffectResult tick(BattleContext* c,const EffectArgs& args){
    const int s=args.int_args[0],id=args.int_args[1],v=args.int_args[2];
    auto& w=c->ws;
    const int k=w.roundChoice[s][1];
    const bool attack=w.roundChoice[s][0]==1&&k>=0&&k<5&&c->getPet(s).skills[k].type!=SkillType::Attribute;
    switch(id){
    // 与 165 的两次能力变化和 920 的通用增伤一致。只恢复下一轮回调，不重跑原技能。
    case 50:
        core_api().stat_change(c,s,2,v);
        core_api().stat_change(c,s,3,v);
        break;
    case 267:w.damage_add_pct[s]+=static_cast<float>(v);break;
    case 183:w.preemptive_level[s]-=v;break;
    case 879:
        if(100LL*c->getPet(s).hp<v*resolve_pet_max_hp(c->getPet(s)))w.priority_nullified[s]=true;
        break;
    case 353:amp_extra(c,s,v);break;
    case 68:w.dodge_rate[s]=v/100.f;break;
    case 390:w.preemptive_level[1-s]-=v;break;
    case 868:case 4623:if(attack)w.preemptive_level[s]+=v;break;
    case 12:{
        const bool before=c->currentState==State::BATTLE_FIRST_ATTACK_DAMAGE ||
                          c->currentState==State::BATTLE_SECOND_ATTACK_DAMAGE;
        if(before==w.skill_resolution_flags[s].allowAttackDamagePipeline &&
           c->skill_use_seq[s]>w.skill_use_seq_round_start[s])
            heal_amount(c,s,c->getPet(s).numericalBase[NumericalPropertyIndex::HP]/v);
        break;
    }
    case 123:w.instant_kill_permille_bonus[s]=v*10;break; // 百分点转千分点，由原生伤害结算独立掷点
    case 13:w.must_crit[s]=true;break;
    case 87:case 238:case 830:w.preemptive_level[s]+=v;break;
    case 774:w.preemptive_level[s]-=v;break;
    case 135:w.preemptive_level[1-s]-=v;break;
    case 170:if(attack)w.guaranteed_first[s]=std::max(9,w.guaranteed_first[s]);break;
    case 108:case 169:case 208:
        for(auto& slot:w.damage_add_extra_mul[s])if(!slot){slot=v;break;}
        break;
    }
    return EffectResult::kOk;
}

struct WireWindow{int code,host,id; State phase;};
constexpr State after_action=State::BATTLE_FIRST_AFTER_ACTION;
constexpr State skill_effect=State::BATTLE_FIRST_SKILL_EFFECT;
constexpr WireWindow windows_table[]={
    {50,4995,165,State::BATTLE_ROUND_START},{267,4921,920,State::BATTLE_ROUND_START},
    {443,3586,1336,State::BATTLE_FIRST_BEFORE_SKILL_HIT},
    {645,4676,2076,skill_effect},
    {634,4911,2039,State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END},
    {271,13311,924,after_action},{725,13311,1886,State::BATTLE_ROUND_START},
    {888,4004,1154,State::BATTLE_FIRST_BEFORE_SKILL_HIT},
    {65,3311,417,after_action},{401,4902,1226,State::BATTLE_OLD_ROUND_END_1},
    {431,3550,1299,State::BATTLE_ROUND_START},{432,3550,1300,State::BATTLE_ROUND_END},
    {636,4930,2040,State::BATTLE_ROUND_START},{434,4853,1304,State::BATTLE_FIRST_BEFORE_SKILL_HIT},
    {434,3550,1304,State::BATTLE_FIRST_BEFORE_SKILL_HIT},{436,4853,1311,State::BATTLE_ROUND_START},
    {365,3739,1154,State::BATTLE_FIRST_BEFORE_SKILL_HIT},
    {365,4004,1154,State::BATTLE_FIRST_BEFORE_SKILL_HIT},
    {404,4354,1235,State::BATTLE_ROUND_START},
    {433,3550,1303,after_action},{433,4930,1303,after_action},
    {606,4853,1892,State::BATTLE_FIRST_ATTACK_DAMAGE},
    {224,4677,802,State::BATTLE_ROUND_START},{586,4930,1818,State::BATTLE_ROUND_START},
    {620,4500,1984,State::BATTLE_ROUND_START},
    {12,4500,57,State::BATTLE_FIRST_ATTACK_DAMAGE},{68,3432,426,State::BATTLE_ROUND_START},
    {68,4677,426,State::BATTLE_ROUND_START},{175,4921,707,after_action},
    {243,3788,861,State::BATTLE_ROUND_END},{269,3586,922,State::BATTLE_OLD_ROUND_END_2},
    {385,4946,1200,State::BATTLE_ROUND_START},{898,4946,2576,State::BATTLE_ROUND_START},
    {580,4361,1798,State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END},
    {273,4946,927,after_action},{273,4004,927,after_action},{279,3541,944,State::BATTLE_ROUND_START},
    {311,4930,1027,after_action},{334,4915,1067,after_action},
    {351,3613,1109,State::BATTLE_ROUND_START},{362,4358,1140,State::BATTLE_ROUND_END},
    {542,4677,1674,after_action},{542,4875,1674,after_action},{547,3739,1695,skill_effect},
    {621,4500,1993,skill_effect},{631,4697,2021,after_action},
    {645,4911,2076,skill_effect},{697,4554,2077,skill_effect},
};
inline void windows(BattleContext& c,int s,List list,bool pending){
    auto& bucket=c.skills_effects;
    const int now=c.roundCount;
    for(auto& [st,both]:bucket.all())for(auto& [k,e]:both[s]){
        if(!e->isRoundEffect()||e->isActionOneShot()||e->scope_!=stage)continue;
        const int id=e->getEffectId();
        int code=0;
        if(st==State::BATTLE_FIRST_BEFORE_SKILL_HIT||st==State::BATTLE_SECOND_BEFORE_SKILL_HIT){
            if(id==2320)code=820;
        }else if(st==State::BATTLE_ROUND_START){
            if(id==789 && c.getPet(s).id==3788)code=108;
            if(id==1044 && (c.getPet(s).id==3941||c.getPet(s).id==4125))code=108;
            switch(id){case 1165:code=784;break;case 58:code=13;break;case 693:code=169;break;
                       case 776:code=208;break;case 47:code=5;break;case 48:code=6;break;}
        }else if(st==State::BATTLE_FIRST_MOVE_RIGHT){
            switch(id){case 1218:case 984:case 1119:code=87;break;case 619:code=135;break;case 694:code=170;break;case 843:code=238;break;
                       case 1994:if(e->getEffect()->args.int_count==3)code=830;break;}
        }
        if(st==State::BATTLE_FIRST_MOVE_RIGHT&&list.pet.contains("visible_buff_ids")){
            if(id==2479&&c.getPet(s).id==3711)code=879;
        }
        if(st==State::BATTLE_FIRST_MOVE_RIGHT && id==1726)code=774;
        // #650 是 2098 本身，动态先制取决于当次选招，不用固定档覆盖原生效果。
        // 完整清单明确没有时才撤。仍在、未识别和缺表都保留原生时长及阈值。
        if(st==State::BATTLE_FIRST_MOVE_RIGHT && id==2098 && list.known(650) && !list.left(650))
            e->force_expire(now);
        // 927816979 T11 阶段 204 已失去告命诗途吸血。撤掉先后手两份
        // 续航窗口；图标尚在、来源未识别或没有完整列表时沿用原生结算。
        if(id==2093 && (st==State::BATTLE_FIRST_AFTER_ACTION || st==State::BATTLE_SECOND_AFTER_ACTION)
           && list.known(646) && !list.left(646))
            e->force_expire(now);
        // 2595 的完整列表已不含 289 才撤销。已识别的 289 由 round_drains 单独传递。
        if(id==2528&&c.getPet(s).id==4930&&list.known(884)&&list.pet.contains("visible_buff_ids"))code=884;
        if(id==971 && !list.pet.contains("round_drain") && list.known(289))
            e->force_expire(now);
        if(st==State::BATTLE_FIRST_MOVE_RIGHT && id==584 && c.getPet(s).id==4762 &&
           list.pet.contains("visible_buff_ids") && list.known(123))code=123;
        const auto host=c.getPet(s).id;
        if(list.pet.contains("visible_buff_ids")){
            for(auto spec:windows_table)
                if(spec.id==id&&spec.host==host&&list.known(spec.code))code=spec.code;
            if(id==1111&&host==4971&&list.known(353))code=353;
            if(id==2145&&list.known(781)&&(!list.left(781)||
                   list.pet.at("buffs").at("781").at(1).is_number_integer()))code=781;
            if(id==1803&&list.known(789))code=789;
            if(id==2355&&list.known(824))code=824;
            if(st==State::BATTLE_FIRST_MOVE_RIGHT){
                if(id==1207&&(host==3994||host==4163))code=390;
                if(id==990244401&&host==13311)code=868;
                if(id==2547&&host==4947)code=4623;
            }
        }
        if(code&&list.known(code))e->force_expire(now);
    }
    bucket.cleanup(now,c.round_effect_valid_id);
    auto put=[&](int code,int id,State st,int value){
        int n=list.left(code);
        if(!n)return;
        Effect e(id,0,s,n,EffectArgs(std::vector<int>{s,code,value}),tick);
        // #169 和 #238 都从下一轮起算。真补位后才推进回合，不能在补位时扣掉一轮。
        const int begin=now+int((code==879||code==50||code==267||code==169||code==238||(code==108&&id==1044)||code==123||code==353||code==12||code==68||code==390||code==868||code==4623) && pending && c.getPet(s).hp>0);
        auto node=std::make_unique<ContinuousEffect>(std::move(e),st,s,n,begin);
        node->source_id_=id;
        c.register_skill_effect(st,s,std::move(node));
    };
    auto right=State::BATTLE_FIRST_MOVE_RIGHT,start=State::BATTLE_ROUND_START;
    for(auto [code,id]:{std::pair{87,1119},{135,619},{238,843},{774,1726},{830,1994},{169,693}})
        if(list.left(code))put(code,id,code==169?start:right,list.amount(code));
    for(auto [code,id]:{std::pair{390,1207},{868,990244401},{4623,2547}})
        if(list.left(code))put(code,id,right,list.amount(code));
    auto remove_listener=[&](int code,int source,EventType type){
        if(!list.pet.contains("visible_buff_ids")||!list.known(code))return;
        std::vector<int> remove;
        auto& center=c.event_center_;
        for(auto& [key,w]:center.watchers())
            if(w.owner==s&&w.scope_==WatcherScope::ON_STAGE&&w.source_effect_id==source&&w.type==type)
                remove.push_back(key);
        for(int key:remove)center.remove_watcher(key);
    };
    auto& self=c.getPet(s);
    // 1786 监听挂在施放者，2355 的监听和回合标记均在受术者。
    // 两者只装断回合监听，不重新执行施放技能的其他分支。
    if(self.id==4354 && list.pet.contains("visible_buff_ids") && list.known(723)){
        const int key=1017860101+2*s; // k1786WatchBase
        if(auto it=c.plugin_storage.find(key);it!=c.plugin_storage.end()){
            if(auto id=std::any_cast<int>(&it->second))c.event_center_.remove_watcher(*id);
            c.plugin_storage.erase(it);
        }
    }
    remove_listener(824,2355,EventType::EVENT_BREAK);
    for(int code:{723,824}){
        const int n=list.left(code);
        if(!n)continue;
        const int owner=code==723?s:1-s;
        const auto& args=list.pet.at("buffs").at(std::to_string(code)).at(1);
        const int id=args.at(0);
        std::vector<int> data{owner,1-owner,n+int(pending)};
        for(size_t j=1;j<args.size();++j)data.push_back(args.at(j));
        EffectArgs payload(std::move(data));
        auto fx=c.getPet(owner).skills[0].clone_effect(id,payload);
        auto prior=std::exchange(c.ws.preemptive_right,PreemptiveRight::NONE);
        const bool ok=fx.logic&&fx.logic(&c,payload)==EffectResult::kOk;
        c.ws.preemptive_right=prior;
        if(!ok)throw std::runtime_error("live purge listener");
    }
    if(list.pet.contains("visible_buff_ids")){
        if(self.soulMark.id==2532&&list.known(4592)){
            if(list.left(4592)){
                gla_pub_set(c.plugin_storage,kGlaPubIdleUntil+1-s,now+int(pending));
                c.plugin_storage.erase(kGlaPubTrapIdle+1-s);
            } // 只在匹配的轮首读取，无需删除下一轮尚未显示的触发记录。
        }
        if(list.left(4530))moni_pub_set(c.plugin_storage,kMoniBiPrioUntilBase+s,now+int(pending));
        if(self.id==3711&&list.known(879)){
            // 原插件挂在施放者，实况显示受方在 3407 换下后仍受限。撤原回调再按受方余量绑定。
            if(c.getPet(1-s).id==3407){
                for(auto& [k,e]:bucket.at(right,1-s))if(e->getEffectId()==2479&&e->scope_==stage)e->force_expire(now);
                bucket.cleanup(now,c.round_effect_valid_id);
            }
            if(list.left(879))put(879,2479,right,list.amount(879));
        }
    }
    if(self.soulMark.id==lightning::thunder151::soul&&list.pet.contains("visible_buff_ids")){
        using namespace lightning::thunder151;
        auto& m=self.on_stage_storage;
        // 魂印入场即有次数，首个图标可能迟到。只校准有回执的次数，
        // 没显示不等于已经消耗。出招扣次、转移及离场清理仍由原生程序处理。
        if(int n=list.left(4654))m[Charges]=n;
        if(list.left(915))m[Extra]=fromBolt;
    }
    if(self.soulMark.id==922 && self.id==3311 && list.pet.contains("visible_buff_ids") && list.known(2690)){
        // 重生后剩余轮次只写已有魂印记忆，原生 power 统一结算，不能另开倍伤。
        auto& m=self.soulmark_storage;
        if(int n=list.left(2690)){
            m[light04::revived]=1;
            m[light04::boostUntil]=now+int(pending)+n-1;
        }else m.erase(light04::boostUntil);
    }
    // 803 只取未触发后的封顶，免疫判定和回血不得再执行。
    // 741 / 766 原生管线没有外部句柄。只校准实况有效区间，挡伤与封顶均幂等；
    // 绝不能再执行 766 的消强。记在各自受方，离场随在场存储清除。
    if(list.pet.contains("visible_buff_ids")){
        for(auto [code,host,id]:{std::tuple{193,4911,741},{203,4706,766},{225,4762,803}}){
            if(self.id!=host||!list.known(code))continue;
            using Guard=std::tuple<int,int,int>;
            auto& memory=self.on_stage_storage;
            if(int n=list.left(code)){
                const int begin=now+int(pending);
                if(memory.insert_or_assign(id,Guard{begin,begin+n,list.amount(code)}).second){
                    const bool block=code==193;
                    c.register_damage_effect(block?DamagePhase::BLOCK:DamagePhase::CAP,s,
                        block?DamageEffectCategory::BLOCK:DamageEffectCategory::MITIGATE,
                        [id,block](BattleContext* b,int side){
                            auto& hit=b->resolvedDamage;
                            if(hit.final<=0||(id!=803&&!hit.isRed)||((block||id==803)?hit.defenderId:hit.attackerId)!=side)return;
                            auto& memory=b->getPet(side).on_stage_storage;
                            auto found=memory.find(id);if(found==memory.end())return;
                            auto [first,end,limit]=std::any_cast<Guard>(found->second);
                            if(b->roundCount<first||b->roundCount>=end||hit.final<=limit)return;
                            if(id==803){
                                int attacker=hit.attackerId;
                                if(attacker>=0&&attacker<=1){
                                    const auto& cred=b->ws.attack_credential[attacker];
                                    if(cred.valid&&cred.ignore_damage_limit)return;
                                }
                                hit.final=limit;
                            }else if(!block){
                                if(!b->ws.attack_credential[side].ignore_damage_limit)hit.final=limit;
                            }else if(!hit.isDirect){
                                hit.base=hit.afterAdd=hit.afterMul=hit.final=hit.addPct=0;hit.mulCoef=0;
                            }
                        },stage,BattleCallbackCopy::Audited);
                }
            }else if(auto it=memory.find(id);it!=memory.end()){
                if(auto* guard=std::any_cast<Guard>(&it->second))std::get<1>(*guard)=now;
            }
        }
    }
    if(self.id==4971&&list.left(353))put(353,1111,start,list.amount(353));
    if(self.soulMark.id==2298&&list.pet.contains("visible_buff_ids")){
        for(auto [code,key]:{std::pair{4344,229802},{4345,229803}}){
            if(!list.known(code))continue;
            if(list.left(code))self.on_stage_storage[key]=now+int(pending);
            else self.on_stage_storage.erase(key);
        }
    }
    if(self.soulMark.id==2520){
        remove_listener(4575,2520,EventType::EVENT_SKILL_USED);
        if(int n=list.left(4575)){
            int begin=now+int(pending);
            c.event_center_.register_watcher(EventType::EVENT_SKILL_USED,s,begin,n,false,
                [s,begin,value=list.amount(4575)](BattleContext* b,const BattleEvent& e){
                    if(e.actor==s&&b->roundCount==begin)
                        deal_pink_damage(b,1-s,value,DamageKind::PERCENT_VALUE,s);
                },WatcherScope::ON_STAGE,c.watcher_valid_id[s],2520);
        }
    }
    if(int n=list.left(745); n && self.hp>0){
        // 原生 2228 在受方留下可断凭据，在施放方的桶乘减一次。凭据仍在时绝不再乘。
        if(!c.rule_center_.has_carrier(s,2228,now+int(pending))){
            EffectArgs args(std::vector<int>{1-s,s,n+int(pending),list.amount(745)});
            auto fx=c.getPet(1-s).skills[0].clone_effect(2228,args);
            auto prior=std::exchange(c.ws.preemptive_right,PreemptiveRight::NONE);
            bool ok=fx.logic&&fx.logic(&c,args)==EffectResult::kOk;
            c.ws.preemptive_right=prior;
            if(!ok)throw std::runtime_error("live 2228");
        }
    }
    if(self.soulMark.id==2547&&list.known(4626)&&list.pet.contains("visible_buff_ids")){
        // 回执是上手两边红伤之和向下取半。奇偶不可逆，不补总伤。
        // 总伤不足 200 等价于半额不足 100。只覆盖本轮的两个消费者，下一轮仍用原生记录。
        remove_listener(4626,2547,EventType::EVENT_ATTACK_RESOLVED);
        remove_listener(4626,2547,EventType::EVENT_SKILL_USED);
        if(int n=list.left(4626);n && self.hp>0){
            constexpr int recordRound=2547104; // k449_bumie_2547
            const int begin=now+int(pending),value=list.amount(4626);
            if(gaia_pet_int(&c,s,recordRound)==begin+1)self.on_stage_storage.erase(recordRound);
            if(value<100)c.event_center_.register_watcher(EventType::EVENT_SKILL_USED,s,begin,n,false,
                [s,begin](BattleContext* b,const BattleEvent& ev){
                    if(ev.actor==s&&!ev.used_attribute&&b->roundCount==begin)b->ws.damage_add_pct[s]+=100;
                },WatcherScope::ON_STAGE,c.watcher_valid_id[s],2547,BattleCallbackCopy::Audited);
            c.event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED,s,begin,n,false,
                [s,begin,value](BattleContext* b,const BattleEvent& ev){
                    if(ev.actor==s&&b->roundCount==begin)
                        deal_pink_damage(b,1-s,value,DamageKind::PERCENT_VALUE,s);
                },WatcherScope::ON_STAGE,c.watcher_valid_id[s],2547,BattleCallbackCopy::Audited);
        }
    }
    if(self.soulMark.id==2547&&list.known(4625)&&list.pet.contains("visible_buff_ids")){
        constexpr int heal_until=990113018;
        if(int n=list.left(4625))self.on_stage_storage[heal_until]=now+int(pending)+n;
        else self.on_stage_storage.erase(heal_until);
    }
    for(auto [code,host,id,phase]:windows_table){
        if(host!=self.id)continue;
        if(id==1200){
            remove_listener(code,id,EventType::EVENT_TAKE_DAMAGE);
            remove_listener(code,id,EventType::EVENT_ATTACK_RESOLVED);
        }
        if(id==2576&&list.known(code)&&!list.left(code)&&list.pet.contains("visible_buff_ids"))
            c.plugin_storage.erase(1025761000+s);
        if(id==2039&&list.known(code)&&!list.left(code)&&list.pet.contains("visible_buff_ids")){
            // k492 的过期回调按登记句柄撤掉。原生重开窗也会自行撤销旧句柄。
            auto it=c.plugin_storage.find(1020390101+2*s);
            if(it!=c.plugin_storage.end()){
                c.event_center_.remove_watcher(any_int_or(it->second));
                c.plugin_storage.erase(it);
            }
        }
        if(id==1226&&list.known(code)&&!list.left(code)&&list.pet.contains("visible_buff_ids")){
            // j_hit_window.cpp 的截止轮。保留已安装的减伤回调，重施时由原生逻辑刷新。
            constexpr int end=990167200;
            if(self.on_stage_storage.contains(end))self.on_stage_storage[end]=now;
        }
        if(id==1886)remove_listener(code,id,EventType::EVENT_BREAK);
        if(id==1235)remove_listener(code,id,EventType::EVENT_HIT);
        if(id==1299)remove_listener(code,id,EventType::EVENT_TAKE_DAMAGE);
        if(id==2040)remove_listener(code,id,EventType::EVENT_SWAP);
        if(id==1311)remove_listener(code,id,EventType::EVENT_SKILL_USED);
        if(id==1300&&list.known(code)&&!list.left(code)&&list.pet.contains("visible_buff_ids")){
            // 1300 安装回调一次，清窗保留安装标志，避免重施叠加。
            auto it=self.on_stage_storage.find(1300000+s);
            if(it!=self.on_stage_storage.end())it->second=std::pair{now,now};
        }
        if(id==1818)remove_listener(code,id,EventType::EVENT_DAMAGE_IMMUNED);
        if(id==1984 && list.known(code)&&!list.left(code)&&list.pet.contains("visible_buff_ids")){
            constexpr int end=990000000+1984*100+22; // round_guard.h，保留安装标志
            if(self.on_stage_storage.contains(end))self.on_stage_storage[end]=now;
        }
        if(id==944)remove_listener(code,id,EventType::EVENT_SKILL_USED);
        if(id==1109)remove_listener(code,id,EventType::EVENT_STAT_BOOSTS_LOST);
        int n=list.left(code);
        if(!n)continue;
        const auto& tail=list.pet.at("buffs").at(std::to_string(code)).at(1);
        if(!tail.is_array()||tail.at(0)!=id)continue;
        // 玲的 57 与 1993 共窗，不能用这轮新选招替代原施放技能来查时点。
        if(code==12){
            for(State st:{State::BATTLE_FIRST_ATTACK_DAMAGE,State::BATTLE_SECOND_ATTACK_DAMAGE,
                          State::BATTLE_FIRST_AFTER_ACTION,State::BATTLE_SECOND_AFTER_ACTION})
                put(code,id,st,tail.at(1));
            continue;
        }
        if(code==68||code==50||code==267){put(code,id,phase,tail.at(1));continue;}
        // 1798 只有延时触发，没有施放时的即时结算。原生回调会再判出招类型和异常免疫。
        std::vector<int> v{s,1-s};
        if(id!=1798)v.push_back(n+int(pending));
        for(size_t j=1;j<tail.size();++j)v.push_back(tail.at(j));
        EffectArgs args(std::move(v));
        auto effect=self.skills[0].clone_effect(id,args);
        // 剩余量已经扣过后手顺延。补位后才推进回合，不能用上轮先手权再挪一次。
        auto old=std::exchange(c.ws.preemptive_right,PreemptiveRight::NONE);
        // 1695 施放时会立刻检查本轮是否已用技。选招校准不是用技，旧轮序号不可触发。
        auto prev=c.ws.skill_use_seq_round_start[s];
        c.ws.skill_use_seq_round_start[s]=c.skill_use_seq[s];
        // 1154 的首跳在施放时已经结算。用原生同轮防重标志只安装后续的命中前回调。
        auto& memory=self.on_stage_storage;
        // 1336 也会在施放时先打一次。登记时临时占用原生同轮标记，选招后再由出手门判定。
        const int once=id==1154?115400:id==1336?133600:0;
        auto saved=once?memory.extract(once):decltype(memory.extract(once)){};
        if(once)memory[once]=now;
        bool ok=effect.logic&&effect.logic(&c,args)==EffectResult::kOk;
        if(once){
            memory.erase(once);
            if(!saved.empty())memory.insert(std::move(saved));
        }
        c.ws.skill_use_seq_round_start[s]=prev;
        c.ws.preemptive_right=old;
        if(!ok)throw std::runtime_error("live window");
        if(id==1798){
            auto& effects=c.skills_effects.at(phase,s);
            auto it=std::ranges::find_if(effects,[id](auto& kv){return kv.second->getEffectId()==id;});
            if(it==effects.end())throw std::runtime_error("missing delayed curse");
            auto e=*it->second->getEffect();
            e.args.owned_int_args.at(4)=now+int(pending);
            auto node=std::make_unique<ContinuousEffect>(e,phase,s,n,now+int(pending));
            node->source_id_=id;
            c.register_skill_effect(phase,s,std::move(node));
        }
        if(id==1299 || id==1303 || id==1304 || id==924){
            // 1299 施放时给整窗，1304 从下轮算。回执已是待选技能时的余额。
            std::array<State,2> stages{State::BATTLE_FIRST_AFTER_ACTION,State::BATTLE_SECOND_AFTER_ACTION};
            if(id==1304)stages={State::BATTLE_FIRST_BEFORE_SKILL_HIT,State::BATTLE_SECOND_BEFORE_SKILL_HIT};
            if(id==1299){
                stages={State::BATTLE_ROUND_START,State::BATTLE_ROUND_END};
                auto& center=c.event_center_;
                auto it=std::ranges::find_if(center.watchers(),[s,id](const auto& kv){
                    auto& w=kv.second;
                    return w.owner==s&&w.scope_==WatcherScope::ON_STAGE&&w.source_effect_id==id&&w.type==EventType::EVENT_TAKE_DAMAGE;
                });
                if(it==center.watchers().end())throw std::runtime_error("missing damage watcher");
                auto w=it->second;
                center.remove_watcher(it->first);
                center.register_watcher(w.type,s,now+int(pending),n,w.once,w.fn,w.scope_,w.valid_id_,id,BattleCallbackCopy::Audited);
            }
            for(State st:stages){
                auto& effects=c.skills_effects.at(st,s);
                auto it=std::ranges::find_if(effects,[id](const auto& kv){
                    return kv.second->getEffectId()==id&&kv.second->scope_==stage&&kv.second->isRoundEffect();
                });
                if(it==effects.end())throw std::runtime_error("missing drain");
                auto effect=*it->second->getEffect();
                // 924 原生回调拒绝施放当轮吸取，快照中此轮已过。
                if(id==924)effect.args.owned_int_args.at(4)=now+int(pending)-1;
                effect.left_round=n;
                auto node=std::make_unique<ContinuousEffect>(std::move(effect),st,s,n,now+int(pending));
                node->source_id_=id;
                c.register_skill_effect(st,s,std::move(node));
            }
        }
    }
    if(self.soulMark.id==2377&&list.known(812)&&list.pet.contains("visible_buff_ids")){
        // 仅校准下一次衍化的次数。不能重新复原武道或重设轨迹。
        if(int n=list.left(812))gaia_pet_set(&c,s,kGaiaEvolveKey,n);
        else self.on_stage_storage.erase(kGaiaEvolveKey);
    }
    if(self.soulMark.id==1716&&list.left(3121)&&list.amount(3121)==self.soulMark.args.owned_int_args.at(1))
        self.on_stage_storage[1716]=now+int(pending); // 原生魂印读取，绝不再给优先级
    if(self.soulMark.id==2548&&list.known(592)&&list.pet.contains("visible_buff_ids")){
        // k466_cap_reflect_and_purge_amp.cpp 的剩余次数。重收到公开图标，由 1834 自己废弃前代。
        if(int n=list.left(592)){
            const auto& cap=list.pet.at("buffs").at("592").at(1);
            EffectArgs a(std::vector<int>{s,1-s,n,cap.at(1),cap.at(2)});
            auto ticket=self.skills[0].clone_effect(1834,a);
            if(!ticket.logic||ticket.logic(&c,a)!=EffectResult::kOk)throw std::runtime_error("cap reflect");
        }else{
            const int remaining=1018340000+16*s;
            if(c.plugin_storage.contains(remaining))c.plugin_storage[remaining]=0;
        }
    }
    if(self.soulMark.id==2533&&list.pet.contains("visible_buff_ids")){
        if(int n=list.left(884)){
            const auto& a=list.pet.at("buffs").at("884").at(1);
            // 击败已经发生。只接管下一次轮首回复，后续粉伤基于实际回量。
            Effect e(2528,0,s,n,EffectArgs(std::vector<int>{s,1-s,a.at(1),a.at(2)}),
                [](BattleContext* b,const EffectArgs& p){
                    const auto* x=p.int_args;
                    auto& pet=b->getPet(x[0]);
                    int before=pet.hp;
                    core_api().heal_amount(b,x[0],pet.numericalBase[NumericalPropertyIndex::HP]/x[2]);
                    pet.on_stage_storage[252801]=(pet.hp-before)*x[3]/100;
                    return EffectResult::kOk;
                });
            auto node=std::make_unique<ContinuousEffect>(e,start,s,n,now+int(pending));
            node->source_id_=2528;
            c.register_skill_effect(start,s,std::move(node));
        }
    }
    if((self.id==4706||self.id==4995)&&list.known(803)&&list.pet.contains("visible_buff_ids")){
        // 与 add_shared_2271 的异常监听分开，必暴只在下一次攻击命中前扣一次。
        remove_listener(803,2271,EventType::EVENT_BEFORE_SKILL_HIT);
        self.on_stage_storage.erase(227100);
        if(int n=list.left(803)){
            self.on_stage_storage[227100]=n;
            c.event_center_.register_watcher(EventType::EVENT_BEFORE_SKILL_HIT,s,now,0,false,
                [s](BattleContext* b,const BattleEvent& ev){
                    int k=b->roundChoice[s][1];
                    if(ev.actor!=s||b->roundChoice[s][0]!=1||k<0||k>=5||b->getPet(s).skills[k].type==SkillType::Attribute)return;
                    auto& state=b->getPet(s).on_stage_storage;
                    auto it=state.find(227100);
                    if(it==state.end()||any_int_or(it->second)<=0)return;
                    b->ws.must_crit[s]=true;
                    it->second=any_int_or(it->second)-1;
                },WatcherScope::ON_STAGE,c.watcher_valid_id[s],2271,BattleCallbackCopy::Audited);
        }
    }
    if(self.soulMark.id==2533&&list.known(890)&&list.pet.contains("visible_buff_ids")){
        if(list.left(890))self.on_stage_storage[252801]=list.amount(890);
        else self.on_stage_storage.erase(252801);
    }
    if(self.id==3788&&list.known(410)&&list.pet.contains("visible_buff_ids")){
        // heal_drain.cpp 的 1256 已经判定低伤和异常，不能重新施加焚烬。
        constexpr int key=990000000+1256*100+7;
        using Pair=std::pair<int,int>;
        auto& data=self.on_stage_storage;
        if(int n=list.left(410)){
            if(data.insert_or_assign(key,Pair{n,list.amount(410)}).second)
                c.register_damage_effect(DamagePhase::AMP_EXTRA,s,DamageEffectCategory::AMP,
                    [](BattleContext* b,int side){
                        auto& hit=b->resolvedDamage;
                        if(hit.attackerId!=side||!hit.isRed||hit.isDirect)return;
                        auto& m=b->getPet(side).on_stage_storage;
                        auto it=m.find(int(key));
                        if(it==m.end())return;
                        auto& v=std::any_cast<Pair&>(it->second);
                        if(v.first>0){--v.first;hit.final=hit.final*(100+v.second)/100;}
                    },stage,BattleCallbackCopy::Audited);
        }else if(data.contains(key))std::any_cast<Pair&>(data.at(key)).first=0;
    }
    if(self.id==4361&&list.known(538)&&list.pet.contains("visible_buff_ids")){
        // k461 的同一在场版本只接一次减伤。保留对手再次使用属性招的原生监听。
        int slot=1016450000+16*s;
        if(int n=list.left(538)){
            c.plugin_storage[slot]=n;c.plugin_storage[slot+4]=list.amount(538);
            if(!c.plugin_storage.contains(slot+1)||any_int_or(c.plugin_storage.at(slot+1))!=c.pipeline_valid_id[s]){
                c.plugin_storage[slot+1]=c.pipeline_valid_id[s];
                c.register_damage_effect(DamagePhase::REDUCE_PCT,s,DamageEffectCategory::MITIGATE,
                    [slot](BattleContext* b,int side){
                        auto& hit=b->resolvedDamage;
                        if(hit.defenderId!=side||!hit.isRed||hit.final<=0)return;
                        auto& left=b->plugin_storage.at(slot);
                        if(int n=any_int_or(left);n>0){
                            left=n-1;hit.reduce_general(any_int_or(b->plugin_storage.at(slot+4)));
                        }
                    },stage,BattleCallbackCopy::Audited);
            }
        }else if(c.plugin_storage.contains(slot))c.plugin_storage[slot]=0;
    }
    if(self.id==4697&&list.known(791)&&list.pet.contains("visible_buff_ids")){
        // 重生已武装。按 add02_wing.cpp 恢复死亡拦截器，不再次判先手。
        if(int n=list.left(791)){
            self.on_stage_storage[224300]=n;
            if(!std::ranges::any_of(c.death_interceptors,[s](const DeathInterceptor& a){
                return a.source_effect_id==2243&&a.owner==s;
            })){
                DeathInterceptor revive;revive.source_effect_id=2243;revive.owner=s;revive.sees_hp_consume=true;
                revive.fn=[s](BattleContext* b,int side,int slot,int,DefeatCause){
                    if(side!=s||slot!=b->on_stage[s])return false;
                    auto& p=b->getPet(s);
                    if(!p.on_stage_storage.erase(224300))return false;
                    p.hp=resolve_pet_max_hp(p);
                    for(int k=0;k<int(p.skills.size());++k)core_api().pp_restore_slot(b,side,slot,k);
                    return true;
                };
                core_api().register_death_interceptor(&c,std::move(revive));
            }
        }else self.on_stage_storage.erase(224300);
    }
    if(self.id==4125&&list.known(357)&&list.pet.contains("visible_buff_ids")){
        if(int n=list.left(357)){
            EffectArgs a(std::vector<int>{s,1-s,n,list.amount(357)});
            auto e=self.skills[0].clone_effect(1121,a);
            if(!e.logic||e.logic(&c,a)!=EffectResult::kOk)throw std::runtime_error("live pink reduction");
        }else{
            // counted_damage::key(1121)。消耗旧次数但不重复安装在场回调。
            constexpr int key=990000000+1121*100+7;
            auto it=self.on_stage_storage.find(key);
            if(it!=self.on_stage_storage.end())std::any_cast<std::pair<int,int>&>(it->second).first=0;
        }
    }
    if(list.left(123))put(123,584,right,list.amount(123));
    put(170,694,right,9);
    put(208,776,start,100);
    if(c.getPet(s).id==3788)put(108,789,start,100);
    else if(list.left(108)&&list.amount(108)==1044)put(108,1044,start,100);
    put(13,58,start,0);
    if(int n=list.left(820))foe_bound::seal(&c,1-s,2320,Kind::SEAL_ATTACK,n,false,now);
    if(int n=list.left(784))foe_bound::seal(&c,1-s,1165,Kind::SEAL_ATTRIBUTE_HIT,n,true,now);
}

inline void correct(Game& game,const json& state,bool pending){
    auto& c=const_cast<BattleContext&>(game.ctx());
    auto& rules=c.rule_center_;
    const int now=c.roundCount;
    for(int s:{0,1}){
        List list{state.at(s?"enemy":"player")};
        if(list.pet.contains("public_drones")){
            const int n=list.pet.at("public_drones");
            for(auto& host:c.seerRobot[s].elfPets){
                if(host.id!=4258||host.soulMark.id!=2545)continue;
                auto& slot=host.soulmark_storage;
                if(&host!=&c.getPet(s)||!host.hp){
                    // 本体倒下后只剩队伍援护，不能给接替者加面板。
                    if(!host.hp)slot[2545001]=n;
                }else if(auto it=slot.find(4258001);it!=slot.end()){
                    // 同 add06_4258.cpp 的 adjust。hp 和上限已由真包给出，
                    // 五维只补上一次已加架数到公开架数的差，不重置补架冷却。
                    auto& d=std::any_cast<ring4258::Drone&>(it->second);
                    for(int j=0;j<5;++j){
                        const int delta=8*(n-d.added);
                        host.numericalBase.arr[j]+=delta;
                        host.numericalProperties.arr[j]+=delta;
                    }
                    d.count=d.added=n;
                }
            }
        }
        if(!list.pet.contains("buffs"))continue;
        auto& entries=rules.*reach(visible::RuleList{});
        // 只在收到完整的银翼骑士实况后给小窗装攻击时点。与 suit.h 一样按套装和
        // 节点覆盖，双方独立，不给训练套装表添加槽位，也不重发永久面板。
        if(list.pet.at("buffs").contains("2286")){
            const auto& data=list.pet.at("buffs").at("2286").at(1);
            const int suit=data.at(0);
            int slot=0;
            for(State st:{State::BATTLE_FIRST_ATTACK_DAMAGE,State::BATTLE_SECOND_ATTACK_DAMAGE}){
                Effect fx(suit*100+slot++,0,s,-1,EffectArgs(std::vector<int>{s,data.at(1),data.at(2)}),
                    [](BattleContext* b,const EffectArgs& a){
                        const auto* v=a.int_args;
                        b->ws.damage_add_pct[v[0]]+=v[1];
                        if(b->currentState==State::BATTLE_FIRST_ATTACK_DAMAGE)b->ws.damage_add_pct[v[0]]+=v[2];
                        return EffectResult::kOk;
                    });
                auto node=std::make_unique<ContinuousEffect>(fx,st,s,-1,now);
                node->scope_=EffectScope::TEAM;
                node->source_id_=suit;
                c.register_suit_effect(st,s,std::move(node));
            }
        }
        // 788 在攻击者一侧显示，1786 由防御者持有。只校准这一来源的次数。
        if(list.pet.contains("visible_buff_ids")&&list.known(788)){
            if(int n=list.left(788)){
                rules.grant_hit_invalid(1-s,-1,list.amount(788),int(HitInvalidMode::kEffectsOnly),
                                        n,false,EffectScope::TEAM);
            }else std::erase_if(entries,[&](const RuleTicket& t){
                return t.category==Cat::HIT_INVALID_ATTACK&&t.target==1-s&&
                       t.source_effect_id==1786&&t.scope==EffectScope::TEAM;
            });
        }
        // 651315610 首次免攻在命中前已消耗。常驻图标在场且次数图标确已消失才撤。
        // 开局 2000 阶段先于首发魂印，尚没有可核销的回执。
        const bool spent = now>0 && c.getPet(s).soulMark.id==1133 && list.pet.at("buffs").contains("2966")
                           && list.known(2965) && !list.left(2965);
        std::erase_if(entries,[&](const RuleTicket& t){
            if(t.category==Cat::IMMUNE&&t.target==s&&list.pet.contains("visible_buff_ids")){
                for(auto [code,source]:{std::pair{224,802},{586,1818},{290,972},{889,2527}})
                    if(source==t.source_effect_id&&list.known(code)&&!list.left(code)&&
                       t.subtype==int(code==224?ImmunityType::ANOMALY:code==290?ImmunityType::DAMAGE:ImmunityType::PINK_DAMAGE))
                        return true;
            }
            if(spent && t.category==Cat::SEAL && t.scope==stage && t.source_effect_id==1133 &&
               t.source_owner==s && t.target==1-s && t.subtype==int(Kind::SEAL_ATTACK))return true;
            if(t.category==Cat::SEAL && t.scope==EffectScope::TEAM && t.target==s){
                if(t.source_effect_id==1165&&t.subtype==int(Kind::SEAL_ATTRIBUTE_HIT))return list.known(784);
                if(t.source_effect_id==2320&&t.subtype==int(Kind::SEAL_ATTACK))return list.known(820);
            }
            // 2527 也有同号的其他词条。只同步天堂极龙兽实际施加的在场封技。
            if(t.category==Cat::SEAL && t.scope==stage && t.source_effect_id==2527 &&
               t.target==s && t.source_owner==1-s && c.getPet(1-s).soulMark.id==2527){
                if(t.subtype==int(Kind::SEAL_ATTRIBUTE))return list.known(4585);
                if(t.subtype==int(Kind::SEAL_ATTACK))return list.known(4586);
            }
            int i=icon(t);
            return i&&list.known(i)&&(i==829?t.target:t.source_owner)==s;
        });
        rules.cleanup(now);
        windows(c,s,list,pending);
        if(c.getPet(s).id==3941&&list.known(183)&&list.pet.contains("visible_buff_ids")){
            // #183 在施放者显示，723 挂到对手先制桶。
            auto st=State::BATTLE_FIRST_MOVE_RIGHT;
            for(auto& [key,e]:c.skills_effects.at(st,1-s))
                if(e->getEffectId()==723&&e->isRoundEffect()&&e->scope_==stage)e->force_expire(now);
            c.skills_effects.cleanup(now,c.round_effect_valid_id);
            if(int n=list.left(183)){
                Effect e(723,0,1-s,n,EffectArgs(std::vector<int>{1-s,183,list.amount(183)}),tick);
                auto node=std::make_unique<ContinuousEffect>(e,st,1-s,n,now+int(pending));
                node->source_id_=723;
                c.register_skill_effect(st,1-s,std::move(node));
            }
        }
        // SEAL 按挂载方、来源、种类覆盖。只改收到的那一份，次数盔不靠当前回合续杯。
        for(int code:{900,899,2965,4639}){
            const int n=list.left(code);
            if(!n)continue;
            const int source=code==899&&list.pet.at("buffs").at("899").at(1).is_null()
                             ?2583:list.amount(code);
            const bool once=code==2965||code==4639;
            rules.grant_seal(s,c.on_stage[s],source,1-s,
                code==899?Kind::SEAL_ATTRIBUTE:Kind::SEAL_ATTACK,
                once?n:0,once?0:n,code!=2965,stage,nullptr,
                c.round_effect_valid_id[s],false,now+int(pending&&!once));
        }
        // 事象观测下一轮先制，复用魂印消费的同一个槽，原生已挂时不会再加一档。
        if(c.getPet(s).soulMark.id==2520 && list.known(4576) && list.pet.contains("visible_buff_ids")){
            auto& store=c.plugin_storage;
            const int key=992520800+s;
            if(list.left(4576))store[key]=now+int(pending);
            else store.erase(key);
        }
        const int begin=now+int(pending);
        // 死后停留的崩坏图标只复核原宿主，不能封住替补。已存在的两种原生票保留原时点。
        if(int n=list.left(4613);n&&c.getPet(s).hp>0&&c.getPet(1-s).soulMark.id==2545&&
           !std::ranges::any_of(entries,[s](const RuleTicket& t){
               return t.category==Cat::SEAL&&t.target==s&&t.source_owner==1-s&&
                      (t.source_effect_id==557||t.source_effect_id==2545)&&t.subtype==int(Kind::SEAL_ATTACK);
           }))foe_bound::seal(&c,1-s,557,Kind::SEAL_ATTACK,n,false,begin);
        if(int n=list.left(482)){
            // add02_skill_heal 的受方载体，分母与封疗同寿；施放方退场不清。
            c.getPet(s).on_stage_storage[1449]=list.amount(482);
            int h=rules.grant_carrier(s,1449,n,begin,stage,c.round_effect_valid_id[s]);
            auto st=State::BATTLE_ROUND_COMPLETION;
            Effect end(1449,0,s,0,EffectArgs(std::vector<int>{h,begin+n-1}),
                [](BattleContext* b,const EffectArgs& a){
                    if(b->roundCount==a.int_args[1])b->rule_center_.revoke(a.int_args[0]);
                    return EffectResult::kOk;
                });
            auto e=std::make_unique<ContinuousEffect>(end,st,s,1,begin+n-1);
            e->source_id_=1449;c.register_skill_effect(st,s,std::move(e));
        }
        if(int n=list.left(317))rules.grant_immune(s,int(ImmunityType::DAMAGE),coverage_all(),0,
            n,begin,0,false,stage,-1,0,list.amount(317));
        for(int code:{648,4597})if(int n=list.left(code)){
            int owner=code==648?s:1-s;
            rules.grant_seal(owner,c.on_stage[owner],list.amount(code),1-owner,
                code==648?Kind::SEAL_ATTACK:Kind::SEAL_ALL,0,n,code==648,stage,nullptr,
                c.round_effect_valid_id[owner],false,begin);
        }
        if(list.pet.contains("visible_buff_ids")){
            if(c.getPet(s).soulMark.id==1011&&list.known(2797)){
                std::erase_if(entries,[s](const RuleTicket& t){
                    return t.source_owner==s&&t.target==1-s&&t.source_effect_id==1011&&
                        t.category==Cat::SEAL&&t.subtype==int(Kind::SEAL_ATTRIBUTE);
                });
                if(int n=list.left(2797))rules.grant_seal(s,-1,1011,1-s,Kind::SEAL_ATTRIBUTE,n,0,true,
                    stage,nullptr,c.round_effect_valid_id[s],false,begin);
            }
            // 35788 的虚弱票跟当前受方。受方阵亡或离场后不得传给下一只。
            if(list.known(352)&&(!list.left(352)||list.pet.at("buffs").at("352").at(1)==1110)){
                std::erase_if(entries,[s](const RuleTicket& t){
                    return t.target==s&&t.source_effect_id==1110&&t.category==Cat::SEAL&&t.subtype==int(Kind::SEAL_ATTRIBUTE);
                });
                if(list.left(352)&&list.pet.at("hp")>0)
                    rules.grant_seal(s,c.on_stage[s],1110,s,Kind::SEAL_ATTRIBUTE,list.left(352),0,false,
                        stage,nullptr,c.round_effect_valid_id[s],false,begin);
            }
        }
        // 按实际施放者恢复同一张封技票。253 的持有者换下清，受方补位不清。
        if(list.pet.contains("visible_buff_ids")){
            if(c.getPet(s).id==4915&&list.known(253)){
                std::erase_if(entries,[s](const RuleTicket& t){
                    return t.category==Cat::SEAL&&t.source_owner==s&&t.target==1-s&&
                           t.source_effect_id==1876&&t.subtype==int(Kind::SEAL_ALL);
                });
                if(int n=list.left(253))rules.grant_seal(s,c.on_stage[s],1876,1-s,Kind::SEAL_ALL,n,0,false,
                    stage,nullptr,c.round_effect_valid_id[s],false,begin);
            }
            if(list.known(698)&&(list.left(698)||list.pet.contains("spent_immunity")&&
               std::find(list.pet.at("spent_immunity").begin(),list.pet.at("spent_immunity").end(),698)!=list.pet.at("spent_immunity").end())){
                std::erase_if(entries,[s](const RuleTicket& t){
                    return t.category==Cat::IMMUNE&&t.target==s&&t.scope==EffectScope::TEAM&&
                           t.source_effect_id==2087&&t.subtype==int(ImmunityType::ANOMALY);
                });
                if(int n=list.left(698))c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,0,
                    2087,false,EffectScope::TEAM,n,2087);
            }
        }
        if(c.getPet(s).id==4706&&list.known(757)&&list.pet.contains("visible_buff_ids")&&
           (list.left(757)||list.pet.contains("spent_immunity")&&
            std::find(list.pet.at("spent_immunity").begin(),list.pet.at("spent_immunity").end(),757)!=list.pet.at("spent_immunity").end())){
            std::erase_if(entries,[s](const RuleTicket& t){
                return t.category==Cat::IMMUNE&&t.target==s&&t.scope==stage&&
                       t.source_effect_id==2238&&t.subtype==int(ImmunityType::ANOMALY);
            });
            if(int n=list.left(757))c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,0,0,false,stage,n,2238);
        }
        if(int n=list.left(889))c.grant_immunity(s,ImmunityType::PINK_DAMAGE,coverage_all(),0,n+int(pending),
                                                0,false,EffectScope::TEAM,0,list.amount(889));
        if(int n=list.left(290))c.grant_immunity(s,ImmunityType::DAMAGE,coverage_all(),0,0,
                                                list.amount(290),false,stage,n,list.amount(290));
        for(int code:{789,781})if(int n=list.left(code)){
            if(!list.pet.at("buffs").at(std::to_string(code)).at(1).is_number_integer())continue;
            int id=list.amount(code);
            foe_bound::seal(&c,1-s,id,Kind::SEAL_ATTRIBUTE_HIT,n,code==781,begin);
            if(code==781)for(State st:{State::BATTLE_FIRST_BEFORE_SKILL_HIT,State::BATTLE_SECOND_BEFORE_SKILL_HIT}){
                foe_bound::round(&c,1-s,st,id,n,begin,{1-s,begin},
                    [](BattleContext* b,const EffectArgs& a){
                        if(b->roundCount>=a.int_args[1])
                            b->rule_center_.grant_hit_invalid(a.int_args[0],-1,2145,int(HitInvalidMode::kEffectsOnly),
                                                             0,false,EffectScope::TEAM,0,1,b->roundCount);
                        return EffectResult::kOk;
                    });
            }
        }
        if(c.getPet(s).id==4971&&list.pet.contains("visible_buff_ids")&&list.known(913)){
            auto& m=c.getPet(s).on_stage_storage;
            if(list.left(913)){
                m[262801]=list.amount(913);
                if(m.emplace(262802,true).second){
                    c.register_damage_effect(DamagePhase::REDUCE_PCT,s,DamageEffectCategory::MITIGATE,
                        [](BattleContext* b,int side){
                            auto& d=b->resolvedDamage;
                            if(d.defenderId!=side||!d.isRed||d.isDirect||d.final<=0)return;
                            auto& state=b->getPet(side).on_stage_storage;
                            if(auto it=state.find(262801);it!=state.end()){
                                d.reduce_general(std::any_cast<int>(it->second));
                                state.erase(it);
                            }
                        },stage,BattleCallbackCopy::Audited);
                }
            }else m.erase(262801);
        }
        // 绑受方的 2616 用现成的双层窗口，其余按插件自身授予方覆盖。
        for(int code:{332,649,867,908,4649,4650}){
            const int n=list.left(code);
            if(!n)continue;
            const auto& ref=list.pet.at("buffs").at(std::to_string(code)).at(1);
            if(ref.is_null())continue; // 已有 4865 的 332 走旧路径。
            const int source=ref;
            const int target=(code==332)?1-s:s;
            // 受限者实际持有 2577 的图标，换下时不能把封属和 2626 改系传给替补。
            const int owner=source==2577?target:1-target;
            if(source==2577)std::erase_if(entries,[&](const RuleTicket& t){
                return t.category==Cat::SEAL&&t.source_effect_id==source&&t.target==target&&
                       t.subtype==int(code==4649?Kind::SEAL_ATTACK:Kind::SEAL_ATTRIBUTE);
            });
            const auto kind=code==332||code==4649?Kind::SEAL_ATTACK:Kind::SEAL_ATTRIBUTE;
            if(source==2097 && c.getPet(owner).id!=4586){
                std::erase_if(entries,[&](const RuleTicket& t){
                    return t.category==Cat::SEAL&&t.target==target&&t.source_effect_id==source&&t.subtype==int(kind);
                });
                foe_bound::seal(&c,owner,source,kind,n,true,begin);
                continue;
            }
            if(source==2616){
                foe_bound::seal(&c,owner,source,kind,n,true,now+int(pending));
                continue;
            }
            rules.grant_seal(owner,c.on_stage[owner],source,target,kind,0,n,
                             code!=332&&source!=2577,stage,nullptr,
                             c.round_effect_valid_id[owner],false,now+int(pending));
        }
        if(int n=list.left(828))rules.grant_switch_lock(1-s,list.amount(828),s,n,now+int(pending),stage,c.round_effect_valid_id[s]);
        if(int n=list.left(560))c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,0,0,false,stage,n,list.amount(560));
        if(int n=list.left(4564)){
            const int slot=c.on_stage[s];
            c.grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),0,0,92204,false,EffectScope::TEAM,
                n,list.amount(4564),ImmunityTier::Modern,[s,slot](const BattleContext* b,int){return b->on_stage[s]==slot;});
        }
        // 只接收同一轮、同寿的两个公开图标，不回填出战历史。
        if(c.getPet(s).soulMark.id==2509 && list.known(published_book::attack) && list.known(published_book::cap)){
            auto& slots=c.getPet(s).on_stage_storage;
            const int n=list.left(published_book::attack);
            if(n>0 && n==list.left(published_book::cap))
                slots[published_book::attack]=now+n;
            else if(!n)slots.erase(published_book::attack);
        }
        // 2107 双盾解放。实战倒下但模拟未倒时，死亡事件漏掉三项队伍效果。
        // 三个公开图标齐全同寿且原生封疗票不存在时补一次，避免重复增伤。
        if(int n=list.left(4605); n && n==list.left(4604) && n==list.left(4058) &&
           !std::ranges::any_of(entries,[&](const RuleTicket& t){
               return t.category==Cat::IMMUNE && t.subtype==int(ImmunityType::HEAL_BLOCK)
                   && t.target==1-s && t.source_effect_id==2107;
           })){
            c.grant_immunity(1-s,ImmunityType::HEAL_BLOCK,coverage_all(),0,n,0,true,
                             EffectScope::TEAM,0,2107);
            c.register_damage_effect(DamagePhase::AMP,s,DamageEffectCategory::AMP,
                [end=now+n](BattleContext* b,int owner){
                    auto& d=b->resolvedDamage;
                    if(b->roundCount<end && d.attackerId==owner && d.isRed){
                        d.addPct+=100;d.final*=2;
                    }
                },EffectScope::TEAM,BattleCallbackCopy::Audited);
            c.register_pink_damage_effect(PinkDamagePhase::AMP,s,
                [end=now+n](BattleContext* b,int owner){
                    auto& d=b->resolvedPink;
                    if(b->roundCount<end && d.actor==owner && d.target!=owner)
                        d.final=d.final*150/100;
                },EffectScope::TEAM,BattleCallbackCopy::Audited);
        }
        if(int n=list.left(614))rules.grant_reflect_counts(s,c.on_stage[s],1935,n,stage);
        if(c.getPet(s).soulMark.id==2510){
            for(auto [code,key]:{std::pair{4547,992510010},{4548,992510020}})
                if(list.known(code)){
                    if(list.left(code))c.plugin_storage[key+s]=now;
                    else c.plugin_storage.erase(key+s);
                }
        }
        if(c.getPet(s).soulMark.id==2220 && list.known(4210)){
            auto& m=c.getPet(s).on_stage_storage;
            if(int n=list.left(4210))m[2220]=now+n;
            else m.erase(2220);
        }
        const int epoch=c.round_effect_valid_id[s];
        for(auto [i,id]:{std::pair{85,478},{582,1128},{800,2269},{813,2301},{822,2334}}){
            int n=list.left(i);
            if(!n)continue;
            bool counted=i==582||i==800;
            if(i==85 && game.last[s]>0){
                for(const auto& h:c.getPet(s).skills)if(h.id==game.last[s])
                    for(const auto& r:h.rawEffectRecords)if(r.effect_id==872)id=872;
            }
            rules.grant_seal(s,c.on_stage[s],id,1-s,i==85?Kind::SEAL_ATTRIBUTE:Kind::SEAL_ATTACK,
                             counted?n:0,counted?0:n,i!=582,stage,nullptr,epoch,false,now);
        }
        if(int n=list.left(743))
            rules.grant_seal(s,-1,2226,1-s,Kind::SEAL_ATTACK,n,0,true,stage,nullptr,epoch);
        for(auto [code,kind]:{std::pair{4585,Kind::SEAL_ATTRIBUTE},{4586,Kind::SEAL_ATTACK}})
            if(int n=list.left(code))
                rules.grant_seal(1-s,c.on_stage[1-s],2527,s,kind,0,n,true,stage,nullptr,
                                 c.round_effect_valid_id[1-s],false,now);
        // 王·圣语空心的 #860 属于受限方场地，换入后仍有效。
        // 只用实报剩余轮数重设 2426 的两项限制。小窗没算出上轮击败时也能补回。
        if(int n=list.left(860)){
            const int begin=now+int(pending);
            rules.grant_attack_nullify(s,2426,s,n,begin,EffectScope::TEAM);
            rules.grant_attach_ban(s,2426,s,RuleCenter::kAttachBanAnomaly,
                                   coverage_all(),n,begin,EffectScope::TEAM);
        }
        if(int n=list.left(570))rules.grant_attack_nullify(s,1776,s,n,now,stage,epoch);
        if(int n=list.left(829)){
            if(list.pet.at("buffs").at("829").at(1).is_null())rules.grant_switch_lock(1-s,1478,s,n,now,stage,epoch);
            else rules.grant_switch_lock(s,list.amount(829),s,n,now+int(pending));
        }
        for(auto [i,id]:{std::pair{163,679},{810,2291}})
            if(int n=list.left(i))rules.grant_carrier(s,id,n,now+int(pending),stage,epoch);
        for(auto [i,id]:{std::pair{5,47},{6,48},{58,191},{218,794},{347,1440},{398,1258}}){
            int n=list.left(i);
            if(!n)continue;
            bool counted=i==347||i==398;
            auto type=i==5?ImmunityType::STAT_DROP:i==218?ImmunityType::DAMAGE:ImmunityType::ANOMALY;
            std::function<bool(const BattleContext*,int)> valid;
            if(!counted&&i!=218)valid=[s,epoch](const BattleContext* b,int){return b->round_effect_valid_id[s]==epoch;};
            c.grant_immunity(s,type,coverage_all(),0,counted?0:n,0,false,stage,counted?n:0,id,
                i==6?ImmunityTier::Ancient:ImmunityTier::Modern,valid);
            if(i==58)rules.grant_reflect(s,-1,id,s,n,stage,epoch,now);
        }
        if(list.known(491)){
            auto& store=c.getPet(s).on_stage_storage;
            if(list.left(491)||store.contains(1475)){
            auto& token=store[1475];
            int gen=(std::any_cast<int>(&token)?std::any_cast<int>(token):0)+1;
            token=gen;
            if(int n=list.left(491)){
                int pct=std::min(100,list.amount(491));
                c.register_pink_damage_effect(PinkDamagePhase::REDUCE_EXTRA,s,
                    [s,epoch,now,n,pct,gen](BattleContext* b,int side){
                        if(s!=side||b->roundCount>=now+n||b->round_effect_valid_id[s]!=epoch||
                           b->resolvedPink.target!=s||b->resolvedPink.final<=0)return;
                        if(visible::number(b->getPet(s).on_stage_storage,1475)==gen)
                            b->resolvedPink.final=b->resolvedPink.final*(100-pct)/100;
                    },stage,BattleCallbackCopy::Audited);
            }
            }
        }
        // 1164 的封属和必暴在插件中是跨回合标记，不能当成自身的技能封禁。
        if(c.getPet(s).id==3577){
            auto& m=c.plugin_storage;
            int key=990116421+s*2+(now&1);
            if(list.known(3004)){
                m.erase(key);m.erase(key+10);
                if(list.left(3004)&&c.getPet(1-s).hp>0){
                    m[key]=now;m[key+10]=c.on_stage[1-s];
                }
            }
            if(list.known(3005)){
                m.erase(990116407+s);
                if(list.left(3005))m[990116407+s]=now;
            }
        }
    }
    // 827 随施放者，829 随受术者。两边同时出现只需要一条限制。
    for(int s:{0,1}){
        List src{state.at(s?"enemy":"player")},dst{state.at(s?"player":"enemy")};
        if(int n=src.left(827);n&&!dst.left(829))
            rules.grant_switch_lock(s,1994,1-s,n,now,stage,c.round_effect_valid_id[1-s]);
    }
}

// 训练观察器会把未目击施放的部分条目折叠到施放方私有行，或略过挂在
// 受方的窗口。2595 已公开这些状态，只补对应行，不揭示其余私有信息。
inline void publish(Game& g,const json& buffs){
    auto& o=g.observer;
    auto add=[&](visible::Row row){
        int id=row[2];
        if(!g.cat.tables.has(id))return;
        auto same=[&](const visible::Row& old){
            return old[0]==row[0]&&old[1]==row[1]&&old[2]==id&&old[3]==row[3]&&
                   old[7]==row[7]&&old[12]==0;
        };
        if(!std::ranges::any_of(o.common,same)&&!std::ranges::any_of(o.private_rows[0],same))
            o.common.push_back(row);
    };
    for(int s:{0,1}){
        const auto& b=buffs.at(s);
        for(auto [code,id]:{std::pair{820,2320},{784,1165},{163,679},{482,1449},{810,2291},{491,1475}}){
            auto key=std::to_string(code);
            if(!b.contains(key))continue;
            int phase=int(code==820?State::BATTLE_FIRST_BEFORE_SKILL_HIT:State::BATTLE_ROUND_START);
            add(visible::make(visible::Window,s,id,b.at(key).at(0),0,phase));
        }
        // 2595 是选招时的公开信息。不能把补位时迟到的一整帧再当成技能执行一次。
        // 只校准这一帧给模型的行，不改训练词表，不发事件。后续结算仍由原生技能消费。
        auto expose=[&](visible::Row row){
            if(!g.cat.tables.has(row[2]))return;
            auto same=[&](const visible::Row& old){
                if(old[0]!=row[0]||old[1]!=row[1]||old[2]!=row[2]||old[3]!=row[3]||
                   old[7]!=row[7]||old[12])return false;
                return old[6]==row[6]||(!old[6]&&row[0]==visible::Charges);
            };
            for(auto* list:{&o.common,&o.private_rows[0]}){
                auto hit=std::ranges::find_if(*list,same);
                if(hit!=list->end()){
                    (*hit)[4]=row[4];(*hit)[5]=row[5];
                    return;
                }
            }
            o.common.push_back(row);
        };
        for(auto [code,id]:{std::pair{9,54},{68,950},{71,433},{74,440},{76,448},{104,532},{127,597},
             {154,663},{180,717},{201,762},{269,922},{308,1023},{333,1065},{340,1077},{342,1549},
             {353,1111},{369,1162},{379,1188},{390,1207},{404,1235},{419,1269},{433,1303},{434,1304},
             {440,1322},{489,1469},{539,1647},{542,1674},{546,1693},{575,1784},{643,2067},{646,2093},
             {650,2098},{651,2099},{712,1165},{749,738},{756,2238},{781,2145},{782,1077},{802,2271},
             {819,2320},{847,2403},{848,1655},{860,2426},{874,2459},{907,2615},{2809,1328},{3020,1171},
             {3121,2004},{3122,1315},{3203,1328},{3933,2004},{4058,2107},{4298,2268},{4508,2471},
             {4510,2471},{4513,2471},{4554,2509},{4604,2107},{4605,2107},{4630,2552}}){
            auto it=b.find(std::to_string(code));
            if(it==b.end())continue;
            if(code==3121&&g.ctx().seerRobot[s].elfPets[g.ctx().on_stage[s]].id==4126)id=1716;
            if(code==404&&g.ctx().seerRobot[s].elfPets[g.ctx().on_stage[s]].id==4354)continue;
            if((code==390&&it->at(1).is_number_integer())||
               ((code==68||code==269||code==542||code==433||code==434)&&it->at(1).is_array()))continue;
            int n=it->at(0),v=0;
            if(!n)continue;
            // 712 的图标跟被监视方。复用原生 MOVE_RIGHT 行，和 784 封属分开。
            if(code==712){
                expose(visible::make(visible::Window,s,id,n,0,int(State::BATTLE_FIRST_MOVE_RIGHT)));
                continue;
            }
            int owner=(code==749||code==390||code==9||code==74)?1-s:s;
            State phase=State::BATTLE_ROUND_START;
            switch(code){
                case 342:case 390:case 4508:case 4513:case 3121:case 4298:case 650:case 4630:
                    phase=State::BATTLE_FIRST_MOVE_RIGHT;break;
                case 104:case 127:case 180:case 333:case 369:case 433:case 539:case 542:
                case 546:case 646:case 651:case 819:phase=State::BATTLE_FIRST_AFTER_ACTION;break;
                case 419:case 434:phase=State::BATTLE_FIRST_BEFORE_SKILL_HIT;break;
                case 201:phase=State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS;break;
                case 269:case 848:phase=State::BATTLE_OLD_ROUND_END_2;break;
                case 340:phase=State::BATTLE_ROUND_END;break;
            }
            auto& tail=it->at(1);
            if(tail.is_number_integer())v=tail.get<int>();
            else if(tail.is_array()&&!tail.empty()&&code!=819&&code!=71&&code!=76)v=tail.at(0);
            if(code==4554)for(int k:{4554,4549,4550,4551,4552,4553})v+=b.contains(std::to_string(k));
            if(code==4508||code==4513){
                if(code==4513&&b.contains("4508"))continue;
                v=int(b.contains("4508"))+int(b.contains("4513"));
                if(b.contains("4513"))n=std::max(n,b.at("4513").at(0).get<int>());
            }
            if(code==3203||code==3933||code==4058)v=100;
            if(code==4510)v=60;
            if(code==4630)v=2;
            auto row=visible::make(visible::Window,owner,id,n,v,int(phase));
            if(code==4510||code==4058||code==4604||code==4605||code==860)row[13]=4;
            if(code==4604)row[5]=50;
            if(code==4605){row[5]=100;row[3]=1-s;}
            expose(row);
        }
        if(auto it=b.find("253");it!=b.end()){
            auto row=visible::make(visible::Seal,s,it->at(1),0,it->at(0),
                                   int(Kind::SEAL_ALL));
            row[3]=1-s;row[7]=int(Cat::SEAL);expose(row);
        }
        if(b.contains("698")){
            auto row=visible::make(visible::Immunity,s,2087,0,b.at("698").at(0));
            row[3]=s;row[6]=int(ImmunityType::ANOMALY);row[7]=int(Cat::IMMUNE);row[13]=4;expose(row);
        }
        if(b.contains("4613")){
            auto row=visible::make(visible::Seal,1-s,557,b.at("4613").at(0),0,int(Kind::SEAL_ATTACK));
            row[3]=s;row[7]=int(Cat::SEAL);expose(row);
        }
        if(b.contains("4592")){
            const auto& v=b.at("4592");
            auto row=visible::make(visible::Window,s,v.at(1),v.at(0),0,int(State::BATTLE_FIRST_MOVE_RIGHT));
            row[3]=1-s;expose(row);
        }
        for(int code:{879,4530}){
            auto it=b.find(std::to_string(code));if(it==b.end())continue;
            expose(visible::make(visible::Window,s,code==879?2479:2492,it->at(0),
                code==879?it->at(1).get<int>():0,int(State::BATTLE_FIRST_MOVE_RIGHT)));
        }
        if(b.contains("745")){
            const auto& v=b.at("745");
            auto row=visible::make(visible::Window,1-s,2228,v.at(0),v.at(1),int(State::BATTLE_FIRST_ATTACK_DAMAGE));
            row[3]=s;expose(row);
        }
        if(b.contains("4626")){
            const auto& v=b.at("4626");
            expose(visible::make(visible::Window,s,2547,v.at(0),v.at(1),int(State::BATTLE_FIRST_ATTACK_DAMAGE)));
        }
        if(b.contains("2690"))expose(visible::make(visible::Window,s,922,b.at("2690").at(0),0,int(State::BATTLE_FIRST_BEFORE_SKILL_HIT)));
        for(int code:{193,203,225})if(auto it=b.find(std::to_string(code));it!=b.end()){
            auto row=visible::make(visible::Window,s,code==193?741:code==225?803:766,it->at(0),
                it->at(1),int(State::BATTLE_FIRST_ATTACK_DAMAGE));
            expose(row);
        }
        if(b.contains("757")){
            auto row=visible::make(visible::Immunity,s,2238,0,b.at("757").at(0));
            row[3]=s;row[6]=int(ImmunityType::ANOMALY);row[7]=int(Cat::IMMUNE);expose(row);
        }
        for(auto [code,id]:{std::pair{230,816},{357,1121},{915,2635},{4654,2579},{410,1256},{538,1645},{791,2243},{803,2271},{890,2528},{242,855},{370,1162},{573,994},{694,2148},{841,1343},
             {870,2456},{4147,2175},{4258,2260},{4415,2375},{4443,2411},{4462,2427},
             {4463,2427},{4590,2532},{4591,2532},{4593,2532}}){
            auto it=b.find(std::to_string(code));
            if(it==b.end())continue;
            auto row=visible::make(visible::Charges,s,id,0,it->at(0));
            if(code==4462||code==4463)row[6]=code==4462?1:2;
            if(code==4590||code==4591||code==4593)row[6]=code-4589;
            expose(row);
        }
        for(auto [code,host,id,phase]:windows_table){
            auto it=b.find(std::to_string(code));
            if(it==b.end()||!it->at(1).is_array()||g.ctx().seerRobot[s].elfPets[g.ctx().on_stage[s]].id!=host)continue;
            if(code==224)continue;
            expose(visible::make(visible::Window,s,id,it->at(0),0,int(phase)));
        }
        if(b.contains("2797")){
            auto row=visible::make(visible::Seal,s,1011,0,b.at("2797").at(0),int(Kind::SEAL_ATTRIBUTE));
            row[3]=1-s;row[7]=int(Cat::SEAL);row[13]=32;expose(row);
        }
        if(b.contains("183"))expose(visible::make(visible::Window,1-s,723,b.at("183").at(0),-b.at("183").at(1).get<int>(),int(State::BATTLE_FIRST_MOVE_RIGHT)));
        if(b.contains("884"))expose(visible::make(visible::Window,s,2528,b.at("884").at(0),0,int(State::BATTLE_ROUND_START)));
        for(int code:{648,4597}){
            auto it=b.find(std::to_string(code));
            if(it==b.end())continue;
            int owner=code==648?s:1-s;
            auto row=visible::make(visible::Seal,owner,it->at(1),it->at(0),0,
                                   int(code==648?Kind::SEAL_ATTACK:Kind::SEAL_ALL));
            row[3]=1-owner;row[7]=int(Cat::SEAL);
            if(code==648)row[13]=32;
            expose(row);
        }
        for(auto [code,id]:{std::pair{224,802},{586,1818},{889,2527},{290,972},{317,1034}}){
            auto it=b.find(std::to_string(code));
            if(it==b.end())continue;
            int n=it->at(0);
            auto row=visible::make(visible::Immunity,s,id,code==290?0:n,code==290?n:0);
            row[3]=s;
            row[6]=int(code==290||code==317?ImmunityType::DAMAGE:code==224?ImmunityType::ANOMALY:ImmunityType::PINK_DAMAGE);
            row[7]=int(Cat::IMMUNE);
            if(code==889)row[13]|=4;
            expose(row);
        }
        for(int code:{723,824})if(auto it=b.find(std::to_string(code));it!=b.end()){
            auto row=visible::make(visible::Window,s,it->at(1).at(0),it->at(0),0,int(EventType::EVENT_BREAK));
            row[13]=64;
            expose(row);
        }
        if(b.contains("108")&&b.at("108").at(1)==1044)
            expose(visible::make(visible::Window,s,1044,b.at("108").at(0),100,int(State::BATTLE_ROUND_START)));
        // 985 已由引擎在轮首发票。这里只同步给建议及筛招，重复发票会改变断回合判定。
        if(b.contains("295")){
            auto row=visible::make(visible::Seal,s,b.at("295").at(1),b.at("295").at(0),0,int(Kind::SEAL_ATTRIBUTE));
            row[3]=1-s;row[7]=int(Cat::SEAL);row[13]=32;
            expose(row);
        }
        if(b.contains("788")){
            auto row=visible::make(visible::Charges,1-s,b.at("788").at(1),0,b.at("788").at(0),
                                   int(HitInvalidMode::kEffectsOnly));
            row[3]=1-s;row[7]=int(Cat::HIT_INVALID_ATTACK);row[13]=4;
            expose(row);
        }
        if(b.contains("789"))expose(visible::make(visible::Window,s,1803,b.at("789").at(0),0,int(State::BATTLE_FIRST_BEFORE_SKILL_HIT)));
        for(auto [code,id]:{std::pair{390,1207},{868,2444},{4623,2547}}){
            auto it=b.find(std::to_string(code));
            if(it==b.end()||!it->at(1).is_number_integer())continue;
            int v=it->at(1);
            expose(visible::make(visible::Window,s,id,it->at(0),code==390?-v:v,int(State::BATTLE_FIRST_MOVE_RIGHT)));
        }
        for(int code:{332,649,867,908,4649,4650,828,829,560,4564}){
            auto it=b.find(std::to_string(code));
            if(it==b.end()||it->at(1).is_null())continue;
            const int n=it->at(0),source=it->at(1);
            if(source==2616){
                expose(visible::make(visible::Window,s,source,n,0,int(State::BATTLE_ROUND_START)));
                continue;
            }
            const bool immune=code==560||code==4564,lock=code==828||code==829;
            const int target=(code==332)?1-s:s;
            const int owner=immune||code==829||source==2577?target:1-target;
            auto row=visible::make(immune?visible::Immunity:visible::Seal,owner,source,immune?0:n,immune?n:0);
            row[3]=target;
            row[6]=immune?int(ImmunityType::ANOMALY):lock?0:int(code==332||code==4649?Kind::SEAL_ATTACK:Kind::SEAL_ATTRIBUTE);
            row[7]=int(immune?Cat::IMMUNE:lock?Cat::SWITCH_LOCK:Cat::SEAL);
            if(!immune&&!lock&&code!=332&&source!=2577)row[13]=32;
            if(code==4564)row[13]=4|8;
            expose(row);
        }
        for(int code:{900,899,2965,4639,123,4576}){
            auto it=b.find(std::to_string(code));
            if(it==b.end() || it->at(1).is_null())continue;
            const int n=it->at(0),v=it->at(1);
            if(code==123 || code==4576){
                // 584 的训练 Window 仅有时长，秒杀率交独立掷点，不能误写到先制值。
                expose(visible::make(visible::Window,s,code==123?584:2520,n,
                                     code==123?0:v,int(State::BATTLE_FIRST_MOVE_RIGHT)));
                continue;
            }
            const bool once=code==2965||code==4639;
            auto row=visible::make(visible::Seal,s,v,once?0:n,once?n:0,
                                   int(code==899?Kind::SEAL_ATTRIBUTE:Kind::SEAL_ATTACK));
            row[3]=1-s;row[7]=int(Cat::SEAL);row[13]=code==2965?0:32;
            expose(row);
        }
        for(int code:{4585,4586,743}){
            auto it=b.find(std::to_string(code));
            if(it==b.end())continue;
            int n=it->at(0),owner=code==743?s:1-s;
            auto row=visible::make(visible::Seal,owner,code==743?2226:2527,code==743?0:n,code==743?n:0);
            row[3]=1-owner;
            row[6]=int(code==4585?Kind::SEAL_ATTRIBUTE:Kind::SEAL_ATTACK);
            row[7]=int(Cat::SEAL);
            row[13]=32; // 和原生 2226、2527 一致，免攻可被穿透。
            expose(row);
        }
        if(b.contains("4464"))expose(visible::make(visible::Layers,s,2427,0,b.at("4464").at(1)));
        for(auto [code,id]:{std::pair{116,570},{274,928},{292,976},{332,1060},{352,1798},{641,2059},
             {750,738},{801,2270},{861,2427},{875,2459},{899,2583},{2534,1315},{4297,2268},
             {4340,2268},{4341,2268},{4350,2306},{4515,2476}}){
            auto it=b.find(std::to_string(code));
            if(it==b.end())continue;
            if((code==899||code==332)&&!it->at(1).is_null())continue;
            bool counted=code==116||code==274||code==292||code==352||code==641||code==801||code==875;
            bool immune=code==274||code==641;
            int n=it->at(0),owner=code==352||code==4297||code==4340||code==4341?1-s:s;
            if(code==352&&!it->at(1).is_null()){id=1110;owner=s;}
            auto row=visible::make(immune?visible::Immunity:visible::Seal,owner,id,counted?0:n,counted?n:0);
            // 352 不论由哪种技能施放，封属对象都是收到这条状态的一方。
            row[3]=immune||code==750||code==2534||code==352?s:1-owner;
            row[7]=int(immune?Cat::IMMUNE:code==750?Cat::ATTACK_NULLIFY:code==4297?Cat::SKILL_BAN:
                    code==4340||code==4341?Cat::ATTACH_BAN:Cat::SEAL);
            if(immune)row[6]=int(ImmunityType::ANOMALY);
            else if(code==4340||code==4341)row[6]=code==4340?RuleCenter::kAttachBanAnomaly:RuleCenter::kAttachBanStatDrop;
            else if(row[7]==int(Cat::SEAL))
                row[6]=int(code==861?Kind::SEAL_ATTRIBUTE_HIT:
                    code==292||code==352||code==899||code==2534?Kind::SEAL_ATTRIBUTE:Kind::SEAL_ATTACK);
            if(code==4515)row[13]=4|32;
            if(code==116||code==274||code==292||code==332||code==801||code==861||code==899)row[13]|=32;
            expose(row);
        }

        // #4206 是常驻图标。2217 的条件票由原生观察器按当前烧伤状态决定是否公开。
        if(b.contains("425")){
            auto row=visible::make(visible::Seal,s,1284,b.at("425").at(0),0,int(Kind::SEAL_ATTRIBUTE));
            row[3]=1-s;row[7]=int(Cat::SEAL);row[13]=32;
            expose(row);
        }
        for(auto& r:o.private_rows[1]){
            if(r[0]!=visible::Seal||r[12]!=0)continue;
            for(auto [code,id]:{std::pair{85,478},{85,872},{582,1128},{800,2269},{813,2301},{822,2334},
                                 {570,1776},{829,1478},{827,1994}}){
                if(r[2]==id&&r[code==829?3:1]==s&&b.contains(std::to_string(code)))add(r);
            }
        }
    }
}
}
