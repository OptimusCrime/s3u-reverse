#pragma once

// The original's vtable of every instance of the skip-list templates
// (watcom/value_skip_list.h, which includes this file): one specialization of
// StoreOriginalVtable (watcom/except.h) each. An instance whose vtable
// S3.EXE doesn't have (the original's compiler dropped the store: a
// derived class's or a base's follows at once) stores nothing.

#include "common/word_size.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_skip_list.h"
