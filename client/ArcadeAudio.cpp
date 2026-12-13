#include "ArcadeAudio.hpp"
#include <iostream>
#include <stdexcept>

namespace snowstorm
{
ArcadeAudio::ArcadeAudio(const std::filesystem::path& root)
{
    constexpr std::array names{"throw","slide","hit","knockout","build","shatter","respawn","finish"};
    for (std::size_t i=0;i<names.size();++i)
    {
        const auto path=root/"audio"/(std::string(names[i])+".wav");
        loaded_[i]=buffers_[i].loadFromFile(path);
        if (!loaded_[i]) std::cerr << "Optional arcade sound unavailable: " << path << '\n';
    }
    constexpr std::array tracks{"winter-bell.mp3","arcade.mp3"};
    for (std::size_t i=0;i<tracks.size();++i)
    {
        auto path=root/"audio"/tracks[i];
        if (!std::filesystem::exists(path)) path.replace_extension(".wav");
        musicLoaded_[i]=music_[i].openFromFile(path);
        if (!musicLoaded_[i]) std::cerr << "Optional music unavailable: " << path << '\n';
        music_[i].setLooping(true);
        music_[i].setVolume(static_cast<float>(musicVolume_));
    }
}
void ArcadeAudio::play(const std::vector<ArcadeEvent>& events)
{
    if (muted_) return;
    for (const auto& event:events)
    {
        const auto index=static_cast<std::size_t>(event.cue);
        if (!loaded_[index]) continue;
        auto& voice=voices_[next_];
        voice=std::make_unique<sf::Sound>(buffers_[index]);
        voiceLevels_[next_]=event.cue==ArcadeCue::Throw ? 22.0F/35 : 1.0F;
        voice->setVolume(static_cast<float>(effectsVolume_)*voiceLevels_[next_]);
        voice->play();
        next_=(next_+1)%voices_.size();
    }
}
void ArcadeAudio::silence()
{
    for (auto& voice:voices_) if (voice) voice->stop();
}
void ArcadeAudio::setVolumes(int music, int effects)
{
    if (music<0 || music>100 || effects<0 || effects>100)
        throw std::invalid_argument("Audio volumes must be 0..100");
    musicVolume_=music;
    effectsVolume_=effects;
    for (auto& track:music_) track.setVolume(static_cast<float>(music));
    for (std::size_t i=0;i<voices_.size();++i)
        if (voices_[i]) voices_[i]->setVolume(static_cast<float>(effects)*voiceLevels_[i]);
}
void ArcadeAudio::toggleMute()
{
    muted_=!muted_;
    if (muted_) silence();
}
void ArcadeAudio::updateMusic(MusicTrack track, bool paused)
{
    if (track != musicTrack_)
    {
        for (auto& music:music_) music.stop();
        musicTrack_=track;
    }
    if (track == MusicTrack::None) return;
    const std::size_t index=track == MusicTrack::Title ? 0 : 1;
    if (!musicLoaded_[index]) return;
    auto& music=music_[index];
    if (paused || muted_)
    {
        if (music.getStatus() == sf::SoundSource::Status::Playing) music.pause();
    }
    else if (music.getStatus() != sf::SoundSource::Status::Playing) music.play();
}
}
