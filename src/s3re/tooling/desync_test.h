#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// --desync-test <tick> (S3RE_DESYNC_TEST, needs --ftp-dir): at that game tick
// two SyncCheck commands with different checksums, as from two players whose
// games disagree (desync_test.cpp). Called by the logic step hook after each
// step, in original mode too.
void DesyncTestIfDue(game::CLogicThread* self);

}  // namespace s3re::tooling
