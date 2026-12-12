#pragma once

#include "snowstorm/core/Movement.hpp"
#include "snowstorm/simulation/Arena.hpp"
#include "snowstorm/simulation/Weather.hpp"
#include "snowstorm/core/Tick.hpp"
#include <array>
#include <cstddef>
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
struct Player
{
    Vector2 position;
    Vector2 facing;
    int health{3};
    int score{0};
    Tick throwReady{0};
    Tick buildReady{0};
    Tick buildFeedbackUntil{0};
    BuildStatus lastBuildStatus{BuildStatus::Ready};
    Tick respawnAt{0};
    Tick protectedUntil{0};
    Tick stunnedUntil{0};
    Tick duckUntil{0}; // Shot-triggered bulb reaction: opponent projectiles pass overhead.
    Tick slideUntil{0};
    Tick slideReady{0};
    Vector2 slideDirection{};
    unsigned slideShotsRemaining{0};
};
struct Snowball
{
    std::uint64_t id;
    Vector2 position;
    Vector2 velocity;
    std::size_t owner;
    Tick expiresAt;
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
enum class MatchMode { Points, LastSnowmanStanding };
struct MatchRules
{
    int scoreLimit{10};
    Tick duration{5 * 60 * ticksPerSecond};
    SlideBalance slideBalance{SlideBalance::Classic};
    WeatherMode weather{WeatherMode::Clear};
    std::uint32_t weatherSeed{0};
    MatchMode mode{MatchMode::Points};
    [[nodiscard]] constexpr Tick slideCooldownTicks() const noexcept
    {
        return slideBalance==SlideBalance::Tactical ? 150 : 90;
    }
    [[nodiscard]] constexpr unsigned slideRapidShots() const noexcept
    {
        return slideBalance==SlideBalance::Tactical ? 1 : 3;
    }
};
enum class MatchResult { Playing, Draw, Player1, Player2 };
enum class HitOutcome { Damage, SlideBlock, Protected };
struct PlayerHit
{
    std::size_t player;
    std::size_t owner;
    HitOutcome outcome;
};

class World
{
public:
    static constexpr float arenaSize = 24.0F;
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
    static constexpr std::size_t environmentOwner = 2;

    explicit World(MatchRules rules = {}, Arena arena = defaultArena());
    // Each true throw/build/slide flag is a single press, consumed on this tick only.
    void step(const std::array<Vector2, 2>& movement,
              const std::array<bool, 2>& throws = {},
              const std::array<bool, 2>& builds = {},
              const std::array<Vector2, 2>& aim = {},
              const std::array<bool, 2>& twinStick = {},
              const std::array<bool, 2>& slides = {});
    [[nodiscard]] const std::array<Player, 2>& players() const noexcept;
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
    [[nodiscard]] Tick tick() const noexcept;
    [[nodiscard]] Tick remainingTicks() const noexcept;
    [[nodiscard]] MatchResult result() const noexcept;

private:
    [[nodiscard]] bool canOccupy(Vector2 position) const noexcept;
    void respawn(std::size_t player);
    void advanceSnowballs();
    void touchObstacle(std::size_t obstacle, std::size_t player, bool bumped);
    void advanceObstacles();
    Arena arena_;
    std::array<Player, 2> players_;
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
