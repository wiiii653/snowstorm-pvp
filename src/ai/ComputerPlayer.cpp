#include "snowstorm/ai/ComputerPlayer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace
{
using namespace snowstorm;
constexpr float clearance = World::playerRadius + 0.04F;
constexpr int gridWidth = 48;
constexpr int cells = gridWidth * gridWidth;

Vector2 difference(Vector2 a, Vector2 b) { return {a.x-b.x, a.y-b.y}; }
float length(Vector2 v) { return std::hypot(v.x, v.y); }
Vector2 unit(Vector2 v)
{
    const float size = length(v);
    return size > 0.0001F ? Vector2{v.x/size, v.y/size} : Vector2{};
}
Vector2 offset(Vector2 p, Vector2 direction, float distance)
{
    return {p.x+direction.x*distance, p.y+direction.y*distance};
}
bool intersectsBox(Vector2 a, Vector2 b, Vector2 low, Vector2 high, float radius)
{
    const auto delta = difference(b,a);
    const std::array<float,2> start{a.x,a.y}, d{delta.x,delta.y};
    const std::array<float,2> minimum{low.x-radius,low.y-radius};
    const std::array<float,2> maximum{high.x+radius,high.y+radius};
    float enter=0, leave=1;
    for (std::size_t axis=0; axis<2; ++axis)
    {
        if (std::abs(d[axis])<0.00001F)
        {
            if (start[axis]<minimum[axis] || start[axis]>maximum[axis]) return false;
        }
        else
        {
            const float first=(minimum[axis]-start[axis])/d[axis];
            const float second=(maximum[axis]-start[axis])/d[axis];
            enter=std::max(enter,std::min(first,second));
            leave=std::min(leave,std::max(first,second));
            if (enter>leave) return false;
        }
    }
    return true;
}
bool clearPath(const World& world, Vector2 a, Vector2 b, float radius)
{
    for (const auto point : {a,b})
        if (point.x<radius || point.y<radius || point.x>World::arenaSize-radius ||
            point.y>World::arenaSize-radius) return false;
    for (const auto& box : world.arena().obstacles)
        if (intersectsBox(a,b,box.minimum,box.maximum,radius)) return false;
    for (const auto& wall : world.walls())
        if (wall.health>0 && intersectsBox(a,b,{wall.center.x-.5F,wall.center.y-.5F},
                                         {wall.center.x+.5F,wall.center.y+.5F},radius)) return false;
    const auto delta=difference(b,a);
    const float squared=delta.x*delta.x+delta.y*delta.y;
    for (const auto& prop : world.obstacles())
    {
        const auto toProp=difference(prop.center,a);
        const float along=squared>0 ? std::clamp((toProp.x*delta.x+toProp.y*delta.y)/squared,0.0F,1.0F) : 0;
        if (length(difference(prop.center,offset(a,delta,along))) <= World::propRadius+radius)
            return false;
    }
    return true;
}
Vector2 cellCenter(int index)
{
    return {(static_cast<float>(index%gridWidth)+.5F)*.5F,
            (static_cast<float>(index/gridWidth)+.5F)*.5F};
}

// Bounded breadth-first search finds a reachable firing position. Connections
// are swept with player clearance, including between the spawn and first cell.
std::vector<Vector2> routeToOpponent(const World& world, Vector2 start, Vector2 target)
{
    std::array<int,cells> parent;
    parent.fill(-1);
    std::array<bool,cells> walkable{};
    std::array<int,cells> queue{};
    int head=0, tail=0;
    for (int i=0; i<cells; ++i)
    {
        const auto center=cellCenter(i);
        walkable[i]=clearPath(world,center,center,clearance);
        if (walkable[i] && length(difference(center,start))<.8F &&
            clearPath(world,start,center,World::playerRadius-.001F))
        {
            parent[i]=i;
            queue[tail++]=i;
        }
    }
    int best=-1;
    float closest=std::numeric_limits<float>::max();
    constexpr std::array<std::array<int,2>,4> neighbors{{{{-1,0}},{{0,-1}},{{1,0}},{{0,1}}}};
    while (head<tail)
    {
        const int current=queue[head++];
        const auto center=cellCenter(current);
        const float distance=length(difference(target,center));
        if (distance<closest) { closest=distance; best=current; }
        if (distance>=4 && distance<=8 && clearPath(world,center,target,World::snowballRadius))
        {
            best=current;
            break;
        }
        for (const auto& delta : neighbors)
        {
            const int x=current%gridWidth+delta[0], y=current/gridWidth+delta[1];
            if (x<0 || y<0 || x>=gridWidth || y>=gridWidth) continue;
            const int next=y*gridWidth+x;
            if (parent[next]>=0 || !walkable[next] || !clearPath(world,center,cellCenter(next),clearance)) continue;
            parent[next]=current;
            queue[tail++]=next;
        }
    }
    std::vector<Vector2> route;
    if (best<0) return route;
    for (int node=best;;node=parent[node])
    {
        route.push_back(cellCenter(node));
        if (parent[node]==node) break;
    }
    std::reverse(route.begin(),route.end());
    return route;
}
Vector2 safeDirection(const World& world, Vector2 position, Vector2 preferred)
{
    const auto direction=unit(preferred);
    if (clearPath(world,position,offset(position,direction,1.0F),clearance)) return direction;
    const Vector2 reverse{-direction.x,-direction.y};
    if (clearPath(world,position,offset(position,reverse,1.0F),clearance)) return reverse;
    // A slide can end against geometry, inside the planning margin. Allow an
    // ordinary legal step away instead of permanently trapping the adapter.
    for (const auto escape : {direction,reverse})
        if (clearPath(world,position,offset(position,escape,1.0F),World::playerRadius-.001F)) return escape;
    return {};
}
} // namespace

namespace snowstorm
{
void ComputerPlayer::reset() { *this=ComputerPlayer{}; }

ComputerCommand ComputerPlayer::update(const World& world, std::size_t slot)
{
    if (slot>=world.players().size()) return {};
    const auto& self=world.players()[slot];
    const auto& target=world.players()[1-slot];
    if (world.result()!=MatchResult::Playing || self.health==0 || world.tick()<self.stunnedUntil)
    {
        reset();
        return {};
    }
    Vector2 targetVelocity{};
    if (trackingTarget_ && target.health>0 && world.tick()>observedTick_)
    {
        const float elapsed=static_cast<float>(world.tick()-observedTick_)*static_cast<float>(tickSeconds);
        targetVelocity=offset({},difference(target.position,previousTarget_),1/elapsed);
        // Reject respawn teleports rather than predicting from them.
        if (length(targetVelocity)>World::playerSpeed+.1F) targetVelocity={};
    }
    previousTarget_=target.position;
    observedTick_=world.tick();
    trackingTarget_=target.health>0;
    command_.throwPressed=false;
    command_.buildPressed=false;
    command_.slidePressed=false;
    if (world.tick()>=nextDecision_)
    {
        nextDecision_=world.tick()+reactionTicks;
        route_.clear();
        waypoint_=0;
        command_.movement={};
        const auto toward=difference(target.position,self.position);
        const float distance=length(toward);
        const float lead=std::min(.4F,distance/World::snowballSpeed);
        const auto aimPoint=offset(target.position,targetVelocity,lead);
        command_.aim=unit(difference(aimPoint,self.position));
        const bool sight=clearPath(world,self.position,target.position,World::snowballRadius);
        if (target.health>0)
        {
            if (distance>8 || !sight)
                route_=routeToOpponent(world,self.position,target.position);
            else
            {
                const auto forward=unit(toward);
                const float side=((world.tick()/(2*ticksPerSecond)+slot)%2)==0 ? 1.0F : -1.0F;
                Vector2 desired{-forward.y*side,forward.x*side};
                if (distance<4) desired={desired.x-forward.x,desired.y-forward.y};
                command_.movement=safeDirection(world,self.position,desired);
            }
            command_.throwPressed=distance<18 && sight &&
                clearPath(world,self.position,aimPoint,World::snowballRadius) &&
                world.tick()>=target.protectedUntil &&
                (world.tick()>=self.throwReady || (world.tick()<self.slideUntil && self.slideShotsRemaining>0));
        }
        // React to an approaching shot, not to the opponent's unissued input.
        for (const auto& ball : world.snowballs())
        {
            if (ball.owner==slot) continue;
            const auto toSelf=difference(self.position,ball.position);
            const float speedSquared=ball.velocity.x*ball.velocity.x+ball.velocity.y*ball.velocity.y;
            if (speedSquared<=0) continue;
            const float arrival=(toSelf.x*ball.velocity.x+toSelf.y*ball.velocity.y)/speedSquared;
            if (arrival<0 || arrival>.65F) continue;
            const auto nearest=offset(ball.position,ball.velocity,arrival);
            if (length(difference(nearest,self.position))>.9F) continue;
            auto dodge=safeDirection(world,self.position,{-ball.velocity.y,ball.velocity.x});
            if (length(dodge)>0)
            {
                route_.clear();
                command_.movement=dodge;
                command_.slidePressed=ball.owner!=World::environmentOwner && arrival<.4F && world.tick()>=self.slideReady;
            }
            command_.buildPressed=!command_.slidePressed && self.health<=2 &&
                world.buildPlacement(slot).status==BuildStatus::Ready;
            break;
        }
    }
    while (waypoint_<route_.size() && length(difference(route_[waypoint_],self.position))<.08F) ++waypoint_;
    if (waypoint_<route_.size())
    {
        const auto toward=difference(route_[waypoint_],self.position);
        const float distance=length(toward);
        command_.movement=offset({},unit(toward),std::min(1.0F,distance/(World::playerSpeed*static_cast<float>(tickSeconds))));
    }
    else if (!route_.empty()) command_.movement={};
    if (!clearPath(world,self.position,offset(self.position,command_.movement,
                   World::playerSpeed*static_cast<float>(tickSeconds)),World::playerRadius-.001F)) command_.movement={};
    if (command_.throwPressed)
    {
        // World moves before launching. Check the actual next launch segment,
        // so a lateral step cannot turn a clear aim into a shot at nearby bulbs.
        const bool sliding=command_.slidePressed || world.tick()+1<self.slideUntil;
        const auto travel=world.tick()+1<self.slideUntil ? self.slideDirection :
            command_.slidePressed ? unit(command_.movement) : command_.movement;
        const auto launch=offset(self.position,travel,
            (sliding ? World::slideSpeed : World::playerSpeed)*static_cast<float>(tickSeconds));
        const auto end=offset(launch,command_.aim,length(difference(target.position,launch)));
        command_.throwPressed=clearPath(world,launch,end,World::snowballRadius+.03F);
    }
    return command_;
}
} // namespace snowstorm
