#pragma once

// Categories derived from the records' fields (the fields themselves have
// their enum types in layout.h: settler.art, building.race, pile.good, ...).

#include "game/enums/settler_types.h"
#include "game/layout.h"
#include "game/tables.h"

namespace s3re::game {

// The class of a settler type (S3.EXE table 0x658f64).
inline SettlerClass ClassOf(SettlerType type) {
    return static_cast<SettlerClass>(g_settlerTypeClass[Value(type)]);
}
inline SettlerClass ClassOf(const layout::Settler& settler) {
    return ClassOf(settler.art);
}

}  // namespace s3re::game
