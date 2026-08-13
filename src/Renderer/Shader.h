#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

class Shader {
public:
  Shader() = default;
  ~Shader();

  Shader(const Shader &) = delete;
  Shader &operator=(const Shader &) = delete;

  bool load(const std::string &vertexPath, const std::string &fragmentPath,
            std::string *error = nullptr);

  void use() const;

  unsigned int id() const { return m_id; }

  void setMat4(const char *name, const glm::mat4 &value) const;
  void setVec3(const char *name, const glm::vec3 &value) const;
  void setVec2(const char *name, const glm::vec2 &value) const;
  void setFloat(const char *name, float value) const;
  void setInt(const char *name, int value) const;

private:
  static unsigned int compile(GLenum type, const std::string &source,
                              std::string *error);
  static std::string readFile(const std::string &path, std::string *error);
  int uniformLocation(const char *name) const;

  unsigned int m_id = 0;
  mutable std::unordered_map<std::string, int> m_uniformLocations;
};
