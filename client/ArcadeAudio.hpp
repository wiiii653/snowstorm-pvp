#pragma once

#include "AudioDirector.hpp"
#include <SFML/Audio.hpp>
#include <filesystem>
#include <memory>

namespace snowstorm
{
enum class MusicTrack { None, Title, Gameplay };
class ArcadeAudio
{
public:
    explicit ArcadeAudio(const std::filesystem::path& root);
    void beginMatch(const World& world,bool automaticReplay=false);
    void observe(const World& world,bool unlocked=false);
    void playPendingTrophy();
    void countdown(int count);
    void play(SoundEvent event);
    void silence();
    void toggleMute();
    void updateMusic(MusicTrack track, bool paused, double elapsed, const World* playing);
    void setVolumes(int music, int effects);
    [[nodiscard]] int musicVolume() const { return musicVolume_; }
    [[nodiscard]] int effectsVolume() const { return effectsVolume_; }
    [[nodiscard]] bool muted() const { return muted_; }
private:
    void refresh();
    void applyLevels();
    // Declare buffers first so every borrowing voice is destroyed before them.
    std::array<sf::SoundBuffer,soundBank.size()> buffers_;
    std::array<bool,soundBank.size()> loaded_{};
    Voices active_{};
    std::array<std::unique_ptr<sf::Sound>,std::tuple_size_v<Voices>> voices_;
    std::uint64_t serial_{};
    struct Loop
    {
        Cue cue;
        std::unique_ptr<sf::Sound> sound{};
        float fade{};
    };
    std::array<Loop,3> loops_{{{Cue::Rain},{Cue::Wind},{Cue::Blizzard}}};
    std::optional<AudioFrame> previous_;
    int count_{};
    bool pendingTrophy_{};
    bool muted_{false};
    int musicVolume_{25};
    int effectsVolume_{35};
    float intensity_{1};
    float duck_{1};
    std::array<sf::Music,2> music_;
    std::array<bool,2> musicLoaded_{};
    MusicTrack musicTrack_{MusicTrack::None};
};
}
