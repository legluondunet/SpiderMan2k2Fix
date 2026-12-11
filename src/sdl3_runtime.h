#pragma once
#include <string>
// Called exclusively from the existing game's GUI thread. Diagnostic only.
namespace sdl3_runtime {
using Reporter=void(*)(const std::string&) noexcept;
void observe(bool focused,bool frontend,Reporter report) noexcept;
void focus_lost(Reporter report) noexcept;
void shutdown(Reporter report) noexcept;
}
