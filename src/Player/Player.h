#pragma once

#include <glm/glm.hpp>

class Input;

class Player {
public:
  void update(const Input &input, float yaw, float deltaTime);
  void respawn(const glm::vec3 &spawnPosition);

  glm::vec3 position{0.0f, 9.0f, 0.0f};
  glm::vec3 velocity{0.0f, 0.0f, 0.0f};

  float eyeHeight = 1.62f;
  float walkSpeed = 4.3f;
  float sprintSpeed = 5.6f;
  // Clears a one-block obstacle with the fixed 20 Hz physics tick.
  float jumpSpeed = 8.8f;
  bool onGround = false;

private:
  bool m_prevJumpHeld = false;
};
