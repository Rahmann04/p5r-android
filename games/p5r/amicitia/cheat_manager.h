#pragma once

namespace nx::game::amicitia {
// True only after startup scanning finds at least one structurally valid cheat
// for the supported P5R Title ID and Build ID. This gates the native Switch trainer.
bool active();
}  // namespace nx::game::amicitia
