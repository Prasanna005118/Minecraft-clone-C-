#pragma once

#include <cstdint>

enum class BlockId : uint8_t {
    Air = 0,
    Grass,
    Dirt,
    Stone,
    Bedrock,
    Sand,
    Gravel,
    Wood,
    Leaves,
};

constexpr int CHUNK_SIZE = 16;
constexpr int CHUNK_AREA = CHUNK_SIZE * CHUNK_SIZE;
constexpr int CHUNK_VOLUME = CHUNK_SIZE * CHUNK_SIZE * CHUNK_SIZE;

// Texture atlas layout: tiles are packed left-to-right in rows of ATLAS_COLS.
constexpr int TILE_SIZE = 16;
constexpr int ATLAS_COLS = 16;
constexpr int ATLAS_ROWS = 1;

enum class Tile : uint8_t {
    GrassTop = 0,
    GrassSide = 1,
    Dirt = 2,
    Stone = 3,
    Bedrock = 4,
    Sand = 5,
    Gravel = 6,
    WoodSide = 7,
    WoodTop = 8,
    Leaves = 9,
};

inline bool isSolid(BlockId id) {
    return id != BlockId::Air;
}

// Face index convention (matches Chunk::FACE_DIRS):
// 0 = +x, 1 = -x, 2 = +y (top), 3 = -y (bottom), 4 = +z, 5 = -z.
inline Tile tileFor(BlockId id, int face) {
    switch (id) {
        case BlockId::Grass:
            return face == 2 ? Tile::GrassTop : (face == 3 ? Tile::Dirt : Tile::GrassSide);
        case BlockId::Dirt:
            return Tile::Dirt;
        case BlockId::Stone:
            return Tile::Stone;
        case BlockId::Bedrock:
            return Tile::Bedrock;
        case BlockId::Sand:
            return Tile::Sand;
        case BlockId::Gravel:
            return Tile::Gravel;
        case BlockId::Wood:
            return (face == 2 || face == 3) ? Tile::WoodTop : Tile::WoodSide;
        case BlockId::Leaves:
            return Tile::Leaves;
        default:
            return Tile::Stone;
    }
}
