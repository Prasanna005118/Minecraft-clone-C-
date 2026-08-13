#include "World/WorldGenerator.h"

#include "World/Blocks.h"
#include "World/Chunk.h"
#include "World/World.h"
#include <algorithm>
#include <cmath>
#include <memory>

namespace {

constexpr int CHUNKS_X = 12;
constexpr int CHUNKS_Z = 12;
constexpr int WORLD_BLOCKS = CHUNKS_X * CHUNK_SIZE;

constexpr int BEDROCK_Y = 0;
constexpr int WATER_LEVEL = 6;
constexpr int MAX_HEIGHT = 13;

unsigned int hash2(int x, int y) {
    unsigned int n = static_cast<unsigned int>(x * 374761393u + y * 668265263u);
    n = (n ^ (n >> 13u)) * 1274126177u;
    n = n ^ (n >> 16u);
    return n;
}

float noise2(float x, float y) {
    int xi = static_cast<int>(std::floor(x));
    int yi = static_cast<int>(std::floor(y));
    float xf = x - static_cast<float>(xi);
    float yf = y - static_cast<float>(yi);
    xf = xf * xf * (3.0f - 2.0f * xf);
    yf = yf * yf * (3.0f - 2.0f * yf);

    float a = static_cast<float>(hash2(xi, yi)) / 4294967295.0f;
    float b = static_cast<float>(hash2(xi + 1, yi)) / 4294967295.0f;
    float c = static_cast<float>(hash2(xi, yi + 1)) / 4294967295.0f;
    float d = static_cast<float>(hash2(xi + 1, yi + 1)) / 4294967295.0f;

    float ab = a + (b - a) * xf;
    float cd = c + (d - c) * xf;
    return ab + (cd - ab) * yf;
}

float fbm(float x, float y, int octaves) {
    float sum = 0.0f;
    float amp = 0.5f;
    float freq = 1.0f;
    float norm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += amp * noise2(x * freq, y * freq);
        norm += amp;
        amp *= 0.5f;
        freq *= 2.0f;
    }
    return sum / norm;
}

int heightAt(int x, int z) {
    // Large rolling hills blended with finer detail.
    float hills = fbm(x * 0.012f, z * 0.012f, 3);
    float detail = fbm(x * 0.05f, z * 0.05f, 3);
    float h = 9.5f + (hills - 0.5f) * 14.0f + (detail - 0.5f) * 5.0f;
    return static_cast<int>(std::lround(h));
}

// Oak tree: trunk plus a rounded leaf blob around the top.
void placeTree(World& world, int x, int z, int groundY) {
    const int trunkHeight = 4 + static_cast<int>(hash2(x, z) % 2u); // 4..5
    const int trunkTop = groundY + trunkHeight;
    if (trunkTop + 2 >= CHUNK_SIZE) {
        return;
    }

    for (int y = groundY + 1; y <= trunkTop; ++y) {
        if (world.getBlock(x, y, z) != BlockId::Air) {
            return;
        }
    }
    for (int y = groundY + 1; y <= trunkTop; ++y) {
        world.setBlock(x, y, z, BlockId::Wood);
    }

    const int leafBottom = trunkTop - 1;
    const int leafTop = trunkTop + 2;
    for (int dy = leafBottom; dy <= leafTop; ++dy) {
        const int radius = (dy == leafBottom || dy == leafTop) ? 1 : 2;
        for (int dx = -radius; dx <= radius; ++dx) {
            for (int dz = -radius; dz <= radius; ++dz) {
                if (dx == 0 && dz == 0 && dy <= trunkTop) {
                    continue; // leave the trunk clear
                }
                if (std::abs(dx) == radius && std::abs(dz) == radius &&
                    (dy == leafBottom || dy == leafTop)) {
                    continue; // trim the corners
                }
                const int wx = x + dx;
                const int wz = z + dz;
                const int wy = dy;
                if (wy < 0 || wy >= CHUNK_SIZE) {
                    continue;
                }
                if (world.getBlock(wx, wy, wz) != BlockId::Air) {
                    continue;
                }
                if (static_cast<int>(hash2(wx, wy + wz * 7)) % 100 < 88) {
                    world.setBlock(wx, wy, wz, BlockId::Leaves);
                }
            }
        }
    }
}

} // namespace

void WorldGenerator::generate(World& world) const {
    for (int cx = 0; cx < CHUNKS_X; ++cx) {
        for (int cz = 0; cz < CHUNKS_Z; ++cz) {
            world.addChunk(std::make_unique<Chunk>(cx, 0, cz));
        }
    }

    for (int z = 0; z < WORLD_BLOCKS; ++z) {
        for (int x = 0; x < WORLD_BLOCKS; ++x) {
            int height = heightAt(x, z);
            height = std::clamp(height, 2, MAX_HEIGHT);

            for (int y = 0; y <= height; ++y) {
                BlockId id;
                if (y == BEDROCK_Y) {
                    id = BlockId::Bedrock;
                } else if (y < height - 3) {
                    id = BlockId::Stone;
                } else if (y < height) {
                    if (height <= WATER_LEVEL + 1) {
                        id = BlockId::Sand;
                    } else if (static_cast<int>(hash2(x, z + y * 31)) % 100 < 4) {
                        id = BlockId::Gravel;
                    } else {
                        id = BlockId::Dirt;
                    }
                } else {
                    id = (height <= WATER_LEVEL + 1) ? BlockId::Sand : BlockId::Grass;
                }
                world.setBlock(x, y, z, id);
            }
        }
    }

    // Scatter trees on grass above the waterline.
    for (int z = 2; z < WORLD_BLOCKS - 2; ++z) {
        for (int x = 2; x < WORLD_BLOCKS - 2; ++x) {
            if (static_cast<int>(hash2(x, z)) % 100 >= 2) {
                continue;
            }
            const int groundY = heightAt(x, z);
            if (groundY < WATER_LEVEL + 2 || groundY > MAX_HEIGHT - 2) {
                continue;
            }
            if (world.getBlock(x, groundY, z) != BlockId::Grass) {
                continue;
            }
            placeTree(world, x, z, groundY);
        }
    }
}
