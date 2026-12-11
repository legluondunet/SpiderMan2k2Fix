#pragma once
#include <string>
// Called exclusively from the existing game's GUI thread. Diagnostic only.
namespace sdl3_runtime {
using Reporter=void(*)(const std::string&) noexcept;
enum class MenuContext { none,frontend,pause,gameplay,exit_dialog,loading };
void observe(bool focused,MenuContext context,Reporter report) noexcept;
bool loading_confirm_down() noexcept;
void focus_lost(Reporter report) noexcept;
void shutdown(Reporter report) noexcept;
}
