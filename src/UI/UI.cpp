#include "UI/UI.h"

#include "Input/Input.h"
#include "Renderer/TextureAtlas.h"
#include "World/Blocks.h"
#include <GL/glew.h>
#include <SDL.h>
#include <SDL_ttf.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace {

constexpr int HOTBAR_SLOTS = 9;
constexpr int FONT_SMALL = 16;
constexpr int FONT_NORMAL = 24;
constexpr int FONT_TITLE = 52;
constexpr const char *FONT_PATH = "assets/fonts/LiberationSans-Regular.ttf";

constexpr glm::vec4 kButtonFill(0.2f, 0.2f, 0.2f, 0.85f);
constexpr glm::vec4 kButtonFillHover(0.38f, 0.38f, 0.38f, 0.95f);
constexpr glm::vec4 kButtonBorder(0.6f, 0.6f, 0.6f, 1.0f);
constexpr glm::vec4 kButtonBorderHover(1.0f, 1.0f, 1.0f, 1.0f);
constexpr glm::vec4 kTextColor(1.0f, 1.0f, 1.0f, 1.0f);
constexpr glm::vec4 kTextHoverColor(1.0f, 1.0f, 0.55f, 1.0f);
constexpr glm::vec4 kTextShadow(0.0f, 0.0f, 0.0f, 0.8f);
constexpr glm::vec4 kDim(0.0f, 0.0f, 0.0f, 0.35f);

void pushQuad(std::vector<UI::Vertex> &out, float x, float y, float w, float h,
              const glm::vec4 &color, float u0, float v0, float u1, float v1) {
  out.push_back({x, y, u0, v0, color.r, color.g, color.b, color.a});
  out.push_back({x + w, y, u1, v0, color.r, color.g, color.b, color.a});
  out.push_back({x + w, y + h, u1, v1, color.r, color.g, color.b, color.a});
  out.push_back({x, y, u0, v0, color.r, color.g, color.b, color.a});
  out.push_back({x + w, y + h, u1, v1, color.r, color.g, color.b, color.a});
  out.push_back({x, y + h, u0, v1, color.r, color.g, color.b, color.a});
}

void setError(std::string *error, const char *format, ...) {
  if (error == nullptr) {
    return;
  }
  char buffer[512];
  va_list args;
  va_start(args, format);
  std::vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  *error = buffer;
}

} // namespace

UI::~UI() { shutdown(); }

bool UI::init(std::string *error) {
  if (!m_shader.load("shaders/ui_vertex.glsl", "shaders/ui_fragment.glsl",
                     error)) {
    return false;
  }

  if (TTF_Init() != 0) {
    setError(error, "SDL_ttf init failed: %s", TTF_GetError());
    return false;
  }

  for (int size : {FONT_SMALL, FONT_NORMAL, FONT_TITLE}) {
    TTF_Font *font = TTF_OpenFont(FONT_PATH, size);
    if (font == nullptr) {
      setError(error, "Failed to load font '%s': %s", FONT_PATH,
               TTF_GetError());
      shutdown();
      return false;
    }
    m_fonts[size] = font;
  }
  return true;
}

void UI::shutdown() {
  for (const auto &entry : m_textCache) {
    if (entry.second.tex != 0) {
      glDeleteTextures(1, &entry.second.tex);
    }
  }
  m_textCache.clear();
  m_textDraws.clear();

  for (const auto &entry : m_fonts) {
    TTF_CloseFont(entry.second);
  }
  m_fonts.clear();
  if (TTF_WasInit()) {
    TTF_Quit();
  }

  if (m_vbo != 0) {
    glDeleteBuffers(1, &m_vbo);
    m_vbo = 0;
  }
}

TTF_Font *UI::fontFor(int size) {
  const auto it = m_fonts.find(size);
  return it == m_fonts.end() ? nullptr : it->second;
}

UI::TextGlyph UI::textGlyph(int fontSize, const char *text) {
  if (text == nullptr || *text == '\0') {
    return {};
  }

  std::string key = std::to_string(fontSize) + "|" + text;
  const auto cached = m_textCache.find(key);
  if (cached != m_textCache.end()) {
    return cached->second;
  }

  TTF_Font *font = fontFor(fontSize);
  if (font == nullptr) {
    return {};
  }

  SDL_Color white{255, 255, 255, 255};
  SDL_Surface *raw = TTF_RenderUTF8_Solid(font, text, white);
  if (raw == nullptr) {
    std::fprintf(stderr, "TTF_RenderUTF8_Solid failed: %s\n", TTF_GetError());
    return {};
  }

  SDL_Surface *surface =
      SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(raw);
  if (surface == nullptr) {
    std::fprintf(stderr, "SDL_ConvertSurfaceFormat failed: %s\n",
                 SDL_GetError());
    return {};
  }

  TextGlyph glyph;
  glyph.w = surface->w;
  glyph.h = surface->h;

  glGenTextures(1, &glyph.tex);
  glBindTexture(GL_TEXTURE_2D, glyph.tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, glyph.w, glyph.h, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, surface->pixels);

  SDL_FreeSurface(surface);

  m_textCache[key] = glyph;
  return glyph;
}

int UI::textWidth(int fontSize, const char *text) {
  return textGlyph(fontSize, text).w;
}

void UI::drawText(float x, float y, int fontSize, const char *text,
                  const glm::vec4 &color) {
  const TextGlyph glyph = textGlyph(fontSize, text);
  if (glyph.tex == 0) {
    return;
  }

  m_textDraws.push_back(TextDraw{});
  TextDraw &draw = m_textDraws.back();
  draw.tex = glyph.tex;
  draw.verts.reserve(6);
  pushQuad(draw.verts, x, y, static_cast<float>(glyph.w),
           static_cast<float>(glyph.h), color, 0.0f, 0.0f, 1.0f, 1.0f);
}

void UI::update(float deltaTime, SDL_Window *window, const Input &input) {
  int width = 0;
  int height = 0;
  SDL_GetWindowSize(window, &width, &height);

  m_pressedButton = -1;

  if (m_screen == Screen::Playing) {
    const int wheel = input.wheelDelta();
    if (wheel > 0) {
      m_selectedSlot = (m_selectedSlot + 1) % HOTBAR_SLOTS;
    } else if (wheel < 0) {
      m_selectedSlot = (m_selectedSlot + HOTBAR_SLOTS - 1) % HOTBAR_SLOTS;
    }
    for (int slot = 0; slot < HOTBAR_SLOTS; ++slot) {
      if (input.keyPressed(static_cast<SDL_Scancode>(SDL_SCANCODE_1 + slot))) {
        m_selectedSlot = slot;
      }
    }
    for (int i = 0; i < HOTBAR_SLOTS; ++i) {
      if (input.keyPressed(static_cast<SDL_Scancode>(SDL_SCANCODE_1 + i))) {
        m_selectedSlot = i;
      }
    }
    m_buttons.clear();
    m_hoveredButton = -1;
  } else {
    buildLayout(width, height);
    processMenuInput(input, width, height);
  }

  m_accumulator += deltaTime;
  ++m_frameCount;

  if (m_accumulator >= 0.5f) {
    float fps = static_cast<float>(m_frameCount) / m_accumulator;
    char title[128];
    std::snprintf(title, sizeof(title), "Minecraft Clone | FPS: %.1f", fps);
    SDL_SetWindowTitle(window, title);
    m_accumulator = 0.0f;
    m_frameCount = 0;
  }
}

void UI::buildLayout(int width, int height) {
  m_buttons.clear();
  m_hoveredButton = -1;

  constexpr float buttonW = 220.0f;
  constexpr float buttonH = 42.0f;
  constexpr float gap = 12.0f;
  const float cx = static_cast<float>(width) * 0.5f;
  const float startY = static_cast<float>(height) * 0.42f;

  switch (m_screen) {
  case Screen::Menu: {
    const char *labels[] = {"Singleplayer", "Multiplayer", "Settings",
                            "Quit to Desktop"};
    for (int i = 0; i < 4; ++i) {
      m_buttons.push_back({labels[i], cx - buttonW * 0.5f,
                           startY + static_cast<float>(i) * (buttonH + gap),
                           buttonW, buttonH, i});
    }
    break;
  }
  case Screen::Multiplayer: {
    const char *labels[] = {"Back"};
    for (int i = 0; i < 1; ++i) {
      m_buttons.push_back({labels[i], cx - buttonW * 0.5f,
                           startY + static_cast<float>(i) * (buttonH + gap),
                           buttonW, buttonH, i});
    }
    break;
  }
  case Screen::Settings: {
    const char *labels[] = {
        m_fullscreen ? "Fullscreen: ON" : "Fullscreen: OFF",
        "Back",
    };
    for (int i = 0; i < 2; ++i) {
      m_buttons.push_back({labels[i], cx - buttonW * 0.5f,
                           startY + static_cast<float>(i) * (buttonH + gap),
                           buttonW, buttonH, i});
    }
    break;
  }
  case Screen::Paused: {
    const char *labels[] = {"Resume", "Settings", "Quit to Title"};
    for (int i = 0; i < 3; ++i) {
      m_buttons.push_back({labels[i], cx - buttonW * 0.5f,
                           startY + static_cast<float>(i) * (buttonH + gap),
                           buttonW, buttonH, i});
    }
    break;
  }
  case Screen::Playing:
    break;
  }
}

void UI::processMenuInput(const Input &input, int width, int height) {
  (void)width;
  (void)height;

  const int mx = input.mouseX();
  const int my = input.mouseY();

  m_hoveredButton = -1;
  for (size_t i = 0; i < m_buttons.size(); ++i) {
    const Button &b = m_buttons[i];
    if (static_cast<float>(mx) >= b.x && static_cast<float>(mx) <= b.x + b.w &&
        static_cast<float>(my) >= b.y && static_cast<float>(my) <= b.y + b.h) {
      m_hoveredButton = static_cast<int>(i);
      break;
    }
  }

  if (m_hoveredButton >= 0 && input.leftClicked()) {
    m_pressedButton = m_buttons[static_cast<size_t>(m_hoveredButton)].id;
  }
}

void UI::render(int width, int height, const TextureAtlas &atlas) {
  m_plainVertices.clear();
  m_iconVertices.clear();
  m_textDraws.clear();

  buildLayout(width, height);

  const float fw = static_cast<float>(width);
  const float fh = static_cast<float>(height);

  if (m_screen == Screen::Playing) {
    // Crosshair: dark outline + white center bars.
    const float cx = fw * 0.5f;
    const float cy = fh * 0.5f;
    pushQuad(m_plainVertices, cx - 1.5f, cy - 7.0f, 3.0f, 14.0f,
             glm::vec4(0.0f, 0.0f, 0.0f, 0.7f), 0, 0, 1, 1);
    pushQuad(m_plainVertices, cx - 7.0f, cy - 1.5f, 14.0f, 3.0f,
             glm::vec4(0.0f, 0.0f, 0.0f, 0.7f), 0, 0, 1, 1);
    pushQuad(m_plainVertices, cx - 0.5f, cy - 5.0f, 1.0f, 10.0f,
             glm::vec4(1.0f, 1.0f, 1.0f, 0.9f), 0, 0, 1, 1);
    pushQuad(m_plainVertices, cx - 5.0f, cy - 0.5f, 10.0f, 1.0f,
             glm::vec4(1.0f, 1.0f, 1.0f, 0.9f), 0, 0, 1, 1);

    // Hotbar.
    constexpr float slotSize = 48.0f;
    constexpr float slotGap = 4.0f;
    const float barWidth =
        HOTBAR_SLOTS * slotSize + (HOTBAR_SLOTS - 1) * slotGap;
    const float startX = (fw - barWidth) * 0.5f;
    const float barY = fh - slotSize - 16.0f;

    static constexpr Tile barItems[HOTBAR_SLOTS] = {
        Tile::GrassTop, Tile::Dirt,   Tile::Stone,   Tile::Sand,  Tile::Gravel,
        Tile::WoodSide, Tile::Leaves, Tile::Bedrock, Tile::Stone,
    };

    for (int i = 0; i < HOTBAR_SLOTS; ++i) {
      const float x = startX + static_cast<float>(i) * (slotSize + slotGap);
      const bool selected = i == m_selectedSlot;

      pushQuad(m_plainVertices, x, barY, slotSize, slotSize,
               glm::vec4(0.0f, 0.0f, 0.0f, selected ? 0.45f : 0.35f), 0, 0, 1,
               1);

      const glm::vec4 border = selected ? glm::vec4(1.0f, 1.0f, 1.0f, 1.0f)
                                        : glm::vec4(0.35f, 0.35f, 0.35f, 0.5f);
      const float bw = selected ? 2.0f : 1.0f;
      pushQuad(m_plainVertices, x, barY, slotSize, bw, border, 0, 0, 1, 1);
      pushQuad(m_plainVertices, x, barY + slotSize - bw, slotSize, bw, border,
               0, 0, 1, 1);
      pushQuad(m_plainVertices, x, barY, bw, slotSize, border, 0, 0, 1, 1);
      pushQuad(m_plainVertices, x + slotSize - bw, barY, bw, slotSize, border,
               0, 0, 1, 1);

      // Item icon: inset textured quad using the block tile.
      float u0, v0, u1, v1;
      atlas.tileUV(static_cast<int>(barItems[i]), u0, v0, u1, v1);
      const float pad = 7.0f;
      pushQuad(m_iconVertices, x + pad, barY + pad, slotSize - 2.0f * pad,
               slotSize - 2.0f * pad, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), u0, v0,
               u1, v1);
    }
  } else {
    // Dim the world behind the menu/pause overlay.
    pushQuad(m_plainVertices, 0.0f, 0.0f, fw, fh, kDim, 0, 0, 1, 1);

    const char *title = nullptr;
    switch (m_screen) {
    case Screen::Menu:
      title = "Minecraft Clone";
      break;
    case Screen::Multiplayer:
      title = "Multiplayer";
      break;
    case Screen::Settings:
      title = "Settings";
      break;
    case Screen::Paused:
      title = "Paused";
      break;
    case Screen::Playing:
      break;
    }
    if (title != nullptr) {
      const float cx = fw * 0.5f;
      const float titleY = fh * 0.14f;
      const float tw = static_cast<float>(textWidth(FONT_TITLE, title));
      drawText(cx - tw * 0.5f + 2.0f, titleY + 2.0f, FONT_TITLE, title,
               kTextShadow);
      drawText(cx - tw * 0.5f, titleY, FONT_TITLE, title, kTextColor);
    }

    // Buttons.
    for (size_t i = 0; i < m_buttons.size(); ++i) {
      const Button &b = m_buttons[i];
      const bool hovered = static_cast<int>(i) == m_hoveredButton;
      const glm::vec4 &fill = hovered ? kButtonFillHover : kButtonFill;
      const glm::vec4 &border = hovered ? kButtonBorderHover : kButtonBorder;

      pushQuad(m_plainVertices, b.x, b.y, b.w, b.h, fill, 0, 0, 1, 1);
      constexpr float bw = 1.5f;
      pushQuad(m_plainVertices, b.x, b.y, b.w, bw, border, 0, 0, 1, 1);
      pushQuad(m_plainVertices, b.x, b.y + b.h - bw, b.w, bw, border, 0, 0, 1,
               1);
      pushQuad(m_plainVertices, b.x, b.y, bw, b.h, border, 0, 0, 1, 1);
      pushQuad(m_plainVertices, b.x + b.w - bw, b.y, bw, b.h, border, 0, 0, 1,
               1);

      const TextGlyph labelGlyph = textGlyph(FONT_NORMAL, b.label);
      const float lx = b.x + (b.w - static_cast<float>(labelGlyph.w)) * 0.5f;
      const float ly = b.y + (b.h - static_cast<float>(labelGlyph.h)) * 0.5f;
      const glm::vec4 &textColor = hovered ? kTextHoverColor : kTextColor;
      drawText(lx + 1.0f, ly + 1.0f, FONT_NORMAL, b.label, kTextShadow);
      drawText(lx, ly, FONT_NORMAL, b.label, textColor);
    }

    // Footer.
    const char *footer = "Not affiliated with Mojang Studios";
    const int footerW = textWidth(FONT_SMALL, footer);
    drawText((fw - static_cast<float>(footerW)) * 0.5f, fh - 36.0f, FONT_SMALL,
             footer, glm::vec4(1.0f, 1.0f, 1.0f, 0.6f));
  }

  if (m_vbo == 0) {
    glGenBuffers(1, &m_vbo);
  }

  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  drawVertices(m_plainVertices, atlas.id(), 0, width, height);
  drawVertices(m_iconVertices, atlas.id(), 1, width, height);
  for (const TextDraw &draw : m_textDraws) {
    drawVertices(draw.verts, draw.tex, 1, width, height);
  }

  glDisable(GL_BLEND);
  glEnable(GL_CULL_FACE);
  glEnable(GL_DEPTH_TEST);
}

void UI::drawVertices(const std::vector<Vertex> &vertices, unsigned int texture,
                      int useTexture, int width, int height) {
  if (vertices.empty()) {
    return;
  }

  m_shader.use();
  m_shader.setVec2("u_viewport", glm::vec2(static_cast<float>(width),
                                           static_cast<float>(height)));
  m_shader.setInt("u_useTexture", useTexture);
  m_shader.setInt("u_tex", 0);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture);

  glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
  glBufferData(GL_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
               vertices.data(), GL_STREAM_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        reinterpret_cast<const void *>(offsetof(Vertex, x)));
  // Shader uses the same locations as the world shader: position=0,
  // UV=2, and color=3. Feeding them into 1/2 left aColor at its black
  // default value, turning the menu's full-screen overlay opaque black.
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        reinterpret_cast<const void *>(offsetof(Vertex, u)));
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        reinterpret_cast<const void *>(offsetof(Vertex, r)));

  glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

  glDisableVertexAttribArray(0);
  glDisableVertexAttribArray(2);
  glDisableVertexAttribArray(3);
}
