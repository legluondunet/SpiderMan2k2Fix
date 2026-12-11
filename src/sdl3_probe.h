#pragma once
#include <cstddef>
#include <filesystem>
extern const unsigned char sdl3_payload[];
extern const std::size_t sdl3_payload_size;
extern const unsigned char sdl3_license_payload[];
extern const std::size_t sdl3_license_payload_size;
int run_sdl3_probe(const std::filesystem::path& dll,bool smoke);
