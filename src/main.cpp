#include "Camera/Camera.h"
#include "Input/Input.h"
#include "Physics/Physics.h"
#include "Player/Player.h"
#include "Renderer/Renderer.h"
#include "UI/UI.h"
#include "World/World.h"
#include "World/WorldGenerator.h"

#include <GL/glew.h>
#include <SDL.h>
#include <cmath>
#include <cstdio>

namespace {

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

// Fixed simulation timestep (Minecraft uses 20 ticks per second).
constexpr float TICK_RATE = 20.0f;
constexpr float TICK_TIME = 1.0f / TICK_RATE;
constexpr float PLAYER_HALF_WIDTH = 0.3f;
constexpr float PLAYER_HEIGHT = 1.8f;
constexpr float BLOCK_REACH = 6.0f;

struct BlockHit {
  glm::ivec3 block{};
  glm::ivec3 previous{};
  bool found = false;
};

BlockHit raycastBlock(const World &world, const glm::vec3 &origin,
                      const glm::vec3 &direction) {
  constexpr float step = 0.05f;
  glm::ivec3 previous = glm::ivec3(glm::floor(origin));
  for (float distance = step; distance <= BLOCK_REACH; distance += step) {
    const glm::ivec3 block =
        glm::ivec3(glm::floor(origin + direction * distance));
    if (block == previous) {
      continue;
    }
    if (isSolid(world.getBlock(block.x, block.y, block.z))) {
      return {block, previous, true};
    }
    previous = block;
  }
  return {};
}

BlockId blockForHotbarSlot(int slot) {
  static constexpr BlockId blocks[] = {
      BlockId::Grass,  BlockId::Dirt,    BlockId::Stone,
      BlockId::Sand,   BlockId::Gravel,  BlockId::Wood,
      BlockId::Leaves, BlockId::Bedrock, BlockId::Stone,
  };
  return blocks[slot];
}

bool intersectsPlayer(const glm::ivec3 &block, const Player &player) {
  const float blockMinX = static_cast<float>(block.x);
  const float blockMinY = static_cast<float>(block.y);
  const float blockMinZ = static_cast<float>(block.z);
  return blockMinX < player.position.x + PLAYER_HALF_WIDTH &&
         blockMinX + 1.0f > player.position.x - PLAYER_HALF_WIDTH &&
         blockMinY < player.position.y + PLAYER_HEIGHT &&
         blockMinY + 1.0f > player.position.y &&
         blockMinZ < player.position.z + PLAYER_HALF_WIDTH &&
         blockMinZ + 1.0f > player.position.z - PLAYER_HALF_WIDTH;
}

glm::vec3 findSafeSpawn(const World &world, int centerX, int centerZ) {
  // Trees and uneven terrain can overlap the player-width around a column.
  // Pick the nearest clear two-block-tall space instead of spawning inside a
  // trunk or leaf canopy and relying on collision to eject the player.
  for (int radius = 0; radius <= 16; ++radius) {
    for (int dz = -radius; dz <= radius; ++dz) {
      for (int dx = -radius; dx <= radius; ++dx) {
        if (std::max(std::abs(dx), std::abs(dz)) != radius) {
          continue;
        }
        const int x = centerX + dx;
        const int z = centerZ + dz;
        const int y = world.highestSolidAt(x, z) + 1;
        bool clear = true;
        for (int bx = x - 1; bx <= x; ++bx) {
          for (int bz = z - 1; bz <= z; ++bz) {
            for (int by = y; by <= y + 1; ++by) {
              if (isSolid(world.getBlock(bx, by, bz))) {
                clear = false;
              }
            }
          }
        }
        if (clear) {
          return glm::vec3(static_cast<float>(x) + 0.5f, static_cast<float>(y),
                           static_cast<float>(z) + 0.5f);
        }
      }
    }
  }
  return glm::vec3(
      static_cast<float>(centerX) + 0.5f,
      static_cast<float>(world.highestSolidAt(centerX, centerZ) + 1),
      static_cast<float>(centerZ) + 0.5f);
}

SDL_Window *createWindow(int width, int height, SDL_GLContext *context) {
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::fprintf(stderr, "SDL init failed: %s\n", SDL_GetError());
    return nullptr;
  }

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

  SDL_Window *window = SDL_CreateWindow(
      "Minecraft Clone", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width,
      height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
  if (window == nullptr) {
    std::fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
    SDL_Quit();
    return nullptr;
  }

  *context = SDL_GL_CreateContext(window);
  if (*context == nullptr) {
    std::fprintf(stderr, "GL context creation failed: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return nullptr;
  }

  // Avoid spending CPU and GPU time drawing frames that cannot be displayed.
  // Some drivers may decline this request; rendering remains functional then.
  SDL_GL_SetSwapInterval(1);

  return window;
}

} // namespace

int main() {
  SDL_GLContext context = nullptr;
  SDL_Window *window = createWindow(WINDOW_WIDTH, WINDOW_HEIGHT, &context);
  if (window == nullptr) {
    return 1;
  }

  int exitCode = 0;
  {
    Renderer renderer;
    std::string error;
    if (!renderer.init(window, WINDOW_WIDTH, WINDOW_HEIGHT, &error)) {
      std::fprintf(stderr, "Renderer init failed: %s\n", error.c_str());
      exitCode = 1;
    } else {
      UI ui;
      if (!ui.init(&error)) {
        std::fprintf(stderr, "UI init failed: %s\n", error.c_str());
        exitCode = 1;
      } else {

        World world;
        WorldGenerator generator;
        generator.generate(world);
        world.rebuildMeshes();

        // Spawn in the middle of the map, standing on the terrain.
        const int spawnX = (12 * CHUNK_SIZE) / 2;
        const int spawnZ = (12 * CHUNK_SIZE) / 2;
        const glm::vec3 spawnPosition = findSafeSpawn(world, spawnX, spawnZ);

        Player player;
        player.position = spawnPosition;

        Camera camera;
        camera.follow(player);

        Input input;
        input.setWindow(window);

        Physics physics;

        UI::Screen settingsReturn = UI::Screen::Playing;
        bool fullscreen = false;
        float menuYaw = 0.0f;

        Uint64 previousTicks = SDL_GetPerformanceCounter();
        float accumulator = 0.0f;
        bool running = true;

        while (running) {
          Uint64 currentTicks = SDL_GetPerformanceCounter();
          float frameTime = static_cast<float>(currentTicks - previousTicks) /
                            static_cast<float>(SDL_GetPerformanceFrequency());
          previousTicks = currentTicks;
          if (frameTime > 0.25f) {
            frameTime = 0.25f;
          }
          accumulator += frameTime;

          input.poll();

          if (input.quitRequested()) {
            running = false;
          }

          UI::Screen screen = ui.screen();

          // Handle a button click reported by the UI this frame.
          const int button = ui.pressedButton();
          switch (screen) {
          case UI::Screen::Menu:
            if (button == 0) {
              ui.setScreen(UI::Screen::Playing);
            } else if (button == 1) {
              ui.setScreen(UI::Screen::Multiplayer);
            } else if (button == 2) {
              settingsReturn = UI::Screen::Menu;
              ui.setScreen(UI::Screen::Settings);
            } else if (button == 3) {
              running = false;
            }
            break;
          case UI::Screen::Multiplayer:
            if (button == 0) {
              ui.setScreen(UI::Screen::Menu);
            }
            break;
          case UI::Screen::Settings:
            if (button == 0) {
              fullscreen = !fullscreen;
              SDL_SetWindowFullscreen(
                  window, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
              ui.setFullscreen(fullscreen);
            } else if (button == 1) {
              ui.setScreen(settingsReturn);
            }
            break;
          case UI::Screen::Paused:
            if (button == 0) {
              ui.setScreen(UI::Screen::Playing);
            } else if (button == 1) {
              settingsReturn = UI::Screen::Paused;
              ui.setScreen(UI::Screen::Settings);
            } else if (button == 2) {
              ui.setScreen(UI::Screen::Menu);
            }
            break;
          case UI::Screen::Playing:
            break;
          }

          screen = ui.screen();

          // ESC toggles between playing and the pause menu.
          if (screen == UI::Screen::Playing &&
              input.keyPressed(SDL_SCANCODE_ESCAPE)) {
            ui.setScreen(UI::Screen::Paused);
          } else if (screen == UI::Screen::Paused &&
                     input.keyPressed(SDL_SCANCODE_ESCAPE)) {
            ui.setScreen(UI::Screen::Playing);
          }

          screen = ui.screen();

          // The mouse is only captured while actively playing.
          const bool enteredPlaying =
              screen == UI::Screen::Playing && !input.mouseCaptured();
          input.setMouseCaptured(screen == UI::Screen::Playing);
          if (enteredPlaying) {
            // The click that selected Singleplayer belongs to the menu, not
            // to the world. Also discard any stale key state and the mouse
            // warp generated when relative mode begins.
            input.clearControls();
            player.velocity.x = 0.0f;
            player.velocity.z = 0.0f;
          }

          // Creative-style block editing: left click mines the targeted block;
          // right click places the selected hotbar block on its exposed face.
          // This is the core create/explore loop and uses a bounded ray so
          // clicks cannot modify distant terrain.
          if (screen == UI::Screen::Playing && input.mouseCaptured() &&
              (input.leftClicked() || input.rightClicked())) {
            const BlockHit hit =
                raycastBlock(world, camera.position(), camera.forward());
            if (hit.found && input.leftClicked() &&
                world.getBlock(hit.block.x, hit.block.y, hit.block.z) !=
                    BlockId::Bedrock) {
              world.setBlock(hit.block.x, hit.block.y, hit.block.z,
                             BlockId::Air);
              world.rebuildMeshesAround(hit.block.x, hit.block.y, hit.block.z);
            } else if (hit.found && input.rightClicked() &&
                       world.getBlock(hit.previous.x, hit.previous.y,
                                      hit.previous.z) == BlockId::Air &&
                       !intersectsPlayer(hit.previous, player)) {
              world.setBlock(hit.previous.x, hit.previous.y, hit.previous.z,
                             blockForHotbarSlot(ui.selectedSlot()));
              world.rebuildMeshesAround(hit.previous.x, hit.previous.y,
                                        hit.previous.z);
            }
          }

          // Menu background: slow orbit around the world.
          if (screen == UI::Screen::Menu) {
            menuYaw += frameTime * 0.25f;
            camera.setPosition(glm::vec3(static_cast<float>(spawnX) + 0.5f,
                                         spawnPosition.y + 16.0f,
                                         static_cast<float>(spawnZ) + 0.5f));
            camera.setOrientation(menuYaw, glm::radians(-14.0f));
          } else if (screen == UI::Screen::Playing && input.mouseCaptured()) {
            camera.look(input.mouseDX(), input.mouseDY());
          }

          // Fixed timestep: run the simulation 20x per second regardless of
          // render rate; catch up on any backlog. Simulation only runs while
          // actively playing so the world is frozen in menus.
          while (accumulator >= TICK_TIME) {
            if (screen == UI::Screen::Playing) {
              player.update(input, camera.yaw(), TICK_TIME);
              physics.update(player, world, TICK_TIME);
              // The world is currently finite. Falling beyond it should not
              // leave the player trapped below the map indefinitely.
              if (player.position.y < -32.0f) {
                player.respawn(spawnPosition);
              }
            }
            accumulator -= TICK_TIME;
          }

          if (screen != UI::Screen::Menu) {
            camera.follow(player);
          }

          // Keep the viewport in sync with the (resizable) window.
          int width = 0;
          int height = 0;
          SDL_GetWindowSize(window, &width, &height);
          if (width != renderer.width() || height != renderer.height()) {
            renderer.onResize(width, height);
          }

          renderer.render(world, camera);
          ui.update(frameTime, window, input);
          ui.render(renderer.width(), renderer.height(), renderer.atlas());
          renderer.present();

          input.endFrame();
        }

        ui.shutdown();
        renderer.shutdown();
      }
    }
  }

  // All GL-owning automatic objects have been destroyed above while this
  // context is current; only then is it safe to release SDL's GL objects.
  SDL_GL_DeleteContext(context);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return exitCode;
}
