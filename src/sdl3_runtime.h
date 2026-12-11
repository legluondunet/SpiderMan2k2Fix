#pragma once
#include <string>
// Called exclusively from the existing game's GUI thread. Diagnostic only.
namespace sdl3_runtime {
using Reporter=void(*)(const std::string&) noexcept;
enum class MenuContext { none,frontend,pause,gameplay,exit_dialog,loading,movie };
void observe(bool focused,MenuContext context,Reporter report,bool cinematic_bands=false) noexcept;
bool loading_confirm_down() noexcept;
bool movie_active() noexcept;
void observe_movie_draw(void* device) noexcept;
void focus_lost(Reporter report) noexcept;
void shutdown(Reporter report) noexcept;
}
