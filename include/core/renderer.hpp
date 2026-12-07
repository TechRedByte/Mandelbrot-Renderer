#pragma once

#include <vector>
#include <cstdint>
#include <cstddef>
#include <atomic>

struct Rgb8 {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

struct IterationSettings {
    std::size_t width;
    std::size_t height;
    double center_x;
    double center_y;
    double scale;
    unsigned int max_iterations;

    bool operator==(const IterationSettings& other) const {
        return width == other.width &&
            height == other.height &&
            center_x == other.center_x &&
            center_y == other.center_y &&
            scale == other.scale &&
            max_iterations == other.max_iterations;
    }
};

struct ColorSettings {
    unsigned int density;
    double rotation; // Must be between 0.0 and 1.0
    bool smooth;

    bool operator==(const ColorSettings& other) const {
        return density == other.density &&
            rotation == other.rotation &&
            smooth == other.smooth;
    }
};

struct IterationData {
    unsigned int escape_iteration_4;
    bool never_escaped_4;
    unsigned int escape_iteration_128;
    bool never_escaped_128;
    double magnitude_squared; // Magnitude squared when it exceded 128
};

std::vector<IterationData> calculate_iterations(const IterationSettings& iteration_settings, std::atomic<float>* progress = nullptr);
std::vector<Rgb8> colorize(const std::vector<IterationData>& iteration_data, const ColorSettings& color_settings);