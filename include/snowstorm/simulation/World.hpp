#pragma once

#include "snowstorm/core/Movement.hpp"
#include "snowstorm/simulation/Arena.hpp"
#include "snowstorm/simulation/Weather.hpp"
#include "snowstorm/core/Tick.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <type_traits>
#include <vector>

namespace snowstorm
{
enum class BuildStatus { Ready, Cooldown, Limit, Blocked, Dead, Stunned, Finished };
struct ArenaObstacle
{
    std::uint64_t id;
    Vector2 center;
    ObstacleKind kind;
    bool bulbsIntact{true};
    Tick reactionAt{0};
    Tick reactionReady{0};
    Vector2 reactionTarget{};
    Tick shatteredUntil{0};
    Tick bulbsReady{0};
    Tick snowShedAt{0}; // Latest player projectile hit; presentation sheds current powder.
};
struct BuildPlacement
{
    Vector2 center;
    BuildStatus status;
};
enum class MatchMode { FreeForAll, KingOfTheHill, LastSnowmanStanding, CaptureTheFlag };
[[nodiscard]] constexpr bool validPlayerCount(MatchMode mode, std::size_t count) noexcept
{
    return count>=2 && count<=maxPlayers && (mode!=MatchMode::CaptureTheFlag || count%2==0);
}
[[nodiscard]] constexpr std::size_t flagTeam(std::size_t slot) noexcept { return slot%2; }
struct Flag
{
    Vector2 home{}, position{};
    std::optional<std::size_t> carrier;
    Tick returnAt{};
    [[nodiscard]] bool atHome() const noexcept { return !carrier && !returnAt; }
};
enum class PowerUp { None, GiantSnowball, TripleShot, FrostShield, QuickBuild };
[[nodiscard]] constexpr std::string_view powerUpName(PowerUp power) noexcept
{
    switch (power)
    {
    case PowerUp::GiantSnowball: return "GIANT SNOWBALL";
    case PowerUp::TripleShot: return "TRIPLE SHOT";
    case PowerUp::FrostShield: return "FROST SHIELD";
    case PowerUp::QuickBuild: return "QUICK BUILD";
    default: return "";
    }
}
struct ActivePower
{
    PowerUp kind{PowerUp::None};
    Tick expiresAt{};
    unsigned throwsRemaining{};
};
struct Hill
{
    Vector2 center;
    Vector2 next;
    Tick movesAt;
    std::array<Tick, maxPlayers> progress{};
    unsigned occupants{}; // One bit per player slot.
    [[nodiscard]] bool contested() const noexcept { return (occupants & (occupants-1))!=0; }
    [[nodiscard]] std::optional<std::size_t> capturer() const noexcept
    {
        for (std::size_t slot=0;slot<maxPlayers;++slot)
            if (occupants==(1U<<slot)) return slot;
        return std::nullopt;
    }
};
struct Present
{
    Vector2 center;
    PowerUp kind;
    Tick spawnedAt;
};
struct Player
{
    Vector2 position;
    Vector2 facing;
    int health{3};
    int lives{3};
    int score{0};
    Tick throwReady{0};
    Tick buildReady{0};
    Tick buildStartedAt{0};
    Tick buildFeedbackUntil{0};
    BuildStatus lastBuildStatus{BuildStatus::Ready};
    Tick respawnAt{0};
    Tick knockedOutAt{0};
    Tick protectedUntil{0};
    Tick stunnedUntil{0};
    Tick duckUntil{0}; // Shot-triggered bulb reaction: opponent projectiles pass overhead.
    Tick slideUntil{0};
    Tick slideReady{0};
    Vector2 slideDirection{};
    unsigned slideShotsRemaining{0};
    ActivePower power{};
};
struct Snowball
{
    std::uint64_t id;
    Vector2 position;
    Vector2 velocity;
    std::size_t owner;
    Tick expiresAt;
    float radius{0.10F};
    PowerUp power{PowerUp::None};
};
struct SnowWall
{
    std::uint64_t id;
    Vector2 center;
    std::size_t owner;
    Tick expiresAt;
    int health{3};
    unsigned meltRemaining{wallMeltCapacity};
};
struct Impact
{
    Vector2 position;
    Tick expiresAt;
};
enum class SlideBalance { Classic, Tactical };
struct MatchRules
{
    int scoreLimit{10};
    Tick duration{5 * 60 * ticksPerSecond};
    SlideBalance slideBalance{SlideBalance::Classic};
    WeatherMode weather{WeatherMode::Clear};
    std::uint32_t weatherSeed{0};
    MatchMode mode{MatchMode::FreeForAll};
    bool presentDrops{mode==MatchMode::KingOfTheHill};
    std::uint32_t objectiveSeed{0};
    std::size_t playerCount{2};
    [[nodiscard]] constexpr Tick slideCooldownTicks() const noexcept
    {
        return slideBalance==SlideBalance::Tactical ? 150 : 90;
    }
    [[nodiscard]] constexpr unsigned slideRapidShots() const noexcept
    {
        return slideBalance==SlideBalance::Tactical ? 1 : 3;
    }
};
enum class MatchResult { Playing, Draw, Player1, Player2, Player3, Player4, TeamA, TeamB };
[[nodiscard]] constexpr MatchResult slotResult(std::size_t slot) noexcept
{
    return static_cast<MatchResult>(static_cast<int>(MatchResult::Player1)+slot);
}
[[nodiscard]] constexpr bool hasWinner(MatchResult result) noexcept
{
    return result>=MatchResult::Player1 && result<=MatchResult::Player4;
}
[[nodiscard]] constexpr bool hasTeamWinner(MatchResult result) noexcept
{
    return result==MatchResult::TeamA || result==MatchResult::TeamB;
}
[[nodiscard]] constexpr std::size_t winnerSlot(MatchResult result) noexcept
{
    return static_cast<std::size_t>(static_cast<int>(result)-static_cast<int>(MatchResult::Player1));
}
enum class HitOutcome { Damage, SlideBlock, Protected, ShieldBlock };
struct PlayerHit
{
    std::size_t player;
    std::size_t owner;
    HitOutcome outcome;
    PowerUp power{PowerUp::None};
};

struct PlayerMatchStats
{
    unsigned throws{}, projectiles{}, hits{}, knockouts{}, knockedOut{}, walls{}, dodges{};
    std::array<unsigned,4> powers{};
    Tick captureTicks{}, survivalTicks{};
    [[nodiscard]] unsigned presents() const noexcept
    {
        return powers[0]+powers[1]+powers[2]+powers[3];
    }
    [[nodiscard]] double accuracy() const noexcept
    {
        return projectiles ? static_cast<double>(hits)/projectiles : 0.0;
    }
};

enum class MatchEnd { Playing, ScoreLimit, TimeLimit, LastSurvivor, NoSurvivors };
[[nodiscard]] constexpr std::string_view matchEndName(MatchEnd reason) noexcept
{
    switch (reason)
    {
    case MatchEnd::ScoreLimit: return "score_limit";
    case MatchEnd::TimeLimit: return "time_limit";
    case MatchEnd::LastSurvivor: return "last_survivor";
    case MatchEnd::NoSurvivors: return "no_survivors";
    default: return "playing";
    }
}
struct MatchStats
{
    std::array<PlayerMatchStats,maxPlayers> players{};
    Tick contestedTicks{}, longestScoreGap{}, lastScoreChange{};
};

class World
{
public:
    static constexpr float arenaSize = 24.0F;
    static constexpr float hillRadius = 1.6F;
    static constexpr Tick hillPointTicks = ticksPerSecond;
    static constexpr Tick hillMoveTicks = 450;
    static constexpr Tick hillWarningTicks = 60;
    static constexpr float presentRadius = 0.45F;
    static constexpr Tick presentInterval = 240;
    static constexpr Tick powerDuration = 360;
    static constexpr float giantRadius = 0.22F;
    static constexpr Tick quickBuildCooldown = 75;
    static constexpr float playerRadius = 0.35F;
    static constexpr float playerSpeed = 4.0F;
    static constexpr float snowballRadius = 0.10F;
    static constexpr float snowballSpeed = 12.0F;
    static constexpr Tick throwCooldown = 15;
    static constexpr Tick respawnDelay = 90;
    static constexpr Tick protectionDuration = 30;
    static constexpr Tick snowballLifetime = 60;
    static constexpr Tick buildCooldown = 150;
    static constexpr Tick wallLifetime = clearWallLifetime;
    static constexpr std::size_t maxWallsPerPlayer = 3;
    static constexpr float propRadius = holidayPropRadius;
    static constexpr Tick bulbStunDuration = 24;
    static constexpr Tick bulbRechargeDuration = 10 * ticksPerSecond;
    static constexpr Tick snowmanWindup = 15;
    static constexpr Tick snowmanCooldown = 90;
    // Clear-weather baseline: 3.2 units over 1.2 seconds.
    static constexpr Tick slideDuration = weatherSlideDuration(WeatherKind::Clear);
    static constexpr Tick slideCooldown = MatchRules{}.slideCooldownTicks();
    static constexpr unsigned slideShotAllowance = MatchRules{}.slideRapidShots();
    static constexpr float slideSpeed = playerSpeed * (2.0F / 3.0F);
    // Environment projectiles damage players but award no elimination points.
    static constexpr std::size_t environmentOwner = maxPlayers;

    static constexpr float flagRadius=.85F;
    static constexpr Tick flagReturnDelay=10*ticksPerSecond;
    [[nodiscard]] bool captureTheFlag() const noexcept { return rules_.mode==MatchMode::CaptureTheFlag; }
    [[nodiscard]] const std::array<Flag,2>& flags() const noexcept { return flags_; }
    [[nodiscard]] int teamScore(std::size_t team) const noexcept;
    [[nodiscard]] bool allies(std::size_t a, std::size_t b) const noexcept
    {
        return captureTheFlag() && a<players_.size() && b<players_.size() && flagTeam(a)==flagTeam(b);
    }

    explicit World(MatchRules rules = {}, Arena arena = defaultArena());
    // Each true throw/build/slide flag is a single press, consumed on this tick only.
    void step(const std::array<Vector2, maxPlayers>& movement,
              const std::array<bool, maxPlayers>& throws = {},
              const std::array<bool, maxPlayers>& builds = {},
              const std::array<Vector2, maxPlayers>& aim = {},
              const std::array<bool, maxPlayers>& twinStick = {},
              const std::array<bool, maxPlayers>& slides = {});
    // Expand fixed-size inputs from callers that only command a subset of slots.
    template<std::size_t N>
    void step(const std::array<Vector2, N>& movement,
              const std::array<bool, N>& throws = {},
              const std::array<bool, N>& builds = {},
              const std::array<Vector2, N>& aim = {},
              const std::array<bool, N>& twinStick = {},
              const std::array<bool, N>& slides = {})
    {
        static_assert(N <= maxPlayers);
        const auto expand=[](const auto& source) {
            std::array<typename std::decay_t<decltype(source)>::value_type, maxPlayers> result{};
            std::copy(source.begin(),source.end(),result.begin());
            return result;
        };
        step(expand(movement),expand(throws),expand(builds),expand(aim),expand(twinStick),expand(slides));
    }
    [[nodiscard]] const std::vector<Player>& players() const noexcept;
    [[nodiscard]] const std::vector<Snowball>& snowballs() const noexcept;
    [[nodiscard]] const std::vector<SnowWall>& walls() const noexcept;
    // Natural melts accepted on the latest tick; destroyed walls never enter this list.
    [[nodiscard]] const std::vector<Vector2>& meltedWalls() const noexcept { return meltedWalls_; }
    [[nodiscard]] WeatherState weather() const noexcept { return weatherAt(rules_.weather,rules_.weatherSeed,tick_); }
    [[nodiscard]] const std::vector<ArenaObstacle>& obstacles() const noexcept;
    [[nodiscard]] BuildPlacement buildPlacement(std::size_t player) const;
    [[nodiscard]] const std::vector<Impact>& impacts() const noexcept;
    // Contacts accepted on the latest simulation tick; presentation never infers their cause.
    [[nodiscard]] const std::vector<PlayerHit>& playerHits() const noexcept { return playerHits_; }
    [[nodiscard]] const Arena& arena() const noexcept;
    [[nodiscard]] const MatchRules& rules() const noexcept;
    [[nodiscard]] const std::optional<Hill>& hill() const noexcept { return hill_; }
    [[nodiscard]] bool hillMoveImminent() const noexcept
    {
        return hill_ && hill_->movesAt>tick_ && hill_->movesAt-tick_<=hillWarningTicks;
    }
    [[nodiscard]] const std::optional<Present>& present() const noexcept { return present_; }
    [[nodiscard]] Tick tick() const noexcept;
    [[nodiscard]] Tick remainingTicks() const noexcept;
    [[nodiscard]] MatchResult result() const noexcept;

    [[nodiscard]] const MatchStats& stats() const noexcept { return stats_; }
    [[nodiscard]] MatchEnd endReason() const noexcept { return endReason_; }

private:
    MatchStats stats_{};
    MatchEnd endReason_{MatchEnd::Playing};
    [[nodiscard]] bool canOccupy(Vector2 position) const noexcept;
    void respawn(std::size_t player);
    void advanceSnowballs();
    void touchObstacle(std::size_t obstacle, std::size_t player, bool bumped);
    void advanceObstacles();
    void initializeObjectives();
    void updateHill();
    void updateFlags();
    std::array<Flag,2> flags_{};
    void updatePresent();
    [[nodiscard]] std::uint32_t objectiveRandom(std::uint32_t& state) const noexcept;
    std::vector<Vector2> hillPoints_;
    std::vector<Vector2> giftPoints_;
    std::optional<Hill> hill_;
    std::optional<Present> present_;
    std::size_t nextHill_{};
    std::uint32_t hillRandom_{};
    std::uint32_t giftRandom_{};
    Arena arena_;
    std::vector<Player> players_;
    std::vector<Snowball> snowballs_;
    std::vector<SnowWall> walls_;
    std::vector<Vector2> meltedWalls_;
    std::vector<Impact> impacts_;
    std::vector<PlayerHit> playerHits_;
    std::vector<ArenaObstacle> obstacles_;
    MatchRules rules_;
    MatchResult result_{MatchResult::Playing};
    Tick tick_{0};
    std::uint64_t nextEntityId_{9};
};
} // namespace snowstorm
