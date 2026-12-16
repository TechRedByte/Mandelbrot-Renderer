#pragma once

#include "core/pixelformats.hpp"

class Sdl3 {
    std::size_t texture_width;
    std::size_t texture_height;

    SDL_Texture *texture = nullptr;

public:
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;

    Sdl3(const std::size_t& width, const std::size_t& height);
    ~Sdl3();
    void update_texture(const std::vector<Rgb8>& image, std::size_t width, std::size_t height);
    void render_clear();
    void render_texture(const SDL_FRect& dstrect);
    void render_present();
};