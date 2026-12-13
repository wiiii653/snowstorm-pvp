#include "snowstorm/data/Files.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace
{
using J=nlohmann::json;
using namespace snowstorm;

void fillUnevenTeam(Settings& settings)
{
    if (settings.playerCount!=3 || validPlayerCount(settings.mode,settings.playerCount)) return;
    settings.slotTypes[3]=Opponent::Computer;
    settings.slotDifficulties[3]=settings.difficulty;
    settings.playerCount=4;
}

[[noreturn]] void fail(const std::string& message) { throw std::invalid_argument(message); }
float number(const J& value)
{
    if (!value.is_number()) fail("expected a number");
    const double n=value.get<double>();
    if (!std::isfinite(n) || std::abs(n)>std::numeric_limits<float>::max()) fail("number must be finite");
    return static_cast<float>(n);
}
int integer(const J& value)
{
    if (!value.is_number_integer()) fail("expected an integer");
    const auto n=value.get<double>();
    if (n<0 || n>std::numeric_limits<int>::max()) fail("integer out of range");
    return value.get<int>();
}
std::string read(const std::filesystem::path& path)
{
    std::ifstream file(path,std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open "+path.string());
    std::string text;
    char buffer[4096];
    while (file.read(buffer,sizeof(buffer)) || file.gcount()>0)
    {
        text.append(buffer,static_cast<std::size_t>(file.gcount()));
        if (text.size()>2*1024*1024) fail("JSON file exceeds 2 MiB");
    }
    if (!file.eof()) throw std::runtime_error("Cannot read "+path.string());
    return text;
}
void write(const std::filesystem::path& path, const J& data)
{
    if (path.empty()) fail("empty output path");
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
    auto temporary=path;
    temporary += ".tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    try
    {
        {
            std::ofstream file(temporary,std::ios::binary|std::ios::trunc);
            file << data.dump(2) << '\n';
            file.flush();
            if (!file) throw std::runtime_error("Cannot write "+path.string());
            file.close();
            if (!file) throw std::runtime_error("Cannot close "+path.string());
        }
        std::filesystem::rename(temporary,path);
    }
    catch (...)
    {
        std::error_code ignored;
        std::filesystem::remove(temporary,ignored);
        throw;
    }
}
Arena nativeArena(const J& root)
{
    if (integer(root.at("version"))!=1) fail("unsupported arena version");
    const auto& size=root.at("size");
    if (!size.is_array() || size.size()!=2) fail("size must contain width and height");
    Arena a{root.at("id").get<std::string>(),root.at("name").get<std::string>(),number(size[0]),number(size[1]),{}, {}};
    if (!root.at("obstacles").is_array() || !root.at("spawns").is_array()) fail("obstacles and spawns must be arrays");
    for (const auto& o:root.at("obstacles"))
    {
        const float x=number(o.at("x")), y=number(o.at("y"));
        a.obstacles.push_back({static_cast<std::uint32_t>(integer(o.at("id"))), {x,y},
            {x+number(o.at("width")),y+number(o.at("height"))}});
    }
    for (const auto& s:root.at("spawns"))
        a.spawns.push_back({static_cast<std::uint32_t>(integer(s.at("id"))),{number(s.at("x")),number(s.at("y"))}});
    if (root.contains("props"))
    {
        if (!root.at("props").is_array()) fail("props must be an array");
        for (const auto& p:root.at("props"))
        {
            const auto kind=p.at("kind").get<std::string>();
            if (kind!="tree" && kind!="bulbed-tree" && kind!="snowman") fail("unknown prop kind");
            a.props.push_back({static_cast<std::uint32_t>(integer(p.at("id"))),
                {number(p.at("x")),number(p.at("y"))}, kind=="tree" ? ObstacleKind::Tree :
                kind=="bulbed-tree" ? ObstacleKind::BulbedTree : ObstacleKind::Snowman});
        }
    }
    if (root.contains("hill_points"))
    {
        const auto& points=root.at("hill_points");
        if (!points.is_array()) fail("hill_points must be an array");
        for (const auto& point:points)
            a.hillPoints.push_back({number(point.at("x")),number(point.at("y"))});
    }
    return a;
}
Arena ldtkArena(const J& root, std::string_view selected)
{
    if (root.value("externalLevels",false)) fail("LDtk external levels are not supported; embed levels before saving");
    if (!root.value("worlds",J::array()).empty()) fail("LDtk multi-world projects are not supported");
    const auto& levels=root.at("levels");
    if (!levels.is_array() || levels.empty()) fail("LDtk project contains no levels");
    const J* level=nullptr;
    if (selected.empty())
    {
        if (levels.size()!=1) fail("select an LDtk level with --level IDENTIFIER");
        level=&levels[0];
    }
    else for (const auto& candidate:levels)
        if (candidate.at("identifier").get<std::string>()==selected) level=&candidate;
    if (!level) fail("requested LDtk level was not found");
    Arena a;
    a.name=level->at("identifier").get<std::string>();
    a.id=a.name;
    for (auto& c:a.id) if (c>='A'&&c<='Z') c=static_cast<char>(c-'A'+'a');
    const auto& layers=level->at("layerInstances");
    if (!layers.is_array()) fail("LDtk level must contain embedded layer instances");
    bool collision=false, spawnLayer=false;
    for (const auto& layer:layers)
    {
        const auto name=layer.at("__identifier").get<std::string>();
        if (name!="Collision" && name!="Spawns") continue;
        if (integer(layer.at("__cWid"))!=24 || integer(layer.at("__cHei"))!=24) fail("LDtk layers must be 24 by 24 cells");
        const int grid=integer(layer.at("__gridSize"));
        if (grid<=0 || grid>256 || integer(level->at("pxWid"))!=24*grid || integer(level->at("pxHei"))!=24*grid)
            fail("LDtk level dimensions must match its 24x24 grid");
        if (number(layer.value("__pxTotalOffsetX",J(0)))!=0 || number(layer.value("__pxTotalOffsetY",J(0)))!=0)
            fail("LDtk layer offsets are not supported");
        if (name=="Collision")
        {
            if (collision || layer.at("__type")!="IntGrid") fail("expected one Collision IntGrid layer");
            collision=true;
            const auto& cells=layer.at("intGridCsv");
            if (!cells.is_array() || cells.size()!=576) fail("Collision needs 576 grid cells");
            std::uint32_t id=1;
            for (int y=0;y<24;++y)
                for (int x=0;x<24;)
                {
                    const auto value=integer(cells[y*24+x]);
                    if (value>1) fail("Collision values must be 0 (empty) or 1 (cover)");
                    if (value==0) { ++x; continue; }
                    const int start=x;
                    while (x<24 && integer(cells[y*24+x])==1) ++x;
                    // Extend identical runs on the previous row into one cover block.
                    auto previous=std::find_if(a.obstacles.begin(),a.obstacles.end(),[&](const auto& o) {
                        return o.minimum.x==start && o.maximum.x==x && o.maximum.y==y;
                    });
                    if (previous!=a.obstacles.end()) previous->maximum.y=static_cast<float>(y+1);
                    else a.obstacles.push_back({id++,{static_cast<float>(start),static_cast<float>(y)},
                        {static_cast<float>(x),static_cast<float>(y+1)}});
                }
        }
        else
        {
            if (spawnLayer || layer.at("__type")!="Entities") fail("expected one Spawns entity layer");
            spawnLayer=true;
            for (const auto& entity:layer.at("entityInstances"))
            {
                const auto kind=entity.at("__identifier");
                if (kind!="PlayerSpawn" && kind!="HillPoint") continue;
                const auto& gridPosition=entity.at("__grid");
                if (!gridPosition.is_array() || gridPosition.size()!=2) fail("PlayerSpawn and HillPoint need a grid position");
                if (kind=="HillPoint")
                {
                    a.hillPoints.push_back({integer(gridPosition[0])+0.5F,integer(gridPosition[1])+0.5F});
                    continue;
                }
                const J* spawnId=nullptr;
                for (const auto& field:entity.at("fieldInstances"))
                    if (field.at("__identifier")=="SpawnId") spawnId=&field.at("__value");
                if (!spawnId) fail("PlayerSpawn needs an integer SpawnId field");
                a.spawns.push_back({static_cast<std::uint32_t>(integer(*spawnId)),
                    {static_cast<float>(integer(gridPosition[0]))+0.5F,static_cast<float>(integer(gridPosition[1]))+0.5F}});
            }
        }
    }
    if (!collision || !spawnLayer) fail("LDtk needs Collision and Spawns layers");
    return a;
}
}
namespace snowstorm
{
Arena parseArena(std::string_view source, std::string_view level)
{
    try
    {
        auto root=J::parse(source);
        if (!root.is_object()) fail("arena root must be an object");
        auto a=root.contains("levels") ? ldtkArena(root,level) : nativeArena(root);
        validateArena(a);
        return a;
    }
    catch (const std::exception& e) { throw std::invalid_argument(std::string("Cannot parse arena: ")+e.what()); }
}
Arena loadArena(const std::filesystem::path& path, std::string_view level)
{
    try { return parseArena(read(path),level); }
    catch (const std::exception& e) { throw std::runtime_error(path.string()+": "+e.what()); }
}
void saveArena(const std::filesystem::path& path, Arena a)
{
    validateArena(a);
    J root={{"version",1},{"id",a.id},{"name",a.name},{"size",{a.width,a.height}},{"obstacles",J::array()},{"spawns",J::array()}};
    for (const auto& o:a.obstacles) root["obstacles"].push_back({{"id",o.id},{"x",o.minimum.x},{"y",o.minimum.y},
        {"width",o.maximum.x-o.minimum.x},{"height",o.maximum.y-o.minimum.y}});
    for (const auto& s:a.spawns) root["spawns"].push_back({{"id",s.id},{"x",s.position.x},{"y",s.position.y}});
    root["props"]=J::array();
    for (const auto& p:a.props)
        root["props"].push_back({{"id",p.id},{"x",p.center.x},{"y",p.center.y},
            {"kind",p.kind==ObstacleKind::Tree ? "tree" : p.kind==ObstacleKind::BulbedTree ? "bulbed-tree" : "snowman"}});
    if (!a.hillPoints.empty())
        for (const auto point:a.hillPoints) root["hill_points"].push_back({{"x",point.x},{"y",point.y}});
    write(path,root);
}
char playerNameCharacter(char32_t c)
{
    if (c>='a' && c<='z') c=c-'a'+'A';
    if ((c>='A' && c<='Z') || (c>='0' && c<='9') || c==' ' || c=='-' ||
        c=='/' || c=='.' || c==':' || c=='+') return static_cast<char>(c);
    return 0;
}
std::string sanitizePlayerName(std::string_view name)
{
    std::string clean;
    for (unsigned char byte : name)
    {
        const auto c=playerNameCharacter(byte);
        if (c && (c!=' ' || !clean.empty())) clean+=c;
        if (clean.size()==playerNameLimit) break;
    }
    while (!clean.empty() && clean.back()==' ') clean.pop_back();
    return clean;
}
void cycleProfileColor(PlayerProfiles& profiles, std::size_t slot, int direction)
{
    auto& profile=profiles.at(slot);
    constexpr std::size_t count=6; // Base outfits. Earned variants require a career check.
    const auto step=direction<0 ? count-1 : 1;
    do profile.colorId=(profile.colorId+step)%count;
    while (std::any_of(profiles.begin(),profiles.end(),[&](const auto& other) {
        return &other!=&profile && other.colorId==profile.colorId;
    }));
}

void normalizeProfiles(PlayerProfiles& profiles, Opponent opponent)
{
    for (std::size_t slot=0;slot<profiles.size();++slot)
    {
        auto& p=profiles[slot];
        p.name=sanitizePlayerName(p.name);
        if (p.name.empty() || (slot==1 && (p.name=="P2" || p.name=="CPU")))
            p.name=slot==1 && opponent==Opponent::Computer ? "CPU" : defaultPlayerProfiles[slot].name;
        if (p.colorId>=playerColorIds.size()) p.colorId=slot;
        if (p.trailId>=trailIds.size()) p.trailId=0;
        if (p.podiumId>=podiumIds.size()) p.podiumId=0;
        if (p.hatId>=playerHatIds.size()) p.hatId=defaultPlayerProfiles[slot].hatId;
    }
    std::array<bool,playerColorIds.size()> used{};
    for (auto& profile:profiles)
    {
        while (used[profile.colorId]) profile.colorId=(profile.colorId+1)%6;
        used[profile.colorId]=true;
    }
}

MatchRules Settings::matchRules() const
{
    validateSettings(*this);
    return {scoreLimit,static_cast<Tick>(durationSeconds)*ticksPerSecond,slideBalance,weather,weatherSeed,mode,
        presentDrops.value_or(mode==MatchMode::KingOfTheHill),objectiveSeed,playerCount};
}
void applyMatchPreset(Settings& settings, MatchPreset preset)
{
    settings.customHillLimits=settings.mode==MatchMode::KingOfTheHill && preset==MatchPreset::Custom;
    if (preset==MatchPreset::Custom) return;
    if (settings.mode!=MatchMode::LastSnowmanStanding)
        settings.scoreLimit=presetScore(settings.mode,preset,settings.playerCount);
    settings.durationSeconds=preset==MatchPreset::Quick ? 180 : 300;
}
void cyclePlayerCount(Settings& settings, int direction)
{
    auto count=settings.playerCount;
    do
    {
        if (direction<0) count=count==2 ? maxPlayers : count-1;
        else count=count==maxPlayers ? 2 : count+1;
    } while (!validPlayerCount(settings.mode,count));
    changePlayerCount(settings,count);
}
void changePlayerCount(Settings& settings, std::size_t count)
{
    const auto preset=matchPreset(settings);
    settings.playerCount=count;
    fillUnevenTeam(settings);
    applyMatchPreset(settings,preset);
}
void changeMatchMode(Settings& settings, MatchMode mode)
{
    const auto preset=matchPreset(settings);
    settings.mode=mode;
    fillUnevenTeam(settings);
    settings.scoreLimit=std::min(settings.scoreLimit,maxScoreLimit(mode));
    applyMatchPreset(settings,preset);
    settings.presentDrops.reset();
}
void validateSettings(const Settings& s)
{
    if (s.tutorialStars<0 || s.tutorialStars>255) fail("tutorial_stars must be 0..255");
    if (!validPlayerCount(s.mode,s.playerCount)) fail("player_count must be 2..4 (2 or 4 for Capture the Flag)");
    for (std::size_t slot=0;slot<maxPlayers;++slot)
    {
        (void)computerTuning(s.aiLevel(slot));
        if (s.type(slot)!=Opponent::Human && s.type(slot)!=Opponent::Computer)
            fail("Invalid slot type");
    }
    if (!validWeatherMode(s.weather) || s.weatherSeed>static_cast<std::uint32_t>(std::numeric_limits<int>::max()))
        fail("Weather mode must be dynamic, clear, rain, snow or blizzard; seed must be 0..2147483647");
    if ((s.mode!=MatchMode::FreeForAll && s.mode!=MatchMode::KingOfTheHill && s.mode!=MatchMode::LastSnowmanStanding &&
         s.mode!=MatchMode::CaptureTheFlag) ||
        s.objectiveSeed>static_cast<std::uint32_t>(std::numeric_limits<int>::max()))
        fail("Invalid match mode or objective seed");
    if (static_cast<std::size_t>(s.rumble)>=rumbleIds.size()) fail("Invalid rumble setting");
    validateBindings(s.keyboardBindings);
    validateBindings(s.padBindings);
    if (static_cast<std::size_t>(s.displayStyle)>=displayStyleIds.size()) fail("Invalid display style");
    if ((s.uiScale!=1 && s.uiScale!=2) || s.musicVolume<0 || s.musicVolume>100 || s.effectsVolume<0 || s.effectsVolume>100)
        fail("UI scale must be 1 or 2; music/effects volume must be 0..100");
    if (s.opponent!=Opponent::Human && s.opponent!=Opponent::Computer)
        fail("Invalid opponent: expected human or computer");
    if (s.slideBalance!=SlideBalance::Classic && s.slideBalance!=SlideBalance::Tactical)
        fail("Invalid slide balance: expected classic or tactical");
    if (s.scoreLimit<1 || s.scoreLimit>maxScoreLimit(s.mode) || s.durationSeconds<30 || s.durationSeconds>1800 ||
        !std::isfinite(s.movementDeadzone) || s.movementDeadzone<0 || s.movementDeadzone>0.5F ||
        !std::isfinite(s.aimDeadzone) || s.aimDeadzone<0 || s.aimDeadzone>0.5F ||
        s.pixelScale<1 || s.pixelScale>4 || s.map.empty() || s.map.size()>512 || s.level.size()>64)
        fail("Invalid settings: score 1..50 (1..100 in KotH), duration 30..1800s, deadzones 0..0.5, scale 1..4, nonempty map path required");
}
Settings parseSettings(std::string_view source)
{
    try
    {
        const auto root=J::parse(source);
        if (integer(root.at("version"))!=1) fail("unsupported settings version");
        Settings s;
        const auto mode=root.value("match_mode",std::string("free-for-all"));
        if (mode=="king-of-the-hill") s.mode=MatchMode::KingOfTheHill;
        else if (mode=="capture-the-flag") s.mode=MatchMode::CaptureTheFlag;
        else if (mode=="last-snowman-standing" || mode=="last_snowman_standing")
            s.mode=MatchMode::LastSnowmanStanding;
        else if (mode!="free-for-all" && mode!="points") fail("Unknown match_mode");
        if (root.contains("present_drops")) s.presentDrops=root.at("present_drops").get<bool>();
        if (root.contains("objective_seed")) s.objectiveSeed=static_cast<std::uint32_t>(integer(root.at("objective_seed")));
        if (root.contains("weather"))
        {
            const auto value=root.at("weather").get<std::string>();
            constexpr std::array<std::string_view,5> modes{"dynamic","clear","rain","snow","blizzard"};
            const auto found=std::find(modes.begin(),modes.end(),value);
            if (found==modes.end()) fail("weather must be dynamic, clear, rain, snow or blizzard");
            s.weather=static_cast<WeatherMode>(found-modes.begin());
        }
        if (root.contains("weather_seed")) s.weatherSeed=static_cast<std::uint32_t>(integer(root.at("weather_seed")));
        if (root.contains("ai_difficulty"))
        {
            const auto value=root.at("ai_difficulty").get<std::string>();
            if (value!="easy" && value!="normal" && value!="hard") fail("ai_difficulty must be easy, normal or hard");
            s.difficulty=value=="easy" ? ComputerDifficulty::Easy : value=="hard" ? ComputerDifficulty::Hard : ComputerDifficulty::Normal;
        }
        if (root.contains("display_style"))
        {
            const auto style=root.at("display_style").get<std::string>();
            const auto found=std::find(displayStyleIds.begin(),displayStyleIds.end(),style);
            if (found==displayStyleIds.end()) fail("display_style must be clean, arcade or crt");
            s.displayStyle=static_cast<DisplayStyle>(found-displayStyleIds.begin());
        }
        if (root.contains("ui_scale")) s.uiScale=integer(root.at("ui_scale"));
        if (root.contains("music_volume")) s.musicVolume=integer(root.at("music_volume"));
        if (root.contains("effects_volume")) s.effectsVolume=integer(root.at("effects_volume"));
        if (root.contains("keyboard_bindings"))
        {
            const auto& bindings=root.at("keyboard_bindings");
            if (!bindings.is_object()) fail("keyboard_bindings must be an object");
            for (const auto& player:bindings.items())
            {
                if ((player.key()!="p1" && player.key()!="p2") || !player.value().is_object()) fail("Invalid keyboard player bindings");
                const std::size_t slot=player.key()=="p1" ? 0 : 1;
                for (const auto& action:player.value().items())
                {
                    const auto found=std::find(actionNames.begin(),actionNames.end(),action.key());
                    if (found==actionNames.end()) fail("Unknown keyboard action");
                    const auto key=parseKey(action.value().get<std::string>());
                    if (!key) fail("Unsupported or reserved keyboard binding");
                    s.keyboardBindings[slot][static_cast<std::size_t>(found-actionNames.begin())]=*key;
                }
            }
        }
        if (root.contains("controller_bindings"))
        {
            const auto& bindings=root.at("controller_bindings");
            if (!bindings.is_object()) fail("controller_bindings must be an object");
            for (const auto& player:bindings.items())
            {
                if (player.key().size()!=2 || player.key()[0]!='p' || player.key()[1]<'1' ||
                    player.key()[1]>'4' || !player.value().is_object()) fail("Invalid controller player bindings");
                const std::size_t slot=player.key()[1]-'1';
                for (const auto& action:player.value().items())
                {
                    const auto found=std::find(actionNames.begin()+4,actionNames.begin()+7,action.key());
                    if (found==actionNames.begin()+7 || !action.value().is_array()) fail("Invalid controller action");
                    PadMask mask=0;
                    for (const auto& value:action.value())
                    {
                        const auto name=value.get<std::string>();
                        const auto button=std::find(padControlNames.begin(),padControlNames.end(),name);
                        if (button==padControlNames.end()) fail("Unsupported controller binding");
                        const auto bit=padBit(static_cast<PadControl>(button-padControlNames.begin()));
                        if (mask & bit) fail("Duplicate controller binding");
                        mask=static_cast<PadMask>(mask|bit);
                    }
                    s.padBindings[slot][static_cast<std::size_t>(found-(actionNames.begin()+4))]=mask;
                }
            }
        }
        if (root.contains("opponent"))
        {
            const auto opponent=root.at("opponent").get<std::string>();
            if (opponent!="human" && opponent!="computer") fail("opponent must be human or computer");
            s.opponent=opponent=="computer" ? Opponent::Computer : Opponent::Human;
        }
        if (root.contains("player_count")) s.playerCount=integer(root.at("player_count"));
        s.scoreLimit=root.contains("score_limit") ? integer(root.at("score_limit")) :
            presetScore(s.mode,MatchPreset::Standard,s.playerCount);
        if (root.contains("duration_seconds")) s.durationSeconds=integer(root.at("duration_seconds"));
        if (s.mode==MatchMode::KingOfTheHill || s.mode==MatchMode::CaptureTheFlag)
        {
            const auto preset=root.value("match_preset",std::string{});
            if (preset=="quick") applyMatchPreset(s,MatchPreset::Quick);
            else if (preset=="standard") applyMatchPreset(s,MatchPreset::Standard);
            else if (preset=="custom") applyMatchPreset(s,MatchPreset::Custom);
            else if (!preset.empty()) fail("Unknown match_preset");
            else if (s.mode==MatchMode::KingOfTheHill && root.contains("score_limit"))
            {
                // Only complete two-player pairs denoted presets in older saves.
                const auto legacy=root.contains("duration_seconds") ?
                    matchPreset(s.mode,s.scoreLimit,s.durationSeconds,2) : MatchPreset::Custom;
                applyMatchPreset(s,legacy);
            }
        }
        if (root.contains("movement_deadzone")) s.movementDeadzone=number(root.at("movement_deadzone"));
        if (root.contains("aim_deadzone")) s.aimDeadzone=number(root.at("aim_deadzone"));
        if (root.contains("match_log")) s.matchLog=root.at("match_log").get<bool>();
        if (root.contains("tutorial_stars")) s.tutorialStars=integer(root.at("tutorial_stars"));
        if (root.contains("rumble"))
        {
            const auto value=root.at("rumble").get<std::string>();
            const auto found=std::find(rumbleIds.begin(),rumbleIds.end(),value);
            if (found==rumbleIds.end()) fail("rumble must be off, low or normal");
            s.rumble=static_cast<Rumble>(found-rumbleIds.begin());
        }
        if (root.contains("auto_replay")) s.autoReplay=root.at("auto_replay").get<bool>();
        if (root.contains("screen_shake")) s.screenShake=root.at("screen_shake").get<bool>();
        if (root.contains("animations")) s.animations=root.at("animations").get<bool>();
        if (root.contains("keyboard_auto_fire")) s.keyboardAutoFire=root.at("keyboard_auto_fire").get<bool>();
        if (root.contains("slide_balance"))
        {
            const auto value=root.at("slide_balance").get<std::string>();
            if (value!="classic" && value!="tactical") fail("slide_balance must be classic or tactical");
            s.slideBalance=value=="tactical" ? SlideBalance::Tactical : SlideBalance::Classic;
        }
        if (root.contains("pixel_scale")) s.pixelScale=integer(root.at("pixel_scale"));
        if (root.contains("map")) s.map=root.at("map").get<std::string>();
        if (root.contains("level")) s.level=root.at("level").get<std::string>();
        if (root.contains("slots"))
        {
            const auto& slots=root.at("slots");
            if (!slots.is_array() || slots.size()>maxPlayers) fail("slots must be an array of up to four entries");
            for (std::size_t slot=0;slot<slots.size();++slot)
            {
                const auto& entry=slots.at(slot);
                const auto type=entry.at("type").get<std::string>();
                const auto level=entry.at("difficulty").get<std::string>();
                if (type!="human" && type!="computer") fail("Invalid slot type");
                if (level!="easy" && level!="normal" && level!="hard") fail("Invalid slot difficulty");
                const auto opponent=type=="human" ? Opponent::Human : Opponent::Computer;
                const auto difficulty=level=="easy" ? ComputerDifficulty::Easy :
                    level=="hard" ? ComputerDifficulty::Hard : ComputerDifficulty::Normal;
                if (slot==1) { s.opponent=opponent; s.difficulty=difficulty; }
                else { s.slotTypes[slot]=opponent; s.slotDifficulties[slot]=difficulty; }
                const bool onPad=entry.value("controller_only",false);
                s.controllerOnly[slot]=slot>=2 || onPad;
            }
        }
        const auto profiles=root.find("players");
        const auto colorId=[](std::string_view value) -> std::optional<std::size_t> {
            // Profile names previously saved on this branch map in palette order.
            constexpr std::array<std::string_view,4> oldIds{"mint","plum","gold","slate"};
            const auto found=std::find(playerColorIds.begin(),playerColorIds.end(),value);
            if (found!=playerColorIds.end()) return found-playerColorIds.begin();
            const auto old=std::find(oldIds.begin(),oldIds.end(),value);
            if (old!=oldIds.end()) return 2+(old-oldIds.begin());
            return std::nullopt;
        };
        if (profiles==root.end() && root.contains("outfits"))
        {
            const auto& outfits=root.at("outfits");
            if (!outfits.is_object()) fail("outfits must be an object");
            for (const auto& entry:outfits.items())
            {
                if (entry.key()!="p1" && entry.key()!="p2") fail("Invalid outfit player");
                const auto color=colorId(entry.value().get<std::string>());
                if (!color) fail("Unknown outfit colour");
                s.players[entry.key()=="p1" ? 0 : 1].colorId=*color;
            }
            if (s.players[0].colorId==s.players[1].colorId) fail("Legacy outfits must differ");
        }
        if (profiles!=root.end() && profiles->is_array())
        {
            for (std::size_t i=0;i<std::min(s.players.size(),profiles->size());++i)
            {
                const auto& item=(*profiles)[i];
                if (!item.is_object()) continue;
                auto& p=s.players[i];
                const auto name=item.find("name");
                if (name!=item.end() && name->is_string()) p.name=name->get<std::string>();
                const auto id=[&](const char* key,const auto& values,std::size_t fallback) {
                    const auto field=item.find(key);
                    if (field==item.end() || !field->is_string()) return fallback;
                    const auto found=std::find(values.begin(),values.end(),field->get_ref<const std::string&>());
                    return found==values.end() ? fallback : static_cast<std::size_t>(found-values.begin());
                };
                const auto color=item.find("colorId");
                if (color!=item.end() && color->is_string())
                    p.colorId=colorId(color->get_ref<const std::string&>()).value_or(i);
                p.trailId=id("trailId",trailIds,0);
                p.podiumId=id("podiumId",podiumIds,0);
                p.hatId=id("hatId",playerHatIds,defaultPlayerProfiles[i].hatId);
            }
        }
        normalizeProfiles(s.players,s.opponent);
        fillUnevenTeam(s);
        validateSettings(s);
        return s;
    }
    catch (const std::exception& e) { throw std::invalid_argument(std::string("Cannot parse settings: ")+e.what()); }
}
Settings loadSettings(const std::filesystem::path& path) { return parseSettings(read(path)); }
Settings accessibilitySettings(Settings active, const Settings& edited)
{
    active.displayStyle=edited.displayStyle;
    active.uiScale=edited.uiScale;
    active.matchLog=edited.matchLog;
    active.screenShake=edited.screenShake;
    active.rumble=edited.rumble;
    active.autoReplay=edited.autoReplay;
    active.musicVolume=edited.musicVolume;
    active.effectsVolume=edited.effectsVolume;
    active.keyboardAutoFire=edited.keyboardAutoFire;
    active.keyboardBindings=edited.keyboardBindings;
    active.padBindings=edited.padBindings;
    validateSettings(active);
    return active;
}
Settings profileSettings(Settings active, PlayerProfiles edited)
{
    normalizeProfiles(edited,active.opponent);
    active.players=std::move(edited);
    return active;
}
void saveSettings(const std::filesystem::path& path, const Settings& s)
{
    validateSettings(s);
    auto weather=std::string(weatherModeName(s.weather));
    std::transform(weather.begin(),weather.end(),weather.begin(),[](char c) { return static_cast<char>(c-'A'+'a'); });
    J keyboard=J::object(), pads=J::object();
    for (std::size_t slot=0;slot<maxPlayers;++slot)
    {
        const auto player="p"+std::to_string(slot+1);
        for (std::size_t action=0;slot<2 && action<actionNames.size();++action)
            keyboard[player][std::string(actionNames[action])]=keyName(s.keyboardBindings[slot][action]);
        for (std::size_t action=0;action<3;++action)
        {
            auto values=J::array();
            for (std::size_t button=0;button<padControlNames.size();++button)
                if (s.padBindings[slot][action] & padBit(static_cast<PadControl>(button))) values.push_back(padControlNames[button]);
            pads[player][std::string(actionNames[action+4])]=std::move(values);
        }
    }
    auto profiles=s.players;
    normalizeProfiles(profiles,s.opponent);
    J players=J::array();
    for (const auto& profile:profiles)
        players.push_back({{"name",profile.name},{"colorId",playerColorIds[profile.colorId]},
                           {"hatId",playerHatIds[profile.hatId]},{"trailId",trailIds[profile.trailId]},
                           {"podiumId",podiumIds[profile.podiumId]}});
    J slots=J::array();
    for (std::size_t slot=0;slot<maxPlayers;++slot)
    {
        const auto level=s.aiLevel(slot);
        slots.push_back({{"type",s.type(slot)==Opponent::Computer ? "computer" : "human"},
            {"difficulty",level==ComputerDifficulty::Easy ? "easy" : level==ComputerDifficulty::Hard ? "hard" : "normal"},
            {"controller_only",slot>=2 || s.controllerOnly[slot]}});
    }
    J root={{"version",1},{"players",std::move(players)},{"slots",std::move(slots)},{"player_count",s.playerCount},{"score_limit",s.scoreLimit},{"duration_seconds",s.durationSeconds},
        {"movement_deadzone",s.movementDeadzone},{"aim_deadzone",s.aimDeadzone},{"screen_shake",s.screenShake},
        {"tutorial_stars",s.tutorialStars},
        {"animations",s.animations},{"match_log",s.matchLog},
        {"pixel_scale",s.pixelScale},{"map",s.map},{"level",s.level},
        {"opponent",s.opponent==Opponent::Computer ? "computer" : "human"},
        {"keyboard_auto_fire",s.keyboardAutoFire},
        {"weather",weather},{"weather_seed",s.weatherSeed},
        {"slide_balance",s.slideBalance==SlideBalance::Tactical ? "tactical" : "classic"},
        {"ai_difficulty",s.difficulty==ComputerDifficulty::Easy ? "easy" : s.difficulty==ComputerDifficulty::Hard ? "hard" : "normal"},
        {"rumble",rumbleIds.at(static_cast<std::size_t>(s.rumble))},{"auto_replay",s.autoReplay},
        {"display_style",displayStyleIds.at(static_cast<std::size_t>(s.displayStyle))},
        {"ui_scale",s.uiScale},{"music_volume",s.musicVolume},{"effects_volume",s.effectsVolume},
        {"keyboard_bindings",std::move(keyboard)},{"controller_bindings",std::move(pads)},
        {"match_mode",s.mode==MatchMode::CaptureTheFlag ? "capture-the-flag" :
            s.mode==MatchMode::KingOfTheHill ? "king-of-the-hill" :
            s.mode==MatchMode::LastSnowmanStanding ? "last-snowman-standing" : "free-for-all"},
        {"objective_seed",s.objectiveSeed}};
    if (s.mode==MatchMode::KingOfTheHill || s.mode==MatchMode::CaptureTheFlag)
    {
        const auto preset=matchPreset(s);
        root["match_preset"]=preset==MatchPreset::Quick ? "quick" :
            preset==MatchPreset::Standard ? "standard" : "custom";
    }
    if (s.presentDrops) root["present_drops"]=*s.presentDrops;
    write(path,root);
}
}
