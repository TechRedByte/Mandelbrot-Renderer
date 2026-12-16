#include <stdexcept>
#include <cstdint>
#include <format>
#include <vector>

#include <SDL3/SDL.h>

#include "core/pixelformats.hpp"
#include "gui/sdl3.hpp"

Sdl3::Sdl3(const std::size_t& width, const std::size_t& height) : texture_width(width), texture_height(height) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        throw std::runtime_error(std::format("Error: SDL_Init(): {}", SDL_GetError()));
    }

    window = SDL_CreateWindow("Mandelbrot Renderer", width, height, SDL_WINDOW_RESIZABLE);
    if (window == nullptr) {
        throw std::runtime_error(std::format("Error: SDL_CreateWindow: {}", SDL_GetError()));
    }

    renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr) {
        throw std::runtime_error(std::format("Error: SDL_CreateRenderer: {}", SDL_GetError()));
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, width, height);
    if (texture == nullptr) {
        throw std::runtime_error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError()));
    }
}

Sdl3::~Sdl3() {
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void Sdl3::update_texture(const std::vector<Rgb8>& image, std::size_t width, std::size_t height) {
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

void Sdl3::render_clear() {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

void Sdl3::render_texture(const SDL_FRect& dstrect) {
    if (!SDL_RenderTexture(renderer, texture, nullptr, &dstrect)) {
        throw std::runtime_error(std::format("Error: SDL_RenderTexture: {}", SDL_GetError()));
    }
}

void Sdl3::render_present() {
    if (!SDL_RenderPresent(renderer)) {
        throw std::runtime_error(std::format("Error: SDL_RenderPresent: {}", SDL_GetError()));
    }
}