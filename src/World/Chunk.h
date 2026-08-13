#pragma once

#include "World/Blocks.h"
#include <array>
#include <cstdint>

class World;

class Chunk {
public:
    Chunk() = default;
    Chunk(int cx, int cy, int cz);

    ~Chunk();

    Chunk(const Chunk&) = delete;
    Chunk& operator=(const Chunk&) = delete;

    int cx() const { return m_cx; }
    int cy() const { return m_cy; }
    int cz() const { return m_cz; }

    BlockId getBlock(int x, int y, int z) const;
    void setBlock(int x, int y, int z, BlockId id);

    bool isEmpty() const;

    void buildMesh(const World& world);
    void draw() const;

private:
    int index(int x, int y, int z) const { return (y * CHUNK_SIZE + z) * CHUNK_SIZE + x; }

    int m_cx = 0;
    int m_cy = 0;
    int m_cz = 0;
    std::array<BlockId, CHUNK_VOLUME> m_blocks{};

    unsigned int m_vbo = 0;
    unsigned int m_ebo = 0;
    unsigned int m_indexCount = 0;
    bool m_meshValid = false;
};
