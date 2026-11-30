#pragma once

#include "Renderer/Shader.h"
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>
#include <vector>

class Input;
class TextureAtlas;
struct SDL_Window;
typedef struct _TTF_Font TTF_Font;

class UI {
public:
    enum class Screen {
        Menu,
        Playing,
        Paused,
        Settings,
        Multiplayer,
    };

    struct Vertex {
        float x, y;
        float u, v;
        float r, g, b, a;
    };

    UI() = default;
    ~UI();

    UI(const UI&) = delete;
    UI& operator=(const UI&) = delete;

    bool init(std::string* error = nullptr);
    void shutdown();

    void update(float deltaTime, SDL_Window* window, const Input& input);
    void render(int width, int height, const TextureAtlas& atlas);

    int selectedSlot() const { return m_selectedSlot; }

    Screen screen() const { return m_screen; }
    void setScreen(Screen screen) { m_screen = screen; }

    void setFullscreen(bool fullscreen) { m_fullscreen = fullscreen; }

    // Id of the button pressed this frame (-1 if none). Valid until the next
    // call to update().
    int pressedButton() const { return m_pressedButton; }

private:
    struct Button {
        const char* label;
        float x, y, w, h;
        int id;
    };

    struct TextGlyph {
        unsigned int tex = 0;
        int w = 0;
        int h = 0;
    };

    struct TextDraw {
        unsigned int tex = 0;
        std::vector<Vertex> verts;
    };

    void drawVertices(const std::vector<Vertex>& vertices, unsigned int texture,
                      int useTexture, int width, int height);

    void buildLayout(int width, int height);
    void processMenuInput(const Input& input, int width, int height);

    void drawText(float x, float y, int fontSize, const char* text, const glm::vec4& color);
    int textWidth(int fontSize, const char* text);

    TextGlyph textGlyph(int fontSize, const char* text);
    TTF_Font* fontFor(int size);

    Shader m_shader;
    unsigned int m_vbo = 0;
    std::vector<Vertex> m_plainVertices;
    std::vector<Vertex> m_iconVertices;
    std::vector<TextDraw> m_textDraws;

    std::unordered_map<int, TTF_Font*> m_fonts;
    std::unordered_map<std::string, TextGlyph> m_textCache;

    std::vector<Button> m_buttons;
    int m_hoveredButton = -1;
    int m_pressedButton = -1;

    float m_accumulator = 0.0f;
    int m_frameCount = 0;
    int m_selectedSlot = 0;

    Screen m_screen = Screen::Menu;
    bool m_fullscreen = false;
};
