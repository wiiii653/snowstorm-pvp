#include "PostProcess.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace snowstorm
{
PostProcess::PostProcess(const std::filesystem::path& assets)
{
    const auto path=assets/"shaders/monitor.frag";
    std::error_code error;
    if (!sf::Shader::isAvailable() || !std::filesystem::is_regular_file(path,error))
    {
        std::cerr<<"Monitor shader unavailable. Using Clean display.\n";
        return;
    }
    // SFML logs compilation/link failures. Make only one attempt per session.
    available_=monitor_.loadFromFile(path,sf::Shader::Type::Fragment);
    if (available_) monitor_.setUniform("source",sf::Shader::CurrentTexture);
}

void PostProcess::reveal(sf::RenderTarget& frame, LocalScreen screen, const ScreenTransition& transition)
{
    const float progress=transition.progress(screen);
    if (progress>=1) return;
    overlay_.clear();
    const auto rect=[&](float x,float y,float w,float h,sf::Color c) {
        const sf::Vertex a{{x,y},c}, b{{x+w,y},c}, d{{x,y+h},c}, e{{x+w,y+h},c};
        for (auto v:{a,b,d,d,b,e}) overlay_.append(v);
    };
    const float width=static_cast<float>(frame.getSize().x);
    const float height=static_cast<float>(frame.getSize().y);
    if (screen==LocalScreen::Title)
    {
        const float y=std::floor((height+40)*progress);
        for (int i=0;i<20;++i)
            rect(0,y-i*2,width,1,{112,240,255,static_cast<std::uint8_t>(80-i*4)});
        rect(0,y,width,2,{255,225,164,92});
    }
    else
    {
        // Reveal the centre first. Break up the iris edge with a 4x4 Bayer tile.
        constexpr int bayer[]{0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
        constexpr int cell=10;
        for (int y=0;y<height;y+=cell)
            for (int x=0;x<width;x+=cell)
            {
                const float u=(x+cell/2)/width-0.5F;
                const float v=(y+cell/2)/height-0.5F;
                const float edge=std::sqrt(u*u+v*v)+bayer[(y/cell%4)*4+x/cell%4]*0.015F-progress;
                if (edge>0.045F) rect(x,y,cell,cell,{8,14,46,206});
                else if (edge>0) rect(x,y,cell,cell,{88,203,255,92});
            }
    }
    frame.draw(overlay_);
}

void PostProcess::present(sf::RenderTarget& target, const sf::Texture& pixels, DisplayStyle style,
                          float warmth)
{
    const auto size=target.getSize();
    const sf::Vector2f native(pixels.getSize());
    const float fit=std::min(size.x/native.x,size.y/native.y);
    const float scale=fit>=1 ? std::floor(fit) : fit;
    target.setView(sf::View(sf::FloatRect({0,0},sf::Vector2f(size))));
    target.clear(sf::Color(13,29,44));
    sf::Sprite screen(pixels);
    screen.setScale({scale,scale});
    screen.setPosition({std::floor((size.x-native.x*scale)/2),std::floor((size.y-native.y*scale)/2)});
    sf::RenderStates states;
    if (available_ && style!=DisplayStyle::Clean)
    {
        monitor_.setUniform("texel",sf::Glsl::Vec2{1/native.x,1/native.y});
        monitor_.setUniform("scale",scale);
        monitor_.setUniform("strength",style==DisplayStyle::CRT ? 1.0F : 0.55F);
        monitor_.setUniform("warmth",warmth);
        states.shader=&monitor_;
    }
    target.draw(screen,states);
}
} // namespace snowstorm
