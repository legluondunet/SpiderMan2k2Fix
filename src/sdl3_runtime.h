#pragma once
#include <string>
#include <cstdint>
#include "combo_prompts.h"
// Called exclusively from the existing game's GUI thread.
namespace sdl3_runtime {
using Reporter=void(*)(const std::string&) noexcept;
enum class MenuContext { none,frontend,pause,gameplay,exit_dialog,loading,movie,bonus };
void observe(bool focused,MenuContext context,Reporter report,bool cinematic_bands=false) noexcept;
// Authenticated menu-script key capture boundary.
void keyboard_capture_waiting(bool waiting) noexcept;
// Native scalar output only; no synthesized gameplay events.
void vibration_output(float level,bool preview=false) noexcept;
void vibration_stop() noexcept;
bool vibration_active() noexcept;
void vibration_refresh(bool native_active) noexcept;
bool loading_confirm_down() noexcept;
// Selected, connected controller vendor; 0 means no ready owner.
std::uint16_t selected_vendor() noexcept;
// Last deliberate input for visual prompts only; never alters ownership.
combo_prompts::Style prompt_style() noexcept;
bool movie_active() noexcept;
void observe_movie_draw(void* device) noexcept;
void focus_lost(Reporter report) noexcept;
void shutdown(Reporter report) noexcept;
}
