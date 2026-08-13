#include "Player/Player.h"

#include "Input/Input.h"
#include <algorithm>
#include <cmath>

namespace {

float approach(float value, float target, float amount) {
  if (value < target) {
    return std::min(value + amount, target);
  }
  return std::max(value - amount, target);
}

} // namespace

void Player::update(const Input &input, float yaw, float deltaTime) {
  (void)deltaTime;
  glm::vec3 moveDir(0.0f);

  if (input.keyDown(SDL_SCANCODE_W)) {
    moveDir.x -= std::sin(yaw);
    moveDir.z -= std::cos(yaw);
  }
  if (input.keyDown(SDL_SCANCODE_S)) {
    moveDir.x += std::sin(yaw);
    moveDir.z += std::cos(yaw);
  }
  if (input.keyDown(SDL_SCANCODE_A)) {
    moveDir.x -= std::cos(yaw);
    moveDir.z += std::sin(yaw);
  }
  if (input.keyDown(SDL_SCANCODE_D)) {
    moveDir.x += std::cos(yaw);
    moveDir.z -= std::sin(yaw);
  }

  if (glm::length(moveDir) > 0.0f) {
    moveDir = glm::normalize(moveDir);
  }

  const bool sprinting =
      input.keyDown(SDL_SCANCODE_LCTRL) || input.keyDown(SDL_SCANCODE_RCTRL);
  const float speed = sprinting ? sprintSpeed : walkSpeed;
  const float acceleration = onGround ? 32.0f : 10.0f;
  const float targetX = moveDir.x * speed;
  const float targetZ = moveDir.z * speed;

  // Gradual acceleration and explicit deceleration keep movement stable if
  // focus changes or a key-up event is delayed, while preserving responsive
  // Minecraft-like controls.
  velocity.x = approach(velocity.x, targetX, acceleration * deltaTime);
  velocity.z = approach(velocity.z, targetZ, acceleration * deltaTime);

  bool jumpHeld = input.keyDown(SDL_SCANCODE_SPACE);
  if (jumpHeld && !m_prevJumpHeld && onGround) {
    velocity.y = jumpSpeed;
    onGround = false;
  }
  m_prevJumpHeld = jumpHeld;
}

void Player::respawn(const glm::vec3 &spawnPosition) {
  position = spawnPosition;
  velocity = glm::vec3(0.0f);
  onGround = false;
  m_prevJumpHeld = false;
}
