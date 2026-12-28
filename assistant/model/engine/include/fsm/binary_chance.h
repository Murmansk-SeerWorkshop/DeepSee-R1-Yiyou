#pragma once

#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

#include <fsm/state.h>

class ParsedEffectProgram;

 
 
 
enum class BinaryChanceEdge { ConditionFailed, RollFailed, Success, Immune, Blocked, Other };

enum class ChanceSiteKind { Weighted, ParsedPercent, ForcedExpel, NativeSkill, SoulMark, Engine, Trait, Suit };
 
 
enum class EngineChanceRule {
    Accuracy, CriticalHit, Blinded, Distraction, MedicineTie, SpeedTie,
    AnomalyResistance, ComboCount, AnomalyApplication, RandomAnomaly,
    DerivedAnomaly, TicketsAnomaly, AnomalyImmunity, PeriodicAnomaly, SkillSeal,
    AnomalyDuration,
};
enum class ChanceSingleton { SkipDraw, ConsumeDraw };

struct ChanceRange {
    int low;
    int high;
    bool operator==(const ChanceRange&) const = default;
};
 
 
 
 
enum class ChanceDraw { Uniform, LegacyModulo, LegacySlotRejection };

struct ChanceOption {
    int id;
    std::uint32_t weight;
    bool operator==(const ChanceOption&) const = default;
};

struct BinaryChancePoint {
    std::shared_ptr<const ParsedEffectProgram> program;
    std::vector<int> arguments;
    int root_index = -1;
    int unit_index = -1;
    bool skip_root_condition = false;
    std::vector<BinaryChanceEdge> path;
    int round = 0;
    State state = State::GAME_START;
    int actor = -1;
    int target = -1;
    int percent = 0;   

    ChanceSiteKind kind = ChanceSiteKind::Weighted;
    int rule_id = 0;   
    int subsite_id = 0;   
    ChanceDraw draw = ChanceDraw::Uniform;
    std::vector<ChanceOption> options;   
    std::optional<ChanceRange> range;    

    bool operator==(const BinaryChancePoint&) const = default;
};

using ChancePoint = BinaryChancePoint;

inline ChancePoint chance_site(ChanceSiteKind kind, int rule, int subsite, int actor, int target) {
    ChancePoint site;
    site.kind = kind;
    site.rule_id = rule;
    site.subsite_id = subsite;
    site.actor = actor;
    site.target = target;
    return site;
}

inline ChancePoint engine_chance(EngineChanceRule rule, int subsite, int actor, int target) {
    return chance_site(ChanceSiteKind::Engine, static_cast<int>(rule), subsite, actor, target);
}
struct ChancePick {
    ChancePoint point;
    int outcome;   
};

class ChanceResolver {
public:
    virtual ~ChanceResolver() = default;
     
     
    virtual bool should_enumerate(const ChancePoint&) const { return true; }
    virtual int choose(const ChancePoint&) = 0;
     
    virtual void record_sample(const ChancePoint&, int  ) {}
};

struct BinaryChanceChoice {
    BinaryChancePoint point;
    bool outcome;
};

 
 
class BinaryPathResolver {
public:
    virtual ~BinaryPathResolver() = default;
    virtual bool choose(const BinaryChancePoint&) = 0;
};

struct BinaryChanceReplay {
    std::vector<BinaryChanceChoice> prefix;
    std::size_t cursor = 0;
     
     
    BinaryPathResolver* resolver = nullptr;
     
    ChanceResolver* weighted_resolver = nullptr;
     
     
    std::unique_ptr<ChanceResolver> owned_resolver;
     
     
    std::uint64_t classified_draws = 0;  
    std::uint64_t sampled_draws = 0;     
     
     
    std::exception_ptr control_error;
};

 
struct BinaryChanceNeeded { BinaryChancePoint point; };

struct BinaryChanceMismatch : std::runtime_error {
    using std::runtime_error::runtime_error;
};
