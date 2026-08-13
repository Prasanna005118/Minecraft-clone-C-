#pragma once

#include <glm/glm.hpp>

class Player;

class Camera {
public:
  Camera() = default;

  void look(float dx, float dy);

  void follow(const Player &player);

  void setPosition(const glm::vec3 &position) { m_position = position; }
  void setOrientation(float yaw, float pitch) {
    m_yaw = yaw;
    m_pitch = pitch;
  }

  glm::mat4 viewMatrix() const;
  glm::vec3 forward() const;

  const glm::vec3 &position() const { return m_position; }
  float yaw() const { return m_yaw; }
  float pitch() const { return m_pitch; }

private:
  glm::vec3 m_position{0.0f, 1.62f, 0.0f};
  float m_yaw = 0.0f;
  float m_pitch = 0.0f;

  static constexpr float SENSITIVITY = 0.002f;
};
