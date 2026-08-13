#include "Input/Input.h"

#include <algorithm>
#include <cstring>

void Input::poll() {
  m_mouseDX = 0;
  m_mouseDY = 0;
  m_wheelDelta = 0;
  m_leftClicked = false;
  m_rightClicked = false;
  m_quit = false;

  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      m_quit = true;
    } else if (event.type == SDL_KEYDOWN) {
      m_keys[event.key.keysym.scancode] = true;
    } else if (event.type == SDL_KEYUP) {
      m_keys[event.key.keysym.scancode] = false;
    } else if (event.type == SDL_WINDOWEVENT &&
               event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
      // Alt-tab can send the key-up event to another application. Never let
      // the player retain a movement direction after losing focus.
      std::fill_n(m_keys, SDL_NUM_SCANCODES, false);
    } else if (event.type == SDL_MOUSEMOTION) {
      if (m_mouseCaptured) {
        m_mouseDX += event.motion.xrel;
        m_mouseDY += event.motion.yrel;
      } else {
        m_mouseX = event.motion.x;
        m_mouseY = event.motion.y;
      }
    } else if (event.type == SDL_MOUSEWHEEL) {
      m_wheelDelta += event.wheel.y;
    } else if (event.type == SDL_MOUSEBUTTONDOWN &&
               event.button.button == SDL_BUTTON_LEFT) {
      m_leftClicked = true;
      m_mouseX = event.button.x;
      m_mouseY = event.button.y;
    } else if (event.type == SDL_MOUSEBUTTONDOWN &&
               event.button.button == SDL_BUTTON_RIGHT) {
      m_rightClicked = true;
      m_mouseX = event.button.x;
      m_mouseY = event.button.y;
    }
  }

  if (m_mouseCaptured) {
    SDL_GetRelativeMouseState(nullptr, nullptr);
  }
}

void Input::setWindow(SDL_Window *window) { m_window = window; }

void Input::setMouseCaptured(bool captured) {
  if (m_mouseCaptured == captured) {
    return;
  }
  m_mouseCaptured = captured;
  SDL_SetRelativeMouseMode(captured ? SDL_TRUE : SDL_FALSE);
  SDL_ShowCursor(captured ? SDL_DISABLE : SDL_ENABLE);
}

void Input::clearMouseClicks() {
  m_leftClicked = false;
  m_rightClicked = false;
}

void Input::clearControls() {
  std::fill_n(m_keys, SDL_NUM_SCANCODES, false);
  std::fill_n(m_prevKeys, SDL_NUM_SCANCODES, false);
  clearMouseClicks();
  m_mouseDX = 0;
  m_mouseDY = 0;
}

void Input::endFrame() { std::memcpy(m_prevKeys, m_keys, sizeof(m_prevKeys)); }

bool Input::keyDown(SDL_Scancode scancode) const { return m_keys[scancode]; }

bool Input::keyPressed(SDL_Scancode scancode) const {
  return m_keys[scancode] && !m_prevKeys[scancode];
}

float Input::mouseDX() const { return static_cast<float>(m_mouseDX); }

float Input::mouseDY() const { return static_cast<float>(m_mouseDY); }

bool Input::mouseCaptured() const { return m_mouseCaptured; }

bool Input::quitRequested() const { return m_quit; }

int Input::wheelDelta() const { return m_wheelDelta; }
