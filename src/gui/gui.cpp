#include <expected>
#include <cstdint>
#include <format>
#include <vector>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include <SDL3/SDL.h>

#include "gui/gui.hpp"
#include "core/renderer.hpp"

#include "error.hpp"
#include "logger.hpp"
#include "core/renderer.hpp"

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

    std::expected<void, Error> init() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            return std::unexpected(Error(std::format("Error: SDL_Init(): {}", SDL_GetError())));
        }

        window = SDL_CreateWindow("Mandelbrot Renderer", default_width, default_height, SDL_WINDOW_RESIZABLE);
        if (window == nullptr) {
            return std::unexpected(Error(std::format("Error: SDL_CreateWindow: {}", SDL_GetError())));
        }

        renderer = SDL_CreateRenderer(window, nullptr);
        if (renderer == nullptr) {
            return std::unexpected(Error(std::format("Error: SDL_CreateRenderer: {}", SDL_GetError())));
        }

        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, default_width, default_height);
        if (texture == nullptr) {
            return std::unexpected(Error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError())));
        }

        return {};
    }

    std::expected<void, Error> update_texture(const std::vector<Rgb8>& image, unsigned int width, unsigned int height) {
        if (image.size() != width * height) {
            return std::unexpected(Error(std::format(
                "Error: update_texture: image size ({}) and provided image dimensions (width: {}, height: {}) don't match.",
                image.size(),
                width, height
            )));
        }

        if (width != texture_width || height != texture_height) {
            SDL_DestroyTexture(texture);
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, width, height);
            if (texture == nullptr) {
                return std::unexpected(Error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError())));
            }

            texture_width = width;
            texture_height = height;
        }

        if (!SDL_UpdateTexture(texture, nullptr, image.data(), texture_width * sizeof(Rgb8))) {
            return std::unexpected(Error(std::format("Error: SDL_UpdateTexture: {}", SDL_GetError())));
        };
        
        return {};
    }

    std::expected<void, Error> render_texture() {
        if (!SDL_RenderTexture(renderer, texture, nullptr, nullptr)) {
            return std::unexpected(Error(std::format("Error: SDL_RenderTexture: {}", SDL_GetError())));
        }
        return {};
    }

    std::expected<void, Error> render_present() {
        if (!SDL_RenderPresent(renderer)) {
            return std::unexpected(Error(std::format("Error: SDL_RenderPresent: {}", SDL_GetError())));
        }
        return {};
    }

    ~Sdl3() {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }
};

class ImGuiInterface {
public:
    std::expected<void, Error> init(const Sdl3& sdl3) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        if (!ImGui_ImplSDL3_InitForSDLRenderer(sdl3.window, sdl3.renderer)) {
            return std::unexpected(Error(std::format("Error: ImGui_ImplSDL3_InitForSDLRenderer")));
        }

        if (!ImGui_ImplSDLRenderer3_Init(sdl3.renderer)) {
            return std::unexpected(Error(std::format("Error: ImGui_ImplSDLRenderer3_Init")));
        }

        return {};
    }

    void build_gui() {
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Cool window");
        ImGui::Text("Text of cool window");
        ImGui::End();

        ImGui::Render();
    }

    void render_gui(Sdl3& sdl3) {
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), sdl3.renderer);
    }

    ~ImGuiInterface() {
        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }
};

void process_events(Sdl3& sdl3) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);

        // Quit requested
        if (event.type == SDL_EVENT_QUIT)
            running = false;
        if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(sdl3.window))
            running = false;
    }
}

int gui_main() {
    // Init SDL3
    Sdl3 sdl3;
    if (auto result = sdl3.init(); !result) {
        log(result.error().message);
        return 1;
    }

    // Init Dear ImGui
    ImGuiInterface imgui;
    if (auto result = imgui.init(sdl3); !result) {
        log(result.error().message);
        return 1;
    }

    // Create initial image
    IterationSettings iteration_settings;
    iteration_settings.width = default_width;
    iteration_settings.height = default_height;
    iteration_settings.center_x = -0.75;
    iteration_settings.center_y = 0.0;
    iteration_settings.max_iterations = 1000;
    iteration_settings.scale = 0.004;

    std::vector<IterationData> iteration_data = calculate_iterations(iteration_settings);

    ColorSettings color_settings;
    color_settings.density = 10;
    color_settings.rotation = 0.0;
    color_settings.smooth = false;

    std::vector<Rgb8> image = colorize(iteration_data, color_settings);

    if (auto result = sdl3.update_texture(image, 800, 600); !result) {
        log(result.error().message);
        return 1;
    }

    // Main application loop
    while (running) {
        process_events(sdl3);

        imgui.build_gui();

        // Render image then gui
        if (auto result = sdl3.render_texture(); !result) {
            log(result.error().message);
            return 1;
        }
        imgui.render_gui(sdl3);

        if (auto result = sdl3.render_present(); !result) {
            log(result.error().message);
            return 1;
        }
    }

    return 0;
}