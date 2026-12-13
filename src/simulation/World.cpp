#include "snowstorm/simulation/World.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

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
float coverHit(Vector2 start, Vector2 delta, Vector2 low, Vector2 high, float r)
{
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

float boundaryHit(Vector2 start, Vector2 delta, float lo)
{
    const float hi = snowstorm::World::arenaSize - lo;
    const Vector2 end{start.x + delta.x, start.y + delta.y};
    float t = miss;
    if (end.x < lo) t = std::min(t, (lo-start.x)/delta.x);
    if (end.x > hi) t = std::min(t, (hi-start.x)/delta.x);
    if (end.y < lo) t = std::min(t, (lo-start.y)/delta.y);
    if (end.y > hi) t = std::min(t, (hi-start.y)/delta.y);
    return t;
}

struct ObjectiveGrid
{
    static constexpr int width=47;
    static constexpr int cells=width*width;
    static constexpr float clearance=snowstorm::World::playerRadius+.03F;
    const snowstorm::Arena& arena;
    const std::vector<snowstorm::SnowWall>& walls;

    static Vector2 center(int cell)
    {
        return {.5F+.5F*(cell%width),.5F+.5F*(cell/width)};
    }

    static int index(Vector2 point)
    {
        return static_cast<int>(point.x*2-1)+width*static_cast<int>(point.y*2-1);
    }

    bool clear(Vector2 a, Vector2 b, float radius) const
    {
        if (b.x<radius || b.y<radius || b.x>arena.width-radius || b.y>arena.height-radius)
            return false;
        const Vector2 delta{b.x-a.x,b.y-a.y};
        for (const auto& cover:arena.obstacles)
            if (coverHit(a,delta,cover.minimum,cover.maximum,radius)<=1) return false;
        for (const auto& prop:arena.props)
            if (circleHit(a,delta,prop.center,snowstorm::holidayPropRadius+radius)<=1) return false;
        for (const auto& wall:walls)
            if (wall.health>0 && coverHit(a,delta,{wall.center.x-.5F,wall.center.y-.5F},
                    {wall.center.x+.5F,wall.center.y+.5F},radius)<=1) return false;
        return true;
    }

    bool connects(Vector2 a, Vector2 b, float radius) const
    {
        return std::abs(a.x-b.x)<=.75F && std::abs(a.y-b.y)<=.75F && clear(a,b,radius);
    }

    std::array<unsigned,cells> reachableFromSpawns() const
    {
        // Count swept half-unit flood routes from each spawn.
        std::array<unsigned,cells> visits{};
        for (const auto& spawn:arena.spawns)
        {
            std::array<bool,cells> seen{};
            std::vector<int> queue;
            queue.reserve(cells);
            for (int cell=0;cell<cells;++cell)
                if (connects(spawn.position,center(cell),snowstorm::World::playerRadius-.0001F) &&
                    clear(center(cell),center(cell),clearance))
                {
                    seen[cell]=true;
                    queue.push_back(cell);
                }
            for (std::size_t head=0;head<queue.size();++head)
            {
                const int cell=queue[head];
                ++visits[cell];
                const int x=cell%width, y=cell/width;
                for (const int next:{x>0 ? cell-1 : -1,x+1<width ? cell+1 : -1,
                                     y>0 ? cell-width : -1,y+1<width ? cell+width : -1})
                    if (next>=0 && !seen[next] && clear(center(cell),center(next),clearance))
                    {
                        seen[next]=true;
                        queue.push_back(next);
                    }
            }
        }
        return visits;
    }
};
} // namespace

namespace snowstorm
{
World::World(MatchRules rules, Arena arena)
    : arena_(std::move(arena)), players_{}, rules_(rules)
{
    validateArena(arena_);
    if (rules.mode!=MatchMode::FreeForAll && rules.mode!=MatchMode::KingOfTheHill &&
        rules.mode!=MatchMode::LastSnowmanStanding && rules.mode!=MatchMode::CaptureTheFlag)
        throw std::invalid_argument("Unknown match mode");
    if (!validPlayerCount(rules.mode,rules.playerCount))
        throw std::invalid_argument("Match requires 2 to 4 players (2 or 4 for Capture the Flag)");
    if (arena_.spawns.size()<rules.playerCount)
    {
        const auto reachable=ObjectiveGrid{arena_,walls_}.reachableFromSpawns();
        const auto originalCount=arena_.spawns.size();
        while (arena_.spawns.size()<rules.playerCount)
        {
            float best=2.0F;
            std::optional<Vector2> selected;
            for (int cell=0;cell<ObjectiveGrid::cells;++cell)
            {
                if (reachable[cell]!=originalCount) continue;
                const auto point=ObjectiveGrid::center(cell);
                float distance=arenaSize*2;
                for (const auto& spawn:arena_.spawns)
                    distance=std::min(distance,std::hypot(point.x-spawn.position.x,point.y-spawn.position.y));
                if (distance>best) { best=distance; selected=point; }
            }
            if (!selected) throw std::invalid_argument("Map has too little connected space for this player count");
            std::uint32_t id=0;
            while (std::any_of(arena_.spawns.begin(),arena_.spawns.end(),[&](const auto& spawn) {
                return spawn.id==id;
            })) ++id;
            arena_.spawns.push_back({id,*selected});
        }
    }
    players_.resize(rules.playerCount);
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
    if (rules.scoreLimit <= 0 || rules.duration == 0)
        throw std::invalid_argument("Match score limit and duration must be positive");
    if (rules.slideBalance!=SlideBalance::Classic && rules.slideBalance!=SlideBalance::Tactical)
        throw std::invalid_argument("Unknown slide balance");
    if (!validWeatherMode(rules.weather)) throw std::invalid_argument("Unknown weather mode");
    initializeObjectives();
    snowballs_.reserve(16);
    impacts_.reserve(16);
    playerHits_.reserve(16);
    walls_.reserve(players_.size()*maxWallsPerPlayer);
    meltedWalls_.reserve(players_.size()*maxWallsPerPlayer);
}
std::uint32_t World::objectiveRandom(std::uint32_t& state) const noexcept
{
    // Independent unsigned streams keep the hill sequence unchanged by present pickups.
    state += 0x9e3779b9U;
    auto value=state;
    value=(value^(value>>16))*0x85ebca6bU;
    value=(value^(value>>13))*0xc2b2ae35U;
    return value^(value>>16);
}

void World::initializeObjectives()
{
    if (captureTheFlag())
    {
        for (std::size_t team=0;team<flags_.size();++team)
            flags_[team].home=flags_[team].position=arena_.spawns[team].position;
        const auto a=flags_[0].home, b=flags_[1].home;
        if (std::hypot(a.x-b.x,a.y-b.y)<=2*flagRadius)
            throw std::invalid_argument("Flag bases must be farther apart");
    }
    if (!captureTheFlag() && rules_.mode!=MatchMode::KingOfTheHill && !rules_.presentDrops) return;
    hillRandom_=rules_.objectiveSeed;
    giftRandom_=rules_.objectiveSeed^0xa341316cU;
    const ObjectiveGrid grid{arena_,walls_};
    const auto visits=grid.reachableFromSpawns();
    if (captureTheFlag())
    {
        if (std::find(visits.begin(),visits.end(),arena_.spawns.size())==visits.end())
            throw std::invalid_argument("Flag bases need a route from every spawn");
        if (!rules_.presentDrops) return;
    }
    const auto awayFromSpawn=[&](Vector2 point, float radius)
    {
        return std::none_of(arena_.spawns.begin(),arena_.spawns.end(),[&](const auto& spawn)
        {
            return std::hypot(point.x-spawn.position.x,point.y-spawn.position.y)<radius;
        });
    };
    for (int cell=0;cell<ObjectiveGrid::cells;++cell)
    {
        if (visits[cell]!=arena_.spawns.size()) continue;
        const auto point=grid.center(cell);
        if (rules_.presentDrops && cell%ObjectiveGrid::width%3==0 && cell/ObjectiveGrid::width%3==0 &&
            grid.clear(point,point,presentRadius) && awayFromSpawn(point,1))
            giftPoints_.push_back(point);
        if (arena_.hillPoints.empty() && cell%ObjectiveGrid::width%4==0 && cell/ObjectiveGrid::width%4==0 &&
            grid.clear(point,point,hillRadius) && awayFromSpawn(point,hillRadius+.5F))
            hillPoints_.push_back(point);
    }
    if ((rules_.presentDrops && giftPoints_.empty()) ||
        (rules_.mode==MatchMode::KingOfTheHill && arena_.hillPoints.empty() && hillPoints_.empty()))
    {
        const bool needGifts=rules_.presentDrops && giftPoints_.empty();
        const bool needHills=rules_.mode==MatchMode::KingOfTheHill && arena_.hillPoints.empty() && hillPoints_.empty();
        for (int cell=0;cell<ObjectiveGrid::cells;++cell)
        {
            if (visits[cell]!=arena_.spawns.size()) continue;
            const auto point=grid.center(cell);
            if (needGifts && grid.clear(point,point,presentRadius)) giftPoints_.push_back(point);
            if (needHills && grid.clear(point,point,hillRadius)) hillPoints_.push_back(point);
        }
    }
    if (rules_.mode!=MatchMode::KingOfTheHill) return;
    for (const auto point:arena_.hillPoints)
    {
        bool reachable=false;
        if (std::isfinite(point.x) && std::isfinite(point.y) && grid.clear(point,point,hillRadius))
            for (int cell=0;cell<ObjectiveGrid::cells && !reachable;++cell)
                reachable=visits[cell]==arena_.spawns.size() && grid.connects(grid.center(cell),point,ObjectiveGrid::clearance);
        if (!reachable) throw std::invalid_argument("Hill point needs clearance and a route from every spawn");
        if (std::none_of(hillPoints_.begin(),hillPoints_.end(),[&](Vector2 other)
            { return point.x==other.x && point.y==other.y; }))
            hillPoints_.push_back(point);
    }
    if (hillPoints_.empty()) throw std::invalid_argument("Map has no reachable hill with room for its ring");
    const auto first=objectiveRandom(hillRandom_)%hillPoints_.size();
    nextHill_=(first+1+objectiveRandom(hillRandom_)%std::max<std::size_t>(1,hillPoints_.size()-1))%hillPoints_.size();
    hill_=Hill{hillPoints_[first],hillPoints_[nextHill_],hillPoints_.size()>1 ? hillMoveTicks : 0};
}

int World::teamScore(std::size_t team) const noexcept
{
    int score=0;
    for (std::size_t slot=team;slot<players_.size();slot+=2) score+=players_[slot].score;
    return score;
}

void World::updateFlags()
{
    const auto touches=[&](std::size_t slot, Vector2 point) {
        const auto& player=players_[slot];
        return player.health>0 &&
            std::hypot(player.position.x-point.x,player.position.y-point.y)<=flagRadius &&
            ObjectiveGrid{arena_,walls_}.clear(player.position,point,.001F);
    };
    const auto reset=[](Flag& flag) {
        flag.position=flag.home;
        flag.carrier.reset();
        flag.returnAt=0;
    };
    // Resolve both steals and returns after damage, before either team can score.
    for (std::size_t team=0;team<flags_.size();++team)
    {
        auto& flag=flags_[team];
        if (flag.carrier)
        {
            const auto& carrier=players_[*flag.carrier];
            flag.position=carrier.position;
            if (carrier.health>0) continue;
            flag.carrier.reset();
            flag.returnAt=tick_+flagReturnDelay;
        }
        if (flag.returnAt)
        {
            bool recovered=tick_>=flag.returnAt;
            for (std::size_t slot=team;slot<players_.size();slot+=2)
                if (touches(slot,flag.position)) recovered=true;
            if (recovered)
            {
                reset(flag);
                continue;
            }
        }
        for (std::size_t slot=1-team;slot<players_.size();slot+=2)
            if (touches(slot,flag.position))
            {
                flag.carrier=slot;
                flag.position=players_[slot].position;
                flag.returnAt=0;
                break;
            }
    }
    for (std::size_t team=0;team<flags_.size();++team)
    {
        auto& stolen=flags_[1-team];
        if (stolen.carrier && flags_[team].atHome() && touches(*stolen.carrier,flags_[team].home))
        {
            ++players_[*stolen.carrier].score;
            stats_.lastScoreChange=tick_;
            reset(stolen);
        }
    }
}

void World::updateHill()
{
    if (!hill_) return;
    auto& hill=*hill_;
    if (tick_==hill.movesAt && hillPoints_.size()>1)
    {
        hill.center=hill.next;
        nextHill_=(nextHill_+1+objectiveRandom(hillRandom_)%(hillPoints_.size()-1))%hillPoints_.size();
        hill.next=hillPoints_[nextHill_];
        hill.movesAt+=hillMoveTicks;
    }
    hill.occupants=0;
    for (std::size_t i=0;i<players_.size();++i)
    {
        const auto& player=players_[i];
        if (player.health>0 && std::hypot(player.position.x-hill.center.x,player.position.y-hill.center.y)<=hillRadius)
            hill.occupants|=1U<<i;
    }
    if (hill.contested()) ++stats_.contestedTicks;
    if (const auto slot=hill.capturer())
    {
        ++stats_.players[*slot].captureTicks;
        if (++hill.progress[*slot]==hillPointTicks)
        {
            hill.progress[*slot]=0;
            ++players_[*slot].score;
            stats_.lastScoreChange=tick_;
        }
    }
}

void World::updatePresent()
{
    for (auto& player:players_)
        if (tick_>=player.power.expiresAt) player.power={};
    if (!giftPoints_.empty() && tick_%presentInterval==0)
    {
        present_.reset();
        const auto first=objectiveRandom(giftRandom_)%giftPoints_.size();
        const auto kind=static_cast<PowerUp>(1+objectiveRandom(giftRandom_)%4);
        const ObjectiveGrid grid{arena_,walls_};
        const auto visits=walls_.empty() ? std::nullopt :
            std::optional{grid.reachableFromSpawns()};
        for (std::size_t offset=0;offset<giftPoints_.size();++offset)
        {
            const auto point=giftPoints_[(first+offset)%giftPoints_.size()];
            if (visits && ((*visits)[ObjectiveGrid::index(point)]!=arena_.spawns.size() ||
                           !grid.clear(point,point,presentRadius))) continue;
            present_=Present{point,kind,tick_};
            break;
        }
    }
    if (!present_) return;
    for (std::size_t slot=0;slot<players_.size();++slot)
    {
        auto& player=players_[slot];
        if (player.health==0 || std::hypot(player.position.x-present_->center.x,
            player.position.y-present_->center.y)>playerRadius+presentRadius) continue;
        const auto kind=present_->kind;
        ++stats_.players[slot].powers[static_cast<std::size_t>(kind)-1];
        player.power={kind,tick_+powerDuration,
            kind==PowerUp::GiantSnowball ? 2U : kind==PowerUp::TripleShot ? 1U : 0U};
        if (kind==PowerUp::QuickBuild && player.buildReady>tick_+quickBuildCooldown)
        {
            player.buildStartedAt=tick_;
            player.buildReady=tick_+quickBuildCooldown;
        }
        present_.reset();
        break;
    }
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
    if (captureTheFlag())
        for (const auto& flag:flags_)
            if (circleOverlaps(flag.home,flagRadius,low,high) ||
                (flag.returnAt && circleOverlaps(flag.position,flagRadius,low,high)))
                return {center,BuildStatus::Blocked};
    if (present_ && circleOverlaps(present_->center,presentRadius,low,high)) return {center,BuildStatus::Blocked};
    for (const auto& spawn : arena_.spawns)
        if (circleOverlaps(spawn.position, playerRadius, low, high)) return {center, BuildStatus::Blocked};
    for (const auto& wall : walls_)
        if (wall.health > 0 && std::abs(center.x-wall.center.x) < 1 && std::abs(center.y-wall.center.y) < 1)
            return {center, BuildStatus::Blocked};
    return {center, BuildStatus::Ready};
}

void World::respawn(std::size_t index)
{
    float best = -1;
    const Spawn* selected=nullptr;
    for (const auto& spawn : arena_.spawns)
    {
        // Respawn defenders at home, even during a raid. Players can overlap
        // and the usual respawn protection still applies.
        if (captureTheFlag())
        {
            selected=&arena_.spawns[flagTeam(index)];
            break;
        }
        const auto point=spawn.position;
        if (!canOccupy(point)) continue;
        float distance=arenaSize*arenaSize*2;
        for (std::size_t slot=0;slot<players_.size();++slot)
        {
            const auto& other=players_[slot];
            if (slot==index || other.health==0) continue;
            const float dx=point.x-other.position.x, dy=point.y-other.position.y;
            distance=std::min(distance,dx*dx+dy*dy);
        }
        if (distance<4*playerRadius*playerRadius) continue;
        if (distance>best || (selected && distance==best && spawn.id<selected->id))
        { best=distance; selected=&spawn; }
    }
    if (!selected) return; // Retry on the next tick if no valid spawn is available.
    auto& p = players_[index];
    p.position = selected->position;
    const double dx=arena_.width/2-p.position.x, dy=arena_.height/2-p.position.y;
    const double length=std::hypot(dx,dy);
    p.facing=length>0 ? Vector2{static_cast<float>(dx/length),static_cast<float>(dy/length)} : Vector2{1,0};
    p.health = 3;
    p.respawnAt = 0;
    p.knockedOutAt=0;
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
        float hit=boundaryHit(ball.position,delta,ball.radius);
        for (const auto& o:arena_.obstacles) hit=std::min(hit,coverHit(ball.position,delta,o.minimum,o.maximum,ball.radius));
        std::size_t hitWall = walls_.size();
        std::size_t hitObstacle = obstacles_.size();
        for (std::size_t i = 0; i < obstacles_.size(); ++i)
        {
            const float t = circleHit(ball.position, delta, obstacles_[i].center,
                                      propRadius+ball.radius);
            if (t < hit) { hit = t; hitObstacle = i; }
        }
        for (std::size_t i = 0; i < walls_.size(); ++i)
        {
            const auto& wall = walls_[i];
            if (wall.health == 0) continue;
            const float t = coverHit(ball.position, delta,
                {wall.center.x-0.5F,wall.center.y-0.5F}, {wall.center.x+0.5F,wall.center.y+0.5F},ball.radius);
            if (t < hit) { hit = t; hitWall = i; hitObstacle = obstacles_.size(); }
        }
        std::size_t victim = players_.size();
        for (std::size_t i = 0; i < players_.size(); ++i)
        {
            if (i == ball.owner || allies(i,ball.owner) || players_[i].health == 0) continue;
            if (ball.owner < players_.size() && tick_ < players_[i].duckUntil) continue;
            const float t = circleHit(ball.position, delta, players_[i].position,
                                      playerRadius+ball.radius);
            // Geometry takes precedence for equal-time contact; lower player ID wins ties.
            if (t < hit) { hit = t; victim = i; hitWall = walls_.size(); hitObstacle = obstacles_.size(); }
        }
        if (hit <= 1)
        {
            const Vector2 position{ball.position.x+delta.x*hit, ball.position.y+delta.y*hit};
            impacts_.push_back({position, tick_+8});
            ball.expiresAt = tick_;
            if (hitWall < walls_.size()) walls_[hitWall].health = std::max(0,walls_[hitWall].health-(ball.power==PowerUp::GiantSnowball ? 2 : 1));
            if (hitObstacle < obstacles_.size()) touchObstacle(hitObstacle, ball.owner, false);
            if (victim < players_.size())
            {
                auto& p = players_[victim];
                const bool dodgingOpponent = ball.owner < players_.size() && tick_ < p.slideUntil;
                const auto outcome = tick_ < p.protectedUntil ? HitOutcome::Protected :
                    dodgingOpponent ? HitOutcome::SlideBlock :
                    p.power.kind==PowerUp::FrostShield ? HitOutcome::ShieldBlock : HitOutcome::Damage;
                playerHits_.push_back({victim,ball.owner,outcome,
                    outcome==HitOutcome::ShieldBlock ? PowerUp::FrostShield : ball.power});
                if (outcome==HitOutcome::SlideBlock) ++stats_.players[victim].dodges;
                if (outcome==HitOutcome::ShieldBlock) p.power={};
                if (outcome==HitOutcome::Damage)
                {
                    if (ball.owner<players_.size()) ++stats_.players[ball.owner].hits;
                    p.health=std::max(0,p.health-(ball.power==PowerUp::GiantSnowball ? 2 : 1));
                    if (p.health == 0)
                    {
                        ++stats_.players[victim].knockedOut;
                        if (ball.owner<players_.size()) ++stats_.players[ball.owner].knockouts;
                        if (rules_.mode==MatchMode::LastSnowmanStanding && --p.lives==0)
                            stats_.players[victim].survivalTicks=tick_;
                        p.knockedOutAt=tick_;
                        if (rules_.mode!=MatchMode::LastSnowmanStanding || p.lives>0) p.respawnAt=tick_+respawnDelay;
                        p.duckUntil = 0;
                        p.slideUntil = tick_;
                        p.slideShotsRemaining = 0;
                        p.power={};
                        if (rules_.mode==MatchMode::FreeForAll && ball.owner < players_.size())
                        {
                            stats_.lastScoreChange=tick_;
                            if (++players_[ball.owner].score==rules_.scoreLimit && players_.size()>2)
                            {
                                result_=slotResult(ball.owner);
                                endReason_=MatchEnd::ScoreLimit;
                                break;
                            }
                        }
                    }
                }
            }
        }
        else { ball.position.x += delta.x; ball.position.y += delta.y; }
    }
    snowballs_.erase(std::remove_if(snowballs_.begin(), snowballs_.end(),
        [this](const auto& b) { return tick_ >= b.expiresAt; }), snowballs_.end());
}
void World::step(const std::array<Vector2, maxPlayers>& movement, const std::array<bool, maxPlayers>& throws,
                 const std::array<bool, maxPlayers>& builds, const std::array<Vector2, maxPlayers>& aim,
                 const std::array<bool, maxPlayers>& twinStick, const std::array<bool, maxPlayers>& slides)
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
    updatePresent();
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
                ++stats_.players[i].walls;
                walls_.push_back({nextEntityId_++, placement.center, i,
                    tick_+(wallMeltCapacity+meltRate-1)/meltRate});
                p.buildStartedAt=tick_;
                p.buildReady = tick_+(p.power.kind==PowerUp::QuickBuild ? quickBuildCooldown : buildCooldown);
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
            const auto power=p.power.kind;
            ++stats_.players[i].throws;
            const auto launch=[&](Vector2 direction)
            {
                ++stats_.players[i].projectiles;
                snowballs_.push_back({nextEntityId_++,p.position,
                    {direction.x*snowballSpeed,direction.y*snowballSpeed},i,tick_+snowballLifetime,
                    power==PowerUp::GiantSnowball ? giantRadius : snowballRadius,
                    p.power.throwsRemaining>0 ? power : PowerUp::None});
            };
            launch(p.facing);
            if (power==PowerUp::TripleShot)
                for (const float side : {-1.0F,1.0F})
                    launch({p.facing.x*.978148F-side*p.facing.y*.207912F,
                            p.facing.y*.978148F+side*p.facing.x*.207912F});
            if (p.power.throwsRemaining>0 && --p.power.throwsRemaining==0) p.power={};
        }
    }
    const auto previousScoreChange=stats_.lastScoreChange;
    const bool survival=rules_.mode==MatchMode::LastSnowmanStanding;
    std::array<int,maxPlayers> previousLives{};
    if (survival)
        for (std::size_t slot=0;slot<players_.size();++slot)
            previousLives[slot]=players_[slot].lives;
    advanceSnowballs();
    updateHill();
    if (captureTheFlag()) updateFlags();
    if (rules_.mode!=MatchMode::LastSnowmanStanding)
        stats_.longestScoreGap=std::max(stats_.longestScoreGap,tick_-previousScoreChange);
    walls_.erase(std::remove_if(walls_.begin(), walls_.end(),
        [](const auto& w) { return w.health == 0; }), walls_.end());
    if (result_!=MatchResult::Playing) return;
    if (survival)
    {
        const auto remaining=std::count_if(players_.begin(),players_.end(),[](const Player& player) {
            return player.lives>0;
        });
        for (std::size_t slot=0;slot<players_.size();++slot)
            if (players_[slot].lives>0) stats_.players[slot].survivalTicks=tick_;
        if (remaining>1 && tick_<rules_.duration) return;
        endReason_=remaining==0 ? MatchEnd::NoSurvivors :
            remaining==1 ? MatchEnd::LastSurvivor : MatchEnd::TimeLimit;
        std::pair<int,unsigned> best{};
        result_=MatchResult::Draw;
        for (std::size_t slot=0;slot<players_.size();++slot)
        {
            const int lives=remaining==0 ? previousLives[slot] : players_[slot].lives;
            if (lives==0) continue;
            const auto standing=std::pair{lives,stats_.players[slot].knockouts};
            if (standing==best) result_=MatchResult::Draw;
            if (standing>best)
            {
                best=standing;
                result_=slotResult(slot);
            }
        }
        return;
    }
    if (captureTheFlag())
    {
        const int a=teamScore(0), b=teamScore(1);
        if (std::max(a,b)>=rules_.scoreLimit) endReason_=MatchEnd::ScoreLimit;
        else if (tick_>=rules_.duration) endReason_=MatchEnd::TimeLimit;
        else return;
        result_=a==b ? MatchResult::Draw : a>b ? MatchResult::TeamA : MatchResult::TeamB;
        return;
    }
    int high=-1;
    auto leader=MatchResult::Draw;
    for (std::size_t slot=0;slot<players_.size();++slot)
    {
        const int score=players_[slot].score;
        if (score==high) leader=MatchResult::Draw;
        if (score>high)
        {
            high=score;
            leader=slotResult(slot);
        }
    }
    if (high>=rules_.scoreLimit) endReason_=MatchEnd::ScoreLimit;
    if (endReason_==MatchEnd::Playing && tick_>=rules_.duration) endReason_=MatchEnd::TimeLimit;
    if (endReason_!=MatchEnd::Playing) result_=leader;
}
const std::vector<Player>& World::players() const noexcept { return players_; }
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
