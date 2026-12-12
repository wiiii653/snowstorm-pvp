#pragma once

#include "snowstorm/core/Movement.hpp"
#include "snowstorm/core/PlayerSlot.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace snowstorm
{
inline constexpr float holidayPropRadius = 0.65F;
enum class ObstacleKind { Tree, BulbedTree, Snowman };
struct ArenaProp
{
    std::uint32_t id;
    Vector2 center;
    ObstacleKind kind;
};
struct Obstacle
{
    std::uint32_t id;
    Vector2 minimum;
    Vector2 maximum;
};
struct Spawn
{
    std::uint32_t id;
    Vector2 position;
};
struct Arena
{
    std::string id;
    std::string name;
    float width{24};
    float height{24};
    std::vector<Obstacle> obstacles;
    std::vector<Spawn> spawns;
    std::vector<ArenaProp> props{};
    std::vector<Vector2> hillPoints{};
};
[[nodiscard]] Arena defaultArena();
// Reject invalid geometry/IDs/spawns, then sort by stable IDs for tie-breaking.
void validateArena(Arena& arena);
} // namespace snowstorm
