#include "ArcadeAudio.hpp"
#include "MatchPoint.hpp"
#include <iostream>
#include <stdexcept>

namespace snowstorm
{
ArcadeAudio::ArcadeAudio(const std::filesystem::path& root)
{
    for (std::size_t i=0;i<soundBank.size();++i)
    {
        const auto path=root/"audio"/soundBank[i].file;
        loaded_[i]=buffers_[i].loadFromFile(path);
        if (!loaded_[i]) std::cerr << "Optional arcade sound unavailable: " << path << '\n';
    }
    for (auto& loop:loops_)
    {
        const auto index=static_cast<std::size_t>(loop.cue);
        if (!loaded_[index]) continue;
        loop.sound=std::make_unique<sf::Sound>(buffers_[index]);
        loop.sound->setSpatializationEnabled(false);
        loop.sound->setLooping(true);
        loop.sound->setVolume(0);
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

void ArcadeAudio::beginMatch(const World& world,bool automaticReplay)
{
    previous_.emplace(world);
    count_=4;
    if (!automaticReplay) pendingTrophy_=false;
}

void ArcadeAudio::observe(const World& world,bool unlocked)
{
    if (previous_ && !muted_)
        for (auto event:matchSounds(*previous_,world,unlocked))
        {
            if (event.cue==Cue::Trophy) pendingTrophy_=true;
            else play(event);
        }
    previous_.emplace(world);
}

void ArcadeAudio::playPendingTrophy()
{
    if (!pendingTrophy_) return;
    refresh();
    for (const auto& voice:active_)
        if (voice.serial && (voice.cue==Cue::Victory || voice.cue==Cue::Draw || voice.cue==Cue::FlagCapture))
            return;
    pendingTrophy_=false;
    play({Cue::Trophy});
}

void ArcadeAudio::countdown(int count)
{
    if (count==count_) return;
    count_=count;
    play({count ? Cue::Count : Cue::Go,0,1.F+.06F*(3-count)});
}

void ArcadeAudio::refresh()
{
    for (std::size_t i=0;i<voices_.size();++i)
        if (active_[i].serial && voices_[i]->getStatus()==sf::SoundSource::Status::Stopped)
            active_[i]={};
}

void ArcadeAudio::play(SoundEvent event)
{
    const auto index=static_cast<std::size_t>(event.cue);
    if (muted_ || !effectsVolume_ || !loaded_[index]) return;
    refresh();
    const auto channel=chooseVoice(active_,event.cue);
    if (!channel) return;
    auto& sound=voices_[*channel];
    if (!sound)
    {
        sound=std::make_unique<sf::Sound>(buffers_[index]);
        sound->setSpatializationEnabled(false);
    }
    else
    {
        sound->stop();
        sound->setBuffer(buffers_[index]);
    }
    active_[*channel]={event.cue,++serial_};
    sound->setPitch(event.pitch);
    sound->setPan(event.pan);
    applyLevels();
    sound->play();
}

void ArcadeAudio::silence()
{
    for (auto& voice:voices_) if (voice) voice->stop();
    active_={};
}

void ArcadeAudio::setVolumes(int music, int effects)
{
    if (music<0 || music>100 || effects<0 || effects>100)
        throw std::invalid_argument("Audio volumes must be 0..100");
    musicVolume_=music;
    effectsVolume_=effects;
    applyLevels();
}

void ArcadeAudio::applyLevels()
{
    // All generated samples peak at .53. Scale both buses together only
    // when the combination would exhaust headroom at high settings.
    float weight=0;
    for (auto v:active_) if (v.serial) weight+=mixGain(active_,v.cue);
    for (const auto& loop:loops_) weight+=loop.fade*spec(loop.cue).gain;
    const float music=musicVolume_*intensity_*duck_;
    const float trim=96.F/std::max(96.F,music+.53F*weight*effectsVolume_);
    for (auto& track:music_) track.setVolume(trim*music);
    for (std::size_t i=0;i<voices_.size();++i)
        if (active_[i].serial)
            voices_[i]->setVolume(trim*effectsVolume_*mixGain(active_,active_[i].cue));
    for (auto& loop:loops_)
        if (loop.sound) loop.sound->setVolume(trim*effectsVolume_*spec(loop.cue).gain*loop.fade);
}

void ArcadeAudio::toggleMute()
{
    muted_=!muted_;
    if (!muted_) return;
    silence();
    for (auto& loop:loops_)
    {
        if (loop.sound) loop.sound->stop();
        loop.fade=0;
    }
}

void ArcadeAudio::updateMusic(MusicTrack track, bool paused, double elapsed, const World* playing)
{
    refresh();
    const float dt=static_cast<float>(std::clamp(elapsed,0.,.25));
    const bool sting=std::any_of(active_.begin(),active_.end(),[](Voice v) {
        return v.serial && (v.cue==Cue::Match || v.cue==Cue::Knockout ||
                            v.cue==Cue::FlagCapture || v.cue==Cue::FlagAlarm ||
                            v.cue==Cue::Trophy || v.cue==Cue::Victory || v.cue==Cue::Draw);
    });
    duck_=std::clamp(duck_+dt*(sting ? -10.F : 1.5F),.42F,1.F);
    const bool lift=playing && matchPointMask(*playing);
    intensity_=std::clamp(intensity_+dt*(lift ? .4F : -.8F),1.F,1.14F);
    for (auto& loop:loops_)
    {
        if (!loop.sound) continue;
        const bool on=playing && !paused && !muted_ && ambience(playing->weather().kind)==loop.cue;
        const float target=on ? (playing->weather().kind==WeatherKind::Clear ? .4F : 1.F) : 0.F;
        loop.fade+=std::clamp(target-loop.fade,-dt*3,dt*2);
        if (loop.fade>0 && loop.sound->getStatus()!=sf::SoundSource::Status::Playing)
            loop.sound->play();
        if (loop.fade==0 && loop.sound->getStatus()==sf::SoundSource::Status::Playing)
            loop.sound->stop();
    }
    applyLevels();
    if (track!=musicTrack_)
    {
        for (auto& music:music_) music.stop();
        musicTrack_=track;
    }
    if (track==MusicTrack::None) return;
    const std::size_t index=track==MusicTrack::Title ? 0 : 1;
    if (!musicLoaded_[index]) return;
    auto& music=music_[index];
    if (paused || muted_)
    {
        if (music.getStatus()==sf::SoundSource::Status::Playing) music.pause();
    }
    else if (music.getStatus()!=sf::SoundSource::Status::Playing) music.play();
}
}
