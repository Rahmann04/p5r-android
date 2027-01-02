#pragma once
#include <filesystem>
#include <vector>
namespace nx::p5r::costumes {
void initialize_from_mod_roots(const std::vector<std::filesystem::path>& roots);
} // namespace nx::p5r::costumes
