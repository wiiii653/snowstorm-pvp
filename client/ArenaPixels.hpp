#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>

namespace snowstorm
{
class ArenaPixels
{
  public:
    void box(int x,int y,int w,int h,sf::Color color)
    {
        const float left=x, right=x+w, top=y, bottom=y+h;
        vertices_.append({{left,top},color,{}});
        vertices_.append({{right,top},color,{}});
        vertices_.append({{left,bottom},color,{}});
        vertices_.append({{left,bottom},color,{}});
        vertices_.append({{right,top},color,{}});
        vertices_.append({{right,bottom},color,{}});
    }

    void flush(sf::RenderTarget& target)
    {
        if (vertices_.getVertexCount()) target.draw(vertices_);
        vertices_.clear();
    }

  private:
    sf::VertexArray vertices_{sf::PrimitiveType::Triangles};
};
}
