#pragma once
#include <cstdint>
#include <cmath>
#include <string>
#include <string_view>

using uchar = unsigned char;

// ---- Opaque MCBE types (treated as raw pointers; layouts resolved by symbols) ----
class Block;
class BlockSource;
class LevelChunk;
class Dimension;
class ILevel;
class Level;
class Actor;
class Player;
class LocalPlayer;
class Inventory;
class ItemStack;
class Item;
class BlockTypeRegistry;
class Tick;
class HashedString;

// ---- Minimal POD mirrors ----
struct Vec3 {
    float x, y, z;
};

struct BlockPos {
    int x, y, z;
    bool operator==(BlockPos const& o) const noexcept {
        return x == o.x && y == o.y && z == o.z;
    }
    static BlockPos fromVec3(Vec3 const& v) {
        return { (int)std::floor(v.x), (int)std::floor(v.y), (int)std::floor(v.z) };
    }
};

struct ChunkBlockPos {
    int16_t x; uint16_t y; int16_t z;
};

// Armor slots mirror SharedTypes::Legacy::ArmorSlot
enum class ArmorSlot : int {
    Head  = 0,
    Chest = 1,
    Legs  = 2,
    Feet  = 3,
    Body  = 4,
};
