#include <stdexcept>
#include <cstdint>
#include <format>
#include <vector>

#include <SDL3/SDL.h>

#include "core/pixelformats.hpp"
#include "gui/sdl3.hpp"

Sdl3Texture::Sdl3Texture(SDL_Renderer* renderer_ptr, const std::vector<Rgb8>& image, std::size_t image_width, std::size_t image_height) : renderer(renderer_ptr), width(image_width), height(image_height) {
    if (image.size() != image_width * image_height) {
        throw std::out_of_range(std::format(
            "Error: update_texture: image size ({}) and provided image dimensions (width: {}, height: {}) don't match.",
            image.size(),
            image_width, image_height
        ));
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, width, height);
    if (texture == nullptr) {
        throw std::runtime_error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError()));
    }

    if (!SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND)) {
        throw std::runtime_error(std::format("Error: SDL_SetTextureBlendMode: {}", SDL_GetError()));
    }

    if (!SDL_UpdateTexture(texture, nullptr, image.data(), image_width * sizeof(Rgb8))) {
        throw std::runtime_error(std::format("Error: SDL_UpdateTexture: {}", SDL_GetError()));
    }
}

Sdl3Texture::~Sdl3Texture() {
    SDL_DestroyTexture(texture);
    texture = nullptr;
}

SDL_Texture* Sdl3Texture::get_texture() const {
    return texture;
}

std::size_t Sdl3Texture::get_width() const {
    return width;
}

std::size_t Sdl3Texture::get_height() const {
    return height;
}

void Sdl3Texture::update_texture(const std::vector<Rgb8>& image, std::size_t image_width, std::size_t image_height) {
    if (image.size() != image_width * image_height) {
        throw std::out_of_range(std::format(
            "Error: update_texture: image size ({}) and provided image dimensions (width: {}, height: {}) don't match.",
            image.size(),
            image_width, image_height
        ));
    }

    if (width != image_width || height != image_height) {
        width = image_width;
        height = image_height;

        SDL_DestroyTexture(texture);
        texture = nullptr;
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, width, height);
        if (texture == nullptr) {
            throw std::runtime_error(std::format("Error: SDL_CreateTexture: {}", SDL_GetError()));
        }
        if (!SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND)) {
            throw std::runtime_error(std::format("Error: SDL_SetTextureBlendMode: {}", SDL_GetError()));
        }
    }

    if (!SDL_UpdateTexture(texture, nullptr, image.data(), width * sizeof(Rgb8))) {
        throw std::runtime_error(std::format("Error: SDL_UpdateTexture: {}", SDL_GetError()));
    }
}

void Sdl3Texture::set_alpha(std::uint8_t alpha) {
    if (!SDL_SetTextureAlphaMod(texture, alpha)) {
        throw std::runtime_error(std::format("Error: SDL_SetTextureAlphaMod: {}", SDL_GetError()));
    }
}

Sdl3Texture::Sdl3Texture(Sdl3Texture&& other) noexcept {
    renderer = other.renderer;
    texture = other.texture;
    width = other.width;
    height = other.height;
    dstrect = other.dstrect;

    other.renderer = nullptr;
    other.texture = nullptr;
    other.width = 0;
    other.height = 0;
    other.dstrect = {};
}

Sdl3Texture& Sdl3Texture::operator=(Sdl3Texture&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    SDL_DestroyTexture(texture);

    renderer = other.renderer;
    texture = other.texture;
    width = other.width;
    height = other.height;
    dstrect = other.dstrect;

    other.renderer = nullptr;
    other.texture = nullptr;
    other.width = 0;
    other.height = 0;
    other.dstrect = {};

    return *this;
}

Sdl3::Sdl3(const std::size_t& width, const std::size_t& height) {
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
}

Sdl3::~Sdl3() {
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void Sdl3::render_clear() {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

void Sdl3::render_texture(const Sdl3Texture& texture) {
    if (!SDL_RenderTexture(renderer, texture.get_texture(), nullptr, &texture.dstrect)) {
        throw std::runtime_error(std::format("Error: SDL_RenderTexture: {}", SDL_GetError()));
    }
}

void Sdl3::render_present() {
    if (!SDL_RenderPresent(renderer)) {
        throw std::runtime_error(std::format("Error: SDL_RenderPresent: {}", SDL_GetError()));
    }
}