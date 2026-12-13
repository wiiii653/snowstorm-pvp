#include "snowstorm/data/MatchLog.hpp"
#include <nlohmann/json.hpp>
#include <chrono>
#include <fstream>

namespace snowstorm
{
bool appendMatchLog(const std::filesystem::path& path, const World& world, const Settings& settings,
                    const MatchInputKinds& inputs, std::string_view buildVersion, bool enabled) noexcept
{
    if (!enabled || world.result()==MatchResult::Playing) return true;
    try
    {
        using nlohmann::json;
        const auto& rules=world.rules();
        constexpr std::array modes{"free_for_all","king_of_the_hill","last_snowman_standing","capture_the_flag"};
        constexpr std::array weather{"dynamic","clear","rain","snow","blizzard"};
        const auto preset=[&]() {
            if (rules.mode==MatchMode::KingOfTheHill && settings.customHillLimits) return "custom";
            switch (matchPreset(rules.mode,rules.scoreLimit,static_cast<int>(rules.duration/ticksPerSecond),world.players().size()))
            {
            case MatchPreset::Quick: return "quick";
            case MatchPreset::Standard: return "standard";
            default: return "custom";
            }
        };
        const auto now=std::chrono::system_clock::now().time_since_epoch();
        json record{
            {"schema_version",1},{"timestamp_unix",std::chrono::duration_cast<std::chrono::seconds>(now).count()},
            {"build_version",buildVersion},{"map",world.arena().id},{"mode",modes.at(static_cast<std::size_t>(rules.mode))},
            {"preset",preset()},{"weather",weather.at(static_cast<std::size_t>(rules.weather))},
            {"final_weather",weatherName(world.weather().kind)},{"weather_seed",rules.weatherSeed},{"objective_seed",rules.objectiveSeed},{"presents_enabled",rules.presentDrops},
            {"score_limit",rules.scoreLimit},{"time_limit_ticks",rules.duration},
            {"player_count",world.players().size()},{"duration_ticks",world.tick()},{"ticks_per_second",ticksPerSecond},
            {"end_reason",matchEndName(world.endReason())},{"players",json::array()}};
        if (hasWinner(world.result())) record["winner_slot"]=winnerSlot(world.result())+1;
        else record["winner_slot"]=nullptr;
        if (world.captureTheFlag())
        {
            record["winner_team"]=hasTeamWinner(world.result()) ?
                json(world.result()==MatchResult::TeamA ? "A" : "B") : json(nullptr);
            record["team_scores"]={{"A",world.teamScore(0)},{"B",world.teamScore(1)}};
        }
        for (std::size_t slot=0;slot<world.players().size();++slot)
        {
            const auto& player=world.players()[slot];
            const auto& stats=world.stats().players[slot];
            const bool ai=settings.type(slot)==Opponent::Computer;
            record["players"].push_back({
                {"slot",slot+1},{"type",ai ? "computer" : "human"},{"input",inputs[slot]},
                {"difficulty",ai ? json(difficultyName(settings.aiLevel(slot))) : json(nullptr)},
                {"score",player.score},{"health",player.health},{"lives",player.lives},{"throws",stats.throws},{"projectiles",stats.projectiles},
                {"hits",stats.hits},{"accuracy",stats.accuracy()},{"knockouts",stats.knockouts},{"knocked_out",stats.knockedOut},
                {"walls",stats.walls},{"slide_dodges",stats.dodges},{"presents",stats.presents()},
                {"capture_ticks",stats.captureTicks},{"survival_ticks",stats.survivalTicks}});
            if (world.captureTheFlag()) record["players"].back()["team"]=flagTeam(slot)==0 ? "A" : "B";
        }
        const auto line=record.dump()+'\n';
        if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
        std::ofstream output(path,std::ios::app);
        output.exceptions(std::ios::failbit|std::ios::badbit);
        output<<line;
        output.close();
        return true;
    }
    catch (...)
    {
        return false;
    }
}
} // namespace snowstorm
