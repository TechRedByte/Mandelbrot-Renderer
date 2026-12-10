#include <stdexcept>
#include <optional>
#include <cstdint>
#include <format>
#include <vector>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include <SDL3/SDL.h>

#include "gui/gui.hpp"

#include "core/render_manager.hpp"

constexpr std::size_t DEFAULT_WIDTH = 800;
constexpr std::size_t DEFAULT_HEIGHT = 600;

bool running = true;

class Sdl3 {
    std::size_t texture_width = DEFAULT_WIDTH;
    std::size_t texture_height = DEFAULT_HEIGHT;

    SDL_Texture *texture = nullptr;

public:
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;

    Sdl3() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            throw std::runtime_error(std::format("Error: SDL_Init(): {}", SDL_GetError()));
        }

        window = SDL_CreateWindow("Mandelbrot Renderer", DEFAULT_WIDTH, DEFAULT_HEIGHT, SDL_WINDOW_RESIZABLE);
        if (window == nullptr) {
            throw std::runtime_error(std::format("Error: SDL_CreateWindow: {}", SDL_GetError()));
        }

        renderer = SDL_CreateRenderer(window, nullptr);
        if (renderer == nullptr) {
            throw std::runtime_error(std::format("Error: SDL_CreateRenderer: {}", SDL_GetError()));
        }

        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, DEFAULT_WIDTH, DEFAULT_HEIGHT);
        if (texture == nullptr) {
            throw std::runtime_error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError()));
        }
    }

    ~Sdl3() {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    void update_texture(const std::vector<Rgb8>& image, std::size_t width, std::size_t height) {
        if (image.size() != width * height) {
            throw std::out_of_range(std::format(
                "Error: update_texture: image size ({}) and provided image dimensions (width: {}, height: {}) don't match.",
                image.size(),
                width, height
            ));
        }

        if (width != texture_width || height != texture_height) {
            SDL_DestroyTexture(texture);
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, width, height);
            if (texture == nullptr) {
                throw std::runtime_error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError()));
            }

            texture_width = width;
            texture_height = height;
        }

        if (!SDL_UpdateTexture(texture, nullptr, image.data(), texture_width * sizeof(Rgb8))) {
            throw std::runtime_error(std::format("Error: SDL_UpdateTexture: {}", SDL_GetError()));
        };
    }

    void render_texture(const SDL_FRect& dstrect) {
        if (!SDL_RenderTexture(renderer, texture, nullptr, &dstrect)) {
            throw std::runtime_error(std::format("Error: SDL_RenderTexture: {}", SDL_GetError()));
        }
    }

    void render_present() {
        if (!SDL_RenderPresent(renderer)) {
            throw std::runtime_error(std::format("Error: SDL_RenderPresent: {}", SDL_GetError()));
        }
    }
};

class ImGuiInterface {
public:
    ImGuiInterface(const Sdl3& sdl3) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        if (!ImGui_ImplSDL3_InitForSDLRenderer(sdl3.window, sdl3.renderer)) {
            throw std::runtime_error(std::format("Error: ImGui_ImplSDL3_InitForSDLRenderer"));
        }

        if (!ImGui_ImplSDLRenderer3_Init(sdl3.renderer)) {
            throw std::runtime_error(std::format("Error: ImGui_ImplSDLRenderer3_Init"));
        }
    }

    ~ImGuiInterface() {
        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }

    void build_gui(RenderManager& render_manager) {
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Cool window");
        ImGui::Text("Text of cool window");
        if (const std::optional<float> progress = render_manager.return_render_progress()) {
            ImGui::Text("Progress: %.1f%%", *progress * 100.0f);
        } else {
            ImGui::Text("Progress: unavailable");
        }
        ImGui::End();

        ImGui::Render();
    }

    void render_gui(Sdl3& sdl3) {
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), sdl3.renderer);
    }
};

class ImageHandler {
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
    std::vector<Rgb8> image;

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
    bool render_needed;
public:
    ImageHandler(RenderManager& render_manager) : image(DEFAULT_WIDTH * DEFAULT_HEIGHT, {0, 0, 0}) {
        render_manager.priority_submit_task(current_iteration_settings, current_color_settings);
    }

    void update_size(std::size_t width, std::size_t height) {
        if (width != current_iteration_settings.width || height != current_iteration_settings.height) {
            current_iteration_settings.width = width;
            current_iteration_settings.height = height;
            render_needed = true;
        }
    }

    void update_position(int x_offset, int y_offset) {
        if (x_offset || y_offset) {
            current_iteration_settings.center_x += x_offset;
            current_iteration_settings.center_y += y_offset;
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
                image = std::move(result->image);
                image_iteration_settings = result->iteration_settings;
                image_color_settings = result->color_settings;
                sdl3.update_texture(image, image_iteration_settings.width, image_iteration_settings.height);
            }
        }

        float zoom = image_iteration_settings.scale / current_iteration_settings.scale;
        float rect_width = image_iteration_settings.width * zoom;
        float rect_height = image_iteration_settings.height * zoom;
        float x_offset = (current_iteration_settings.center_x - image_iteration_settings.center_x) / image_iteration_settings.scale;
        float y_offset = (current_iteration_settings.center_y - image_iteration_settings.center_y) / image_iteration_settings.scale;
        float rect_x = (rect_width - current_iteration_settings.width) / -2.0f - x_offset * zoom;
        float rect_y = (rect_height - current_iteration_settings.height) / -2.0f - y_offset * zoom;

        SDL_FRect dstrect{
            rect_x,
            rect_y,
            rect_width,
            rect_height
        };

        sdl3.render_texture(dstrect);
    }
};

class InputHandler {
public:
    void process_event(const SDL_Event& event, bool capture_mouse, bool capture_keyboard, ImageHandler& image_handler) {
        switch (event.type) {
            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                if (capture_mouse) return;
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                if (capture_mouse) return;
                break;
            }
            case SDL_EVENT_MOUSE_MOTION: {
                if (capture_mouse) return;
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
    Sdl3 sdl3;
    ImGuiInterface imgui(sdl3);
    RenderManager render_manager;
    InputHandler input_handler;
    ImageHandler image_handler(render_manager);

    // Main application loop
    while (running) {
        // Handle events
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event); // Handle ImGui events

            const ImGuiIO& io = ImGui::GetIO();

            input_handler.process_event(event, io.WantCaptureMouse, io.WantCaptureKeyboard, image_handler);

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

        // Build gui
        imgui.build_gui(render_manager);

        // Render image then gui
        image_handler.render_image(sdl3, render_manager);
        imgui.render_gui(sdl3);

        // Present frame
        sdl3.render_present();
    }
    return 0;
}