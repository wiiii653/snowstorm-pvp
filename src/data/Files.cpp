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
                if (entity.at("__identifier")!="PlayerSpawn") continue;
                const auto& gridPosition=entity.at("__grid");
                if (!gridPosition.is_array() || gridPosition.size()!=2) fail("PlayerSpawn must have a grid position");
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
    write(path,root);
}
MatchRules Settings::matchRules() const
{
    validateSettings(*this);
    return {scoreLimit,static_cast<Tick>(durationSeconds)*ticksPerSecond};
}
void validateSettings(const Settings& s)
{
    if (s.opponent!=Opponent::Human && s.opponent!=Opponent::Computer)
        fail("Invalid opponent: expected human or computer");
    if (s.scoreLimit<1 || s.scoreLimit>50 || s.durationSeconds<30 || s.durationSeconds>1800 ||
        !std::isfinite(s.movementDeadzone) || s.movementDeadzone<0 || s.movementDeadzone>0.5F ||
        !std::isfinite(s.aimDeadzone) || s.aimDeadzone<0 || s.aimDeadzone>0.5F ||
        s.pixelScale<1 || s.pixelScale>4 || s.map.empty() || s.map.size()>512 || s.level.size()>64)
        fail("Invalid settings: score 1..50, duration 30..1800s, deadzones 0..0.5, scale 1..4, nonempty map path required");
}
Settings parseSettings(std::string_view source)
{
    try
    {
        const auto root=J::parse(source);
        if (integer(root.at("version"))!=1) fail("unsupported settings version");
        Settings s;
        if (root.contains("opponent"))
        {
            const auto opponent=root.at("opponent").get<std::string>();
            if (opponent!="human" && opponent!="computer") fail("opponent must be human or computer");
            s.opponent=opponent=="computer" ? Opponent::Computer : Opponent::Human;
        }
        if (root.contains("score_limit")) s.scoreLimit=integer(root.at("score_limit"));
        if (root.contains("duration_seconds")) s.durationSeconds=integer(root.at("duration_seconds"));
        if (root.contains("movement_deadzone")) s.movementDeadzone=number(root.at("movement_deadzone"));
        if (root.contains("aim_deadzone")) s.aimDeadzone=number(root.at("aim_deadzone"));
        if (root.contains("animations")) s.animations=root.at("animations").get<bool>();
        if (root.contains("pixel_scale")) s.pixelScale=integer(root.at("pixel_scale"));
        if (root.contains("map")) s.map=root.at("map").get<std::string>();
        if (root.contains("level")) s.level=root.at("level").get<std::string>();
        validateSettings(s);
        return s;
    }
    catch (const std::exception& e) { throw std::invalid_argument(std::string("Cannot parse settings: ")+e.what()); }
}
Settings loadSettings(const std::filesystem::path& path) { return parseSettings(read(path)); }
void saveSettings(const std::filesystem::path& path, const Settings& s)
{
    validateSettings(s);
    write(path,{{"version",1},{"score_limit",s.scoreLimit},{"duration_seconds",s.durationSeconds},
        {"movement_deadzone",s.movementDeadzone},{"aim_deadzone",s.aimDeadzone},{"animations",s.animations},
        {"pixel_scale",s.pixelScale},{"map",s.map},{"level",s.level},
        {"opponent",s.opponent==Opponent::Computer ? "computer" : "human"}});
}
}
