#pragma once

#include <condition_variable>
#include <optional>
#include <atomic>
#include <vector>
#include <thread>
#include <deque>
#include <mutex>

#include "core/pixelformats.hpp"
#include "core/renderer.hpp"

class RenderManager {
public:
    struct Result {
        IterationSettings iteration_settings;
        ColorSettings color_settings;
        std::vector<Rgb8> image;
    };

private:
    struct RenderTask {
        IterationSettings iteration_settings;
        ColorSettings color_settings;
    };

    struct IterationCache {
        bool valid = false;
        IterationSettings iteration_settings;
        std::vector<IterationData> iteration_data;
    };

    std::condition_variable_any start_processing;

    std::mutex task_mutex;

    std::optional<RenderTask> priority_task;
    std::optional<Result> priority_result;
    std::mutex priority_result_mutex;
    IterationCache priority_cache;
    std::atomic<float> priority_render_progress{0.0f};
    std::atomic<bool> priority_rendering{false};
    float priority_last_render_time = -1.0f;

    std::deque<RenderTask> queue_tasks;
    std::deque<Result> queue_results;
    std::mutex queue_result_mutex;
    IterationCache queue_cache;
    std::atomic<float> queue_render_progress{0.0f};
    std::atomic<bool> queue_rendering{false};

    void manager_main_thread(std::stop_token stop_token);

    std::jthread thread;
public:
    RenderManager();

    void priority_submit_task(const IterationSettings& iteration_settings, const ColorSettings& color_settings);
    std::optional<Result> priority_return_result();
    std::optional<float> priority_return_render_progress();
    float priority_return_last_render_time();
    
    void queue_submit_task(const IterationSettings& iteration_settings, const ColorSettings& color_settings);
    bool queue_result_available();
    std::optional<Result> queue_return_result();
    std::optional<float> queue_return_render_progress();
};