#pragma once

#include "DisplayFeedback.hpp"
#include "snowstorm/data/Files.hpp"
#include <SFML/Graphics.hpp>
#include <filesystem>

namespace snowstorm
{
class PostProcess
{
public:
    explicit PostProcess(const std::filesystem::path& assets);
    void reveal(sf::RenderTarget& frame, LocalScreen screen, const ScreenTransition& transition);
    void present(sf::RenderTarget& target, const sf::Texture& pixels, DisplayStyle style,
                 float warmth=0);

private:
    sf::Shader monitor_;
    bool available_{};
    sf::VertexArray overlay_{sf::PrimitiveType::Triangles};
};
} // namespace snowstorm
