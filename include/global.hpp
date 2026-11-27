#pragma once

#include <string>
#include <cstdint>

struct Error {
    std::string message;
    Error(std::string text) : message(text) {}
};

struct Pixel {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

constexpr std::size_t default_width = 800;
constexpr std::size_t default_height = 600;