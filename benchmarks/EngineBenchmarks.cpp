#include "Physics/Physics.h"
#include "Player/Player.h"
#include "World/Blocks.h"
#include "World/Chunk.h"
#include "World/World.h"
#include "World/WorldGenerator.h"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>

namespace {
using Clock = std::chrono::steady_clock;

template <typename Fn>
double milliseconds(Fn &&fn) {
    const auto start = Clock::now();
    fn();
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

std::uint64_t countVisibleFaces(const World &world) {
    constexpr int width = 12 * CHUNK_SIZE;
    constexpr int height = CHUNK_SIZE;
    constexpr int directions[6][3] = {
        {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
        {0, -1, 0}, {0, 0, 1}, {0, 0, -1},
    };
    std::uint64_t faces = 0;
    for (int y = 0; y < height; ++y) {
        for (int z = 0; z < width; ++z) {
            for (int x = 0; x < width; ++x) {
                if (!isSolid(world.getBlock(x, y, z))) continue;
                for (const auto &direction : directions) {
                    if (!isSolid(world.getBlock(x + direction[0],
                                                y + direction[1],
                                                z + direction[2]))) {
                        ++faces;
                    }
                }
            }
        }
    }
    return faces;
}
} // namespace

int main() {
    WorldGenerator generator;
    constexpr int repetitions = 3;

    double generationMs = 0.0;
    for (int i = 0; i < repetitions; ++i) {
        generationMs += milliseconds([&] {
            World sample;
            generator.generate(sample);
        });
    }

    // Build a separate stable world for the face-scan and collision workloads.
    World world;
    generator.generate(world);

    std::uint64_t visibleFaces = 0;
    const double meshingScanMs = milliseconds([&] {
        visibleFaces = countVisibleFaces(world);
    });

    Player player;
    player.position = {96.5f, 24.0f, 96.5f};
    Physics physics;
    constexpr int collisionSteps = 20'000;
    const double collisionMs = milliseconds([&] {
        for (int i = 0; i < collisionSteps; ++i) {
            physics.update(player, world, 1.0f / 20.0f);
        }
    });

    std::cout << std::fixed << std::setprecision(3)
              << "world_generation_mean_ms=" << generationMs / repetitions << '\n'
              << "chunk_face_visibility_scan_ms=" << meshingScanMs << '\n'
              << "visible_faces=" << visibleFaces << '\n'
              << "collision_updates=" << collisionSteps << '\n'
              << "collision_total_ms=" << collisionMs << '\n'
              << "collision_us_per_update="
              << (collisionMs * 1000.0 / collisionSteps) << '\n';
    return 0;
}
