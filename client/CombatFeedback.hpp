#pragma once

#include "WeatherFeedback.hpp"
#include "Particles.hpp"
#include "snowstorm/simulation/World.hpp"
#include <array>
#include <tweeny/tweeny.h>
#include <vector>

namespace snowstorm
{
struct PlayerFeedback
{
    float recoil{0};
    float flash{0};
    float scorePop{0};
    bool moving{false};
    // Cosmetic stride follows distance travelled, including proportional sticks.
    static constexpr float strideLength = 2.0F;
    static constexpr Tick throwDuration = 9;
    float stride{0}; // Normalized eight-pose walk cycle, [0,1).
    Tick idleTicks{0};
    Tick throwTicks{0}; // Remaining accepted-shot follow-through, never an input delay.
    Tick animationTick{0};
    Tick slideTicks{0}; // Elapsed ticks since this slide was accepted.
};
enum class NoticeKind
{
    None,
    Hit,
    SnowmanHit,
    SlideBlock,
    Protected,
    TreeShot,
    TreeBump,
    ShieldBlock,
    GiantHit,
    TripleHit
};
struct CombatNotice
{
    NoticeKind kind{NoticeKind::None};
    Tick until{0};
};
enum class ArcadeCue
{
    Throw,
    Slide,
    Hit,
    Knockout,
    Build,
    Shatter,
    Respawn,
    Finish
};
struct ArcadeEvent
{
    ArcadeCue cue;
    Vector2 position;
    std::size_t player;
};
struct SnowBurst
{
    ArcadeEvent event;
    Tick born;
};
struct WallPuddle
{
    Vector2 center;
    Tick born;
    static constexpr Tick lifetime = 5 * ticksPerSecond;
};
class CombatFeedback
{
  public:
    void reset(const World &world);
    // Called once after every simulation tick, never from rendering.
    void observe(const World &world);
    [[nodiscard]] const Particles& particles() const { return particles_; }
    [[nodiscard]] std::array<PlayerFeedback, maxPlayers> values() const;
    [[nodiscard]] const std::vector<ArcadeEvent> &events() const
    {
        return events_;
    }
    [[nodiscard]] const std::vector<SnowBurst> &bursts() const
    {
        return bursts_;
    }
    [[nodiscard]] const std::vector<WallPuddle> &puddles() const
    {
        return puddles_;
    }
    [[nodiscard]] const std::array<CombatNotice, maxPlayers> &notices() const
    {
        return notices_;
    }
    [[nodiscard]] const WeatherFeedback &weather() const
    {
        return weather_;
    }

  private:
    struct Track
    {
        tweeny::tween<float> recoil = tweeny::from(0.0F).to(0.0F).during(1U).build();
        tweeny::tween<float> flash = tweeny::from(0.0F).to(0.0F).during(1U).build();
        tweeny::tween<float> score = tweeny::from(0.0F).to(0.0F).during(1U).build();
        float stride{0};
        Tick idleTicks{0};
        Tick throwUntil{0};
        Tick slideTicks{0};
    };
    std::array<Track, maxPlayers> tracks_;
    std::vector<Player> previous_{};
    Tick tick_{0};
    MatchResult result_{MatchResult::Playing};
    std::vector<ArenaObstacle> props_;
    std::vector<ArcadeEvent> events_;
    std::vector<SnowBurst> bursts_;
    std::vector<WallPuddle> puddles_;
    std::array<CombatNotice, maxPlayers> notices_{};
    std::array<bool, maxPlayers> moving_{};
    WeatherFeedback weather_;
    Particles particles_;
};
} // namespace snowstorm
