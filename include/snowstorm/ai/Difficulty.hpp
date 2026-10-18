#pragma once

#include "snowstorm/core/Tick.hpp"
#include <stdexcept>
#include <string_view>

namespace snowstorm
{
enum class ComputerDifficulty { Easy, Normal, Hard };
inline constexpr std::string_view difficultyName(ComputerDifficulty value)
{
    return value==ComputerDifficulty::Easy ? "EASY" : value==ComputerDifficulty::Hard ? "HARD" : "NORMAL";
}
struct ComputerTuning
{
    Tick reactionTicks;
    float leadLimit;
    float leadFraction;
    float aimError;
    float dodgeLookahead;
    float slideLookahead;
    bool useSlides;
};
inline ComputerTuning computerTuning(ComputerDifficulty value)
{
    switch (value)
    {
    case ComputerDifficulty::Easy: return {12,.25F,.35F,.14F,.35F,.2F,false};
    case ComputerDifficulty::Normal: return {6,.4F,1,0,.65F,.4F,true};
    case ComputerDifficulty::Hard: return {3,1.2F,1,0,.85F,.5F,true};
    }
    throw std::invalid_argument("Unknown computer difficulty");
}
} // namespace snowstorm
