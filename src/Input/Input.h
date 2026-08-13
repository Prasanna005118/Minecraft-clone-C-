#pragma once

#include <SDL.h>

class Input {
public:
  void poll();
  void endFrame();

  bool keyDown(SDL_Scancode scancode) const;
  bool keyPressed(SDL_Scancode scancode) const;

  float mouseDX() const;
  float mouseDY() const;
  bool mouseCaptured() const;
  bool quitRequested() const;
  int wheelDelta() const;

  // Absolute cursor position (window coordinates). Only meaningful while the
  // mouse is not captured (menus, pause screen).
  int mouseX() const { return m_mouseX; }
  int mouseY() const { return m_mouseY; }

  // True on the frame the left button is pressed.
  bool leftClicked() const { return m_leftClicked; }
  bool rightClicked() const { return m_rightClicked; }

  void setWindow(SDL_Window *window);
  void setMouseCaptured(bool captured);
  void clearMouseClicks();
  void clearControls();

private:
  SDL_Window *m_window = nullptr;
  bool m_prevKeys[SDL_NUM_SCANCODES]{};
  bool m_keys[SDL_NUM_SCANCODES]{};
  bool m_mouseCaptured = false;
  int m_mouseDX = 0;
  int m_mouseDY = 0;
  int m_wheelDelta = 0;
  int m_mouseX = 0;
  int m_mouseY = 0;
  bool m_leftClicked = false;
  bool m_rightClicked = false;
  bool m_quit = false;
};
