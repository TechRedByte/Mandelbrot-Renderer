#include <stdexcept>
#include <format>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include "core/render_manager.hpp"

#include "gui/imgui.hpp"

ImGuiInterface::ImGuiInterface(const Sdl3& sdl3) {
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

void ImGuiInterface::build_gui(RenderManager& render_manager) {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("Cool window");
    ImGui::Text("Text of cool window");
    if (const std::optional<float> progress = render_manager.return_render_progress()) {
        ImGui::Text("Progress: %.1f%%", *progress * 100.0f);
    } else {
        ImGui::Text("Progress: unavailable");
    }
    ImGui::End();

    ImGui::Render();
}

void ImGuiInterface::render_gui(Sdl3& sdl3) {
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), sdl3.renderer);
}