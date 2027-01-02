#pragma once
#include "costume_framework_core.h"
#include <filesystem>
#include <memory>
#include <vector>
namespace nx::p5r::costumes {
// Readers retain a stable immutable snapshot while mod roots are rescanned.
std::shared_ptr<const Registry> runtime_registry();
void initialize_from_mod_roots(const std::vector<std::filesystem::path>& roots);
} // namespace nx::p5r::costumes
