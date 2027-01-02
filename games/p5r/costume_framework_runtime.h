#pragma once
#include "costume_framework_core.h"
#include <filesystem>
#include <vector>
namespace nx::p5r::costumes {
const Registry& runtime_registry();
void initialize_from_mod_roots(const std::vector<std::filesystem::path>& roots);
} // namespace nx::p5r::costumes
