#pragma once

#include <optional>

#include "gui/sdl3.hpp"

struct ImGuiInput {
    double x;
    double y;
    double scale;
    std::optional<unsigned int> pixel_iteration;

    std::optional<float> rendering_progress;
    float last_render_time = -1.0f;
};

class ImGuiInterface {
    ImGuiInput& input;
public:
    struct ImGuiCapture {
        bool want_capture_mouse;
        bool want_capture_keyboard;
    };

    ImGuiInterface(const Sdl3& sdl3, ImGuiInput& input);
    ~ImGuiInterface();
    ImGuiCapture process_event(const SDL_Event& event);
    void build_gui();
    void render_gui(Sdl3& sdl3);
};