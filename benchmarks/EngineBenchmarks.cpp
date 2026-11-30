#include "Physics/Physics.h"
#include "Player/Player.h"
#include "World/Blocks.h"
#include "World/World.h"
#include "World/WorldGenerator.h"

#include <GL/glew.h>
#include <SDL2/SDL.h>

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>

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
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL video initialization failed: " << SDL_GetError() << '\\n';
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_Window *window = SDL_CreateWindow(
        "engine-benchmarks", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window) {
        std::cerr << "OpenGL benchmark window creation failed: " << SDL_GetError() << '\\n';
        SDL_Quit();
        return 1;
    }

    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context) {
        std::cerr << "OpenGL context creation failed: " << SDL_GetError() << '\\n';
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK) {
        std::cerr << "GLEW initialization failed: "
                  << reinterpret_cast<const char *>(glewGetErrorString(glewStatus)) << '\\n';
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    // GLEW may leave GL_INVALID_ENUM set while initializing a legacy context.
    while (glGetError() != GL_NO_ERROR) {}

    WorldGenerator generator;
    constexpr int repetitions = 3;
    double generationMs = 0.0;
    double meshBuildMs = 0.0;
    double collisionMs = 0.0;
    std::uint64_t visibleFaces = 0;
    constexpr int collisionSteps = 20'000;

    {
        for (int i = 0; i < repetitions; ++i) {
            generationMs += milliseconds([&] {
                World sample;
                generator.generate(sample);
            });
        }

        World world;
        generator.generate(world);

        // Includes CPU face construction and OpenGL buffer uploads for all chunks.
        meshBuildMs = milliseconds([&] { world.rebuildMeshes(); });
        visibleFaces = countVisibleFaces(world);

        Player player;
        player.position = {96.5f, 24.0f, 96.5f};
        Physics physics;
        collisionMs = milliseconds([&] {
            for (int i = 0; i < collisionSteps; ++i) {
                physics.update(player, world, 1.0f / 20.0f);
            }
        });
    } // Destroy chunk GPU buffers while the GL context is still current.

    std::cout << std::fixed << std::setprecision(3)
              << "world_generation_mean_ms=" << generationMs / repetitions << '\\n'
              << "chunk_mesh_build_and_upload_ms=" << meshBuildMs << '\\n'
              << "visible_faces=" << visibleFaces << '\\n'
              << "collision_updates=" << collisionSteps << '\\n'
              << "collision_total_ms=" << collisionMs << '\\n'
              << "collision_us_per_update="
              << (collisionMs * 1000.0 / collisionSteps) << '\\n';

    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
