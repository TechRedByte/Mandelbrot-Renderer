# pragma once

#include "core/render_manager.hpp"

#include "gui/sdl3.hpp"

class ImGuiInterface {
public:
    struct ImGuiCapture {
        bool want_capture_mouse;
        bool want_capture_keyboard;
    };

    ImGuiInterface(const Sdl3& sdl3);
    ~ImGuiInterface();
    ImGuiCapture process_event(const SDL_Event& event);
    void build_gui(RenderManager& render_manager);
    void render_gui(Sdl3& sdl3);
};