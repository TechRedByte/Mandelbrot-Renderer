#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>

#include <SDL3/SDL.h>

#include "core/pixelformats.hpp"

class Sdl3Texture {
    SDL_Renderer* renderer; // Pointer to the SDL3 renderer the texture belongs to
    SDL_Texture* texture = nullptr;
    std::size_t width;
    std::size_t height;
public:
    SDL_FRect dstrect;

    Sdl3Texture(SDL_Renderer* renderer, const std::vector<Rgb8>& image, std::size_t image_width, std::size_t image_height);
    ~Sdl3Texture();

    SDL_Texture* get_texture() const;
    std::size_t get_width() const;
    std::size_t get_height() const;

    void update_texture(const std::vector<Rgb8>& image, std::size_t image_width, std::size_t image_height);
    void set_alpha(std::uint8_t alpha);

    Sdl3Texture(const Sdl3Texture&) = delete;
    Sdl3Texture& operator=(const Sdl3Texture&) = delete;

    Sdl3Texture(Sdl3Texture&& other) noexcept;
    Sdl3Texture& operator=(Sdl3Texture&& other) noexcept;
};

class Sdl3 {
public:
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;

    Sdl3(const std::size_t& width, const std::size_t& height);
    ~Sdl3();
    void render_clear();
    void render_texture(const Sdl3Texture& texture);
    void render_present();

    Sdl3(const Sdl3&) = delete;
    Sdl3& operator=(const Sdl3&) = delete;
};