#pragma once

#include "snowstorm/core/Movement.hpp"
#include "snowstorm/core/Tick.hpp"
#include <array>
#include <cstddef>
#include <vector>

namespace snowstorm
{
enum class BuildStatus { Ready, Cooldown, Limit, Blocked, Dead, Stunned, Finished };
enum class ObstacleKind { Tree, BulbedTree, Snowman };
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
    Tick slideUntil{0};
    Tick slideReady{0};
    Vector2 slideDirection{};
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
};
struct Impact
{
    Vector2 position;
    Tick expiresAt;
};
struct MatchRules
{
    int scoreLimit{10};
    Tick duration{5 * 60 * ticksPerSecond};
};
enum class MatchResult { Playing, Draw, Player1, Player2 };

class World
{
public:
    static constexpr float arenaSize = 24.0F;
    static constexpr float playerRadius = 0.35F;
    static constexpr float playerSpeed = 4.0F;
    static constexpr float obstacleMin = 10.0F;
    static constexpr float obstacleMax = 14.0F;
    static constexpr float snowballRadius = 0.10F;
    static constexpr float snowballSpeed = 12.0F;
    static constexpr Tick throwCooldown = 15;
    static constexpr Tick respawnDelay = 90;
    static constexpr Tick protectionDuration = 30;
    static constexpr Tick snowballLifetime = 60;
    static constexpr Tick buildCooldown = 150;
    static constexpr Tick wallLifetime = 300;
    static constexpr std::size_t maxWallsPerPlayer = 2;
    static constexpr float propRadius = 0.65F;
    static constexpr Tick bulbStunDuration = 24;
    static constexpr Tick snowmanWindup = 15;
    static constexpr Tick snowmanCooldown = 90;
    static constexpr Tick slideDuration = 12;
    static constexpr Tick slideCooldown = 90;
    static constexpr float slideSpeed = 8.0F;
    // Environment projectiles damage players but award no elimination points.
    static constexpr std::size_t environmentOwner = 2;

    explicit World(MatchRules rules = {});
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
    [[nodiscard]] const std::array<ArenaObstacle, 6>& obstacles() const noexcept;
    [[nodiscard]] BuildPlacement buildPlacement(std::size_t player) const;
    [[nodiscard]] const std::vector<Impact>& impacts() const noexcept;
    [[nodiscard]] Tick tick() const noexcept;
    [[nodiscard]] Tick remainingTicks() const noexcept;
    [[nodiscard]] MatchResult result() const noexcept;

private:
    [[nodiscard]] bool canOccupy(Vector2 position) const noexcept;
    void respawn(std::size_t player);
    void advanceSnowballs();
    void touchObstacle(std::size_t obstacle, std::size_t player, bool bumped);
    void advanceObstacles();
    std::array<Player, 2> players_;
    std::vector<Snowball> snowballs_;
    std::vector<SnowWall> walls_;
    std::vector<Impact> impacts_;
    std::array<ArenaObstacle, 6> obstacles_{{
        {3, {6,8}, ObstacleKind::Snowman}, {4, {18,16}, ObstacleKind::Snowman},
        {5, {17,8}, ObstacleKind::Tree}, {6, {7,16}, ObstacleKind::Tree},
        {7, {12,6}, ObstacleKind::BulbedTree}, {8, {12,18}, ObstacleKind::BulbedTree}
    }};
    MatchRules rules_;
    MatchResult result_{MatchResult::Playing};
    Tick tick_{0};
    std::uint64_t nextEntityId_{9};
};
} // namespace snowstorm
