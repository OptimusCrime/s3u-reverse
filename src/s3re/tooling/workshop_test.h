#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// --workshop-test <tick> (S3RE_WORKSHOP_TEST): from that game tick on every
// player builds its race's war machine workshop and a shipyard, orders, stops
// and finishes their products, loses a workshop in the middle of its work and
// has its ships shot at until they sink (workshop_test.cpp). Called by the
// logic step hook after each step, in original mode too.
void WorkshopTestIfDue(game::CLogicThread* self);

}  // namespace s3re::tooling
