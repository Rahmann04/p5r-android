#pragma once

#include <cstddef>
#include <string>

namespace nx::game::amicitia {
bool active();
std::size_t cheat_count();
std::string cheat_name(std::size_t index);
bool execute_cheat(std::size_t index);
}  // namespace nx::game::amicitia
