#pragma once

#include "CombatFeedback.hpp"
#include <SFML/Audio.hpp>
#include <array>
#include <filesystem>
#include <memory>

namespace snowstorm
{
enum class MusicTrack { None, Title, Gameplay };
// Client-only voice pool. Buffers outlive every sound that borrows them.
class ArcadeAudio
{
public:
    explicit ArcadeAudio(const std::filesystem::path& root);
    void play(const std::vector<ArcadeEvent>& events);
    void silence();
    void toggleMute();
    void updateMusic(MusicTrack track, bool paused);
    void setVolumes(int music, int effects);
    [[nodiscard]] int musicVolume() const { return musicVolume_; }
    [[nodiscard]] int effectsVolume() const { return effectsVolume_; }
    [[nodiscard]] bool muted() const { return muted_; }
private:
    std::array<sf::SoundBuffer,8> buffers_;
    std::array<bool,8> loaded_{};
    std::array<std::unique_ptr<sf::Sound>,12> voices_;
    std::size_t next_{0};
    bool muted_{false};
    int musicVolume_{25};
    int effectsVolume_{35};
    std::array<float,12> voiceLevels_{};
    std::array<sf::Music,2> music_;
    std::array<bool,2> musicLoaded_{};
    MusicTrack musicTrack_{MusicTrack::None};
};
}
