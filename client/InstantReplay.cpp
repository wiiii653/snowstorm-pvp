#include "InstantReplay.hpp"
#include <stdexcept>

namespace snowstorm
{
void ReplayTape::recordAndStep(World& world, const TickCommands& commands)
{
    if (world.result()!=MatchResult::Playing) return;
    if (world.tick()==0) blocks_.clear();
    if (blocks_.empty() || blocks_.back().count==interval)
    {
        // Evict only complete blocks, retaining at least ten seconds after wrap.
        if (size()==capacity) blocks_.pop_front();
        blocks_.push_back(Block{world});
    }
    auto& block=blocks_.back();
    block.inputs[block.count++]=commands;
    commands.apply(world);
}

Tick ReplayTape::size() const
{
    return blocks_.empty() ? 0 : (blocks_.size()-1)*interval+blocks_.back().count;
}

const TickCommands& ReplayTape::at(Tick offset) const
{
    if (offset>=size()) throw std::out_of_range("Replay command index");
    return blocks_[offset/interval].inputs[offset%interval];
}

InstantReplay::InstantReplay(const ReplayTape& tape, bool animations, bool automatic)
    : tape_(tape), world_(tape.first()), animations_(animations), automatic_(automatic)
{
    restart();
}

void InstantReplay::restart()
{
    offset_=0;
    elapsed_=0;
    paused_=false;
    world_=tape_.first();
    feedback_.reset(world_);
    // Rebuild recent particles, tracks and surface effects silently before showing the clip.
    while (remaining()>length()) step();
}

void InstantReplay::step()
{
    tape_.at(offset_++).apply(world_);
    feedback_.observe(world_);
}

void InstantReplay::input(MenuCommand command)
{
    if (automatic_)
    {
        if (command.back || command.start || command.confirm) finished_=true;
        return;
    }
    if (command.back || command.start) finished_=true;
    else if (command.confirm) paused_=!paused_;
    else if (command.horizontal<0) restart();
    else if (command.horizontal>0 && animations_) slowOverride_=!slow();
}

bool InstantReplay::slow() const
{
    return animations_ && (automatic_ || slowOverride_.value_or(remaining()<=ticksPerSecond*3/2));
}

float InstantReplay::progress() const
{
    return 1.0F-static_cast<float>(remaining())/std::min(length(),tape_.size());
}
}
