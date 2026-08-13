#include "Physics/Physics.h"

#include "Player/Player.h"
#include "World/Blocks.h"
#include "World/World.h"
#include <algorithm>
#include <cmath>

namespace {

constexpr float PLAYER_HALF_WIDTH = 0.3f;
constexpr float PLAYER_HEIGHT = 1.8f;

bool isSolidBlock(BlockId id) { return isSolid(id); }

// Resolves movement along a single axis against solid voxels. The player box
// is swept only along the given axis so we can slide along walls and land on
// the tops of blocks (trees, ...) instead of standing on whole columns.
void moveAxis(Player &player, const World &world, const glm::vec3 &delta,
              int axis) {
  // Select the actual component being resolved. The previous implementation
  // always used .x here, so gravity and Z collision resolution changed the
  // player's X position and launched them sideways on spawn.
  float &pos = axis == 0   ? player.position.x
               : axis == 1 ? player.position.y
                           : player.position.z;
  float &vel = axis == 0   ? player.velocity.x
               : axis == 1 ? player.velocity.y
                           : player.velocity.z;

  const float oldPos = pos;
  const float newPos = oldPos + delta[axis];

  if (delta[axis] == 0.0f) {
    return;
  }

  const float minX = player.position.x - PLAYER_HALF_WIDTH;
  const float maxX = player.position.x + PLAYER_HALF_WIDTH;
  const float minZ = player.position.z - PLAYER_HALF_WIDTH;
  const float maxZ = player.position.z + PLAYER_HALF_WIDTH;
  const float minY = player.position.y;
  const float maxY = player.position.y + PLAYER_HEIGHT;

  const int x0 = static_cast<int>(std::floor(minX));
  const int x1 = static_cast<int>(std::floor(maxX - 1.0e-4f));
  const int y0 = static_cast<int>(std::floor(minY));
  const int y1 = static_cast<int>(std::floor(maxY - 1.0e-4f));
  const int z0 = static_cast<int>(std::floor(minZ));
  const int z1 = static_cast<int>(std::floor(maxZ - 1.0e-4f));

  const float positiveExtent = axis == 1 ? PLAYER_HEIGHT : PLAYER_HALF_WIDTH;
  const float negativeExtent = axis == 1 ? 0.0f : PLAYER_HALF_WIDTH;
  // The player's position is at their feet on Y, but at their center on X/Z.
  // Using PLAYER_HEIGHT for downward movement starts the sweep below the feet
  // and skips the ground.
  const float oldLeadingEdge =
      delta[axis] > 0.0f ? oldPos + positiveExtent : oldPos - negativeExtent;
  const float newLeadingEdge =
      delta[axis] > 0.0f ? newPos + positiveExtent : newPos - negativeExtent;
  const int startCell = static_cast<int>(
      std::floor(oldLeadingEdge - (delta[axis] > 0.0f ? 1.0e-4f : 0.0f)));
  const int endCell = static_cast<int>(
      std::floor(newLeadingEdge - (delta[axis] > 0.0f ? 1.0e-4f : 0.0f)));
  const int step = delta[axis] > 0.0f ? 1 : -1;

  // Check every leading voxel crossed by this movement, in travel order.
  // A single final-cell test permits a long fall or a lag catch-up frame to
  // skip completely through intervening terrain.
  bool hit = false;
  int leadCell = endCell;
  for (leadCell = startCell;
       step > 0 ? leadCell <= endCell : leadCell >= endCell; leadCell += step) {
    for (int y = y0; y <= y1 && !hit; ++y) {
      for (int z = z0; z <= z1 && !hit; ++z) {
        for (int x = x0; x <= x1; ++x) {
          const int bx = axis == 0 ? leadCell : x;
          const int by = axis == 1 ? leadCell : y;
          const int bz = axis == 2 ? leadCell : z;
          if (isSolidBlock(world.getBlock(bx, by, bz))) {
            hit = true;
            break;
          }
        }
      }
    }
    if (hit) {
      break;
    }
  }

  if (!hit) {
    pos = newPos;
    return;
  }

  // Snap to the block boundary.
  if (delta[axis] > 0.0f) {
    if (axis == 1) {
      pos = static_cast<float>(leadCell) - PLAYER_HEIGHT;
    } else {
      pos = static_cast<float>(leadCell) - PLAYER_HALF_WIDTH;
    }
  } else {
    if (axis == 1) {
      pos = static_cast<float>(leadCell + 1);
    } else {
      pos = static_cast<float>(leadCell + 1) + PLAYER_HALF_WIDTH;
    }
  }
  vel = 0.0f;

  if (axis == 1) {
    player.onGround = delta.y < 0.0f;
  }
}

} // namespace

void Physics::update(Player &player, const World &world, float deltaTime) {
  constexpr float gravity = 25.0f;

  player.velocity.y = std::max(player.velocity.y - gravity * deltaTime, -55.0f);

  const glm::vec3 delta = player.velocity * deltaTime;

  moveAxis(player, world, glm::vec3(delta.x, 0.0f, 0.0f), 0);
  moveAxis(player, world, glm::vec3(0.0f, 0.0f, delta.z), 2);

  // A player that has just stepped off an edge must not keep the previous
  // frame's grounded state and be allowed to jump in midair.
  player.onGround = false;
  moveAxis(player, world, glm::vec3(0.0f, delta.y, 0.0f), 1);
}
