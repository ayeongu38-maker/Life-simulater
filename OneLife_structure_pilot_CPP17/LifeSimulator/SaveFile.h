#pragma once

#include "Player.h"

#include <filesystem>
#include <random>
#include <vector>

namespace SaveFile {
// LIFE1/LIFE2 읽기, LIFE2 쓰기. 검사 실패 시 현재 인생은 변경되지 않는다.
bool write(const std::filesystem::path& path, const Player& player, const std::mt19937& rng);
bool read(const std::filesystem::path& path, const std::vector<Country>& countries,
          Player& player, std::mt19937& rng);
}
