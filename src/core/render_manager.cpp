#include <condition_variable>
#include <optional>
#include <thread>
#include <vector>

#include "core/render_manager.hpp"

#include "core/renderer.hpp"

RenderManager::RenderManager() : thread([this](std::stop_token stop_token) {manager_main_thread(stop_token);}) {}

void RenderManager::manager_main_thread(std::stop_token stop_token) {
    while (!stop_token.stop_requested()) {
        {
            std::unique_lock<std::mutex> lock(requested_job_mutex);

            bool has_job = start_processing.wait(lock, stop_token, [this] {
                return requested_job.has_value();
            });

            if (!has_job) {
                break;
            }

            result_ready.store(false);
            current_job = std::move(*requested_job);
            requested_job.reset();
        }

        if (cached_job && cached_job->iteration_settings == current_job.iteration_settings) {
            current_job.iterating_progress = 1.0f;
            current_job.iteration_data = cached_job->iteration_data;
        } else {
            cached_job.reset();
            cached_job.emplace();

            current_job.iteration_data = calculate_iterations(current_job.iteration_settings, &current_job.iterating_progress);
            cached_job->iteration_settings = current_job.iteration_settings;
            cached_job->iteration_data = current_job.iteration_data;
        }

        current_job.image = colorize(current_job.iteration_data, current_job.color_settings);

        result_ready.store(true);

    }
}

void RenderManager::submit_job(const IterationSettings& iteration_settings, const ColorSettings& color_settings) {
    {
        std::lock_guard<std::mutex> lock(requested_job_mutex);

        requested_job.emplace();

        requested_job->iteration_settings = iteration_settings;
        requested_job->color_settings = color_settings;
    }

    start_processing.notify_one();
}

std::optional<std::vector<Rgb8>> RenderManager::request_result() {
    if (result_ready.load()) {
        return current_job.image;
    } else {
        return std::nullopt;
    }
}

double RenderManager::request_progress() {
    return current_job.iterating_progress.load();
}