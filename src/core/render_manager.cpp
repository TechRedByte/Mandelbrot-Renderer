#include <condition_variable>
#include <optional>
#include <atomic>
#include <thread>
#include <vector>

#include "core/render_manager.hpp"

#include "core/pixelformats.hpp"
#include "core/renderer.hpp"

RenderManager::RenderManager() : thread([this](std::stop_token stop_token) {manager_main_thread(stop_token);}) {}

void RenderManager::manager_main_thread(std::stop_token stop_token) {
    while (!stop_token.stop_requested()) {
        RenderTask current_task;
        std::vector<IterationData> iteration_data;
        bool priority;
        {
            std::unique_lock<std::mutex> lock(task_mutex);

            bool has_task = start_processing.wait(lock, stop_token, [this] {
                return priority_task.has_value() || !queue_tasks.empty();
            });

            if (!has_task) {
                break;
            }

            if (priority_task.has_value()) {
                current_task = std::move(*priority_task);
                priority_task.reset();
                priority = true;
            } else {
                current_task = std::move(queue_tasks.front());
                queue_tasks.pop_front();
                priority = false;
            }
        }
        auto start_time = std::chrono::steady_clock::now();
        if (priority) {
            priority_rendering.store(true, std::memory_order_relaxed);
            if (priority_cache.valid && current_task.iteration_settings == priority_cache.iteration_settings) {
                iteration_data = priority_cache.iteration_data;
                priority_render_progress.store(1.0f, std::memory_order_relaxed);
            } else {
                priority_render_progress.store(0.0f, std::memory_order_relaxed);
                iteration_data = calculate_iterations(current_task.iteration_settings, &priority_render_progress);
                priority_render_progress.store(1.0f, std::memory_order_relaxed);

                priority_cache.iteration_settings = current_task.iteration_settings;
                priority_cache.iteration_data = iteration_data;
                priority_cache.valid = true;
            }
        } else {
            queue_rendering.store(true, std::memory_order_relaxed);
            if (queue_cache.valid && current_task.iteration_settings == queue_cache.iteration_settings) {
                iteration_data = queue_cache.iteration_data;
                queue_render_progress.store(1.0f, std::memory_order_relaxed);
            } else {
                queue_render_progress.store(0.0f, std::memory_order_relaxed);
                iteration_data = calculate_iterations(current_task.iteration_settings, &queue_render_progress);
                queue_render_progress.store(1.0f, std::memory_order_relaxed);

                queue_cache.iteration_settings = current_task.iteration_settings;
                queue_cache.iteration_data = iteration_data;
                queue_cache.valid = true;
            }
        }

        std::vector<Rgb8> image = colorize(iteration_data, current_task.color_settings);

        if (priority) {
            std::lock_guard<std::mutex> lock(priority_result_mutex);

            priority_result.emplace(
                current_task.iteration_settings,
                current_task.color_settings,
                std::move(image),
                std::move(iteration_data)
            );

            auto current_time = std::chrono::steady_clock::now();
            priority_result->render_time = std::chrono::duration<float>(current_time - start_time).count();

            priority_rendering.store(false, std::memory_order_relaxed);
        } else {
            std::lock_guard<std::mutex> lock(queue_result_mutex);

            queue_results.emplace_back(
                current_task.iteration_settings,
                current_task.color_settings,
                std::move(image)
            );
            queue_rendering.store(false, std::memory_order_relaxed);
        }
    }
}

void RenderManager::priority_submit_task(const IterationSettings& iteration_settings, const ColorSettings& color_settings) {
    {
        std::lock_guard<std::mutex> lock(task_mutex);

        priority_task.emplace();
        priority_task->iteration_settings = iteration_settings;
        priority_task->color_settings = color_settings;
    }

    start_processing.notify_one();
}

std::optional<RenderManager::Result> RenderManager::priority_return_result() {
    std::lock_guard<std::mutex> lock(priority_result_mutex);

    if (priority_result.has_value()) {
        Result temp_result = std::move(*priority_result);
        priority_result.reset();
        return temp_result;
    } else {
        return {};
    }
}

std::optional<float> RenderManager::priority_return_render_progress() {
    if (priority_rendering) {
        return priority_render_progress.load(std::memory_order_relaxed);
    } else {
        return {};
    }
}

void RenderManager::queue_submit_task(const IterationSettings& iteration_settings, const ColorSettings& color_settings) {
    {
        std::lock_guard<std::mutex> lock(task_mutex);

        queue_tasks.emplace_back(iteration_settings, color_settings);
    }

    start_processing.notify_one();
}

bool RenderManager::queue_result_available() {
    std::lock_guard<std::mutex> lock(queue_result_mutex);

    return !queue_results.empty();
}

std::optional<RenderManager::Result> RenderManager::queue_return_result() {
    std::lock_guard<std::mutex> lock(queue_result_mutex);

    if (!queue_results.empty()) {
        Result temp_result = std::move(queue_results.front());
        queue_results.pop_front();
        return temp_result;
    } else {
        return {};
    }
}

std::optional<float> RenderManager::queue_return_render_progress() {
    if (queue_rendering) {
        return queue_render_progress.load(std::memory_order_relaxed);
    } else {
        return {};
    }
}