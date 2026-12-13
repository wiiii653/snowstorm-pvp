#include "snowstorm/data/Progress.hpp"
#include <nlohmann/json.hpp>
#include <chrono>
#include <fstream>

namespace snowstorm
{
namespace
{
using Json=nlohmann::json;
namespace fs=std::filesystem;
constexpr std::pair<const char*,Total Career::*> fields[]={
    {"throws",&Career::throws},{"projectiles",&Career::projectiles},{"hits",&Career::hits},
    {"knockouts",&Career::knockouts},{"walls",&Career::walls},{"dodges",&Career::dodges},
    {"gifts",&Career::gifts},{"hillTicks",&Career::hillTicks},{"captures",&Career::captures},
    {"returns",&Career::returns},{"ticks",&Career::ticks},{"bestHill",&Career::bestHill},
    {"bestHits",&Career::bestHits},{"streak",&Career::streak},{"bestWins",&Career::bestWins},
    {"maps",&Career::maps},{"weather",&Career::weather},{"flawless",&Career::flawless},{"lastLife",&Career::lastLife}
};

std::optional<Careers> read(const fs::path& path) noexcept
{
    try
    {
        if (fs::file_size(path)>65536) return {};
        std::ifstream file(path);
        const auto depthLimit=[](int depth,Json::parse_event_t,Json&) {
            if (depth>6) throw std::invalid_argument("nested progress");
            return true;
        };
        const auto root=Json::parse(file,depthLimit);
        const auto& rows=root.at("profiles");
        Careers result{};
        const auto version=root.at("version");
        if ((version!=1 && version!=2) || !rows.is_array() || rows.size()!=result.size()) return {};
        const auto count=[](const Json& n) {
            if (!n.is_number_unsigned() || n.get<Total>()>1000000000000ULL)
                throw std::invalid_argument("invalid career total");
            return n.get<Total>();
        };
        for (std::size_t i=0;i<rows.size();++i)
        {
            auto& c=result[i];
            const auto& row=rows[i];
            for (const auto& [key,field]:fields) c.*field=count(row.at(key));
            if (c.weather>15 || c.maps>(version==1 ? 31U : 255U) || c.hits>c.projectiles || c.flawless>1 || c.lastLife>1) return {};
            c.legacyTour=version==1 ? c.maps==31 : row.at("legacyTour").get<bool>();
            if (c.legacyTour && (c.maps&31)!=31) return {};
            for (std::size_t j=0;j<c.won.size();++j)
            {
                c.played[j]=count(row.at("played").at(j));
                c.won[j]=count(row.at("won").at(j));
                if (c.won[j]>c.played[j]) return {};
            }
        }
        return result;
    }
    catch (...) { return {}; }
}

void write(const fs::path& path,const Careers& careers)
{
    Json profiles=Json::array();
    for (const auto& c:careers)
    {
        Json row={{"legacyTour",c.legacyTour},{"played",c.played},{"won",c.won}};
        for (const auto& [key,field]:fields) row[key]=c.*field;
        profiles.push_back(row);
    }
    auto temporary=path;
    temporary+=".tmp."+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    try
    {
        std::ofstream out;
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(temporary);
        out<<Json{{"version",2},{"profiles",profiles}}.dump(2)<<'\n';
        out.close();
        fs::rename(temporary,path);
    }
    catch (...)
    {
        std::error_code ec;
        fs::remove(temporary,ec);
        throw;
    }
}
}
Careers loadProgress(const fs::path& path) noexcept
{
    try
    {
        if (const auto primary=read(path)) return *primary;
        auto backup=path;
        backup+=".bak";
        return read(backup).value_or(Careers{});
    }
    catch (...) { return {}; }
}

bool saveProgress(const fs::path& path,const Careers& careers) noexcept
{
    try
    {
        if (!path.parent_path().empty()) fs::create_directories(path.parent_path());
        auto backup=path;
        backup+=".bak";
        if (const auto previous=read(path)) write(backup,*previous);
        else if (!read(backup)) write(backup,careers);
        write(path,careers);
        return true;
    }
    catch (...) { return false; }
}
}
