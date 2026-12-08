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

constexpr std::size_t default_width = 800;
constexpr std::size_t default_height = 600;

bool running = true;

class Sdl3 {
    std::size_t texture_width = default_width;
    std::size_t texture_height = default_height;

    SDL_Texture *texture = nullptr;

public:
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;

    Sdl3() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            throw std::runtime_error(std::format("Error: SDL_Init(): {}", SDL_GetError()));
        }

        window = SDL_CreateWindow("Mandelbrot Renderer", default_width, default_height, SDL_WINDOW_RESIZABLE);
        if (window == nullptr) {
            throw std::runtime_error(std::format("Error: SDL_CreateWindow: {}", SDL_GetError()));
        }

        renderer = SDL_CreateRenderer(window, nullptr);
        if (renderer == nullptr) {
            throw std::runtime_error(std::format("Error: SDL_CreateRenderer: {}", SDL_GetError()));
        }

        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, default_width, default_height);
        if (texture == nullptr) {
            throw std::runtime_error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError()));
        }
    }

    ~Sdl3() {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    void update_texture(const std::vector<Rgb8>& image, unsigned int width, unsigned int default_height) {
        if (image.size() != width * default_height) {
            throw std::out_of_range(std::format(
                "Error: update_texture: image size ({}) and provided image dimensions (width: {}, default_height: {}) don't match.",
                image.size(),
                width, default_height
            ));
        }

        if (width != texture_width || default_height != texture_height) {
            SDL_DestroyTexture(texture);
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, width, default_height);
            if (texture == nullptr) {
                throw std::runtime_error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError()));
            }

            texture_width = width;
            texture_height = default_height;
        }

        if (!SDL_UpdateTexture(texture, nullptr, image.data(), texture_width * sizeof(Rgb8))) {
            throw std::runtime_error(std::format("Error: SDL_UpdateTexture: {}", SDL_GetError()));
        };
    }

    void render_texture() {
        if (!SDL_RenderTexture(renderer, texture, nullptr, nullptr)) {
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

class InputHandler {
public:
    void process_event(const SDL_Event& event, bool capture_mouse, bool capture_keyboard) {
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

    // Create blank image
    std::size_t image_width = default_width;
    std::size_t image_height = default_height;
    std::vector<Rgb8> image(image_width * image_height, {0, 0, 0});
    sdl3.update_texture(image, image_width, image_height);

    // Initial image settings
    IterationSettings iteration_settings;
    iteration_settings.width = default_width;
    iteration_settings.height = default_height;
    iteration_settings.center_x = -0.75;
    iteration_settings.center_y = 0.0;
    iteration_settings.max_iterations = 1000;
    iteration_settings.scale = 0.004;

    ColorSettings color_settings;
    color_settings.density = 100;
    color_settings.rotation = 0.0f;
    color_settings.smooth = true;

    render_manager.priority_submit_task(iteration_settings, color_settings);

    // Main application loop
    while (running) {
        // Handle events
        bool rerender_requested = false;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event); // Handle ImGui events

            const ImGuiIO& io = ImGui::GetIO();

            input_handler.process_event(event, io.WantCaptureMouse, io.WantCaptureKeyboard);

            if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                iteration_settings.width = event.window.data1;
                iteration_settings.height = event.window.data2;
                rerender_requested = true;
            }
    
            // Quit requested
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(sdl3.window)) {
                running = false;
            }
        }

        // Request a new render if needed
        if (rerender_requested) {
            render_manager.priority_submit_task(iteration_settings, color_settings);
        }

        // Retrieve render result and update texture
        std::optional<RenderManager::Result> result = render_manager.priority_return_result();
        if (result.has_value()) {
            if (result->iteration_settings == iteration_settings && result->color_settings == color_settings) {
                image = std::move(result->image);
                image_width = result->iteration_settings.width;
                image_height = result->iteration_settings.height;
                sdl3.update_texture(image, image_width, image_height);
            }
        }

        // Build gui
        imgui.build_gui(render_manager);

        // Render image then gui
        sdl3.render_texture();
        imgui.render_gui(sdl3);

        // Present frame
        sdl3.render_present();
    }
    return 0;
}