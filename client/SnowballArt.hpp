#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

namespace snowstorm
{
// Use the effect renderer's clipped batch. Keep the existing 7 and 15 pixel bounds.
template<class Batch>
void snowballCore(Batch& batch, sf::Vector2f center, sf::Color owner, bool giant)
{
    using C=sf::Color;
    const auto box=[&](float x,float y,float w,float h,C color) {
        batch.box(center+sf::Vector2f{x,y},{w,h},color);
    };
    constexpr C outline{23,34,72}, shade{80,137,202}, frost{193,237,255};
    if (giant)
    {
        box(-3,-7,7,15,outline);
        box(-5,-6,11,13,outline);
        box(-6,-5,13,11,outline);
        box(-7,-3,15,7,outline);
        box(-3,-6,7,13,owner);
        box(-5,-5,11,11,owner);
        box(-6,-3,13,7,owner);
        box(-4,-5,9,10,shade);
        box(-5,-3,10,6,shade);
        box(-3,-6,6,10,frost);
        box(-5,-4,9,7,frost);
        box(-6,-2,11,3,frost);
        box(-3,-5,5,5,C::White);
        box(-5,-3,5,4,C::White);
        box(3,2,2,1,C::White);
        box(2,3,1,1,C::White);
        box(-1,5,3,1,frost);
    }
    else
    {
        box(-2,-3,5,7,outline);
        box(-3,-2,7,5,outline);
        box(-2,-2,5,5,owner);
        box(-2,-1,5,3,shade);
        box(-2,-2,4,4,frost);
        box(-2,-1,3,2,C::White);
        box(-1,-2,2,1,C::White);
    }
}
}
