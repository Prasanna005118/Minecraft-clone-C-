#pragma once

#include "Renderer/Shader.h"
#include "Renderer/TextureAtlas.h"
#include <glm/glm.hpp>
#include <string>

class World;
class Camera;
struct SDL_Window;

class Renderer {
public:
    bool init(SDL_Window* window, int width, int height, std::string* error = nullptr);
    void shutdown();

    void onResize(int width, int height);
    void render(const World& world, const Camera& camera);
    void present();

    int width() const { return m_width; }
    int height() const { return m_height; }
    const TextureAtlas& atlas() const { return m_atlas; }

private:
    void setProjection(int width, int height);

    SDL_Window* m_window = nullptr;
    Shader m_shader;
    TextureAtlas m_atlas;
    int m_width = 1280;
    int m_height = 720;
    glm::vec3 m_lightDir = glm::normalize(glm::vec3(0.4f, 1.0f, 0.3f));
    glm::vec3 m_fogColor = glm::vec3(0.53f, 0.81f, 0.92f);
    float m_fogStart = 26.0f;
    float m_fogEnd = 110.0f;
    float m_farPlane = 300.0f;
};
