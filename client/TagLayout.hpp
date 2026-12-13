#pragma once

#include <algorithm>
#include <limits>
#include <vector>

namespace snowstorm
{
// Native pixels, before the shake transform. One badge per slot, including KO/respawn.
struct TagBox
{
    int x,y,width,height;

    [[nodiscard]] bool overlaps(TagBox other) const
    {
        return x<other.x+other.width && other.x<x+width &&
               y<other.y+other.height && other.y<y+height;
    }
};

class TagLayout
{
public:
    // A fixed HUD overlay takes priority over all candidate positions.
    void reserveHeader(int left,int right,int bottom)
    {
        headers_.push_back({left,0,right-left,bottom});
    }
    void avoid(TagBox cue) { cues_.push_back(cue); }

    // Prefer the usual position, then a short stack or a side placement.
    // Previously placed labels are hard exclusions. A sight or sprite can
    // cost a detour, but never send a tag to the far side of the arena.
    [[nodiscard]] TagBox place(int feetX,int feetY,int width,int height,bool below)
    {
        const int preferredY=feetY+(below ? 6 : -37-height);
        const int middle=feetY-16-height/2;
        TagBox best{};
        int bestCost=std::numeric_limits<int>::max();
        const auto consider=[&](int cx,int y) {
            TagBox box{std::clamp(cx-width/2,4,636-width),std::clamp(y,79,333-height),width,height};
            for (const auto& header:headers_)
                if (box.overlaps(header)) box.y=header.height;
            const int dx=box.x+width/2-feetX, dy=box.y-preferredY;
            int cost=dx*dx+dy*dy;
            if (cost>=bestCost) return;
            for (const auto& other:placed_)
                if (box.overlaps(other)) return;
            for (const auto& cue:cues_)
                if (box.overlaps(cue)) cost+=6400;
            if (cost<bestCost)
            {
                bestCost=cost;
                best=box;
            }
        };
        consider(feetX,preferredY);
        if (bestCost)
        {
            // At most three prior tags of height <= 18. Even at corners
            // the central column alone offers over six distinct rows.
            for (int step=-7;step<=9;++step)
            {
                const int y=middle+step*20;
                consider(feetX,y);
                consider(feetX+width/2+21,y);
                consider(feetX-width/2-21,y);
            }
        }
        placed_.push_back({best.x-2,best.y-2,width+4,height+4});
        return best;
    }
private:
    std::vector<TagBox> headers_,cues_,placed_;
};
}
