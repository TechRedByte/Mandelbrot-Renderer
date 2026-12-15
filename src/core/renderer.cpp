#include <cmath>
#include <atomic>
#include <vector>
#include <numbers>
#include <cstddef>

#include "core/renderer.hpp"

#include "core/pixelformats.hpp"

const std::vector<Rgb8> GRAY_SCALE {
    {0, 0, 0},
    {255, 255, 255}
};

std::vector<IterationData> calculate_iterations(const IterationSettings& iteration_settings, std::atomic<float>* progress) {
    std::atomic<float> dummy_progress;
    std::atomic<float>& actual_progress = progress ? *progress : dummy_progress;
    actual_progress.store(0.0f, std::memory_order_relaxed);

    std::vector<IterationData> iteration_data(iteration_settings.width * iteration_settings.height);

    for (std::size_t yi = 0; yi < iteration_settings.height; yi++) {
        actual_progress.store((static_cast<float>(yi + 1) / iteration_settings.height), std::memory_order_relaxed);
        for (std::size_t xi = 0; xi < iteration_settings.width; xi++) {
            IterationData& current_pixel = iteration_data[yi * iteration_settings.width + xi];

            double cx = iteration_settings.center_x + (xi - iteration_settings.width / 2.0) * iteration_settings.scale;
            double cy = iteration_settings.center_y + (yi - iteration_settings.height / 2.0) * iteration_settings.scale;

            double zx = 0.0;
            double zy = 0.0;
            unsigned int iteration;
            current_pixel.escape_iteration_4 = iteration_settings.max_iterations;
            current_pixel.never_escaped_4 = true;
            current_pixel.escape_iteration_128 = iteration_settings.max_iterations;
            current_pixel.never_escaped_128 = true;
            for (iteration = 1; iteration < iteration_settings.max_iterations; iteration++) {
                double zx_new = zx * zx - zy * zy + cx;
                double zy_new = 2.0 * zx * zy + cy;

                zx = zx_new;
                zy = zy_new;

                double magnitude_squared = zx * zx + zy * zy;

                if (magnitude_squared > 4.0 && current_pixel.never_escaped_4) {
                    current_pixel.escape_iteration_4 = iteration;
                    current_pixel.never_escaped_4 = false;
                }

                if (magnitude_squared > 128.0 && current_pixel.never_escaped_128) {
                    current_pixel.escape_iteration_128 = iteration;
                    current_pixel.magnitude_squared = magnitude_squared;
                    current_pixel.never_escaped_128 = false;
                    break;
                }
            }
        }
    }
    return iteration_data;
}

std::vector<Rgb8> colorize(const std::vector<IterationData>& iteration_data, const ColorSettings& color_settings) {
    std::vector<Rgb8> image(iteration_data.size());
    if (color_settings.smooth) {
        for (std::size_t i = 0; i < iteration_data.size(); i++) {
            if (!iteration_data[i].never_escaped_128) {
                double smooth_iteration = std::max(0.0, iteration_data[i].escape_iteration_128 + 1.0 - std::log2(std::log2(iteration_data[i].magnitude_squared) / 2.0));
                double palette_position = std::fmod(smooth_iteration, color_settings.density) * GRAY_SCALE.size() / color_settings.density;
                palette_position += GRAY_SCALE.size() * color_settings.rotation;
                palette_position = std::fmod(palette_position, GRAY_SCALE.size());
                double integer_part;
                double fractional_part = std::modf(palette_position, &integer_part);
                unsigned int palette_index = static_cast<unsigned int>(integer_part);

                const uint8_t& red1 = GRAY_SCALE[palette_index].r;
                const uint8_t& red2 = GRAY_SCALE[(palette_index + 1) % GRAY_SCALE.size()].r;
                image[i].r = red1 + (red2 - red1) * fractional_part;

                const uint8_t& green1 = GRAY_SCALE[palette_index].g;
                const uint8_t& green2 = GRAY_SCALE[(palette_index + 1) % GRAY_SCALE.size()].g;
                image[i].g = green1 + (green2 - green1) * fractional_part;

                const uint8_t& blue1 = GRAY_SCALE[palette_index].b;
                const uint8_t& blue2 = GRAY_SCALE[(palette_index + 1) % GRAY_SCALE.size()].b;
                image[i].b = blue1 + (blue2 - blue1) * fractional_part;
            } else {
                image[i].r = 0;
                image[i].g = 0;
                image[i].b = 0;
            }
        }
    } else {
        for (std::size_t i = 0; i < iteration_data.size(); i++) {
            if (!iteration_data[i].never_escaped_4) {
                double palette_position = static_cast<double>(std::fmod(iteration_data[i].escape_iteration_4, color_settings.density)) * GRAY_SCALE.size() / color_settings.density;
                palette_position += GRAY_SCALE.size() * color_settings.rotation;
                palette_position = std::fmod(palette_position, GRAY_SCALE.size());
                double integer_part;
                double fractional_part = std::modf(palette_position, &integer_part);
                unsigned int palette_index = static_cast<unsigned int>(integer_part);

                const uint8_t& red1 = GRAY_SCALE[palette_index].r;
                const uint8_t& red2 = GRAY_SCALE[(palette_index + 1) % GRAY_SCALE.size()].r;
                image[i].r = red1 + (red2 - red1) * fractional_part;

                const uint8_t& green1 = GRAY_SCALE[palette_index].g;
                const uint8_t& green2 = GRAY_SCALE[(palette_index + 1) % GRAY_SCALE.size()].g;
                image[i].g = green1 + (green2 - green1) * fractional_part;

                const uint8_t& blue1 = GRAY_SCALE[palette_index].b;
                const uint8_t& blue2 = GRAY_SCALE[(palette_index + 1) % GRAY_SCALE.size()].b;
                image[i].b = blue1 + (blue2 - blue1) * fractional_part;
            } else {
                image[i].r = 0;
                image[i].g = 0;
                image[i].b = 0;
            }
        }
    }
    return image;
}