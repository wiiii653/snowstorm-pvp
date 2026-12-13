#include "ReplayView.hpp"
#include "InputProjection.hpp"
#include "InstantReplay.hpp"
#include "MenuStyle.hpp"
#include "SceneRenderer.hpp"
#include "TrophyRoom.hpp"

namespace snowstorm
{
namespace
{
// Keep the deciding hit (or the final hill) fixed while pushing in.
Vector2 focalPoint(const World& result)
{
    if (hasTeamWinner(result.result())) return result.flags()[result.result()==MatchResult::TeamA ? 0 : 1].home;
    if (result.hill()) return result.hill()->center;
    for (const auto& hit:result.playerHits())
        if (!result.players()[hit.player].health) return result.players()[hit.player].position;
    if (hasWinner(result.result())) return result.players()[winnerSlot(result.result())].position;
    return {12,12};
}

void frame(sf::RenderTarget& target, const InstantReplay& replay, const Settings& settings)
{
    using C=sf::Color;
    constexpr C black{6,10,22}, gold{255,201,101}, ice{188,227,255}, red{204,48,72};
    const auto bar=[&](float x,float y,float width,float height,C color) {
        sf::RectangleShape strip({width,height});
        strip.setPosition({x,y});
        strip.setFillColor(color);
        target.draw(strip);
    };
    bar(0,0,640,55,black);
    bar(0,337,640,23,black);
    bar(0,336,640,1,gold);
    bar(0,52,640,3,{57,75,103});
    bar(0,52,640*replay.progress(),3,gold);
    bar(12,12,107,27,red);
    for (int i=0;i<5;++i) bar(21+i*2,17+i*2,2,18-4*i,C::White);
    drawBitmapText(target,"REPLAY",{38,19},C::White,2,0);
    const auto& world=replay.world();
    const bool survival=world.rules().mode==MatchMode::LastSnowmanStanding;
    const bool flags=world.captureTheFlag();
    const auto columns=flags ? 2U : world.players().size();
    for (std::size_t i=0;i<columns;++i)
    {
        const auto& p=world.players()[i];
        const float spacing=336.0F/columns;
        const float center=143+spacing*(i+0.5F);
        const auto score=std::to_string(flags ? world.teamScore(i) : survival ? p.lives : p.score);
        const std::string label=flags ? (i==0 ? "TEAM A" : "TEAM B") : "P"+std::to_string(i+1);
        const auto color=flags ? (i==0 ? C(101,221,255) : gold) : playerAccent(settings.players[i]);
        drawBitmapText(target,label,{center-6*label.size(),7},color,2,0);
        drawBitmapText(target,score,{center-6*score.size(),29},C::White,2,0);
        // Only reveal winner decorations on the held final frame.
        if (hasTeamWinner(world.result()) && i==(world.result()==MatchResult::TeamA ? 0U : 1U))
        {
            for (std::size_t slot=i;slot<world.players().size();slot+=2)
                drawPodium(target,settings.players[slot].podiumId,{center+(slot<2 ? -55.F : 55.F),22});
        }
        else if (hasWinner(world.result()) && i==winnerSlot(world.result()))
            drawPodium(target,settings.players[i].podiumId,{center-27,22});
    }
    const std::string_view status=replay.paused() ? "PAUSED" : !replay.remaining() ? "FINISH" :
                                  replay.slow() ? "SLOW 1/2" : "PLAY 1X";
    drawBitmapText(target,status,{624-12.0F*status.size(),19},gold,2,0);
    const std::string_view hint=replay.automatic() ? "ENTER / ESC / START / A / B  SKIP" : settings.animations ?
        "SPACE/A PAUSE  LEFT RESET  RIGHT SPEED  ESC/B EXIT" :
        "SPACE/A PAUSE   LEFT RESET   ESC/B EXIT";
    const int scale=settings.uiScale;
    drawBitmapText(target,hint,{320-3.0F*scale*hint.size(),scale==2 ? 342.F : 345.F},ice,scale,0);
}
}

void drawReplay(sf::RenderTarget& target, const SceneRenderer& renderer, const InstantReplay& replay,
                const World& result, const Settings& settings)
{
    const auto view=target.getView();
    if (settings.animations)
    {
        const auto point=focalPoint(result);
        const sf::Vector2f anchor{point.x*camera::xPixelsPerUnit,
                                  camera::groundTop+point.y*camera::yPixelsPerUnit-14};
        const float t=std::max(0.F,2*replay.progress()-1);
        const float push=0.055F*t*t*(3-2*t);
        auto cameraView=view;
        cameraView.zoom(1-push);
        cameraView.move((anchor-view.getCenter())*push);
        target.setView(cameraView);
    }
    PlayOverlay overlay;
    overlay.replay=true;
    overlay.screenShake=false;
    overlay.players=settings.players;
    overlay.uiScale=settings.uiScale;
    const auto& cues=replay.feedback();
    overlay.particles=&cues.particles();
    renderer.draw(target,replay.world(),false,{},
                  settings.animations ? cues.values() : std::array<PlayerFeedback,maxPlayers>{},
                  cues.bursts(),settings.animations,false,cues.puddles(),overlay,cues.weather());
    target.setView(view);
    frame(target,replay,settings);
}
}
