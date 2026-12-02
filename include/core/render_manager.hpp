#pragma once

#include <condition_variable>
#include <optional>
#include <atomic>
#include <vector>
#include <thread>
#include <mutex>

#include "core/renderer.hpp"

class RenderManager {
    std::jthread thread;

    struct RenderJob {
        IterationSettings iteration_settings;
        ColorSettings color_settings;
        std::vector<IterationData> iteration_data;
        std::atomic<float> iterating_progress{0.0f};
        std::vector<Rgb8> image;

        RenderJob& operator=(RenderJob&& other ) {
            iteration_settings = std::move(other.iteration_settings);
            color_settings = std::move(other.color_settings);
            iteration_data = std::move(other.iteration_data);
            iterating_progress.store(other.iterating_progress.load());
            image = std::move(other.image);

            return *this;
        }
    };

    struct IterationCache {
        IterationSettings iteration_settings;
        std::vector<IterationData> iteration_data;
    };

    std::condition_variable_any start_processing;

    std::optional<RenderJob> requested_job;
    std::mutex requested_job_mutex;
    RenderJob current_job;
    std::optional<IterationCache> cached_job;

    std::atomic<bool> result_ready{false};

    void manager_main_thread(std::stop_token stop_token);

public:
    RenderManager();
    void submit_job(const IterationSettings& iteration_settings, const ColorSettings& color_settings);
    std::optional<std::vector<Rgb8>> request_result();
    double request_progress();
};