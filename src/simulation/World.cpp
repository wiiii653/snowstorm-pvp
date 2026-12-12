#include "snowstorm/simulation/World.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
using snowstorm::Vector2;
constexpr float miss = 2.0F;
float circleHit(Vector2 start, Vector2 delta, Vector2 center, float radius)
{
    const Vector2 offset{start.x - center.x, start.y - center.y};
    const float c = offset.x * offset.x + offset.y * offset.y - radius * radius;
    if (c <= 0) return 0;
    const float a = delta.x * delta.x + delta.y * delta.y;
    if (a == 0) return miss;
    const float b = offset.x * delta.x + offset.y * delta.y;
    const float discriminant = b * b - a * c;
    if (discriminant < 0) return miss;
    const float t = (-b - std::sqrt(discriminant)) / a;
    return t >= 0 && t <= 1 ? t : miss;
}
float boxHit(Vector2 start, Vector2 delta, Vector2 low, Vector2 high)
{
    float enter = 0;
    float leave = 1;
    const std::array<float, 2> s{start.x, start.y}, d{delta.x, delta.y};
    const std::array<float, 2> lo{low.x, low.y}, hi{high.x, high.y};
    for (std::size_t axis = 0; axis < 2; ++axis)
    {
        if (d[axis] == 0)
        {
            if (s[axis] < lo[axis] || s[axis] > hi[axis]) return miss;
            continue;
        }
        const float a = (lo[axis] - s[axis]) / d[axis];
        const float b = (hi[axis] - s[axis]) / d[axis];
        enter = std::max(enter, std::min(a, b));
        leave = std::min(leave, std::max(a, b));
        if (enter > leave) return miss;
    }
    return enter;
}
// Sweep a circle against the actual rounded expansion, including corner arcs.
float coverHit(Vector2 start, Vector2 delta, Vector2 low, Vector2 high)
{
    constexpr float r = snowstorm::World::snowballRadius;
    float t = std::min(boxHit(start, delta, {low.x-r, low.y}, {high.x+r, high.y}),
                       boxHit(start, delta, {low.x, low.y-r}, {high.x, high.y+r}));
    for (const Vector2 corner : std::array<Vector2, 4>{{low, {low.x, high.y}, {high.x, low.y}, high}})
        t = std::min(t, circleHit(start, delta, corner, r));
    return t;
}
bool circleOverlaps(Vector2 p, float radius, Vector2 low, Vector2 high)
{
    const float dx = p.x-std::clamp(p.x, low.x, high.x);
    const float dy = p.y-std::clamp(p.y, low.y, high.y);
    return dx*dx+dy*dy < radius*radius;
}

float boundaryHit(Vector2 start, Vector2 delta)
{
    constexpr float lo = snowstorm::World::snowballRadius;
    constexpr float hi = snowstorm::World::arenaSize - lo;
    const Vector2 end{start.x + delta.x, start.y + delta.y};
    float t = miss;
    if (end.x < lo) t = std::min(t, (lo-start.x)/delta.x);
    if (end.x > hi) t = std::min(t, (hi-start.x)/delta.x);
    if (end.y < lo) t = std::min(t, (lo-start.y)/delta.y);
    if (end.y > hi) t = std::min(t, (hi-start.y)/delta.y);
    return t;
}
} // namespace

namespace snowstorm
{
World::World(MatchRules rules, Arena arena)
    : arena_(std::move(arena)), players_{}, rules_(rules)
{
    validateArena(arena_);
    obstacles_.reserve(arena_.props.size());
    for (const auto& prop : arena_.props)
    {
        obstacles_.push_back({prop.id, prop.center, prop.kind});
        nextEntityId_ = std::max(nextEntityId_, static_cast<std::uint64_t>(prop.id)+1);
    }
    for (std::size_t i=0;i<players_.size();++i)
    {
        auto& p=players_[i];
        p.position=arena_.spawns[i].position;
        const double dx=arena_.width/2-p.position.x, dy=arena_.height/2-p.position.y;
        const double length=std::hypot(dx,dy);
        p.facing=length>0 ? Vector2{static_cast<float>(dx/length),static_cast<float>(dy/length)} : Vector2{1,0};
    }
    if (rules.mode!=MatchMode::Points && rules.mode!=MatchMode::LastSnowmanStanding)
        throw std::invalid_argument("Unknown match mode");
    if (rules.scoreLimit <= 0 || rules.duration == 0)
        throw std::invalid_argument("Match score limit and duration must be positive");
    if (rules.slideBalance!=SlideBalance::Classic && rules.slideBalance!=SlideBalance::Tactical)
        throw std::invalid_argument("Unknown slide balance");
    if (!validWeatherMode(rules.weather)) throw std::invalid_argument("Unknown weather mode");
    snowballs_.reserve(16);
    impacts_.reserve(16);
    playerHits_.reserve(16);
    walls_.reserve(4);
    meltedWalls_.reserve(2*maxWallsPerPlayer);
}
bool World::canOccupy(Vector2 position) const noexcept
{
    if (position.x < playerRadius || position.y < playerRadius ||
        position.x > arenaSize-playerRadius || position.y > arenaSize-playerRadius) return false;
    for (const auto& o:arena_.obstacles)
        if (circleOverlaps(position, playerRadius, o.minimum, o.maximum)) return false;
    for (const auto& wall : walls_)
        if (wall.health > 0 && circleOverlaps(position, playerRadius,
            {wall.center.x-0.5F, wall.center.y-0.5F}, {wall.center.x+0.5F, wall.center.y+0.5F}))
            return false;
    for (const auto& obstacle : obstacles_)
        if (std::hypot(position.x-obstacle.center.x, position.y-obstacle.center.y) <
            playerRadius+propRadius) return false;
    return true;
}
BuildPlacement World::buildPlacement(std::size_t index) const
{
    const auto& p = players_.at(index);
    const Vector2 center{std::floor(p.position.x+p.facing.x)+0.5F,
                         std::floor(p.position.y+p.facing.y)+0.5F};
    if (result_ != MatchResult::Playing) return {center, BuildStatus::Finished};
    if (p.health == 0) return {center, BuildStatus::Dead};
    if (tick_ < p.stunnedUntil) return {center, BuildStatus::Stunned};
    if (tick_ < p.buildReady) return {center, BuildStatus::Cooldown};
    const auto count = std::count_if(walls_.begin(), walls_.end(),
        [index](const auto& w) { return w.owner == index && w.health > 0; });
    if (static_cast<std::size_t>(count) >= maxWallsPerPlayer) return {center, BuildStatus::Limit};
    const Vector2 low{center.x-0.5F,center.y-0.5F}, high{center.x+0.5F,center.y+0.5F};
    if (low.x < 0 || low.y < 0 || high.x > arenaSize || high.y > arenaSize)
        return {center, BuildStatus::Blocked};
    for (const auto& o:arena_.obstacles)
        if (low.x<o.maximum.x && high.x>o.minimum.x && low.y<o.maximum.y && high.y>o.minimum.y)
            return {center, BuildStatus::Blocked};
    for (const auto& obstacle : obstacles_)
        if (circleOverlaps(obstacle.center, propRadius, low, high))
            return {center, BuildStatus::Blocked};
    for (const auto& other : players_)
        if (other.health > 0 && circleOverlaps(other.position, playerRadius, low, high))
            return {center, BuildStatus::Blocked};
    for (const auto& spawn : arena_.spawns)
        if (circleOverlaps(spawn.position, playerRadius, low, high)) return {center, BuildStatus::Blocked};
    for (const auto& wall : walls_)
        if (wall.health > 0 && std::abs(center.x-wall.center.x) < 1 && std::abs(center.y-wall.center.y) < 1)
            return {center, BuildStatus::Blocked};
    return {center, BuildStatus::Ready};
}

void World::respawn(std::size_t index)
{
    const auto& other = players_[1-index];
    float best = -1;
    Vector2 selected = arena_.spawns[0].position;
    for (const auto& spawn : arena_.spawns)
    {
        const auto point=spawn.position;
        if (!canOccupy(point)) continue;
        const float dx = point.x-other.position.x, dy = point.y-other.position.y;
        const float distance = other.health > 0 ? dx*dx+dy*dy : 0;
        if (other.health > 0 && distance < 4*playerRadius*playerRadius) continue;
        if (distance > best) { best = distance; selected = point; }
    }
    if (best < 0) return; // Retry on the next tick if no valid spawn is available.
    auto& p = players_[index];
    p.position = selected;
    const double dx=arena_.width/2-selected.x, dy=arena_.height/2-selected.y;
    const double length=std::hypot(dx,dy);
    p.facing=length>0 ? Vector2{static_cast<float>(dx/length),static_cast<float>(dy/length)} : Vector2{1,0};
    p.health = 3;
    p.respawnAt = 0;
    p.protectedUntil = tick_+protectionDuration;
    p.throwReady = tick_;
    p.stunnedUntil = 0;
    p.duckUntil = 0;
    p.slideUntil = 0;
    p.slideDirection = {};
    p.slideShotsRemaining = 0;
}
void World::touchObstacle(std::size_t index, std::size_t player, bool bumped)
{
    auto& obstacle = obstacles_[index];
    if (!bumped && player < players_.size() && obstacle.kind != ObstacleKind::Snowman)
        obstacle.snowShedAt = tick_;
    if (obstacle.kind == ObstacleKind::BulbedTree && obstacle.bulbsIntact)
    {
        obstacle.bulbsIntact = false;
        obstacle.shatteredUntil = tick_+bulbStunDuration;
        obstacle.bulbsReady = tick_+bulbRechargeDuration;
        if (player < players_.size() && players_[player].health > 0)
        {
            players_[player].stunnedUntil = tick_+bulbStunDuration;
            players_[player].duckUntil = bumped ? 0 : tick_+bulbStunDuration;
            players_[player].slideUntil = tick_;
            players_[player].slideShotsRemaining = 0;
        }
    }
    if (obstacle.kind == ObstacleKind::Snowman && player < players_.size() &&
        tick_ >= obstacle.reactionReady)
    {
        obstacle.reactionTarget = players_[player].position;
        obstacle.reactionAt = tick_+snowmanWindup;
        obstacle.reactionReady = tick_+snowmanCooldown;
    }
}
void World::advanceObstacles()
{
    for (auto& obstacle : obstacles_)
    {
        if (obstacle.reactionAt == 0 || tick_ < obstacle.reactionAt) continue;
        obstacle.reactionAt = 0;
        const Vector2 offset{obstacle.reactionTarget.x-obstacle.center.x,
                             obstacle.reactionTarget.y-obstacle.center.y};
        const float length = std::hypot(offset.x, offset.y);
        if (length == 0) continue;
        const Vector2 direction{offset.x/length, offset.y/length};
        constexpr float launchDistance = propRadius+snowballRadius+0.05F;
        snowballs_.push_back({nextEntityId_++,
            {obstacle.center.x+direction.x*launchDistance, obstacle.center.y+direction.y*launchDistance},
            {direction.x*snowballSpeed, direction.y*snowballSpeed}, environmentOwner,
            tick_+snowballLifetime});
    }
}
void World::advanceSnowballs()
{
    const auto wind=weather().wind;
    // Insertion order is monotonically increasing projectile ID order.
    for (auto& ball : snowballs_)
    {
        if (tick_ >= ball.expiresAt) continue;
        ball.velocity.x+=wind.x/ticksPerSecond;
        ball.velocity.y+=wind.y/ticksPerSecond;
        const Vector2 delta{ball.velocity.x / ticksPerSecond, ball.velocity.y / ticksPerSecond};
        float hit=boundaryHit(ball.position,delta);
        for (const auto& o:arena_.obstacles) hit=std::min(hit,coverHit(ball.position,delta,o.minimum,o.maximum));
        std::size_t hitWall = walls_.size();
        std::size_t hitObstacle = obstacles_.size();
        for (std::size_t i = 0; i < obstacles_.size(); ++i)
        {
            const float t = circleHit(ball.position, delta, obstacles_[i].center,
                                      propRadius+snowballRadius);
            if (t < hit) { hit = t; hitObstacle = i; }
        }
        for (std::size_t i = 0; i < walls_.size(); ++i)
        {
            const auto& wall = walls_[i];
            if (wall.health == 0) continue;
            const float t = coverHit(ball.position, delta,
                {wall.center.x-0.5F,wall.center.y-0.5F}, {wall.center.x+0.5F,wall.center.y+0.5F});
            if (t < hit) { hit = t; hitWall = i; hitObstacle = obstacles_.size(); }
        }
        std::size_t victim = players_.size();
        for (std::size_t i = 0; i < players_.size(); ++i)
        {
            if (i == ball.owner || players_[i].health == 0) continue;
            if (ball.owner < players_.size() && tick_ < players_[i].duckUntil) continue;
            const float t = circleHit(ball.position, delta, players_[i].position,
                                      playerRadius+snowballRadius);
            // Geometry takes precedence for equal-time contact; lower player ID wins ties.
            if (t < hit) { hit = t; victim = i; hitWall = walls_.size(); hitObstacle = obstacles_.size(); }
        }
        if (hit <= 1)
        {
            const Vector2 position{ball.position.x+delta.x*hit, ball.position.y+delta.y*hit};
            impacts_.push_back({position, tick_+8});
            ball.expiresAt = tick_;
            if (hitWall < walls_.size()) --walls_[hitWall].health;
            if (hitObstacle < obstacles_.size()) touchObstacle(hitObstacle, ball.owner, false);
            if (victim < players_.size())
            {
                auto& p = players_[victim];
                const bool dodgingOpponent = ball.owner < players_.size() && tick_ < p.slideUntil;
                playerHits_.push_back({victim,ball.owner,tick_ < p.protectedUntil ? HitOutcome::Protected :
                    dodgingOpponent ? HitOutcome::SlideBlock : HitOutcome::Damage});
                if (tick_ >= p.protectedUntil && !dodgingOpponent)
                {
                    --p.health;
                    if (p.health == 0)
                    {
                        if (rules_.mode == MatchMode::Points) p.respawnAt = tick_+respawnDelay;
                        p.duckUntil = 0;
                        p.slideUntil = tick_;
                        p.slideShotsRemaining = 0;
                        if (rules_.mode == MatchMode::Points && ball.owner < players_.size())
                            ++players_[ball.owner].score;
                    }
                }
            }
        }
        else { ball.position.x += delta.x; ball.position.y += delta.y; }
    }
    snowballs_.erase(std::remove_if(snowballs_.begin(), snowballs_.end(),
        [this](const auto& b) { return tick_ >= b.expiresAt; }), snowballs_.end());
}
void World::step(const std::array<Vector2, 2>& movement, const std::array<bool, 2>& throws,
                 const std::array<bool, 2>& builds, const std::array<Vector2, 2>& aim,
                 const std::array<bool, 2>& twinStick, const std::array<bool, 2>& slides)
{
    if (result_ != MatchResult::Playing) return;
    playerHits_.clear();
    meltedWalls_.clear();
    ++tick_;
    const auto condition=weather().kind;
    const auto meltRate=wallMeltRate(condition);
    for (auto& wall:walls_)
    {
        if (wall.health==0) continue;
        wall.meltRemaining=wall.meltRemaining>meltRate ? wall.meltRemaining-meltRate : 0;
        wall.expiresAt=tick_+(wall.meltRemaining+meltRate-1)/meltRate;
        if (wall.meltRemaining==0) meltedWalls_.push_back(wall.center);
    }
    // Relight before movement and projectile contact on the exact recharge tick.
    for (auto& obstacle:obstacles_)
        if (obstacle.kind==ObstacleKind::BulbedTree && !obstacle.bulbsIntact &&
            tick_>=obstacle.bulbsReady)
        {
            obstacle.bulbsIntact=true;
            obstacle.bulbsReady=0;
        }
    walls_.erase(std::remove_if(walls_.begin(), walls_.end(),
        [this](const auto& w) { return tick_ >= w.expiresAt || w.health == 0; }), walls_.end());
    impacts_.erase(std::remove_if(impacts_.begin(), impacts_.end(),
        [this](const auto& impact) { return tick_ >= impact.expiresAt; }), impacts_.end());
    for (std::size_t i = 0; i < players_.size(); ++i)
    {
        auto& p = players_[i];
        if (tick_ >= p.slideUntil) p.slideShotsRemaining = 0;
        if (p.health == 0 && p.respawnAt != 0 && tick_ >= p.respawnAt) respawn(i);
        if (p.health == 0 || tick_ < p.stunnedUntil) continue;
        const auto intent = clampMovement(movement[i]);
        const auto stickAim = clampMovement(aim[i]);
        const bool hasAim = stickAim.x != 0 || stickAim.y != 0;
        const auto direction = hasAim ? stickAim : intent;
        if (hasAim || (!twinStick[i] && (intent.x != 0 || intent.y != 0)))
        {
            const auto length = std::hypot(static_cast<double>(direction.x), static_cast<double>(direction.y));
            p.facing = {static_cast<float>(direction.x/length), static_cast<float>(direction.y/length)};
        }
        if (slides[i] && tick_ >= p.slideReady && tick_ >= p.slideUntil)
        {
            const float length = std::hypot(intent.x, intent.y);
            p.slideDirection = length > 0 ? Vector2{intent.x/length, intent.y/length} : p.facing;
            p.slideUntil = tick_+weatherSlideDuration(condition);
            p.slideReady = tick_+rules_.slideCooldownTicks();
            p.slideShotsRemaining = rules_.slideRapidShots();
        }
        const bool sliding = tick_ < p.slideUntil;
        const auto travel = sliding ? p.slideDirection : intent;
        const float distance = (sliding ? slideSpeed : playerSpeed)/ticksPerSecond;
        const Vector2 nextX{p.position.x+travel.x*distance, p.position.y};
        // Only attempted movement into a prop triggers its contact behavior.
        const auto touch = [this, i](Vector2 next)
        {
            for (std::size_t j = 0; j < obstacles_.size(); ++j)
                if (std::hypot(next.x-obstacles_[j].center.x, next.y-obstacles_[j].center.y) <
                    playerRadius+propRadius) touchObstacle(j, i, true);
        };
        if (travel.x != 0) touch(nextX);
        if (canOccupy(nextX)) p.position = nextX;
        if (tick_ < p.stunnedUntil) continue;
        const Vector2 nextY{p.position.x, p.position.y+travel.y*distance};
        if (travel.y != 0) touch(nextY);
        if (canOccupy(nextY)) p.position = nextY;
    }
    advanceObstacles();
    for (std::size_t i = 0; i < players_.size(); ++i)
    {
        auto& p = players_[i];
        if (builds[i])
        {
            const auto placement = buildPlacement(i);
            p.lastBuildStatus = placement.status;
            p.buildFeedbackUntil = tick_+30;
            if (placement.status == BuildStatus::Ready)
            {
                walls_.push_back({nextEntityId_++, placement.center, i,
                    tick_+(wallMeltCapacity+meltRate-1)/meltRate});
                p.buildReady = tick_+buildCooldown;
                p.protectedUntil = tick_;
            }
        }
        const bool rapidShot = tick_ < p.slideUntil && p.slideShotsRemaining > 0;
        if (p.health > 0 && tick_ >= p.stunnedUntil && throws[i] &&
            (rapidShot || tick_ >= p.throwReady))
        {
            p.protectedUntil = tick_;
            p.throwReady = tick_+throwCooldown;
            if (rapidShot) --p.slideShotsRemaining;
            snowballs_.push_back({nextEntityId_++, p.position,
                {p.facing.x*snowballSpeed, p.facing.y*snowballSpeed}, i, tick_+snowballLifetime});
        }
    }
    advanceSnowballs();
    walls_.erase(std::remove_if(walls_.begin(), walls_.end(),
        [](const auto& w) { return w.health == 0; }), walls_.end());
    // Resolve only after all impacts, including simultaneous and environmental KOs.
    const bool survival = rules_.mode == MatchMode::LastSnowmanStanding;
    const auto& first = players_[0];
    const auto& second = players_[1];
    const bool decided = survival ? first.health == 0 || second.health == 0 :
                                   first.score >= rules_.scoreLimit || second.score >= rules_.scoreLimit;
    if (decided || tick_ >= rules_.duration)
    {
        const int a = survival ? first.health : first.score;
        const int b = survival ? second.health : second.score;
        result_ = a == b ? MatchResult::Draw : a > b ? MatchResult::Player1 : MatchResult::Player2;
    }
}
const std::array<Player, 2>& World::players() const noexcept { return players_; }
const std::vector<Snowball>& World::snowballs() const noexcept { return snowballs_; }
const std::vector<SnowWall>& World::walls() const noexcept { return walls_; }
const std::vector<ArenaObstacle>& World::obstacles() const noexcept { return obstacles_; }
const std::vector<Impact>& World::impacts() const noexcept { return impacts_; }
const Arena& World::arena() const noexcept { return arena_; }
const MatchRules& World::rules() const noexcept { return rules_; }
Tick World::tick() const noexcept { return tick_; }
Tick World::remainingTicks() const noexcept { return tick_ >= rules_.duration ? 0 : rules_.duration-tick_; }
MatchResult World::result() const noexcept { return result_; }
} // namespace snowstorm
