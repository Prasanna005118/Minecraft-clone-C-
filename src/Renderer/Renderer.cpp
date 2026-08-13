#include "Renderer/Renderer.h"

#include "Camera/Camera.h"
#include "World/World.h"
#include <GL/glew.h>
#include <SDL.h>
#include <glm/gtc/matrix_transform.hpp>

bool Renderer::init(SDL_Window *window, int width, int height,
                    std::string *error) {
  m_window = window;
  m_width = width;
  m_height = height;

  glewExperimental = GL_TRUE;
  GLenum err = glewInit();
  if (err != GLEW_OK) {
    if (error) {
      *error = std::string("GLEW init failed: ") +
               reinterpret_cast<const char *>(glewGetErrorString(err));
    }
    return false;
  }

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  // Warm sun shining down from one side.
  m_lightDir = glm::normalize(glm::vec3(0.35f, 0.9f, 0.25f));
  glClearColor(m_fogColor.r, m_fogColor.g, m_fogColor.b, 1.0f);

  if (!m_shader.load("shaders/vertex.glsl", "shaders/fragment.glsl", error)) {
    return false;
  }

  if (!m_atlas.load("assets/textures", error)) {
    return false;
  }

  setProjection(m_width, m_height);
  return true;
}

void Renderer::shutdown() { m_atlas.shutdown(); }

void Renderer::setProjection(int width, int height) {
  if (width == 0 || height == 0) {
    return;
  }
  glViewport(0, 0, width, height);
}

void Renderer::onResize(int width, int height) {
  m_width = width;
  m_height = height;
  setProjection(width, height);
}

void Renderer::render(const World &world, const Camera &camera) {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  m_shader.use();
  m_shader.setVec3("u_lightDir", m_lightDir);
  m_shader.setVec3("u_fogColor", m_fogColor);
  m_shader.setFloat("u_fogStart", m_fogStart);
  m_shader.setFloat("u_fogEnd", m_fogEnd);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, m_atlas.id());
  m_shader.setInt("u_texture", 0);

  glm::mat4 projection = glm::perspective(glm::radians(70.0f),
                                          static_cast<float>(m_width) /
                                              static_cast<float>(m_height),
                                          0.1f, m_farPlane);
  glm::mat4 view = camera.viewMatrix();
  m_shader.setMat4("u_projection", projection);
  m_shader.setMat4("u_view", view);

  world.drawAll();
}

void Renderer::present() { SDL_GL_SwapWindow(m_window); }
