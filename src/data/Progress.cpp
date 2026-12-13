#include "snowstorm/data/Progress.hpp"
#include <algorithm>
#include <bitset>
#include <cmath>
#include <numeric>

namespace snowstorm
{
Trophies trophies(const Career& c)
{
    const auto wins=std::accumulate(c.won.begin(),c.won.end(),Total{});
    const auto games=std::accumulate(c.played.begin(),c.played.end(),Total{});
    return {{
        {"FIRST FLAKE","FINISH A MATCH",games,1},
        {"GOLD RUSH","WIN A MATCH",wins,1},
        {"HAT TRICK","WIN 3 IN A ROW",c.bestWins,3},
        {"STARDUST","LAND 5 HITS",c.hits,5},
        {"COLD SNAP","10 UNANSWERED HITS",c.bestHits,10},
        {"FRESH POWDER","WIN DAMAGE FREE",c.flawless,1},
        {"FORT KNOX","BUILD 50 WALLS",c.walls,50},
        {"ICE DANCER","25 SLIDE DODGES",c.dodges,25},
        {"NIGHT SHIFT","PLAY 10 MATCHES",games,10},
        {"SLEIGH MAIL","CAPTURE 10 FLAGS",c.captures,10},
        {"HOME FIRES","RETURN 5 FLAGS",c.returns,5},
        {"PEAK SEASON","60 HILL SEC IN A GAME",c.bestHill/ticksPerSecond,60},
        {"THIN ICE","WIN SURVIVAL / 1 LIFE",c.lastLife,1},
        {"ALL SEASONS","WIN IN EACH WEATHER",std::bitset<4>(c.weather).count(),4},
        {"SNOW TOUR","PLAY 8 NATIVE MAPS",c.legacyTour ? 8 : std::bitset<8>(c.maps).count(),8},
        {"GIFT WRAP","COLLECT 10 PRESENTS",c.gifts,10},
        {"GRAND SLAM","WIN IN ALL 4 MODES",static_cast<Total>(std::count_if(c.won.begin(),c.won.end(),[](Total n){return n>0;})),4},
        {"POLAR NIGHT","25 KNOCKOUTS",c.knockouts,25},
        {"FLURRY","THROW 100 TIMES",c.throws,100},
        {"LONG WINTER","PLAY FOR 30 MINUTES",c.ticks/ticksPerSecond/60,30},
        {"AVALANCHE","LAND 250 HITS",c.hits,250},
        {"ICE CASTLE","300 HILL SECONDS",c.hillTicks/ticksPerSecond,300},
        {"SNOW LEGEND","WIN 25 MATCHES",wins,25},
        {"FROST FAIR","PLAY ALL 4 MODES",static_cast<Total>(std::count_if(c.played.begin(),c.played.end(),[](Total n){return n>0;})),4}
    }};
}

void CareerTracker::observe(const World& world)
{
    if (world.tick()==1) *this={};
    for (const auto& hit:world.playerHits())
    {
        if (hit.outcome!=HitOutcome::Damage) continue;
        auto& victim=extras[hit.player];
        victim.damaged=true;
        victim.chain=0;
        if (hit.owner<extras.size())
        {
            auto& attacker=extras[hit.owner];
            ++attacker.chain;
            attacker.bestHits=std::max(attacker.bestHits,attacker.chain);
        }
    }
    if (!world.captureTheFlag()) return;
    for (std::size_t team=0;team<2;++team)
    {
        const auto& old=flags[team];
        if (!world.flags()[team].atHome() || old.atHome()) continue;
        // A carrier can drop and the defenders recover on the very same tick.
        Vector2 point=old.position;
        if (old.carrier)
        {
            const auto& carrier=world.players()[*old.carrier];
            if (carrier.health>0) continue; // Scored.
            point=carrier.position;
        }
        else if (old.returnAt<=world.tick()) continue;
        float nearest=World::flagRadius;
        std::optional<std::size_t> defender;
        for (std::size_t i=team;i<world.players().size();i+=2)
        {
            const auto& p=world.players()[i];
            const float distance=std::hypot(point.x-p.position.x,point.y-p.position.y);
            if (p.health>0 && distance<=nearest && (!defender || distance<nearest))
            {
                nearest=distance;
                defender=i;
            }
        }
        if (defender) ++extras[*defender].returns;
    }
    flags=world.flags();
}

std::vector<Unlock> finishMatch(Careers& careers,const World& world,const Settings& roster,
                                const CareerTracker& tracker,bool liveLocal)
{
    std::vector<Unlock> unlocked;
    const auto result=world.result();
    if (!liveLocal || result==MatchResult::Playing) return unlocked;
    // Bit positions are persisted in progress.json. Append new IDs only.
    constexpr std::array maps{"frosty-crossroads","frosty-clearing","polar-loop","snowfort-courtyard","split-ridge",
                              "candy-cane-village","frozen-harbor","workshop-yard"};
    const auto mode=static_cast<std::size_t>(world.rules().mode);
    for (std::size_t i=0;i<world.players().size();++i)
    {
        if (roster.type(i)!=Opponent::Human) continue;
        auto& c=careers[i];
        const auto before=trophies(c);
        const auto& stats=world.stats().players[i];
        const auto& extra=tracker.extras[i];
        ++c.played[mode];
        if (result==slotResult(i) || result==(flagTeam(i)==0 ? MatchResult::TeamA : MatchResult::TeamB))
        {
            ++c.won[mode];
            ++c.streak;
            c.bestWins=std::max(c.bestWins,c.streak);
            c.weather|=1U<<static_cast<unsigned>(world.weather().kind);
            if (!extra.damaged) c.flawless=1;
            if (world.rules().mode==MatchMode::LastSnowmanStanding && world.players()[i].lives==1) c.lastLife=1;
        }
        else c.streak=0;
        for (std::size_t j=0;j<maps.size();++j)
            if (world.arena().id==maps[j]) c.maps|=1U<<j;
        c.ticks+=world.tick();
        c.throws+=stats.throws;
        c.projectiles+=stats.projectiles;
        c.hits+=stats.hits;
        c.knockouts+=stats.knockouts;
        c.walls+=stats.walls;
        c.dodges+=stats.dodges;
        c.gifts+=stats.presents();
        c.hillTicks+=stats.captureTicks;
        c.bestHill=std::max<Total>(c.bestHill,stats.captureTicks);
        c.bestHits=std::max(c.bestHits,extra.bestHits);
        if (world.captureTheFlag()) c.captures+=world.players()[i].score;
        c.returns+=extra.returns;
        const auto after=trophies(c);
        for (std::size_t j=0;j<after.size();++j)
            if (!before[j].earned() && after[j].earned()) unlocked.push_back({i,j});
    }
    return unlocked;
}

void enforceUnlocks(Settings& settings,const Careers& careers)
{
    for (std::size_t i=0;i<careers.size();++i)
    {
        auto& p=settings.players[i];
        const auto list=trophies(careers[i]);
        for (const auto& reward:rewards)
            if (p.*reward.field==reward.id && !list[reward.trophy].earned())
            {
                if (reward.field==&PlayerProfile::colorId) cycleProfileColor(settings.players,i,1);
                else p.*reward.field=0;
            }
    }
}
}
