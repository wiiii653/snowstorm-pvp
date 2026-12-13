#pragma once

#include "snowstorm/simulation/World.hpp"
#include <array>
#include <optional>
#include <vector>

namespace snowstorm
{
enum class Cue
{
#define SOUND(id, stem, priority, limit, gain) id,
#include "SoundBank.def"
#undef SOUND
    Size
};
struct SoundSpec
{
    const char* file;
    int priority;
    unsigned limit;
    float gain;
};
inline constexpr std::array soundBank{
#define SOUND(id, stem, priority, limit, gain) SoundSpec{#stem ".wav",priority,limit,gain},
#include "SoundBank.def"
#undef SOUND
};
constexpr SoundSpec spec(Cue cue) { return soundBank[static_cast<std::size_t>(cue)]; }

struct SoundEvent
{
    Cue cue;
    float pan{};
    float pitch{1};
};
struct Voice
{
    Cue cue{};
    std::uint64_t serial{}; // Zero denotes an idle channel.
};
using Voices=std::array<Voice,12>;
std::optional<std::size_t> chooseVoice(const Voices& voices, Cue cue);
float mixGain(const Voices& voices, Cue cue);
float stereoPan(float x, float width);
float pitchVariation(Tick tick, unsigned salt);
Cue throwCue(PowerUp power, Tick tick, std::size_t slot);
Cue ambience(WeatherKind kind);

struct AudioFrame
{
    Tick tick{};
    std::vector<Player> players;
    std::vector<SnowWall> walls;
    MatchStats stats;
    std::array<Flag,2> flags;
    bool contested{};
    unsigned matchPoint{};
    explicit AudioFrame(const World& world);
};
// Compare consecutive simulation ticks. The caller owns the previous frame.
std::vector<SoundEvent> matchSounds(const AudioFrame& previous, const World& world,bool unlocked=false);
}
