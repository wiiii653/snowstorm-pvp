#include "snowstorm/ai/ComputerPlayer.hpp"
#include "snowstorm/data/Files.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace
{
using namespace snowstorm;
constexpr std::array maps{"frosty-crossroads","frosty-clearing","snowfort-courtyard","split-ridge","polar-loop",
                          "candy-cane-village","frozen-harbor","workshop-yard"};
constexpr std::array modes{"FFA","KotH","LSS","CTF"};
constexpr std::array levels{"Easy","Normal","Hard","Mixed"};
constexpr std::array presets{"Quick","Standard"};

void stepBots(World& world, std::array<ComputerPlayer,maxPlayers>& bots)
{
    std::array<Vector2,maxPlayers> move{}, aim{};
    std::array<bool,maxPlayers> fire{}, build{}, slide{}, twin{};
    for (std::size_t slot=0;slot<world.players().size();++slot)
    {
        const auto command=bots[slot].update(world,slot);
        move[slot]=command.movement;
        aim[slot]=command.aim;
        fire[slot]=command.throwPressed;
        build[slot]=command.buildPressed;
        slide[slot]=command.slidePressed;
        twin[slot]=true;
    }
    world.step(move,fire,build,aim,twin,slide);
}

void run(std::ostream& csv, std::ostream& report, const std::filesystem::path& data,
         unsigned matches, unsigned firstSeed, std::string_view filter, std::string_view onlyMap)
{
    const bool tiny=filter=="--tiny";
    const std::size_t firstMode=(filter.empty() || filter=="--all") ? 0U : filter=="--ctf" ? 3U : 1U;
    const std::size_t modeEnd=tiny || filter=="--koth" ? 2U : modes.size();
    csv<<"map,mode,slots,difficulty,presents,preset,seed,winner,end_reason,ticks,contested_ticks,score_gap_ticks";
    for (std::size_t slot=1;slot<=maxPlayers;++slot)
        for (auto column:{"spawn","difficulty","score","health","lives","knockouts","knocked_out","capture_ticks","survival_ticks",
                          "giant","triple","shield","quick_build","walls"})
            csv<<",p"<<slot<<'_'<<column;
    csv<<'\n';
    report<<"# AI balance sweep\n\nSeeds "<<firstSeed<<" through "<<firstSeed+matches-1
          <<", inclusive, per cell. Weather is Dynamic and slides are Classic. "
            "Fixed simulation ticks. Mixed difficulty rotates Easy, Normal and Hard through spawn slots. "
            "Initial spawn IDs follow arena order. Win shares include draws in the denominator. "
            "The sweep skips 3-player CTF. CTF records winner A or B and credits each winning teammate. "
            "Power win rates use one observation per player/match with a pickup of that power. "
            "AI-vs-AI results do not replace human playtests.\n\n"
            "| Map | Mode | Players | AI | Gifts | Preset | Slot/spawn wins % | Draw % | Timeout % | Median / P90 s | KO/min | Capture share % | Contested % | LSS median s | Pickups / winner % (Giant, Triple, Shield, Build) | Walls | Flags |\n"
            "|---|---|---:|---|---|---|---|---:|---:|---|---:|---|---:|---:|---|---:|---|\n";
    report<<std::fixed<<std::setprecision(1);
    for (const auto* map:maps)
    {
        if (!onlyMap.empty() && onlyMap!=map) continue;
        const auto arena=loadArena(data/"maps"/(std::string(map)+".json"));
        for (std::size_t mode=firstMode;mode<modeEnd;++mode)
        for (std::size_t count=2;count<=(tiny ? 2U : maxPlayers);++count)
        for (std::size_t level=0;level<(tiny ? 1U : levels.size());++level)
        for (int gifts=tiny ? 1 : 0;gifts<=1;++gifts)
        for (std::size_t preset=0;preset<(tiny ? 1U : presets.size());++preset)
        {
            const auto matchMode=static_cast<MatchMode>(mode);
            if (!validPlayerCount(matchMode,count)) continue;
            std::array<unsigned,maxPlayers> wins{}, spawnIds{}, capture{};
            std::array<unsigned,4> pickups{}, holders{}, winningHolders{};
            std::vector<Tick> lengths;
            unsigned draws=0, timeouts=0, knockouts=0, walls=0, stalled=0;
            double ticks=0, contested=0;
            for (unsigned match=0;match<matches;++match)
            {
                const auto seed=firstSeed+match;
                Settings settings;
                settings.mode=matchMode;
                settings.presentDrops=gifts!=0;
                settings.playerCount=count;
                applyMatchPreset(settings,preset==0 ? MatchPreset::Quick : MatchPreset::Standard);
                settings.weatherSeed=seed;
                settings.objectiveSeed=seed;
                auto rules=settings.matchRules();
                if (tiny) rules.duration=20*ticksPerSecond;
                World world(rules,arena);
                std::array<ComputerPlayer,maxPlayers> bots;
                for (std::size_t slot=0;slot<count;++slot)
                    bots[slot]=ComputerPlayer(static_cast<ComputerDifficulty>(level==3 ? (slot+match)%3 : level));
                while (world.result()==MatchResult::Playing) stepBots(world,bots);
                const auto result=world.result();
                const auto winner=hasWinner(result) ? winnerSlot(result)+1 : 0;
                const auto& stats=world.stats();
                const bool teamWin=hasTeamWinner(result);
                const std::string victor=teamWin ? (result==MatchResult::TeamA ? "A" : "B") : std::to_string(winner);
                draws+=result==MatchResult::Draw;
                timeouts+=world.endReason()==MatchEnd::TimeLimit;
                lengths.push_back(world.tick());
                ticks+=world.tick();
                contested+=stats.contestedTicks;
                stalled+=mode!=2 && stats.longestScoreGap>=60*ticksPerSecond;
                csv<<map<<','<<modes[mode]<<','<<count<<','<<levels[level]<<','<<gifts<<','<<presets[preset]
                   <<','<<seed<<','<<victor<<','<<matchEndName(world.endReason())<<','<<world.tick()
                   <<','<<stats.contestedTicks<<','<<(mode==2 ? 0 : stats.longestScoreGap);
                for (std::size_t slot=0;slot<maxPlayers;++slot)
                {
                    if (slot>=count) { csv<<",,,,,,,,,,,,,,"; continue; }
                    const auto& player=world.players()[slot];
                    const auto& recap=stats.players[slot];
                    spawnIds[slot]=world.arena().spawns[slot].id;
                    const bool won=teamWin ? (flagTeam(slot)==0)==(result==MatchResult::TeamA) : winner==slot+1;
                    wins[slot]+=won;
                    capture[slot]+=recap.captureTicks;
                    knockouts+=recap.knockedOut;
                    walls+=recap.walls;
                    csv<<','<<spawnIds[slot]<<','<<difficultyName(bots[slot].difficulty())<<','<<player.score
                       <<','<<player.health<<','<<player.lives<<','<<recap.knockouts<<','<<recap.knockedOut<<','<<recap.captureTicks
                       <<','<<recap.survivalTicks;
                    for (std::size_t power=0;power<pickups.size();++power)
                    {
                        pickups[power]+=recap.powers[power];
                        holders[power]+=recap.powers[power]>0;
                        winningHolders[power]+=recap.powers[power]>0 && won;
                        csv<<','<<recap.powers[power];
                    }
                    csv<<','<<recap.walls;
                }
                csv<<'\n';
            }
            std::sort(lengths.begin(),lengths.end());
            const double median=(static_cast<double>(lengths[matches/2])+lengths[(matches-1)/2])/2/ticksPerSecond;
            const double p90=static_cast<double>(lengths[matches-1-matches/10])/ticksPerSecond;
            report<<"| "<<map<<" | "<<modes[mode]<<" | "<<count<<" | "<<levels[level]<<" | "<<gifts<<" | "<<presets[preset]<<" | ";
            bool spawnFlag=false;
            for (std::size_t slot=0;slot<count;++slot)
            {
                const double share=100.0*wins[slot]/matches;
                if (slot) report<<", ";
                report<<spawnIds[slot]<<": "<<share;
                spawnFlag|=count==2 || mode==3 ? share<35 || share>65 : share>150.0/count;
            }
            report<<" | "<<100.0*draws/matches<<" | "<<100.0*timeouts/matches<<" | "<<median<<" / "<<p90
                  <<" | "<<knockouts*60.0*ticksPerSecond/ticks<<" | ";
            const auto totalCapture=std::accumulate(capture.begin(),capture.end(),0.0);
            for (std::size_t slot=0;slot<count && totalCapture>0;++slot)
            {
                if (slot) report<<", ";
                report<<100*capture[slot]/totalCapture;
            }
            report<<" | "<<100*contested/ticks<<" | ";
            if (mode==2) report<<median;
            report<<" | ";
            for (std::size_t power=0;power<pickups.size();++power)
            {
                if (power) report<<", ";
                report<<pickups[power]<<"/";
                if (holders[power]) report<<100.0*winningHolders[power]/holders[power]; else report<<"-";
            }
            report<<" | "<<walls<<" | ";
            if (spawnFlag) report<<"Spawn share. ";
            if (100.0*timeouts/matches>30) report<<"Timeout. ";
            if (stalled>0) report<<stalled<<" stalled (60s).";
            report<<" |\n";
        }
        if (tiny) break;
    }
}

unsigned number(const char* arg)
{
    std::size_t consumed=0;
    const auto value=std::stoul(arg,&consumed);
    if (arg[consumed] || value>std::numeric_limits<unsigned>::max())
        throw std::invalid_argument("Invalid unsigned integer");
    return static_cast<unsigned>(value);
}
} // namespace

int main(int argc, char** argv)
{
    try
    {
        if (argc<4 || argc>8)
        {
            std::cerr<<"Usage: snowstorm_sweep DATA_DIR CSV MARKDOWN [MATCHES_PER_CELL=50] [FIRST_SEED=0] [--tiny|--all|--objectives|--koth|--ctf [MAP_ID]]\n";
            return 1;
        }
        const unsigned matches=argc>4 ? number(argv[4]) : 50;
        const unsigned firstSeed=argc>5 ? number(argv[5]) : 0;
        const std::string_view filter=argc>=7 ? argv[6] : "";
        const bool mapFilter=filter=="--all" || filter=="--objectives" || filter=="--koth" || filter=="--ctf";
        const std::string_view onlyMap=argc==8 ? argv[7] : "";
        if (argc==8 && (!mapFilter || std::find(maps.begin(),maps.end(),onlyMap)==maps.end()))
            throw std::invalid_argument("MAP_ID must be a native map and requires --all, --objectives, --koth or --ctf");
        if (!matches || matches>10000 || firstSeed>std::numeric_limits<unsigned>::max()-(matches-1) || (argc>=7 && filter!="--tiny" && !mapFilter))
            throw std::invalid_argument("Invalid seed range, match count or mode");
        std::ofstream csv(argv[2]), report(argv[3]);
        csv.exceptions(std::ios::failbit|std::ios::badbit);
        report.exceptions(std::ios::failbit|std::ios::badbit);
        run(csv,report,argv[1],matches,firstSeed,filter,onlyMap);
        csv.close();
        report.close();
    }
    catch (const std::exception& error)
    {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
