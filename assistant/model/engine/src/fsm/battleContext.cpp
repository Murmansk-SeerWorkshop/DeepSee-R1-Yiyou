#include <effects/ade_c1f66584_anomaly.h>
#include <effects/duel_defeat.h>
#include <primitives/ade_fa7053b3_skill_heal.h>
#include <fsm/battleContext.h>
#include <effects/display_registry.h>
#include <fsm/battleFsm.h>
#include <entities/soul_mark_manager.h>
#include <primitives/battle_primitives.h>

#include <algorithm>
#include <numerical-calculation/calculation.h>
#include <iostream>
#include <sstream>
#include <utility>

namespace {

constexpr std::array<State, 40> kLinearStateOrder = {
    State::GAME_START,
    State::OPERATION_ENTER_EXIT_STAGE,
    State::OPERATION_CHOOSE_SKILL_MEDICAMENT,
    State::OPERATION_PROTECTION_MECHANISM_1,
    State::OPERATION_ENTER_STAGE,
    State::BATTLE_ROUND_START,
    State::BATTLE_FIRST_MOVE_RIGHT,
    State::BATTLE_FIRST_ACTION_START,
    State::BATTLE_FIRST_BEFORE_SKILL_HIT,
    State::BATTLE_FIRST_ON_SKILL_HIT,
    State::BATTLE_FIRST_SKILL_EFFECT,
    State::BATTLE_FIRST_ATTACK_DAMAGE,
    State::BATTLE_FIRST_AFTER_ACTION,
    State::BATTLE_FIRST_ACTION_END,
    State::BATTLE_FIRST_AFTER_ACTION_END,
    State::BATTLE_FIRST_EXTRA_ACTION,
    State::BATTLE_FIRST_MOVER_DEATH,
    State::BATTLE_SECOND_ACTION_START,
    State::BATTLE_SECOND_BEFORE_SKILL_HIT,
    State::BATTLE_SECOND_ON_SKILL_HIT,
    State::BATTLE_SECOND_SKILL_EFFECT,
    State::BATTLE_SECOND_ATTACK_DAMAGE,
    State::BATTLE_SECOND_AFTER_ACTION,
    State::BATTLE_SECOND_ACTION_END,
    State::BATTLE_SECOND_AFTER_ACTION_END,
    State::BATTLE_SECOND_EXTRA_ACTION,
    State::BATTLE_ROUND_END,
    State::BATTLE_SECOND_MOVER_DEATH,
    State::BATTLE_OLD_ROUND_END_1,
    State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS,
    State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END,
    State::BATTLE_OLD_ROUND_END_2,
    State::BATTLE_DEATH_TIMING,
    State::BATTLE_DEFEAT_STATUS,
    State::BATTLE_OPPONENT_DEFEAT_STATUS,
    State::BATTLE_NEW_DEFEAT_MECHANISM,
    State::OPERATION_PROTECTION_MECHANISM_2,
    State::BATTLE_AFTER_DEFEATED,
    State::CHOOSE_AFTER_DEATH,
    State::BATTLE_AFTER_DEFEATING_OPPONENT,
};

std::size_t find_state_index(State state) {
    const auto it = std::find(kLinearStateOrder.begin(), kLinearStateOrder.end(), state);
    if (it == kLinearStateOrder.end()) {
        return kLinearStateOrder.size();
    }
    return static_cast<std::size_t>(std::distance(kLinearStateOrder.begin(), it));
}

TimedBucket& bucket_for(BattleContext* ctx, EffectContainer container) {
    switch (container) {
        case EffectContainer::SoulMark: return ctx->soul_mark_effects;
        case EffectContainer::Set:      return ctx->suit_effects;
        case EffectContainer::Skill:    break;
    }
    return ctx->skills_effects;
}

const TimedBucket& bucket_for(const BattleContext* ctx, EffectContainer container) {
    switch (container) {
        case EffectContainer::SoulMark: return ctx->soul_mark_effects;
        case EffectContainer::Set:      return ctx->suit_effects;
        case EffectContainer::Skill:    break;
    }
    return ctx->skills_effects;
}

 

constexpr std::uint32_t kMaxChanceWeight = 2147483646u;  
 
constexpr std::uint32_t kMaxLegacyRangeWidth = kMaxChanceWeight + 1;

std::uint32_t range_width(int low, int high) {
    const auto width = static_cast<std::int64_t>(high) - low + 1;
    if (width < 1 || width > kMaxLegacyRangeWidth)
        throw std::invalid_argument("chance range does not fit a single RNG ticket");
    return static_cast<std::uint32_t>(width);
}

std::array<ChanceOption, 2> percent_options(int percent) {
    return {ChanceOption{1, static_cast<std::uint32_t>(percent)},
            ChanceOption{0, static_cast<std::uint32_t>(100 - percent)}};
}

}  

std::uint32_t BattleContext::draw_chance_ticket(ChanceTicket ticket) noexcept {
    if (auto& replay = binary_chance_replay) {
        auto& count = ticket == ChanceTicket::Semantic ? replay->classified_draws : replay->sampled_draws;
        ++count;
    }
    return rng_.next();
}

void BattleContext::latch_chance_error() noexcept {
    if (auto& replay = binary_chance_replay; replay && !replay->control_error)
        replay->control_error = std::current_exception();
}

int BattleContext::sample_red_damage_variance() noexcept {
    return 217 + static_cast<int>(draw_chance_ticket(ChanceTicket::SampleOnly) % 39);
}

int BattleContext::sample_legacy_range(int low, int high, ChanceSingleton singleton) {
    const auto width = range_width(low, high);
    if (width == 1 && singleton == ChanceSingleton::SkipDraw) return low;
    return low + static_cast<int>(draw_chance_ticket(ChanceTicket::SampleOnly) % width);
}

int BattleContext::choose_legacy_range(int low, int high, ChancePoint site, ChanceSingleton singleton) try {
    const auto width = range_width(low, high);
    if (width == 1 && singleton == ChanceSingleton::SkipDraw) return low;
    const auto sample = [&] { return low + static_cast<int>(draw_chance_ticket(ChanceTicket::Semantic) % width); };
    auto* resolver = binary_chance_replay ? binary_chance_replay->weighted_resolver : nullptr;
    if (!resolver || width == 1) return sample();
    site.round = roundCount;
    site.state = currentState;
    site.draw = ChanceDraw::LegacyModulo;
    site.options.clear();
    site.range = ChanceRange{low, high};
    if (!resolver->should_enumerate(site)) {
        const int sampled = sample();
        resolver->record_sample(site, sampled);
        return sampled;
    }
    const int forced = resolver->choose(site);
    if (forced < low || forced > high)
        throw BinaryChanceMismatch("forced outcome is outside the chance range");
    (void)sample();
    return forced;
} catch (const BinaryChanceNeeded&) {
    latch_chance_error();
    throw;
} catch (const BinaryChanceMismatch&) {
    latch_chance_error();
    throw;
}

bool BattleContext::roll_legacy_gate(int pass, int total, ChancePoint site, ChanceSingleton singleton) {
    if (total <= 0) throw std::invalid_argument("chance gate requires a positive denominator");
    pass = std::clamp(pass, 0, total);
    const ChanceOption options[] = {{1, static_cast<std::uint32_t>(pass)},
                                    {0, static_cast<std::uint32_t>(total - pass)}};
    return choose_legacy_slot(options, std::move(site), singleton) == 1;
}

int BattleContext::choose_legacy_slot(std::span<const ChanceOption> options, ChancePoint site,
                                     ChanceSingleton singleton) {
    return choose_weighted(options, site, singleton, ChanceDraw::LegacyModulo);
}

int BattleContext::choose_legacy_rejection_slot(std::span<const ChanceOption> options, ChancePoint site) {
    return choose_weighted(options, site, ChanceSingleton::ConsumeDraw, ChanceDraw::LegacySlotRejection);
}

int BattleContext::choose_weighted(std::span<const ChanceOption> options, ChancePoint& site,
                                   ChanceSingleton singleton, ChanceDraw draw) {
    return choose_weighted_impl(options, &site, singleton, draw);
}

int BattleContext::sample_weighted(std::span<const ChanceOption> options,
                                   ChanceSingleton singleton, ChanceDraw draw) {
    return choose_weighted_impl(options, nullptr, singleton, draw);
}

int BattleContext::choose_weighted_impl(std::span<const ChanceOption> options, ChancePoint* site,
                                        ChanceSingleton singleton, ChanceDraw draw) try {
    constexpr auto max_total = kMaxChanceWeight;
    const bool reject_disabled = draw == ChanceDraw::LegacySlotRejection;
    if (reject_disabled && options.size() > kMaxLegacyRangeWidth)
        throw std::invalid_argument("chance pool does not fit a single RNG ticket");
    std::uint32_t total = 0;
    std::size_t positive = 0;
    int sole_id = 0;
    for (std::size_t i = 0; i < options.size(); ++i) {
        const auto [id, weight] = options[i];
        if (reject_disabled && weight > 1)
            throw std::invalid_argument("rejection slots must be enabled or disabled");
         
        for (std::size_t j = 0; j < i; ++j)
            if (options[j].id == id) throw std::invalid_argument("duplicate chance option ID");
        if (weight > max_total - total) throw std::invalid_argument("chance weight total exceeds RNG range");
        total += weight;
        if (weight != 0) {
            ++positive;
            sole_id = id;
        }
    }
    if (positive == 0) throw std::invalid_argument("chance site needs a positive-weight option");
    auto* replay = site && binary_chance_replay ? &*binary_chance_replay : nullptr;
     
    const auto ticket_kind = site ? ChanceTicket::Semantic : ChanceTicket::SampleOnly;
    const auto next_ticket = [&]() noexcept { return draw_chance_ticket(ticket_kind); };
    const auto sample_ticket = [&](std::span<const ChanceOption> candidates) -> std::uint32_t {
        if (reject_disabled) {
            std::size_t index;
            do { index = next_ticket() % candidates.size(); } while (!candidates[index].weight);
            return static_cast<std::uint32_t>(index);
        }
        auto r = next_ticket();
        if (draw == ChanceDraw::Uniform) {
            const auto limit = max_total - max_total % total;
            while (r == 0 || r > limit) r = next_ticket();
        }
        return r % total;
    };
    if (positive == 1) {
        if (reject_disabled) (void)sample_ticket(options);  
        else if (singleton == ChanceSingleton::ConsumeDraw) (void)next_ticket();
        return sole_id;
    }

    const auto sample_id = [&](std::span<const ChanceOption> candidates) {
        auto ticket = sample_ticket(candidates);
        if (reject_disabled) return candidates[ticket].id;
        for (auto option : candidates) {
            if (ticket < option.weight) return option.id;
            ticket -= option.weight;
        }
        throw std::logic_error("validated chance intervals do not cover the draw");
    };
     
    const bool legacy_binary = replay && site->kind == ChanceSiteKind::ParsedPercent &&
                               options.size() == 2 && options[0].id == 1 && options[1].id == 0 &&
                               total == 100 && static_cast<int>(options[0].weight) == site->percent;
    if (replay && (replay->weighted_resolver || legacy_binary)) {
        site->round = roundCount;
        site->state = currentState;
        site->draw = draw;
        site->range.reset();
         
        site->options = std::vector<ChanceOption>(options.begin(), options.end());

        int forced;
        if (auto* resolver = replay->weighted_resolver) {
            if (!resolver->should_enumerate(*site)) {
                const int sampled = sample_id(site->options);
                resolver->record_sample(*site, sampled);
                return sampled;
            }
            forced = resolver->choose(*site);
        } else if (replay->resolver) {
            forced = replay->resolver->choose(*site);
        } else {
            if (replay->cursor == replay->prefix.size()) throw BinaryChanceNeeded{*site};
            if (replay->cursor > replay->prefix.size() || replay->prefix[replay->cursor].point != *site)
                throw BinaryChanceMismatch("binary chance prefix does not match the parsed roll site");
            forced = replay->prefix[replay->cursor++].outcome;
        }
        for (auto option : site->options) {
            if (option.id == forced && option.weight != 0) {
                (void)sample_ticket(site->options);   
                return forced;
            }
        }
        throw BinaryChanceMismatch("forced outcome is not a positive-weight option at this site");
    }

    return sample_id(options);
} catch (const BinaryChanceNeeded&) {
    if (site) latch_chance_error();
    throw;
} catch (const BinaryChanceMismatch&) {
    if (site) latch_chance_error();
    throw;
}

bool BattleContext::roll_binary_percent(int percent, BinaryChancePoint& site, ChanceSiteKind kind) {
    site.kind = kind;
    site.percent = std::clamp(percent, 0, 100);
    return choose_weighted(percent_options(site.percent), site, ChanceSingleton::SkipDraw,
                           ChanceDraw::LegacyModulo) == 1;
}

bool BattleContext::sample_percent(int percent) {
    return sample_weighted(percent_options(std::clamp(percent, 0, 100)), ChanceSingleton::SkipDraw,
                           ChanceDraw::LegacyModulo) == 1;
}

BattleContext::BattleContext(IControlBlock* control_block, const SeerRobot robots[], SbsRng rng)
    : rng_(rng)
    , m_fsm(nullptr)
    , seerRobot{robots[0], robots[1]}
    , roundCount(0)
    , uuid(std::chrono::system_clock::now().time_since_epoch().count())
    , currentState(State::GAME_START)
    , failed_attempts(0)
    , control_block_(control_block)
    , current_player_id_(0)
    , m_buffer(1024)
    , roundChoice(ws.roundChoice)
    , lastActionType(ws.lastActionType)
    , lastActionIndex(ws.lastActionIndex)
    , preemptive_right(ws.preemptive_right)
    , damage_reduce_flat(ws.damage_reduce_flat)
    , damage_reduce_add(ws.damage_reduce_add)
    , damage_reduce_mul(ws.damage_reduce_mul)
    , damage_add_extra_mul(ws.damage_add_extra_mul)
    , pendingDamage(ws.pendingDamage)
    , resolvedDamage(ws.resolvedDamage)
    , resolvedPink(ws.resolvedPink)
{}

BattleContext::BattleContext(IControlBlock* control_block, const SeerRobot robots[],
                             bool pvp_battle, std::optional<unsigned int> seed)
    : BattleContext(control_block, robots, SbsRng(seed ? *seed : static_cast<unsigned int>(sbs_rand_state()))) {
    is_pvp_battle = pvp_battle;
     
     
    for (int side = 0; side < 2; ++side) {
        worn_equipment[side] = robots[side].equip_item_ids;
        if (!worn_equipment[side].empty()) {
            resolve_equipment(side);
        }
    }
    init_battle();
}

BattleContext::~BattleContext() {
}

void BattleContext::init_battle() {
     
    on_stage[0] = 0;
    on_stage[1] = 0;
     
    sync_on_stage_trait(0);
    sync_on_stage_trait(1);
    elf_element_view_bound_slot[0] = -1;   
    elf_element_view_bound_slot[1] = -1;
    clear_all_on_stage_abnormal_statuses();
    reset_operation_collection();
    roundChoice[0][0] = -1;
    roundChoice[0][1] = -1;
    roundChoice[1][0] = -1;
    roundChoice[1][1] = -1;
    install_default_damage_reduction();
    install_default_damage_block();
    install_default_damage_amp();
    install_default_damage_amp_extra();
    install_default_damage_guard_detect();
    install_default_damage_floor();
    pink_damage_pipeline_.clear();
    install_default_pink_mitigation();
     
     
    install_default_abnormal_mods();    
    install_common_trait_effects(this);
     
     
     
    for (int side = 0; side < 2; ++side) {
        for (int slot = 0; slot < 6; ++slot) {
            last_damage_actor[side][slot] = -1;
            last_landed_hit[side][slot] = {};
            anomaly_resist_low_penalty[side][slot] = 0;
        }
    }
     
     
     
     
     
     
    activate_suits();

     
     
     
     
     
     
    for (int side = 0; side < 2; ++side) {
        for (int slot = 0; slot < 6; ++slot) {
            ElfPet& carry_pet = seerRobot[side].elfPets[slot];
            for (std::size_t skill_idx = 0; skill_idx < carry_pet.skills.size(); ++skill_idx) {
                Skills& carry_skill = carry_pet.skills[skill_idx];
                for (const auto& [effect_id, carry_fn] : carry_skill.carryEffects) {
                    carry_fn(this, side, static_cast<int>(skill_idx), effect_id);
                }
            }
        }
    }

     
     
     
     
     
     
     
     
     
    SoulMarkManager::getInstance().run_pre_battle_patches(this, PreBattlePhase::PANEL_SNAPSHOT);
    EffectFactory::getInstance().run_pre_battle_patches(this, PreBattlePhase::PANEL_SNAPSHOT);
    SoulMarkManager::getInstance().run_pre_battle_patches(this, PreBattlePhase::STAT_MODIFY);
    EffectFactory::getInstance().run_pre_battle_patches(this, PreBattlePhase::STAT_MODIFY);
}

void BattleContext::install_default_pink_mitigation() {
    for (int owner = 0; owner < 2; ++owner) {
         
         
         
         
         
         
        register_default_pink_effect(
            PinkDamagePhase::RESIST,
            owner,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                PinkDamageResolved& r = ctx->resolvedPink;
                if (r.target < 0 || r.target > 1 || bucket_owner != r.target) {
                    return;
                }
                const int channel = r.tier == PinkDamageTier::PERCENT ? kPiercePercent : kPierceFixed;
                if (r.actor != r.target && ctx->rule_center_.has_attach_pierce(ctx,r.actor,channel,ctx->roundCount))
                    return;
                if (r.final <= 0) {
                    return;
                }
                 
                 
                 
                 
                 
                 
                 
                 
                 
                 
                const bool resist_pierced =
                    r.actor >= 0 && r.actor <= 1
                    && ctx->rule_center_.has_attach_pierce(ctx, r.actor, kPierceResistBoost,
                                                           ctx->roundCount);
                const int kind_idx = (r.tier == PinkDamageTier::PERCENT) ? 2 : 1;
                int resist_pct;
                if (resist_pierced) {
                    resist_pct = ctx->ws.base_resist_pct[r.target][kind_idx];
                } else if (r.actor >= 0 && r.actor <= 1
                           && ctx->ws.ignore_top_resist[r.actor]) {
                    const int t_slot = ctx->on_stage[r.target];
                    resist_pct = std::clamp(
                        ctx->ws.base_resist_pct[r.target][kind_idx]
                            + ctx->ws.resist_mid_pct[r.target][t_slot][kind_idx],
                        0, 100);
                } else {
                    resist_pct = (r.tier == PinkDamageTier::PERCENT)
                        ? ctx->ws.eff_percent_resist_pct[r.target]
                        : ctx->ws.eff_fixed_resist_pct[r.target];
                }
                if (resist_pct > 0 && ctx->event_center_.has_watchers(EventType::EVENT_RESISTANCE_TRIGGERED))
                    ctx->event_center_.emit({EventType::EVENT_RESISTANCE_TRIGGERED,r.actor,r.target,resist_pct});
                 
                 
                if (ctx->is_pvp_battle)
                    r.final -= static_cast<int>(r.final * static_cast<long long>(resist_pct) / 100);
                else
                    r.final = static_cast<int>(r.final * (100LL - resist_pct) / 100);
                if (r.final < 0) {
                    r.final = 0;
                }
            }, BattleCallbackCopy::Audited);
         
         
         
         
         
         
         
         
        register_default_pink_effect(
            PinkDamagePhase::IMMUNE,
            owner,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                PinkDamageResolved& r = ctx->resolvedPink;
                if (r.target < 0 || r.target > 1 || bucket_owner != r.target) {
                    return;
                }
                const int channel = r.tier == PinkDamageTier::PERCENT ? kPiercePercent : kPierceFixed;
                if (r.actor != r.target && ctx->rule_center_.has_attach_pierce(ctx,r.actor,channel,ctx->roundCount))
                    return;
                if (r.final <= 0) {
                    return;
                }
                 
                 
                 
                 
                 
                 
                 
                if (r.actor >= 0 && r.actor <= 1
                    && ctx->rule_center_.has_attach_pierce(ctx, r.actor, kPiercePink,
                                                           ctx->roundCount)) {
                    return;
                }
                auto immunity = r.tier == PinkDamageTier::PERCENT ? ImmunityType::PERCENT_DAMAGE : ImmunityType::FIXED_DAMAGE;
                if (!ctx->is_immune(r.target,immunity,ctx->currentState)) immunity = ImmunityType::PINK_DAMAGE;
                if (!ctx->is_immune(r.target, immunity, ctx->currentState)) {
                    return;
                }
                ctx->consume_immune(r.target, immunity, ctx->currentState);
                 
                 
                 
                {
                    BattleEvent ev{EventType::EVENT_DAMAGE_IMMUNED, r.actor, r.target,
                                   r.final, static_cast<int>(ctx->currentState)};
                    ev.damage_kind = r.tier == PinkDamageTier::PERCENT
                                         ? static_cast<int>(DamageKind::PERCENT)
                                         : static_cast<int>(DamageKind::FIXED);
                    ctx->event_center_.emit(ev);
                }
                r.final = 0;
            }, BattleCallbackCopy::Audited);
         
         
        register_default_pink_effect(
            PinkDamagePhase::REDUCE_EXTRA,
            owner,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                PinkDamageResolved& r = ctx->resolvedPink;
                if (r.target < 0 || r.target > 1 || bucket_owner != r.target) {
                    return;
                }
                if (r.final <= 0) {
                    return;
                }
                r.final = static_cast<int>(r.final * (100LL - ctx->pink_reduce_pct[r.target]) / 100);
                if (r.final < 0) {
                    r.final = 0;
                }
            }, BattleCallbackCopy::Audited);
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
        register_default_pink_effect(
            PinkDamagePhase::HOOD,
            owner,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                PinkDamageResolved& r = ctx->resolvedPink;
                if (r.target < 0 || r.target > 1 || bucket_owner != r.target) {
                    return;
                }
                const int channel = r.tier == PinkDamageTier::PERCENT ? kPiercePercent : kPierceFixed;
                if (r.actor != r.target && ctx->rule_center_.has_attach_pierce(ctx,r.actor,channel,ctx->roundCount))
                    return;
                if (r.final <= 0) {
                    return;
                }
                 
                const int actor = r.actor;
                if (actor >= 0 && actor <= 1 && ctx->ws.ignore_shield[actor]) {
                    return;
                }
                int broken = 0;
                const int remaining = ctx->getPet(r.target).hood_bank_.absorb(r.final, &broken);
                r.absorbed += r.final - remaining;
                r.final = remaining;
                if (broken > 0) {
                     
                    BattleEvent broken_hood{EventType::EVENT_SHIELD_BROKEN, actor, r.target};
                    broken_hood.damage_kind = static_cast<int>(
                        r.tier == PinkDamageTier::FIXED ? DamageKind::FIXED : DamageKind::PERCENT_VALUE);
                    ctx->event_center_.emit(broken_hood);
                }
            }, BattleCallbackCopy::Audited);
         
         
         
         
         
         
         
         
         
         
         
         
    }
}

void BattleContext::install_default_damage_reduction() {
    for (int owner = 0; owner < 2; ++owner) {
         
         
         
         
         
         
        register_default_damage_effect(
            DamagePhase::REDUCE_FLAT,
            owner,
            DamageEffectCategory::MITIGATE,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                const int defender = ctx->resolvedDamage.defenderId;
                if (defender < 0 || defender > 1 || bucket_owner != defender) {
                    return;
                }
                int flat_sum = 0;
                for (int i = 0; i < 4; ++i) {
                    flat_sum += ctx->damage_reduce_flat[defender][i];
                }
                if (flat_sum == 0) {
                    return;
                }
                ctx->resolvedDamage.final = std::max(0, ctx->resolvedDamage.final - flat_sum);
            }, BattleCallbackCopy::Audited);
         
         
        register_default_damage_effect(
            DamagePhase::REDUCE_PCT,
            owner,
            DamageEffectCategory::MITIGATE,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                const int defender = ctx->resolvedDamage.defenderId;
                if (defender < 0 || defender > 1 || bucket_owner != defender) {
                    return;
                }
                for (int pct : ctx->damage_reduce_add[defender]) {
                    if (pct != 0) {
                        ctx->resolvedDamage.reduce_general(pct);
                    }
                }
                for (int pct : ctx->damage_reduce_mul[defender]) {
                    if (pct != 0) {
                        ctx->resolvedDamage.reduce_extra(pct);
                    }
                }
            }, BattleCallbackCopy::Audited);
    }
}

 
 
 
 
 
 
 
 
 
 
 
 
void BattleContext::install_default_damage_guard_detect() {
    for (int owner = 0; owner < 2; ++owner) {
        register_default_damage_effect(
            DamagePhase::GUARD_DETECT,
            owner,
            DamageEffectCategory::DETECT,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                const DamageSnapshot& damage = ctx->resolvedDamage;
                const int defender = damage.defenderId;
                if (defender < 0 || defender > 1 || bucket_owner != defender) {
                    return;    
                }
                const bool red = damage.isRed && damage.final > 0;
                ctx->ws.guard_detect_damage[defender] = red ? damage.final : 0;
                ctx->ws.guard_detect_happened[defender] = red;
            }, BattleCallbackCopy::Audited);
    }
}

 
 
 
 
 
void BattleContext::install_default_damage_amp_extra() {
    for (int owner = 0; owner < 2; ++owner) {
        register_default_damage_effect(
            DamagePhase::AMP_EXTRA,
            owner,
            DamageEffectCategory::AMP,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& damage = ctx->resolvedDamage;
                if (damage.attackerId < 0 || damage.attackerId > 1
                    || bucket_owner != damage.attackerId) {
                    return;
                }
                if (damage.final <= 0) {
                    return;
                }
                for (int i = 0; i < 4; ++i) {
                    const int v = ctx->damage_add_extra_mul[bucket_owner][i];
                    if (v == 0) {
                        continue;
                    }
                    damage.final = checked_pct_mul(damage.final, v, "battleContext 通用增伤乘区");
                }
                if (damage.final < 0) {
                    damage.final = 0;
                }
            }, BattleCallbackCopy::Audited);
    }
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
void BattleContext::install_default_abnormal_mods() {
    for (int owner = 0; owner < 2; ++owner) {
         
        register_default_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& d = ctx->resolvedDamage;
                if (d.attackerId < 0 || d.attackerId > 1 || bucket_owner != d.attackerId
                    || d.final <= 0) {
                    return;
                }
                int pct = 0;
                if (ade_c1f66584::anomaly_effect(ctx, bucket_owner,
                        static_cast<int>(AbnormalStatusId::StarBlessing))) {
                    pct += 30;
                }
                if (pct == 0) {
                    return;    
                }
                d.addPct += pct;
                d.final = checked_pct_mul(d.final, pct, "battleContext 异常增伤");
            }, BattleCallbackCopy::Audited);

         
        register_default_damage_effect(
            DamagePhase::AMP_EXTRA, owner, DamageEffectCategory::AMP,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& d = ctx->resolvedDamage;
                if (d.attackerId < 0 || d.attackerId > 1 || bucket_owner != d.attackerId
                    || d.final <= 0) {
                    return;
                }
                if (ade_c1f66584::anomaly_effect(ctx, bucket_owner,
                        static_cast<int>(AbnormalStatusId::WeaknessCurse))) {
                    d.final = d.final * 50 / 100;
                }
                if (ade_c1f66584::anomaly_effect(ctx, bucket_owner,
                        static_cast<int>(AbnormalStatusId::Berserk))) {
                    d.final = checked_pct_mul(d.final, 100, "battleContext 狂暴翻倍");
                }
            }, BattleCallbackCopy::Audited);

         
        register_default_damage_effect(
            DamagePhase::AMP_EXTRA, owner, DamageEffectCategory::AMP,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& d = ctx->resolvedDamage;
                if (d.defenderId < 0 || d.defenderId > 1 || bucket_owner != d.defenderId
                    || !d.isRed || d.final <= 0) {
                    return;
                }
                if (ade_c1f66584::anomaly_effect(ctx, bucket_owner,
                        static_cast<int>(AbnormalStatusId::DeathCurse))) {
                    d.final = d.final * 150 / 100;    
                }
            }, BattleCallbackCopy::Audited);

         
         
        register_default_damage_effect(
            DamagePhase::REDUCE_TRAIT, owner, DamageEffectCategory::AMP,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& d = ctx->resolvedDamage;
                if (d.defenderId < 0 || d.defenderId > 1 || bucket_owner != d.defenderId
                    || !d.isRed || d.final <= 0) {
                    return;
                }
                const int weakness = static_cast<int>(AbnormalStatusId::Weakness);
                if (ade_c1f66584::anomaly_effect(ctx, bucket_owner, weakness)) {
                     
                     
                     
                     
                    const int remaining = ctx->get_abnormal_status_end_round(bucket_owner, weakness)
                                        - ctx->roundCount;
                    static constexpr int kWeaknessPct[5] = {25, 50, 100, 250, 500};
                    int idx = remaining < 1 ? 0 : (remaining > 5 ? 4 : remaining - 1);
                    d.final = checked_pct_mul(d.final, kWeaknessPct[idx], "battleContext 虚弱增幅");
                }
            }, BattleCallbackCopy::Audited);

         
         
         
        register_default_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& d = ctx->resolvedDamage;
                if (d.defenderId < 0 || d.defenderId > 1 || bucket_owner != d.defenderId
                    || !d.isRed || d.final <= 0) {
                    return;
                }
                if (ade_c1f66584::anomaly_effect(ctx, 1 - bucket_owner,
                        static_cast<int>(AbnormalStatusId::MountainGuardian))) {
                    d.reduce_general(80);
                }
            }, BattleCallbackCopy::Audited);

         
         
         
         
        register_default_pink_effect(
            PinkDamagePhase::AMP, owner,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                PinkDamageResolved& r = ctx->resolvedPink;
                if (r.actor < 0 || r.actor > 1 || bucket_owner != r.actor || r.final <= 0) {
                    return;
                }
                if (ade_c1f66584::anomaly_effect(ctx, r.actor,
                        static_cast<int>(AbnormalStatusId::StarWisdom))) {
                    r.final = r.final * 130 / 100;
                }
            }, BattleCallbackCopy::Audited);

         
         
         
         
        register_default_damage_effect(
            DamagePhase::FLOOR, owner, DamageEffectCategory::AMP,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& d = ctx->resolvedDamage;
                if (d.defenderId < 0 || d.defenderId > 1 || bucket_owner != d.defenderId
                    || !d.isRed || d.final < 0) {
                    return;
                }
                if (!ade_c1f66584::anomaly_effect(ctx, bucket_owner,
                        static_cast<int>(AbnormalStatusId::Boil))) {
                    return;
                }
                const int max_hp = ctx->seerRobot[bucket_owner]
                                       .elfPets[ctx->on_stage[bucket_owner]]
                                       .numericalBase[NumericalPropertyIndex::HP];
                const int floor_pct = d.isCrit ? 50 : 30;
                const int floor_value = max_hp * floor_pct / 100;
                if (d.final < floor_value) {
                    d.final = floor_value;
                }
            }, BattleCallbackCopy::Audited);
    }
}

 
 
 
 
 
 
void BattleContext::install_default_damage_floor() {
    for (int owner = 0; owner < 2; ++owner) {
        register_default_damage_effect(
            DamagePhase::FLOOR,
            owner,
            DamageEffectCategory::AMP,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& damage = ctx->resolvedDamage;
                if (damage.attackerId < 0 || damage.attackerId > 1
                    || bucket_owner != damage.attackerId) {
                    return;    
                }
                if (!damage.isRed || damage.final < 0) {
                    return;    
                }
                const int floor_value = ctx->ws.damage_floor[damage.attackerId];
                if (floor_value > 0 && damage.final < floor_value) {
                    damage.final = floor_value;
                }
            }, BattleCallbackCopy::Audited);
    }
}

void BattleContext::install_default_damage_block() {
    for (int owner = 0; owner < 2; ++owner) {
         
         
         
        register_default_damage_effect(
            DamagePhase::BLOCK,
            owner,
            DamageEffectCategory::BLOCK,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& damage = ctx->resolvedDamage;
                const int defender = damage.defenderId;
                if (defender < 0 || defender > 1 || bucket_owner != defender) {
                    return;
                }
                if (!damage.isRed || damage.final <= 0) {
                    return;   
                }
                if (damage.skip_routine_block) {
                     
                     
                     
                    return;
                }
                 
                 
                if (!ctx->is_immune(defender, ImmunityType::DAMAGE, ctx->currentState)) {
                    return;
                }
                ctx->consume_immune(defender, ImmunityType::DAMAGE, ctx->currentState);
                 
                {
                    BattleEvent ev{EventType::EVENT_DAMAGE_IMMUNED, damage.attackerId,
                                   defender, damage.final,
                                   static_cast<int>(ctx->currentState)};
                    ev.damage_kind = static_cast<int>(DamageKind::NORMAL);
                    ctx->event_center_.emit(ev);
                }
                 
                damage.base = 0;
                damage.afterAdd = 0;
                damage.afterMul = 0;
                damage.final = 0;
                damage.addPct = 0;
                damage.mulCoef = 0.0;
            }, BattleCallbackCopy::Audited);
    }
}

void BattleContext::install_default_damage_amp() {
    for (int owner = 0; owner < 2; ++owner) {
        register_default_damage_effect(
            DamagePhase::LATE_AMP, owner, DamageEffectCategory::AMP,
            [](BattleContext* ctx, int side) {
                auto& d = ctx->resolvedDamage;
                if (d.attackerId != side || !d.isRed || d.isDirect || d.final <= 0) return;
                for (const auto& grant : ctx->attack_boost_grants[side])
                    if (grant.stage == BoostStage::Late)
                        d.final = checked_pct_mul(d.final, grant.pct, "后置额外增伤");
            }, BattleCallbackCopy::Audited);
         
         
         
         
        register_default_damage_effect(
            DamagePhase::AMP,
            owner,
            DamageEffectCategory::AMP,
            [](BattleContext* ctx, int bucket_owner) {
                if (!ctx) {
                    return;
                }
                DamageSnapshot& damage = ctx->resolvedDamage;
                if (damage.attackerId < 0 || damage.attackerId > 1
                    || bucket_owner != damage.attackerId) {
                    return;
                }
                if (damage.final <= 0) {
                    return;
                }
                int pct = ctx->ws.damage_add_pct[bucket_owner];
                if (damage.isRed && !damage.isDirect) {
                    for (const auto& grant : ctx->attack_boost_grants[bucket_owner])
                        if (grant.stage == BoostStage::General) pct += grant.pct;
                }
                const int flat = ctx->ws.damage_add_flat[bucket_owner];
                if (pct == 0 && flat == 0) {
                    return;
                }
                damage.addPct += pct;    
                damage.final = checked_pct_mul(damage.final, pct, "battleContext 增伤乘加平顶") + flat;
                if (damage.final < 0) {
                    damage.final = 0;
                }
            }, BattleCallbackCopy::Audited);
    }
}

bool BattleContext::need_input() const {
    if (!is_empty) return false;
    switch (currentState) {
        case State::CHOOSE_AFTER_DEATH:
         
         
         
         
        if (seerRobot[0].elfPets[on_stage[0]].hp <= 0
            || seerRobot[1].elfPets[on_stage[1]].hp <= 0
        ) return true;
        else return false;
        case State::OPERATION_CHOOSE_SKILL_MEDICAMENT:
            return true;
        default:
            return false;
    }
}

void BattleContext::generateState() {
    this->failed_attempts = 0;
    if (currentState == State::FINISHED) {
        return;
    }

    const std::size_t index = find_state_index(currentState);
    if (index >= kLinearStateOrder.size()) {
        currentState = State::FINISHED;
        return;
    }

    if (index + 1 >= kLinearStateOrder.size()) {
        currentState = State::BATTLE_ROUND_COMPLETION;
        return;
    }

    currentState = kLinearStateOrder[index + 1];
}

 
 
 
void BattleContext::finish_battle() {
    const bool first_time = !finish_flag;
    finish_flag = true;
    if (first_time) {
         
         
        for (int side = 0; side < 2; ++side) {
            int alive = 0;
            for (int i = 0; i < 6; ++i) {
                if (seerRobot[side].elfPets[i].hp > 0) {
                    ++alive;
                }
            }
            finish_alive_snapshot[side] = alive;
        }
    }
    currentState = State::FINISHED;
    if (first_time && on_finish) {
        on_finish(*this);
    }
}

int BattleContext::settlement_alive_count(int side) const {
    if (side < 0 || side > 1) {
        return 0;
    }
    int alive;
    if (finish_alive_snapshot[side] >= 0) {
        alive = finish_alive_snapshot[side];
    } else {
        alive = 0;
        for (int i = 0; i < 6; ++i) {
            if (seerRobot[side].elfPets[i].hp > 0) {
                ++alive;
            }
        }
    }
     
     
    for (int i = 0; i < 6; ++i) {
        if (settlement_treated_alive[side][i] && seerRobot[side].elfPets[i].hp <= 0) {
            ++alive;
        }
    }
    return alive;
}

void BattleContext::back_to_last_state() {
    ++failed_attempts;
    if (MAX_ATTEMPTS && failed_attempts > MAX_ATTEMPTS) {
        currentState = State::FINISHED;
        return;
    }

    if (currentState == State::FINISHED) {
        currentState = State::BATTLE_ROUND_COMPLETION;
        return;
    }

    const std::size_t index = find_state_index(currentState);
    if (index == 0 || index >= kLinearStateOrder.size()) {
        currentState = State::GAME_START;
        return;
    }

    currentState = kLinearStateOrder[index - 1];
}

void BattleContext::registerEffect(State trigger, int owner, std::unique_ptr<ContinuousEffect> effect,
                                   EffectContainer container) {
     
    bucket_for(this, container).register_effect(trigger, owner, std::move(effect),
                                                round_effect_valid_id[owner]);
}

void BattleContext::clear_on_stage_abnormal_statuses(int robotId) {
    if (robotId < 0 || robotId > 1) {
        return;
    }
    abnormal_status_end_round[robotId].fill(0);
}

void BattleContext::clear_all_on_stage_abnormal_statuses() {
    clear_on_stage_abnormal_statuses(0);
    clear_on_stage_abnormal_statuses(1);
}

void BattleContext::cleanup_expired_effects() {
     
     
     
     
    skills_effects.cleanup(roundCount, round_effect_valid_id);
    soul_mark_effects.cleanup(roundCount, round_effect_valid_id);
    suit_effects.cleanup(roundCount, round_effect_valid_id);    
    passive_effects.cleanup(roundCount, round_effect_valid_id);

     
     
    event_center_.cleanup(roundCount, watcher_valid_id);

     
    rule_center_.cleanup(roundCount);
}

void BattleContext::advanceRound() {
    ++roundCount;
     
     
    skills_effects.cleanup(roundCount, round_effect_valid_id);
    soul_mark_effects.cleanup(roundCount, round_effect_valid_id);
}

 

int BattleContext::register_break_callback(int owner, int duration_rounds,
                                           std::function<void(BattleContext*)> fn) {
    if (owner < 0 || owner > 1) return -1;
     
    return event_center_.register_watcher(
        EventType::EVENT_BREAK,
        owner,
        roundCount,         
        duration_rounds,    
         true,      
        [fn = std::move(fn), owner](BattleContext* ctx, const BattleEvent& event) {
            if (event.target != owner) {
                return;   
            }
            fn(ctx);
        },
        WatcherScope::ON_STAGE,
        watcher_valid_id[owner]);
}

void BattleContext::remove_break_callback(int owner, int callback_id) {
    (void)owner;   
    event_center_.remove_watcher(callback_id);
}


void BattleContext::set_abnormal_status_end_round(int robotId, int statusId, int endRound) {
    if (robotId < 0 || robotId > 1 || !is_valid_abnormal_status_id(statusId)) {
        return;
    }
    abnormal_status_end_round[robotId][statusId] = endRound;
}

void BattleContext::apply_abnormal_status_for_rounds(int robotId, int statusId, int durationRounds) {
    if (durationRounds <= 0) {
        return;
    }
    set_abnormal_status_end_round(robotId, statusId, roundCount + durationRounds);
}

int BattleContext::get_abnormal_status_end_round(int robotId, int statusId) const {
    if (robotId < 0 || robotId > 1 || !is_valid_abnormal_status_id(statusId)) {
        return 0;
    }
    return abnormal_status_end_round[robotId][statusId];
}

bool BattleContext::has_active_abnormal_status(int robotId, int statusId) const {
    if (robotId < 0 || robotId > 1 || !is_valid_abnormal_status_id(statusId)) {
        return false;
    }
    return roundCount < abnormal_status_end_round[robotId][statusId];
}

 
 
 
 
 
 
 
static constexpr int kHpConsumeMarkSourceId = 999900001;

 
static EffectResult hp_consume_mark_settle_node(BattleContext* ctx, const EffectArgs& args) {
    if (ctx && args.int_count >= 1) {
        ctx->settle_hp_consume_marks(args.int_args[0]);
    }
    return EffectResult::kOk;
}

unsigned EventCenter::blocked_defeat_sides(BattleContext* c, const BattleEvent& e) {
    if (!c || e.target < 0 || e.target > 1 || e.slot < 0 || e.slot >= 6) return 0;
    const int victim = e.target, killer = 1 - victim;
    unsigned mask = duel_defeat::lost_duel(c, victim, e.slot) ? 1u << victim : 0;
     
    const auto& hit = c->last_landed_hit[victim][e.slot];
    const bool credited = e.actor == killer ||
        (e.actor < 0 && hit.valid && hit.round == c->roundCount && hit.actor == killer &&
         hit.actor_slot == c->on_stage[killer] && hit.amount > 0);
    if (credited && duel_defeat::lost_duel(c, killer, c->on_stage[killer])) mask |= 1u << killer;
    return mask;
}

static bool is_defeated_timing_state(State state) {
    return state == State::BATTLE_DEFEAT_STATUS
        || state == State::BATTLE_AFTER_DEFEATED;
}

 
 
 
 
 
 
static bool is_action_flow_state(State state) {
    const int id = static_cast<int>(state);
    return (id >= 6 && id <= 13) || (id >= 16 && id <= 23);
}

void BattleContext::execute_registered_actions(int robotId, State state) {
     
     
    if (robotId == -1 && state == State::BATTLE_OLD_ROUND_END_1) {
        for (int side : {host_side, challenger_side()}) {
            soul_mark_effects.execute_at(state, side, this);
            suit_effects.execute_at(state, side, this);
            skill_heal::Scope skill_source(this, side);
            skills_effects.execute_at(state, side, this);
        }
        for (int side : {host_side, challenger_side()})
            passive_effects.execute_at(state, side, this);
        return;
    }
    if (robotId == -1) {
         
        execute_registered_actions(host_side, state);
        execute_registered_actions(challenger_side(), state);
        return;
    }

     
     
     
    const bool acted =
        roundChoice[robotId][0] == static_cast<int>(BattleFsm::ActionType::SELECT_SKILL);
    const bool run_action_buckets = acted || !is_action_flow_state(state);

     
     
    const bool defeated_suppressed =
        (event_center_.defeat_effects_suppressed[robotId] && is_defeated_timing_state(state)) ||
        (((is_defeated_timing_state(state) && getPet(robotId).hp <= 0) ||
          ((state == State::BATTLE_OPPONENT_DEFEAT_STATUS || state == State::BATTLE_AFTER_DEFEATING_OPPONENT)
           && getPet(1 - robotId).hp <= 0)) && duel_defeat::lost_duel(this, robotId, on_stage[robotId]));

    if (run_action_buckets && !defeated_suppressed) {
         
         
        soul_mark_effects.execute_at(state, robotId, this);
        suit_effects.execute_at(state, robotId, this);
        skill_heal::Scope skill_source(this, robotId);
        skills_effects.execute_at(state, robotId, this);
    }
     
    if (!defeated_suppressed) {
        passive_effects.execute_at(state, robotId, this);
    }
}

 

void BattleContext::attach_hp_consume_mark(int marker_side, int marker_slot,
                                           int target_side, int target_slot) {
    if (marker_side < 0 || marker_side > 1 || target_side < 0 || target_side > 1 ||
        marker_slot < 0 || marker_slot >= 6 || target_slot < 0 || target_slot >= 6) {
        return;
    }
    for (const auto& mark : hp_consume_marks) {
        if (mark.marker_side == marker_side && mark.marker_slot == marker_slot &&
            mark.target_side == target_side && mark.target_slot == target_slot) {
            return;   
        }
    }
    if (seerRobot[target_side].elfPets[target_slot].hp <= 0) {
        return;   
    }
    hp_consume_marks.push_back(
        {marker_side, marker_slot, target_side, target_slot,  -1});

     
     
     
     
    static constexpr int kSettleEffectId = 1;   
    const EffectArgs args(std::vector<int>{marker_side});
    for (const State st : {State::BATTLE_FIRST_EXTRA_ACTION,
                           State::BATTLE_SECOND_EXTRA_ACTION}) {
        Effect wrapper(kSettleEffectId, 0, marker_side,  -1, args,
                       &hp_consume_mark_settle_node);
        auto ce = std::make_unique<ContinuousEffect>(
            wrapper, st, marker_side,  -1, roundCount);
        ce->source_id_ = kHpConsumeMarkSourceId;
         
         
         
         
        ce->scope_ = EffectScope::ON_STAGE;
        passive_effects.register_effect(st, marker_side, std::move(ce),
                                        round_effect_valid_id[marker_side]);
    }
}

void BattleContext::clear_hp_consume_marks(int side, int slot) {
    hp_consume_marks.erase(
        std::remove_if(hp_consume_marks.begin(), hp_consume_marks.end(),
                       [side, slot](const HpConsumeMark& m) {
                           return m.target_side == side && m.target_slot == slot;
                       }),
        hp_consume_marks.end());
}

void BattleContext::clear_hp_consume_marks_attached_by(int side, int slot) {
    hp_consume_marks.erase(
        std::remove_if(hp_consume_marks.begin(), hp_consume_marks.end(),
                       [side, slot](const HpConsumeMark& m) {
                           return m.marker_side == side && m.marker_slot == slot;
                       }),
        hp_consume_marks.end());
}

void BattleContext::settle_hp_consume_marks(int marker_side) {
    if (hp_consume_marks.empty()) {
        return;
    }
     
     
    const std::vector<HpConsumeMark> snapshot = hp_consume_marks;
    for (const HpConsumeMark& mark : snapshot) {
        if (mark.marker_side != marker_side || mark.last_settled_round == roundCount) {
            continue;   
        }
        ElfPet& target = seerRobot[mark.target_side].elfPets[mark.target_slot];
        if (target.hp <= 0) {
            continue;   
        }
         
         
        target.hp = 0;
        defeat_pet(this, mark.target_side, mark.target_slot, marker_side,
                   DefeatCause::HP_CONSUME);
         
        for (auto& m : hp_consume_marks) {
            if (m.marker_side == mark.marker_side && m.marker_slot == mark.marker_slot &&
                m.target_side == mark.target_side && m.target_slot == mark.target_slot) {
                m.last_settled_round = roundCount;
                break;
            }
        }
    }
     
    hp_consume_marks.erase(
        std::remove_if(hp_consume_marks.begin(), hp_consume_marks.end(),
                       [this](const HpConsumeMark& m) {
                           return seerRobot[m.target_side].elfPets[m.target_slot].hp <= 0;
                       }),
        hp_consume_marks.end());
}

 
 
 
static int displayed_status_round(const BattleContext& c, int side) {
    const bool pending = c.currentState == State::CHOOSE_AFTER_DEATH ||
        (c.currentState == State::FINISHED && (c.max_rounds <= 0 || c.roundCount < c.max_rounds));
    const bool alive = c.seerRobot[side].elfPets[c.on_stage[side]].hp > 0;
    return c.roundCount + int(pending && alive);
}

std::string BattleContext::getStateJson() const {
     
    auto append_skills = [](std::ostringstream& oss, const ElfPet& pet) {
        oss << "\"skills\":[";
        for (int i = 0; i < 5; ++i) {
            const auto& skill = pet.skills[i];
            oss << "{\"id\":" << skill.id
                << ",\"name\":\"" << skill.name
                << "\",\"pp\":" << skill.pp
                << ",\"maxPp\":" << skill.maxPP
                << "}";
            if (i < 4) {
                oss << ",";
            }
        }
        oss << "]";
    };

     
     
    auto json_escape = [](const std::string& s) -> std::string {
        std::string out;
        for (char c : s) {
            if (c == '"' || c == '\\') {
                out += '\\';
            }
            out += c;
        }
        return out;
    };
    auto append_abnormals = [this, &json_escape](std::ostringstream& oss, int robot_id) {
        oss << "\"abnormalStates\":[";
        bool first = true;
        for (int ab_id = 0; ab_id <= kOfficialAbnormalStatusMaxId; ++ab_id) {
            if (abnormal_status_end_round[robot_id][ab_id] <= displayed_status_round(*this, robot_id)) {
                continue;
            }
            if (!first) {
                oss << ",";
            }
            first = false;
            oss << "{\"id\":" << ab_id
                << ",\"name\":\"" << json_escape(abnormal_status_name_cn(ab_id))
                << "\",\"remaining\":" << (abnormal_status_end_round[robot_id][ab_id] - displayed_status_round(*this, robot_id))
                << "}";
        }
        oss << "]";
    };

     
     
     
     
    auto append_onstage_marks = [this, &json_escape](std::ostringstream& oss, int robot_id) {
        oss << "\"marks\":[";
        const int slot = on_stage[robot_id];
        bool first = true;
        if (slot >= 0 && slot < 6) {
            for (const Mark& m : seerRobot[robot_id].elfPets[slot].marks) {
                if (!first) {
                    oss << ",";
                }
                first = false;
                oss << "{\"id\":" << m.id
                    << ",\"name\":\"" << json_escape(m.name)
                    << "\",\"count\":" << m.count << "}";
            }
        }
        oss << "]";
    };
     
     
     
     
     
     
     
    auto append_effects_summary = [this](std::ostringstream& oss, int robot_id) {
        struct SummaryEntry {
            int effect_id = 0;
            int source_id = 0;
            int remaining = 0;
            int scope = 0;
            std::vector<int> args;
        };
        std::vector<SummaryEntry> entries;
        const auto collect = [&](const TimedBucket& bucket) {
            for (const auto& [state, per_player] : bucket.all()) {
                (void)state;
                for (const auto& [key, eff] : per_player[robot_id]) {
                    (void)key;
                    if (!eff || !eff->isRoundEffect() || eff->isActionOneShot()
                        || eff->isExpired(roundCount)) {
                        continue;
                    }
                    if (eff->scope_ == EffectScope::ON_STAGE
                        && eff->valid_id_ != round_effect_valid_id[robot_id]) {
                        continue;
                    }
                    SummaryEntry e;
                    e.effect_id = eff->getEffectId();
                    e.source_id = eff->source_id_;
                    e.remaining = eff->getDurationRounds()
                        - (roundCount - eff->getRegisteredRound());
                    e.scope = eff->scope_ == EffectScope::TEAM ? 1 : 0;
                    if (const Effect* pe = eff->getEffect(); pe && pe->args.int_count > 0) {
                        for (int ai = 0; ai < pe->args.int_count; ++ai) {
                            e.args.push_back(pe->args.int_args[ai]);
                        }
                    }
                    entries.push_back(std::move(e));
                }
            }
        };
        collect(skills_effects);
        collect(soul_mark_effects);
        collect(suit_effects);
        collect(updater_effects);
        std::sort(entries.begin(), entries.end(),
                  [](const SummaryEntry& a, const SummaryEntry& b) {
                      if (a.effect_id != b.effect_id) {
                          return a.effect_id < b.effect_id;
                      }
                      return a.source_id < b.source_id;
                  });
        oss << "\"effects\":{";
        oss << "\"round\":[";
        for (std::size_t i = 0; i < entries.size(); ++i) {
            const SummaryEntry& e = entries[i];
            if (i > 0) {
                oss << ",";
            }
            oss << "{\"effectId\":" << e.effect_id
                << ",\"sourceId\":" << e.source_id
                << ",\"remaining\":" << e.remaining
                << ",\"scope\":" << e.scope;
            if (!e.args.empty()) {
                oss << ",\"args\":[";
                for (std::size_t ai = 0; ai < e.args.size(); ++ai) {
                    if (ai > 0) {
                        oss << ",";
                    }
                    oss << e.args[ai];
                }
                oss << "]";
            }
            oss << "}";
        }
        oss << "],\"tickets\":[";
        bool first_ticket = true;
        for (const RuleTicket& t : rule_center_.entries()) {
            if (t.source_owner != robot_id || rule_center_.is_expired(t, roundCount)) {
                continue;
            }
            if (!first_ticket) {
                oss << ",";
            }
            first_ticket = false;
             
             
            int rounds = t.remaining_rounds;
            if (t.is_round_type() && is_pure_query_category(t.category)) {
                rounds -= std::max(0, roundCount - t.register_round);
            }
            oss << "{\"sourceEffectId\":" << t.source_effect_id
                << ",\"category\":" << static_cast<int>(t.category)
                << ",\"counts\":" << t.remaining_counts
                << ",\"rounds\":" << rounds << "}";
        }
        oss << "],\"watchers\":[";
         
         
         
         
         
         
        struct WatcherEntry {
            int event = 0;
            int start = 0;
            int rounds = 0;
            int remaining = 0;
            bool once = false;
            int scope = 0;
            int source_effect_id = 0;    
        };
        std::vector<WatcherEntry> wentries;
        for (const auto& [id, w] : event_center_.watchers()) {
            (void)id;
            if (w.owner != robot_id) {
                continue;
            }
            const bool permanent = w.duration_rounds == 0;
            if (!permanent && roundCount >= w.register_round + w.duration_rounds) {
                continue;
            }
            if (w.scope_ == WatcherScope::ON_STAGE
                && w.valid_id_ != watcher_valid_id[robot_id]) {
                continue;
            }
            WatcherEntry e;
            e.event = static_cast<int>(w.type);
            e.start = w.register_round;
            e.rounds = w.duration_rounds;
            e.remaining = permanent ? -1 : (w.register_round + w.duration_rounds - roundCount);
            e.once = w.once;
            e.scope = w.scope_ == WatcherScope::TEAM ? 1 : 0;
            e.source_effect_id = w.source_effect_id;
            wentries.push_back(e);
        }
        std::sort(wentries.begin(), wentries.end(),
                  [](const WatcherEntry& a, const WatcherEntry& b) {
                      if (a.event != b.event) {
                          return a.event < b.event;
                      }
                      return a.start < b.start;
                  });
        for (std::size_t i = 0; i < wentries.size(); ++i) {
            const WatcherEntry& w = wentries[i];
            if (i > 0) {
                oss << ",";
            }
            oss << "{\"event\":" << w.event
                << ",\"start\":" << w.start
                << ",\"rounds\":" << w.rounds
                << ",\"remaining\":" << w.remaining
                << ",\"once\":" << (w.once ? "true" : "false")
                << ",\"scope\":" << w.scope
                << ",\"sourceEffectId\":" << w.source_effect_id << "}";
        }
        oss << "]}";     
    };

    auto append_party = [this, &append_skills](std::ostringstream& oss, int robot_id) {
        oss << "\"party\":[";
        for (int slot = 0; slot < 6; ++slot) {
            const ElfPet& pet = seerRobot[robot_id].elfPets[slot];
            const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
            oss << "{"
                << "\"slot\":" << slot << ","
                << "\"id\":" << pet.id << ","
                << "\"name\":\"" << pet.name << "\","
                << "\"hp\":" << pet.hp << ","
                << "\"maxHp\":" << max_hp << ","
                << "\"alive\":" << (pet.hp > 0 ? "true" : "false") << ","
                << "\"onStage\":" << (on_stage[robot_id] == slot ? "true" : "false") << ",";
            append_skills(oss, pet);
            oss << "}";
            if (slot < 5) {
                oss << ",";
            }
        }
        oss << "]";
    };

    const bool wait_input_state = currentState == State::OPERATION_CHOOSE_SKILL_MEDICAMENT
        || currentState == State::CHOOSE_AFTER_DEATH;
    const bool waiting_input = wait_input_state && is_empty;
    const bool need_death_switch0 = waiting_input && currentState == State::CHOOSE_AFTER_DEATH
        && seerRobot[0].elfPets[on_stage[0]].hp <= 0;
    const bool need_death_switch1 = waiting_input && currentState == State::CHOOSE_AFTER_DEATH
        && seerRobot[1].elfPets[on_stage[1]].hp <= 0;

    std::ostringstream oss;
    oss << "{";
    oss << "\"uuid\":" << uuid << ",";
    oss << "\"round\":" << roundCount << ",";
    oss << "\"state\":" << static_cast<int>(currentState) << ",";
    oss << "\"stateName\":\"" << state_name_cn(currentState) << "\",";
    oss << "\"needInput\":" << (waiting_input ? "true" : "false") << ",";
    oss << "\"inputPlayer\":" << current_player_id_ << ",";
    oss << "\"needDeathSwitch\":{";
    oss << "\"player0\":" << (need_death_switch0 ? "true" : "false") << ",";
    oss << "\"player1\":" << (need_death_switch1 ? "true" : "false");
    oss << "},";

     
    oss << "\"player0\":{";
    oss << "\"onStage\":" << on_stage[0] << ",";
    const ElfPet& pet0 = seerRobot[0].elfPets[on_stage[0]];
    oss << "\"pet\":{";
    oss << "\"id\":" << pet0.id << ",";
    oss << "\"name\":\"" << pet0.name << "\",";
    oss << "\"hp\":" << pet0.hp << ",";
    oss << "\"maxHp\":" << pet0.numericalBase[NumericalPropertyIndex::HP] << ",";
    oss << "\"levels\":[";
    for (int i = 0; i < kAbilityLevelSlotCount; ++i) {
        oss << ability_levels[0][i];    
        if (i + 1 < kAbilityLevelSlotCount) oss << ",";
    }
    oss << "],";
    append_skills(oss, pet0);
    oss << "}";
    oss << ",";
    append_party(oss, 0);
    oss << ",";
    append_abnormals(oss, 0);
    oss << ",";
    append_onstage_marks(oss, 0);
    oss << ",";
    append_effects_summary(oss, 0);
    oss << "},";

     
    oss << "\"player1\":{";
    oss << "\"onStage\":" << on_stage[1] << ",";
    const ElfPet& pet1 = seerRobot[1].elfPets[on_stage[1]];
    oss << "\"pet\":{";
    oss << "\"id\":" << pet1.id << ",";
    oss << "\"name\":\"" << pet1.name << "\",";
    oss << "\"hp\":" << pet1.hp << ",";
    oss << "\"maxHp\":" << pet1.numericalBase[NumericalPropertyIndex::HP] << ",";
    oss << "\"levels\":[";
    for (int i = 0; i < kAbilityLevelSlotCount; ++i) {
        oss << ability_levels[1][i];    
        if (i + 1 < kAbilityLevelSlotCount) oss << ",";
    }
    oss << "],";
    append_skills(oss, pet1);
    oss << "}";
    oss << ",";
    append_party(oss, 1);
    oss << ",";
    append_abnormals(oss, 1);
    oss << ",";
    append_onstage_marks(oss, 1);
    oss << ",";
    append_effects_summary(oss, 1);
    oss << "},";

     
    oss << "\"lastActions\":{";
    oss << "\"player0\":{\"type\":" << ws.lastActionType[0] << ",\"index\":" << ws.lastActionIndex[0] << "},";
    oss << "\"player1\":{\"type\":" << ws.lastActionType[1] << ",\"index\":" << ws.lastActionIndex[1] << "}";
    oss << "},";

     
    oss << "\"damage\":{";
    oss << "\"pending\":{";
    oss << "\"attacker\":" << ws.pendingDamage.attackerId << ",";
    oss << "\"defender\":" << ws.pendingDamage.defenderId << ",";
    oss << "\"final\":" << ws.pendingDamage.final;
    oss << "},";
    oss << "\"resolved\":{";
    oss << "\"attacker\":" << ws.resolvedDamage.attackerId << ",";
    oss << "\"defender\":" << ws.resolvedDamage.defenderId << ",";
    oss << "\"final\":" << ws.resolvedDamage.final;
    oss << "}";
    oss << "}";

     
     
     
    oss << ",\"storage\":{";
    auto append_storage_summary = [&](std::ostringstream& oss,
                                      const std::map<int, std::any>& store,
                                      int robot, int slot, const char* container) {
        bool first = oss.tellp() == 0;
        for (const auto& [key, value] : store) {
            const auto* spec = display_reg::DisplayRegistry::instance().find_storage(key);
            if (spec == nullptr) {
                continue;
            }
            if (!first) {
                oss << ",";
            }
            first = false;
            DecodedValue dv;
            const bool ok = spec->decode != nullptr
                ? spec->decode(value, dv)
                : display_reg::DisplayRegistry::decode_generic(*spec, value, dv);
            oss << "{";
            if (robot >= 0) {
                oss << "\"robot\":" << robot << ",\"slot\":" << slot << ",";
            }
            oss << "\"key\":" << key
                << ",\"container\":\"" << container << "\""
                << ",\"name\":\"" << json_escape(spec->name_zh) << "\""
                << ",\"kind\":\"" << spec->kind << "\""
                << ",\"value\":\"" << (ok ? dv.text : "?") << "\"}";
        }
    };
    std::ostringstream battle_probe;
    append_storage_summary(battle_probe, plugin_storage, -1, -1, "battle");
    std::ostringstream pets_probe;
    for (int r = 0; r < 2; ++r) {
        for (int sl = 0; sl < 6; ++sl) {
            const ElfPet& pet = seerRobot[r].elfPets[sl];
            append_storage_summary(pets_probe, pet.soulmark_storage, r, sl, "soulmark");
            append_storage_summary(pets_probe, pet.on_stage_storage, r, sl, "onStage");
        }
    }
    oss << "\"battle\":[" << battle_probe.str() << "],\"pets\":["
        << pets_probe.str() << "]}";

    oss << "}";
    return oss.str();
}

std::string BattleContext::getFullStateJson() const {
     
    auto json_escape = [](const std::string& s) -> std::string {
        std::string out;
        out.reserve(s.size() + 8);
        for (char c : s) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default: out += c;
            }
        }
        return out;
    };

    auto append_skills_full = [&](std::ostringstream& oss, const ElfPet& pet) {
        oss << "\"skills\":[";
        for (int i = 0; i < 5; ++i) {
            const auto& skill = pet.skills[i];
            oss << "{"
                << "\"id\":" << skill.id << ","
                << "\"name\":\"" << json_escape(skill.name) << "\","
                << "\"pp\":" << skill.pp << ","
                << "\"maxPp\":" << skill.maxPP << ","
                << "\"power\":" << skill.power << ","
                << "\"accuracy\":" << skill.accuracy << ","
                << "\"type\":" << static_cast<int>(skill.type) << ","
                << "\"priority\":" << skill.priority << ","
                << "\"element\":[" << skill.element[0] << "," << skill.element[1] << "]"
                << "}";
            if (i < 4) oss << ",";
        }
        oss << "]";
    };

     
    auto append_medicine_stock = [&](std::ostringstream& oss, const MedicineStock& stock) {
        oss << "[";
        bool first = true;
        for (const auto& [item_id, count] : stock) {
            if (!first) oss << ",";
            first = false;
            oss << "{\"id\":" << item_id << ",\"count\":" << count << "}";
        }
        oss << "]";
    };

    auto append_pet_full = [&](std::ostringstream& oss, const ElfPet& pet, int slot, int robot_id) {        const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
        oss << "{"
            << "\"slot\":" << slot << ","
            << "\"id\":" << pet.id << ","
            << "\"name\":\"" << json_escape(pet.name) << "\","
            << "\"hp\":" << pet.hp << ","
            << "\"maxHp\":" << max_hp << ","
            << "\"alive\":" << (pet.hp > 0 ? "true" : "false") << ","
            << "\"onStage\":" << (on_stage[robot_id] == slot ? "true" : "false") << ","
             
             
            << "\"shield\":" << pet.shield_bank_.total() << ","
            << "\"cover\":" << pet.hood_bank_.total() << ","
            << "\"isLocked\":" << (pet.is_locked ? "true" : "false") << ","
            << "\"speedPriority\":" << pet.speed_priority << ",";
         
        oss << "\"stats\":{"
            << "\"attack\":" << pet.numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK] << ","
            << "\"specialAttack\":" << pet.numericalProperties[NumericalPropertyIndex::SPECIAL_ATTACK] << ","
            << "\"defense\":" << pet.numericalProperties[NumericalPropertyIndex::DEFENSE] << ","
            << "\"specialDefense\":" << pet.numericalProperties[NumericalPropertyIndex::SPECIAL_DEFENSE] << ","
            << "\"speed\":" << pet.numericalProperties[NumericalPropertyIndex::SPEED] << ","
            << "\"hp\":" << pet.numericalProperties[NumericalPropertyIndex::HP]
            << "},";
        oss << "\"baseStats\":{"
            << "\"attack\":" << pet.numericalBase[NumericalPropertyIndex::PHYSICAL_ATTACK] << ","
            << "\"specialAttack\":" << pet.numericalBase[NumericalPropertyIndex::SPECIAL_ATTACK] << ","
            << "\"defense\":" << pet.numericalBase[NumericalPropertyIndex::DEFENSE] << ","
            << "\"specialDefense\":" << pet.numericalBase[NumericalPropertyIndex::SPECIAL_DEFENSE] << ","
            << "\"speed\":" << pet.numericalBase[NumericalPropertyIndex::SPEED] << ","
            << "\"hp\":" << pet.numericalBase[NumericalPropertyIndex::HP]
            << "},";
        oss << "\"levels\":[";
        for (int i = 0; i < kAbilityLevelSlotCount; ++i) {
            oss << ability_levels[robot_id][i];    
            if (i + 1 < kAbilityLevelSlotCount) oss << ",";
        }
        oss << "],";
        oss << "\"elementalAttributes\":[" << pet.elementalAttributes[0] << "," << pet.elementalAttributes[1] << "],";
        oss << "\"soulSeal\":" << pet.soulSeal << ",";
        oss << "\"gender\":" << static_cast<int>(pet.gender) << ",";
        oss << "\"soulMark\":{"
            << "\"id\":" << pet.soulMark.id << ","
            << "\"name\":\"" << json_escape(pet.soulMark.name) << "\""
            << "},";
        append_skills_full(oss, pet);
         
        oss << ",\"marks\":[";
        for (size_t m = 0; m < pet.marks.size(); ++m) {
            oss << "{\"id\":" << pet.marks[m].id
                << ",\"name\":\"" << json_escape(pet.marks[m].name)
                << "\",\"count\":" << pet.marks[m].count << "}";
            if (m + 1 < pet.marks.size()) oss << ",";
        }
        oss << "]";
         
        oss << ",\"abnormalStates\":[";
        bool first_ab = true;
        for (int ab_id = 0; ab_id <= kOfficialAbnormalStatusMaxId; ++ab_id) {
            if (abnormal_status_end_round[robot_id][ab_id] > displayed_status_round(*this, robot_id)) {
                int remaining = abnormal_status_end_round[robot_id][ab_id] - displayed_status_round(*this, robot_id);
                if (!first_ab) oss << ",";
                first_ab = false;
                oss << "{\"id\":" << ab_id
                    << ",\"name\":\"" << json_escape(abnormal_status_name_cn(ab_id))
                    << "\",\"remaining\":" << remaining << "}";
            }
        }
        oss << "]";
        oss << "}";
    };

     
    std::ostringstream oss;
    oss << "{";

     
    oss << "\"uuid\":" << uuid << ",";
    oss << "\"round\":" << roundCount << ",";
    oss << "\"state\":" << static_cast<int>(currentState) << ",";
    oss << "\"stateName\":\"" << state_name_cn(currentState) << "\",";
    oss << "\"needInput\":" << (need_input() ? "true" : "false") << ",";
    oss << "\"inputPlayer\":" << current_player_id_ << ",";

     
    oss << "\"debug\":{"
        << "\"stepMode\":" << (debug_step_mode ? "true" : "false") << ","
        << "\"breakpoints\":[";
    {
        bool first = true;
        for (int bp : breakpoints) {
            if (!first) oss << ",";
            first = false;
            oss << bp;
        }
    }
    oss << "]},";

     
    const bool need_ds0 = currentState == State::CHOOSE_AFTER_DEATH && is_empty &&
        seerRobot[0].elfPets[on_stage[0]].hp <= 0;
    const bool need_ds1 = currentState == State::CHOOSE_AFTER_DEATH && is_empty &&
        seerRobot[1].elfPets[on_stage[1]].hp <= 0;
    oss << "\"needDeathSwitch\":{\"player0\":" << (need_ds0 ? "true" : "false")
        << ",\"player1\":" << (need_ds1 ? "true" : "false") << "},";

     
    oss << "\"player0\":{";
    oss << "\"onStage\":" << on_stage[0] << ",";
    oss << "\"medicines\":";
    append_medicine_stock(oss, seerRobot[0].medicines);
    oss << ",";
    oss << "\"aliveCount\":" << seerRobot[0].allive() << ",";
    oss << "\"party\":[";
    for (int slot = 0; slot < 6; ++slot) {
        append_pet_full(oss, seerRobot[0].elfPets[slot], slot, 0);
        if (slot < 5) oss << ",";
    }
    oss << "],";
     
    oss << "\"abnormalStatusEndRounds\":{";
    {
        bool first = true;
        for (int s = 0; s < kOfficialAbnormalStatusSlotCount; ++s) {
            int end = abnormal_status_end_round[0][s];
            if (end > 0) {
                if (!first) oss << ",";
                first = false;
                oss << "\"" << s << "\":" << end;
            }
        }
    }
    oss << "}";
    oss << "},";

     
    oss << "\"player1\":{";
    oss << "\"onStage\":" << on_stage[1] << ",";
    oss << "\"medicines\":";
    append_medicine_stock(oss, seerRobot[1].medicines);
    oss << ",";
    oss << "\"aliveCount\":" << seerRobot[1].allive() << ",";
    oss << "\"party\":[";
    for (int slot = 0; slot < 6; ++slot) {
        append_pet_full(oss, seerRobot[1].elfPets[slot], slot, 1);
        if (slot < 5) oss << ",";
    }
    oss << "],";
    oss << "\"abnormalStatusEndRounds\":{";
    {
        bool first = true;
        for (int s = 0; s < kOfficialAbnormalStatusSlotCount; ++s) {
            int end = abnormal_status_end_round[1][s];
            if (end > 0) {
                if (!first) oss << ",";
                first = false;
                oss << "\"" << s << "\":" << end;
            }
        }
    }
    oss << "}";
    oss << "},";

     
    oss << "\"workspace\":{";
    oss << "\"preemptiveRight\":\"" << (preemptive_right == PreemptiveRight::SEER_ROBOT_1 ? "player0"
            : preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? "player1" : "none") << "\",";
    oss << "\"preemptiveLevel\":[" << ws.preemptive_level[0] << "," << ws.preemptive_level[1] << "],";
    oss << "\"roundChoice\":[";
    oss << "{\"player0\":{\"type\":" << ws.roundChoice[0][0] << ",\"index\":" << ws.roundChoice[0][1] << "}},";
    oss << "{\"player1\":{\"type\":" << ws.roundChoice[1][0] << ",\"index\":" << ws.roundChoice[1][1] << "}}";
    oss << "],";
    oss << "\"lastActions\":[";
    oss << "{\"player0\":{\"type\":" << ws.lastActionType[0] << ",\"index\":" << ws.lastActionIndex[0] << "}},";
    oss << "{\"player1\":{\"type\":" << ws.lastActionType[1] << ",\"index\":" << ws.lastActionIndex[1] << "}}";
    oss << "],";
    oss << "\"damage\":{";
    oss << "\"pending\":{\"attacker\":" << ws.pendingDamage.attackerId
        << ",\"defender\":" << ws.pendingDamage.defenderId
        << ",\"final\":" << ws.pendingDamage.final
        << ",\"isCrit\":" << (ws.pendingDamage.isCrit ? "true" : "false")
        << ",\"isTrueDamage\":" << (ws.pendingDamage.isTrueDamage ? "true" : "false") << "},";
    oss << "\"resolved\":{\"attacker\":" << ws.resolvedDamage.attackerId
        << ",\"defender\":" << ws.resolvedDamage.defenderId
        << ",\"final\":" << ws.resolvedDamage.final
        << ",\"isCrit\":" << (ws.resolvedDamage.isCrit ? "true" : "false")
        << ",\"isTrueDamage\":" << (ws.resolvedDamage.isTrueDamage ? "true" : "false") << "}";
    oss << "},";
    oss << "\"damageReduce\":{";
    oss << "\"player0Add\":[" << ws.damage_reduce_add[0][0] << "," << ws.damage_reduce_add[0][1]
        << "," << ws.damage_reduce_add[0][2] << "," << ws.damage_reduce_add[0][3] << "],";
    oss << "\"player0Mul\":[" << ws.damage_reduce_mul[0][0] << "," << ws.damage_reduce_mul[0][1]
        << "," << ws.damage_reduce_mul[0][2] << "," << ws.damage_reduce_mul[0][3] << "],";
    oss << "\"player1Add\":[" << ws.damage_reduce_add[1][0] << "," << ws.damage_reduce_add[1][1]
        << "," << ws.damage_reduce_add[1][2] << "," << ws.damage_reduce_add[1][3] << "],";
    oss << "\"player1Mul\":[" << ws.damage_reduce_mul[1][0] << "," << ws.damage_reduce_mul[1][1]
        << "," << ws.damage_reduce_mul[1][2] << "," << ws.damage_reduce_mul[1][3] << "]";
    oss << "},";
    oss << "\"viewLevels\":{"
        << "\"player0\":[" << ws.view_levels[0][0] << "," << ws.view_levels[0][1] << "," << ws.view_levels[0][2]
        << "," << ws.view_levels[0][3] << "," << ws.view_levels[0][4] << "," << ws.view_levels[0][5] << "],"
        << "\"player1\":[" << ws.view_levels[1][0] << "," << ws.view_levels[1][1] << "," << ws.view_levels[1][2]
        << "," << ws.view_levels[1][3] << "," << ws.view_levels[1][4] << "," << ws.view_levels[1][5] << "]"
        << "},";
    oss << "\"battleAttrs\":{"
        << "\"player0\":[" << ws.battle_attrs[0][NumericalPropertyIndex::PHYSICAL_ATTACK]
        << "," << ws.battle_attrs[0][NumericalPropertyIndex::SPECIAL_ATTACK]
        << "," << ws.battle_attrs[0][NumericalPropertyIndex::DEFENSE]
        << "," << ws.battle_attrs[0][NumericalPropertyIndex::SPECIAL_DEFENSE]
        << "," << ws.battle_attrs[0][NumericalPropertyIndex::SPEED]
        << "," << ws.battle_attrs[0][NumericalPropertyIndex::HP] << "],"
        << "\"player1\":[" << ws.battle_attrs[1][NumericalPropertyIndex::PHYSICAL_ATTACK]
        << "," << ws.battle_attrs[1][NumericalPropertyIndex::SPECIAL_ATTACK]
        << "," << ws.battle_attrs[1][NumericalPropertyIndex::DEFENSE]
        << "," << ws.battle_attrs[1][NumericalPropertyIndex::SPECIAL_DEFENSE]
        << "," << ws.battle_attrs[1][NumericalPropertyIndex::SPEED]
        << "," << ws.battle_attrs[1][NumericalPropertyIndex::HP] << "]"
        << "},";
     
     
     
    oss << "\"views\":{"
        << "\"skillPowerView\":{"
        << "\"player0\":{" << "\"value\":" << ws.skill_power_view[0].value
        << ",\"rewritten\":" << (ws.skill_power_view[0].rewritten ? "true" : "false") << "},"
        << "\"player1\":{" << "\"value\":" << ws.skill_power_view[1].value
        << ",\"rewritten\":" << (ws.skill_power_view[1].rewritten ? "true" : "false") << "}"
        << "},";
    oss << "\"skillElementView\":{"
        << "\"player0\":[" << ws.skill_element_view[0][0] << "," << ws.skill_element_view[0][1] << "],"
        << "\"player1\":[" << ws.skill_element_view[1][0] << "," << ws.skill_element_view[1][1] << "]"
        << "},";
    oss << "\"skillTypeView\":[" << ws.skill_type_view[0] << "," << ws.skill_type_view[1] << "],";
    oss << "\"petElementView\":{"
        << "\"player0\":[" << ws.view_elementalAttributes[0][0] << "," << ws.view_elementalAttributes[0][1] << "],"
        << "\"player1\":[" << ws.view_elementalAttributes[1][0] << "," << ws.view_elementalAttributes[1][1] << "]"
        << "},";
    oss << "\"mustCrit\":[" << (ws.must_crit[0] ? "true" : "false") << ","
        << (ws.must_crit[1] ? "true" : "false") << "],";
    oss << "\"ignoreShield\":[" << (ws.ignore_shield[0] ? "true" : "false") << ","
        << (ws.ignore_shield[1] ? "true" : "false") << "]";
    oss << "},";
    oss << "\"attackCredentials\":{"
        << "\"player0\":{\"valid\":" << (ws.attack_credential[0].valid ? "true" : "false")
        << ",\"ignoreAttackImmunity\":" << (ws.attack_credential[0].ignore_attack_immunity ? "true" : "false")
        << ",\"ignoreDamageLimit\":" << (ws.attack_credential[0].ignore_damage_limit ? "true" : "false")
        << ",\"forceExecute\":" << (ws.attack_credential[0].force_execute ? "true" : "false")
        << ",\"mustHit\":" << (ws.attack_credential[0].must_hit ? "true" : "false")
        << ",\"level\":" << ws.attack_credential[0].level << "},"
        << "\"player1\":{\"valid\":" << (ws.attack_credential[1].valid ? "true" : "false")
        << ",\"ignoreAttackImmunity\":" << (ws.attack_credential[1].ignore_attack_immunity ? "true" : "false")
        << ",\"ignoreDamageLimit\":" << (ws.attack_credential[1].ignore_damage_limit ? "true" : "false")
        << ",\"forceExecute\":" << (ws.attack_credential[1].force_execute ? "true" : "false")
        << ",\"mustHit\":" << (ws.attack_credential[1].must_hit ? "true" : "false")
        << ",\"level\":" << ws.attack_credential[1].level << "}"
        << "},";
    oss << "\"critHappened\":[" << (crit_happened[0] ? "true" : "false") << ","
        << (crit_happened[1] ? "true" : "false") << "],";
    oss << "\"executingSkillSlot\":[" << executing_skill_slot(0) << "," << executing_skill_slot(1) << "],";
     
    oss << "\"skillResolution\":{";
    oss << "\"player0Ready\":" << (ws.skill_resolution_ready[0] ? "true" : "false") << ",";
    oss << "\"player1Ready\":" << (ws.skill_resolution_ready[1] ? "true" : "false") << ",";
    oss << "\"player0Used\":" << (ws.skill_used[0] ? "true" : "false") << ",";
    oss << "\"player1Used\":" << (ws.skill_used[1] ? "true" : "false") << ",";
    oss << "\"player0Attacked\":" << (ws.has_attacked[0] ? "true" : "false") << ",";
    oss << "\"player1Attacked\":" << (ws.has_attacked[1] ? "true" : "false");
    oss << "}";
    oss << "},";

     
    auto append_effect_table = [&](std::ostringstream& oss, const TimedBucket& bucket) {
        oss << "{";
        bool first_state = true;
        for (const auto& [state, per_player] : bucket.all()) {
            for (int p = 0; p < 2; ++p) {
                if (per_player[p].empty()) continue;
                if (!first_state) oss << ",";
                first_state = false;
                oss << "\"" << static_cast<int>(state) << "_p" << p << "\":{";
                oss << "\"state\":" << static_cast<int>(state) << ",";
                oss << "\"stateName\":\"" << state_name_cn(state) << "\",";
                oss << "\"player\":" << p << ",";
                oss << "\"count\":" << per_player[p].size() << ",";
                oss << "\"effects\":[";
                size_t ei = 0;
                for (const auto& [key, eff] : per_player[p]) {
                    (void)key;
                     
                     
                     
                     
                    const bool invalidated = eff->scope_ == EffectScope::ON_STAGE
                        && eff->valid_id_ != round_effect_valid_id[p];
                    oss << "{"
                        << "\"effectId\":" << eff->getEffectId() << ","
                        << "\"owner\":" << eff->owner() << ","
                        << "\"sourceId\":" << eff->source_id_ << ","
                        << "\"scope\":" << (eff->scope_ == EffectScope::TEAM ? 1 : 0) << ","
                        << "\"isExpired\":" << (eff->isExpired(roundCount) ? "true" : "false") << ","
                        << "\"isRoundEffect\":" << (eff->isRoundEffect() ? "true" : "false") << ","
                        << "\"once\":" << (eff->once_ ? "true" : "false") << ","
                        << "\"actionOneShot\":" << (eff->isActionOneShot() ? "true" : "false") << ","
                        << "\"invalidated\":" << (invalidated ? "true" : "false") << ","
                        << "\"duration\":" << eff->getDurationRounds() << ","
                        << "\"registeredRound\":" << eff->getRegisteredRound();
                     
                     
                     
                    if (const Effect* e = eff->getEffect(); e && e->args.int_count > 0) {
                        oss << ",\"args\":[";
                        for (int ai = 0; ai < e->args.int_count; ++ai) {
                            if (ai) oss << ",";
                            oss << e->args.int_args[ai];
                        }
                        oss << "]";
                    }
                    oss << "}";
                    if (ei + 1 < per_player[p].size()) oss << ",";
                    ++ei;
                }
                oss << "]}";
            }
        }
        oss << "}";
    };

    oss << "\"skillEffects\":";
    append_effect_table(oss, skills_effects);
    oss << ",\"soulMarkEffects\":";
    append_effect_table(oss, soul_mark_effects);
    oss << ",\"suitEffects\":";
    append_effect_table(oss, suit_effects);
    oss << ",\"updaterEffects\":";
    append_effect_table(oss, updater_effects);
    oss << ",";   

     
     
     
     
     
     
    oss << "\"ruleTickets\":[";
    {
        bool first_ticket = true;
        for (const RuleTicket& t : rule_center_.entries()) {
            if (!first_ticket) oss << ",";
            first_ticket = false;
            oss << "{"
                << "\"category\":" << static_cast<int>(t.category) << ","
                << "\"subtype\":" << t.subtype << ","
                << "\"sourceOwner\":" << t.source_owner << ","
                << "\"sourceSlot\":" << t.source_slot << ","
                << "\"sourceEffectId\":" << t.source_effect_id << ","
                << "\"target\":" << t.target << ","
                << "\"scope\":" << (t.scope == EffectScope::TEAM ? 1 : 0) << ","
                << "\"grantId\":" << t.source_id << ","
                << "\"counts\":" << t.remaining_counts << ","
                << "\"rounds\":" << t.remaining_rounds << ","
                << "\"registerRound\":" << t.register_round << ","
                << "\"expired\":" << (rule_center_.is_expired(t, roundCount) ? "true" : "false") << ","
                << "\"soul\":" << (t.soul ? "true" : "false") << ","
                << "\"tier\":" << t.tier;
             
            if (is_immunity_category(t.category)) {
                oss << ",\"coverage\":" << t.coverage
                    << ",\"anomalyMask\":" << t.anomaly_mask
                    << ",\"conditional\":" << (t.anomaly_condition || t.anomaly_roll ? "true" : "false");
            } else if (t.category == RuleCategory::SEAL) {
                oss << ",\"penetrable\":" << (t.penetrable ? "true" : "false")
                    << ",\"consumedWhenPierced\":" << (t.consumed_when_pierced ? "true" : "false")
                    << ",\"conditional\":" << (t.condition ? "true" : "false");
            } else if (is_penetrate_category(t.category)) {
                oss << ",\"penLevel\":" << t.pen_level
                    << ",\"ignoreAttackImmunity\":" << (t.pen_ignore_attack_immunity ? "true" : "false")
                    << ",\"ignoreDamageLimit\":" << (t.pen_ignore_damage_limit ? "true" : "false");
            } else if (t.category == RuleCategory::CHANCE_GATE) {
                oss << ",\"thresholdPct\":" << t.chance_threshold_pct
                    << ",\"belowResult\":" << t.chance_below_result
                    << ",\"aboveResult\":" << t.chance_above_result
                    << ",\"sourceMask\":" << t.chance_source_mask;
            } else if (t.category == RuleCategory::ATTACH_BAN) {
                oss << ",\"coverage\":" << t.coverage;
            } else if (t.category == RuleCategory::ANOMALY_POOL_MOD) {
                oss << ",\"poolMod\":" << (t.pool_mod ? "true" : "false");
            }
            oss << "}";
        }
    }
    oss << "],";

     
     
     
     
     
    oss << "\"storage\":{";
    bool first_storage = true;   
    auto append_storage_list = [&](std::ostringstream& oss,
                                   const std::map<int, std::any>& store,
                                   int robot, int slot, const char* container,
                                   bool registered_only) {
        for (const auto& [key, value] : store) {
            const auto* spec = display_reg::DisplayRegistry::instance().find_storage(key);
            if (registered_only && spec == nullptr) {
                continue;
            }
            if (!first_storage) {
                oss << ",";
            }
            first_storage = false;
            oss << "{\"key\":" << key
                << ",\"container\":\"" << container << "\"";
            if (robot >= 0) {
                oss << ",\"robot\":" << robot << ",\"slot\":" << slot;
            }
            if (spec == nullptr) {
                oss << ",\"registered\":false}";
                continue;
            }
            oss << ",\"name\":\"" << json_escape(spec->name_zh)
                << "\",\"kind\":\"" << spec->kind << "\"";
            DecodedValue dv;
            const bool ok = spec->decode != nullptr
                ? spec->decode(value, dv)
                : display_reg::DisplayRegistry::decode_generic(*spec, value, dv);
            oss << ",\"value\":\"" << (ok ? dv.text : "?") << "\"}";
        }
    };
    oss << "\"battle\":[";
    append_storage_list(oss, plugin_storage, -1, -1, "battle", false);
    oss << "],\"pets\":[";
    first_storage = true;
    for (int r = 0; r < 2; ++r) {
        for (int sl = 0; sl < 6; ++sl) {
            const ElfPet& pet = seerRobot[r].elfPets[sl];
            append_storage_list(oss, pet.soulmark_storage, r, sl, "soulmark", false);
            append_storage_list(oss, pet.on_stage_storage, r, sl, "onStage", false);
        }
    }
    oss << "]},";

     
    oss << "\"operationLog\":\"" << json_escape(operation_log_) << "\",";

     
    oss << "\"bufferInfo\":{"
        << "\"isEmpty\":" << (is_empty ? "true" : "false") << ","
        << "\"bufferSize\":" << m_buffer.size()
        << "},";

     
    oss << "\"operationCollected\":{"
        << "\"player0\":" << (operation_collected[0] ? "true" : "false") << ","
        << "\"player1\":" << (operation_collected[1] ? "true" : "false")
        << "}";

    oss << "}";
    return oss.str();
}
