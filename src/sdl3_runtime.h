#pragma once
#include <string>
#include <cstdint>
// Called exclusively from the existing game's GUI thread. Diagnostic only.
namespace sdl3_runtime {
using Reporter=void(*)(const std::string&) noexcept;
enum class MenuContext { none,frontend,pause,gameplay,exit_dialog,loading,movie };
void observe(bool focused,MenuContext context,Reporter report,bool cinematic_bands=false) noexcept;
bool loading_confirm_down() noexcept;
// Selected, connected controller vendor; 0 means no ready owner.
std::uint16_t selected_vendor() noexcept;
bool movie_active() noexcept;
void observe_movie_draw(void* device) noexcept;
void focus_lost(Reporter report) noexcept;
void shutdown(Reporter report) noexcept;
}
