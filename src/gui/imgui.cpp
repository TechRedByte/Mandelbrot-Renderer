#include <stdexcept>
#include <format>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include "core/render_manager.hpp"

#include "gui/imgui.hpp"

ImGuiInterface::ImGuiInterface(const Sdl3& sdl3, ImGuiInput& input_ref) : input(input_ref) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    if (!ImGui_ImplSDL3_InitForSDLRenderer(sdl3.window, sdl3.renderer)) {
        throw std::runtime_error(std::format("Error: ImGui_ImplSDL3_InitForSDLRenderer"));
    }

    if (!ImGui_ImplSDLRenderer3_Init(sdl3.renderer)) {
        throw std::runtime_error(std::format("Error: ImGui_ImplSDLRenderer3_Init"));
    }
}

ImGuiInterface::~ImGuiInterface() {
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

ImGuiInterface::ImGuiCapture ImGuiInterface::process_event(const SDL_Event& event) {
    ImGui_ImplSDL3_ProcessEvent(&event);
    const ImGuiIO& io = ImGui::GetIO();
    return {
        .want_capture_mouse = io.WantCaptureMouse,
        .want_capture_keyboard = io.WantCaptureKeyboard
    };
}

void ImGuiInterface::build_gui() {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("Info");
    ImGui::Text("Real:      %.3e", input.x);
    ImGui::Text("Imaginary: %.3e", input.y);
    ImGui::Text("Scale:     %.3e", input.scale);
    if (input.pixel_iteration) {
        ImGui::Text("Pixel iteration: %u", input.pixel_iteration);
    } else {
        ImGui::Text("Pixel iteration: ---");
    }
        if (input.rendering_progress) {
        ImGui::Text("Render progress: %u%%", static_cast<unsigned int>(*input.rendering_progress * 100.0f));
    } else {
        ImGui::Text("Render progress: ---");
    }
    if (input.last_render_time == -1.0f) {
        ImGui::Text("Last render took: ---");
    } else if (input.last_render_time >= 1.0f) {
        ImGui::Text("Last render took: %.1fs", input.last_render_time);
    } else {
        ImGui::Text("Last render took: %.0fms", input.last_render_time * 1000);
    }
    ImGui::End();

    ImGui::Render();
}

void ImGuiInterface::render_gui(Sdl3& sdl3) {
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), sdl3.renderer);
}