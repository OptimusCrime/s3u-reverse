#pragma once

namespace s3re::tooling {

// Whether this run is a simulation without a window (S3RE_SIMULATE).
bool SimulationOnly();

// Runs the game's logic thread alone, in the calling thread, from a
// savegame or a map (--load-save, -map) until --exit-after-ticks: no window, no menus, no
// drawing, no sound. Returns the program's exit code.
int RunSimulation(void* instance, char* commandLine);

}  // namespace s3re::tooling
