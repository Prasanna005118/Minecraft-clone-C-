#include "Camera/Camera.h"

#include "Player/Player.h"
#include <glm/gtc/matrix_transform.hpp>

void Camera::look(float dx, float dy) {
  m_yaw -= dx * SENSITIVITY;
  m_pitch -= dy * SENSITIVITY;

  constexpr float limit = glm::radians(89.0f);
  if (m_pitch > limit) {
    m_pitch = limit;
  }
  if (m_pitch < -limit) {
    m_pitch = -limit;
  }
}

void Camera::follow(const Player &player) {
  m_position = player.position + glm::vec3(0.0f, player.eyeHeight, 0.0f);
}

glm::mat4 Camera::viewMatrix() const {
  return glm::lookAt(m_position, m_position + forward(),
                     glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::vec3 Camera::forward() const {
  return glm::normalize(glm::vec3(-std::cos(m_pitch) * std::sin(m_yaw),
                                  std::sin(m_pitch),
                                  -std::cos(m_pitch) * std::cos(m_yaw)));
}
