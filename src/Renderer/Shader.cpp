#include "Renderer/Shader.h"

#include <GL/glew.h>
#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>

Shader::~Shader() {
  if (m_id != 0) {
    glDeleteProgram(m_id);
  }
}

std::string Shader::readFile(const std::string &path, std::string *error) {
  std::ifstream file(path, std::ios::binary);
  if (!file.is_open()) {
    if (error) {
      *error = "Failed to open shader file: " + path;
    }
    return {};
  }
  std::stringstream ss;
  ss << file.rdbuf();
  return ss.str();
}

unsigned int Shader::compile(GLenum type, const std::string &source,
                             std::string *error) {
  unsigned int shader = glCreateShader(type);
  const char *src = source.c_str();
  glShaderSource(shader, 1, &src, nullptr);
  glCompileShader(shader);

  int success = 0;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
  if (!success) {
    char log[1024] = {};
    glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
    if (error) {
      *error = "Shader compile error:\n" + std::string(log);
    }
    glDeleteShader(shader);
    return 0;
  }
  return shader;
}

bool Shader::load(const std::string &vertexPath,
                  const std::string &fragmentPath, std::string *error) {
  m_uniformLocations.clear();
  std::string vs = readFile(vertexPath, error);
  std::string fs = readFile(fragmentPath, error);
  if (vs.empty() || fs.empty()) {
    return false;
  }

  unsigned int vsId = compile(GL_VERTEX_SHADER, vs, error);
  unsigned int fsId = compile(GL_FRAGMENT_SHADER, fs, error);
  if (vsId == 0 || fsId == 0) {
    return false;
  }

  m_id = glCreateProgram();
  glAttachShader(m_id, vsId);
  glAttachShader(m_id, fsId);

  // Fix attribute locations so the fixed index-based vertex setup in
  // Chunk::draw() and UI::drawVertices() always matches.
  glBindAttribLocation(m_id, 0, "aPos");
  glBindAttribLocation(m_id, 1, "aNormal");
  glBindAttribLocation(m_id, 2, "aUV");
  glBindAttribLocation(m_id, 3, "aBrightness");
  glBindAttribLocation(m_id, 3, "aColor");
  glLinkProgram(m_id);

  int success = 0;
  glGetProgramiv(m_id, GL_LINK_STATUS, &success);
  if (!success) {
    char log[1024] = {};
    glGetProgramInfoLog(m_id, sizeof(log), nullptr, log);
    if (error) {
      *error = "Program link error:\n" + std::string(log);
    }
    glDeleteProgram(m_id);
    m_id = 0;
    glDeleteShader(vsId);
    glDeleteShader(fsId);
    return false;
  }

  glDeleteShader(vsId);
  glDeleteShader(fsId);
  return true;
}

void Shader::use() const { glUseProgram(m_id); }

int Shader::uniformLocation(const char *name) const {
  const auto cached = m_uniformLocations.find(name);
  if (cached != m_uniformLocations.end()) {
    return cached->second;
  }

  const int location = glGetUniformLocation(m_id, name);
  m_uniformLocations.emplace(name, location);
  return location;
}

void Shader::setMat4(const char *name, const glm::mat4 &value) const {
  glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setVec3(const char *name, const glm::vec3 &value) const {
  glUniform3fv(uniformLocation(name), 1, glm::value_ptr(value));
}

void Shader::setVec2(const char *name, const glm::vec2 &value) const {
  glUniform2fv(uniformLocation(name), 1, glm::value_ptr(value));
}

void Shader::setInt(const char *name, int value) const {
  glUniform1i(uniformLocation(name), value);
}

void Shader::setFloat(const char *name, float value) const {
  glUniform1f(uniformLocation(name), value);
}
