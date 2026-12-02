#pragma once
#include <windows.h>
#include <filesystem>
#include <string>

// Callers must verify the original game identity and bundled DLL before use.
// Only the verified original game or the launcher itself is passed here.
DWORD start_with_runtime(const std::filesystem::path& exe,const std::filesystem::path& dll,
                         const std::filesystem::path& cwd,const std::wstring& suffix);
