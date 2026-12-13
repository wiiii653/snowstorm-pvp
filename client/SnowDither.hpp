#pragma once

namespace snowstorm
{
// Four by four ordered coverage, stable in native screen pixels.
constexpr int snowDither(int x, int y)
{
    constexpr int bayer[4][4] = {{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
    return bayer[y & 3][x & 3];
}

template<class Paint>
void snowShadow(int radius, Paint paint)
{
    for (int y=-4;y<=4;++y)
        for (int x=-radius;x<=radius;++x)
        {
            const float falloff=1.f-float(x*x)/(radius*radius)-float(y*y)/21;
            if (falloff<=0) continue;
            const int band=static_cast<int>(falloff*4+snowDither(x,y)/16.f);
            if (band) paint(x+2,y+2,band*30);
        }
}
}
