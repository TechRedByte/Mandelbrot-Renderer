#include <stdexcept>
#include <optional>
#include <cstdint>
#include <format>
#include <vector>

#include <SDL3/SDL.h>

#include "gui/gui.hpp"

#include "gui/sdl3.hpp"
#include "gui/imgui.hpp"
#include "core/render_manager.hpp"

constexpr std::size_t DEFAULT_WIDTH = 800;
constexpr std::size_t DEFAULT_HEIGHT = 600;

bool running = true;

class ImageHandler {
    ImGuiInput& imgui_input;

    IterationSettings image_iteration_settings{
        DEFAULT_WIDTH,
        DEFAULT_HEIGHT,
        -0.75,
        0.0,
        0.004,
        1000
    };
    ColorSettings image_color_settings{
        100,
        0.0f,
        true
    };
    Sdl3Texture texture;
    std::vector<IterationData> iteration_data;

    IterationSettings current_iteration_settings{
        DEFAULT_WIDTH,
        DEFAULT_HEIGHT,
        -0.75,
        0.0,
        0.004,
        1000
    };
    ColorSettings current_color_settings{
        100,
        0.0f,
        true
    };

    bool render_needed = false;
public:
    ImageHandler(Sdl3& sdl3, RenderManager& render_manager, ImGuiInput& input_ref) :
    texture(sdl3.renderer, std::vector<Rgb8>((DEFAULT_WIDTH * DEFAULT_HEIGHT), {0, 0, 0}), DEFAULT_WIDTH, DEFAULT_HEIGHT),
    iteration_data((DEFAULT_WIDTH * DEFAULT_HEIGHT), {0, true, 0, true, 0.0}),
    imgui_input(input_ref) {
        render_manager.priority_submit_task(current_iteration_settings, current_color_settings);
    }

    void update_size(std::size_t width, std::size_t height) {
        if (width != current_iteration_settings.width || height != current_iteration_settings.height) {
            current_iteration_settings.width = width;
            current_iteration_settings.height = height;
            render_needed = true;
        }
    }

    void update_position(float x_offset, float y_offset) {
        if (x_offset || y_offset) {
            current_iteration_settings.center_x -= x_offset * current_iteration_settings.scale;
            current_iteration_settings.center_y -= y_offset * current_iteration_settings.scale;
            render_needed = true;
        }
    }

    void update_size(float scale_multiplier, float mouse_x, float mouse_y) {
        if (scale_multiplier) {
            current_iteration_settings.center_x += (mouse_x - current_iteration_settings.width / 2.0f) * current_iteration_settings.scale * (1.0f - scale_multiplier);
            current_iteration_settings.center_y += (mouse_y - current_iteration_settings.height / 2.0f) * current_iteration_settings.scale * (1.0f - scale_multiplier);
            current_iteration_settings.scale *= scale_multiplier;
            render_needed = true;
        }
    }

    void render_image(Sdl3& sdl3, RenderManager& render_manager) {
        if (render_needed) {
            render_manager.priority_submit_task(current_iteration_settings, current_color_settings);
            render_needed = false;
        }

        std::optional<RenderManager::Result> result = render_manager.priority_return_result();
        if (result.has_value()) {
            if (result->iteration_settings == current_iteration_settings && result->color_settings == current_color_settings) {
                texture.update_texture(std::move(result->image), result->iteration_settings.width, result->iteration_settings.height);
                iteration_data = std::move(result->iteration_data);
                image_iteration_settings = result->iteration_settings;
                image_color_settings = result->color_settings;
                imgui_input.last_render_time = result->render_time;
            }
        }

        float zoom = image_iteration_settings.scale / current_iteration_settings.scale;
        float rect_width = image_iteration_settings.width * zoom;
        float rect_height = image_iteration_settings.height * zoom;
        float x_offset = (current_iteration_settings.center_x - image_iteration_settings.center_x) / image_iteration_settings.scale;
        float y_offset = (current_iteration_settings.center_y - image_iteration_settings.center_y) / image_iteration_settings.scale;
        float rect_x = (rect_width - current_iteration_settings.width) / -2.0f - x_offset * zoom;
        float rect_y = (rect_height - current_iteration_settings.height) / -2.0f - y_offset * zoom;

        texture.dstrect = {
            rect_x,
            rect_y,
            rect_width,
            rect_height
        };

        // Update ImGui
        imgui_input.x = current_iteration_settings.center_x;
        imgui_input.y = current_iteration_settings.center_y;
        imgui_input.scale = current_iteration_settings.scale;
        std::optional<float> progress = render_manager.priority_return_render_progress();
        if (progress) {
            imgui_input.rendering_progress.emplace(*progress);
        } else {
            imgui_input.rendering_progress.reset();
        }

        float coord_x;
        float coord_y;
        SDL_GetMouseState(&coord_x, &coord_y);
        coord_x = (coord_x - rect_x) / zoom;
        coord_y = (coord_y - rect_y) / zoom;
        if ((coord_x > 0 && coord_x < image_iteration_settings.width) && (coord_y > 0 && coord_y < image_iteration_settings.height)) {
            IterationData& iteration_data_entry = iteration_data[static_cast<std::size_t>(coord_y) * image_iteration_settings.width + static_cast<std::size_t>(coord_x)];
            if (iteration_data_entry.never_escaped_4) {
                imgui_input.pixel_iteration.reset();
            } else {
                imgui_input.pixel_iteration.emplace(iteration_data_entry.escape_iteration_4);
            }
        } else {
            imgui_input.pixel_iteration.reset();
        }

        sdl3.render_texture(texture);
    }
};

class InputHandler {
    bool dragging = false;
public:
    void process_event(const SDL_Event& event, bool capture_mouse, bool capture_keyboard, ImageHandler& image_handler) {
        switch (event.type) {
            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                if (capture_mouse) return;
                dragging = true;
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                dragging = false;
                break;
            }
            case SDL_EVENT_MOUSE_MOTION: {
                if (!dragging) return;
                image_handler.update_position(event.motion.xrel, event.motion.yrel);
                break;
            }
            case SDL_EVENT_MOUSE_WHEEL: {
                if (capture_mouse) return;
                if (event.wheel.y > 0) {
                    image_handler.update_size(0.8f, event.wheel.mouse_x, event.wheel.mouse_y);
                } else if (event.wheel.y < 0) {
                    image_handler.update_size(1.25f, event.wheel.mouse_x, event.wheel.mouse_y);
                }
                break;
            }
            case SDL_EVENT_KEY_DOWN: {
                if (capture_keyboard) return;
                break;
            }
            case SDL_EVENT_KEY_UP: {
                if (capture_keyboard) return;
                break;
            }
        }
    }
};

int gui_main() {
    ImGuiInput imgui_input;
    Sdl3 sdl3(DEFAULT_WIDTH, DEFAULT_HEIGHT);
    ImGuiInterface imgui(sdl3, imgui_input);
    RenderManager render_manager;
    InputHandler input_handler;
    ImageHandler image_handler(sdl3, render_manager, imgui_input);

    // Main application loop
    while (running) {
        // Handle events
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGuiInterface::ImGuiCapture imgui_capture = imgui.process_event(event);

            input_handler.process_event(event, imgui_capture.want_capture_mouse, imgui_capture.want_capture_keyboard, image_handler);

            if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                image_handler.update_size(event.window.data1, event.window.data2);
            }
    
            // Quit requested
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(sdl3.window)) {
                running = false;
            }
        }

        imgui.build_gui();

        sdl3.render_clear();

        image_handler.render_image(sdl3, render_manager);
        imgui.render_gui(sdl3);

        sdl3.render_present();
    }
    return 0;
}