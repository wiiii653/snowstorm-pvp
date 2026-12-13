// Device-free stereo preview of a short four-bot match, using the live director.
#include "AudioDirector.hpp"
#include "snowstorm/ai/ComputerPlayer.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace snowstorm;
constexpr unsigned rate=22050;
constexpr unsigned framesPerTick=rate/ticksPerSecond;
using Samples=std::vector<float>;

// Only for the generator's fixed PCM16 mono format, not a general WAV decoder.
Samples readCue(const std::filesystem::path& folder, SoundSpec sound)
{
    std::ifstream input(folder/sound.file,std::ios::binary);
    input.seekg(44);
    Samples samples;
    unsigned char bytes[2];
    while (input.read(reinterpret_cast<char*>(bytes),2))
    {
        const int value=bytes[0]+256*bytes[1];
        samples.push_back(static_cast<float>(value>=32768 ? value-65536 : value));
    }
    if (samples.empty()) throw std::runtime_error(sound.file);
    return samples;
}

void writeWave(const std::filesystem::path& output, const Samples& mix)
{
    std::ofstream file(output,std::ios::binary);
    file.exceptions(std::ios::failbit|std::ios::badbit);
    const auto put=[&](unsigned v, int bytes=4) {
        while (bytes--) { file.put(static_cast<char>(v&255)); v>>=8; }
    };
    const unsigned size=static_cast<unsigned>(mix.size()*2);
    file<<"RIFF"; put(36+size); file<<"WAVEfmt "; put(16); put(1,2); put(2,2);
    put(rate); put(4*rate); put(4,2); put(16,2); file<<"data"; put(size);
    float peak=1;
    for (float v:mix) peak=std::max(peak,std::abs(v));
    for (float v:mix) put(static_cast<unsigned>(std::lround(28000*v/peak)),2);
}

void bots(World& w, std::vector<ComputerPlayer>& ai)
{
    std::array<Vector2,4> move{}, aim{};
    std::array<bool,4> fire{}, build{}, slide{};
    for (unsigned i=0;i<4;++i)
    {
        auto cmd=ai[i].update(w,i);
        move[i]=cmd.movement; aim[i]=cmd.aim;
        fire[i]=cmd.throwPressed; build[i]=cmd.buildPressed; slide[i]=cmd.slidePressed;
    }
    w.step(move,fire,build,aim,{true,true,true,true},slide);
}
}

int main(int argc, char** argv)
{
    const bool flags=argc==4 && std::string_view(argv[3])=="--ctf";
    if (argc!=3 && !flags) { std::cerr<<"Usage: snowstorm_audio_preview assets/audio output.wav [--ctf]\n"; return 1; }
    std::array<Samples,soundBank.size()> bank;
    for (std::size_t i=0;i<bank.size();++i) bank[i]=readCue(argv[1],soundBank[i]);
    MatchRules rules;
    rules.mode=flags ? MatchMode::CaptureTheFlag : MatchMode::KingOfTheHill;
    rules.scoreLimit=5;
    rules.playerCount=4;
    rules.duration=13*ticksPerSecond;
    rules.presentDrops=true;
    rules.weather=WeatherMode::Rain;
    auto arena=defaultArena();
    if (flags)
    {
        // Short routes exercise steals, drops, returns and scoring in thirteen seconds.
        arena.props.clear();
        arena.spawns={{0,{9,12}},{1,{16,12}},{2,{5,16}},{3,{19,8}}};
    }
    World world(rules,arena);
    std::vector<ComputerPlayer> ai(4);
    Voices voices{};
    struct Channel { SoundEvent event{}; double cursor{}; };
    std::array<Channel,std::tuple_size_v<Voices>> channels{};
    std::uint64_t serial=0;
    Samples mix;
    const auto& rain=bank[static_cast<std::size_t>(Cue::Rain)];
    unsigned tail=0;
    while (tail<2*ticksPerSecond)
    {
        if (world.result()==MatchResult::Playing)
        {
            AudioFrame before(world);
            bots(world,ai);
            if (world.result()!=MatchResult::Playing) voices={};
            for (auto event:matchSounds(before,world))
                if (auto slot=chooseVoice(voices,event.cue))
                {
                    voices[*slot]={event.cue,++serial};
                    channels[*slot]={event,0};
                    std::cout<<world.tick()<<" "<<spec(event.cue).file<<'\n';
                }
        }
        else ++tail;
        const float fade=std::min({1.F,world.tick()/15.F,std::max(0.F,1-tail/10.F)});
        const auto start=mix.size();
        for (unsigned j=0;j<framesPerTick;++j)
        {
            const float v=rain[(mix.size()/2)%rain.size()]*spec(Cue::Rain).gain*fade;
            mix.push_back(v); mix.push_back(v);
        }
        const auto active=voices;
        for (std::size_t i=0;i<voices.size();++i)
        {
            if (!voices[i].serial) continue;
            auto& channel=channels[i];
            const auto event=channel.event;
            const auto& samples=bank[static_cast<std::size_t>(event.cue)];
            const float gain=mixGain(active,event.cue);
            for (auto j=start;j<mix.size();j+=2)
            {
                const auto k=static_cast<std::size_t>(channel.cursor);
                if (k+1>=samples.size()) { voices[i]={}; break; }
                const float f=static_cast<float>(channel.cursor-k);
                const float v=gain*((1-f)*samples[k]+f*samples[k+1]);
                mix[j]+=v*std::min(1.F,1-event.pan);
                mix[j+1]+=v*std::min(1.F,1+event.pan);
                channel.cursor+=event.pitch;
            }
        }
    }
    writeWave(argv[2],mix);
}
