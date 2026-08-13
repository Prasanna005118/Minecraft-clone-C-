#include "Physics/Physics.h"
#include "Player/Player.h"
#include "World/Chunk.h"
#include "World/World.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>

namespace {

void populateWorld(World &world) {
  world.addChunk(std::make_unique<Chunk>(0, 0, 0));
  for (int z = 0; z < CHUNK_SIZE; ++z) {
    for (int x = 0; x < CHUNK_SIZE; ++x) {
      world.setBlock(x, 0, z, BlockId::Stone);
    }
  }
}

bool testNoHorizontalDrift() {
  World world;
  populateWorld(world);
  Player player;
  player.position = {0.5f, 1.0f, 0.5f};
  Physics physics;

  for (int i = 0; i < 120; ++i) {
    physics.update(player, world, 1.0f / 20.0f);
  }

  const bool stationary = std::abs(player.position.x - 0.5f) < 0.0001f &&
                          std::abs(player.position.y - 1.0f) < 0.0001f &&
                          std::abs(player.position.z - 0.5f) < 0.0001f;
  if (!stationary) {
    std::cerr << "position=" << player.position.x << ',' << player.position.y
              << ',' << player.position.z << " velocity=" << player.velocity.x
              << ',' << player.velocity.y << ',' << player.velocity.z << '\n';
  }
  return stationary;
}

bool testTreeTrunkBlocksLongMovement() {
  World world;
  populateWorld(world);
  world.setBlock(2, 1, 0, BlockId::Wood);

  Player player;
  player.position = {0.5f, 1.0f, 0.5f};
  player.velocity.x = 100.0f;
  Physics physics;
  physics.update(player, world, 1.0f / 20.0f);

  return player.position.x <= 1.7001f && player.velocity.x == 0.0f;
}

bool testCeilingStopsJump() {
  World world;
  populateWorld(world);
  world.setBlock(0, 3, 0, BlockId::Stone);

  Player player;
  player.position = {0.5f, 1.0f, 0.5f};
  player.velocity.y = 100.0f;
  Physics physics;
  physics.update(player, world, 1.0f / 20.0f);

  return player.position.y <= 1.2001f && player.velocity.y == 0.0f;
}

bool testJumpClearsOneBlockHeight() {
  World world;
  populateWorld(world);
  Player player;
  player.position = {0.5f, 1.0f, 0.5f};
  player.velocity.y = player.jumpSpeed;
  Physics physics;

  float highestY = player.position.y;
  for (int i = 0; i < 20; ++i) {
    physics.update(player, world, 1.0f / 20.0f);
    highestY = std::max(highestY, player.position.y);
  }
  return highestY > 2.05f;
}

} // namespace

int main() {
  if (!testNoHorizontalDrift()) {
    std::cerr << "Player drifted horizontally with zero velocity.\n";
    return 1;
  }
  if (!testTreeTrunkBlocksLongMovement()) {
    std::cerr << "Player crossed a tree trunk.\n";
    return 1;
  }
  if (!testCeilingStopsJump()) {
    std::cerr << "Player crossed a ceiling block.\n";
    return 1;
  }
  if (!testJumpClearsOneBlockHeight()) {
    std::cerr << "Jump did not clear a one-block obstacle.\n";
    return 1;
  }
  return 0;
}
