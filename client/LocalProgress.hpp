#pragma once
#include "snowstorm/data/Progress.hpp"
#include <algorithm>

namespace snowstorm
{
struct LocalProgress
{
    std::filesystem::path path;
    Careers careers;
    CareerTracker tracker{};
    std::vector<Unlock> unlocks;
    std::size_t slot{};
    bool saveFailed{};

    explicit LocalProgress(const std::filesystem::path& settings)
        : path(settings.parent_path()/((settings.filename()=="progress.json" || settings.filename()=="progress.json.bak") ? "career.json" : "progress.json")), careers(loadProgress(path)) {}

    void finish(const World& world,const Settings& roster,bool live)
    {
        unlocks=finishMatch(careers,world,roster,tracker,live);
        bool human=false;
        for (std::size_t i=0;i<world.players().size();++i)
            if (roster.type(i)==Opponent::Human) human=true;
        saveFailed=live && human && !saveProgress(path,careers);
    }
    bool erase()
    {
        auto next=careers;
        next[slot]={};
        if (!saveProgress(path,next)) return false;
        careers=next;
        unlocks.clear();
        saveFailed=false;
        return true;
    }
    std::string toast(double seconds) const
    {
        if (saveFailed) return "CAREER SAVE FAILED";
        const auto index=static_cast<std::size_t>(seconds/3);
        if (index>=unlocks.size()) return {};
        const auto u=unlocks[index];
        return "P"+std::to_string(u.slot+1)+" UNLOCKED  "+trophies(careers[u.slot])[u.trophy].name+
            (index+1<unlocks.size() ? " +"+std::to_string(unlocks.size()-index-1) : "");
    }
};

inline void cycleReward(Settings& draft,const Career& career,std::size_t slot,int row,int direction)
{
    const auto field=row==2 ? &PlayerProfile::colorId : row==3 ? &PlayerProfile::hatId :
                     row==5 ? &PlayerProfile::trailId : &PlayerProfile::podiumId;
    const auto count=row==2 ? playerColorIds.size() : row==3 ? playerHatIds.size() :
                     row==5 ? trailIds.size() : podiumIds.size();
    auto& p=draft.players[slot];
    auto& id=p.*field;
    const auto list=trophies(career);
    do
    {
        id=(id+count+direction)%count;
        if (row==2 && std::any_of(draft.players.begin(),draft.players.end(),[&](const auto& other) {
            return &other!=&p && other.colorId==id;
        })) continue;
        if (std::none_of(rewards.begin(),rewards.end(),[&](const Reward& r){
            return field==r.field && id==r.id && !list[r.trophy].earned();
        })) return;
    } while (true);
}
}
