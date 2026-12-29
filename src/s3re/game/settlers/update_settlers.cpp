// CGameData::UpdateSettlers (0x004e9670): the settler update of every logic
// step (CLogicThread::Step, after UpdateEnvironment and UpdateEconomy).
// () thiscall, ret; EAX = the settler high water at the end (the caller
// ignores it; reproduced anyway).
//
// For settlers 1..high water (+0x12a5e5c, re-read after every settler):
// free records (owner 0xff) are skipped; a settler whose counter (+0xc) is
// not 0 only counts it down; a soldier-like settler (class 1..9) with flag
// 0x80 (+0x14) gets counter 0 and waits; otherwise its job (+0xe, 0..0x194;
// larger values are skipped) selects a handler through the jump table
// 0x4f9270. A handler can ask for the same settler to run again in the same
// step (after a job change; WalkSettler's EAX for the walking jobs).
//
// The ~300 handlers (16,600 instructions) are in the settler_jobs_*.cpp
// files, one per range of the original's code (settler_jobs.h); this file
// has the loop, the dispatch and the differential test harness
// (settler_jobs_test.h). Analysis: re/update_settlers.md,
// re/update_settlers_jobs.csv.

#include "game/settlers/jobs/settler_jobs.h"
#include "hooks.h"

#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using namespace settler_jobs;

constexpr std::uint8_t kFree = 0xff;             // Settler::owner of a free record
constexpr std::uint8_t kSettlerFlagWaits = 0x80;  // Settler::flags: a soldier that waits (counter held at 0)
constexpr std::uint32_t kLastJob = 0x194;

// The family of each job's handler (by the handler's address in the
// original, settler_jobs.h): u units, b building, m metal, f food, d drinks,
// s special, '-' straight to the loop end (0x4f9202: jobs 0x39, 0x43, 0x89,
// 0x106, 0x10d, 0x114, 0x11b, 0x154, 0x162, 0x172..0x17b, 0x17d).
constexpr char kJobFamily[] =
    "uuuuububbbububbububbbbbsbbbbuubb"  // 0..31
    "bbbbbbbbbbuububbummmmumub-mmmmmm"  // 32..63
    "mmb-mmmmmmmmububbbmmmmmmmmmmmmmm"  // 64..95
    "mmmmmbbbubbmffffffffmffffffffmmm"  // 96..127
    "mmmffffff-bbbsufuffuffffufffufff"  // 128..159
    "fffffffffbbuuuumufuffufffffuufff"  // 160..191
    "ffffffffffffffffffffddmmmmmmmmmm"  // 192..223
    "mmddduddudddduddduddddudduddddud"  // 224..255
    "dduddd-dddddd-dddddd-dddddd-dddd"  // 256..287
    "ddddddddmmmmmmddsffususmmmssssss"  // 288..319
    "uusssssuuuusssssssss-sssssssssss"  // 320..351
    "ss-ssussusussussus----------s-ss"  // 352..383
    "ssssssmmmmmmmmmmsssss";            // 384..404
static_assert(sizeof(kJobFamily) == kLastJob + 2);

JobResult RunJob(SettlerContext& ctx) {
    switch (kJobFamily[ctx.job]) {
    case 'u': return RunUnitJobs(ctx);
    case 'b': return RunBuildingJobs(ctx);
    case 'm': return RunMetalJobs(ctx);
    case 'f': return RunFoodJobs(ctx);
    case 'd': return RunDrinkJobs(ctx);
    case 's': return RunSpecialJobs(ctx);
    default: return JobResult::Next;
    }
}

}  // namespace

// Purpose: Moves every settler on by one step of its current job: walking,
// working in its building, carrying, building, fighting, sailing. This is
// where almost everything the settlers do happens.
std::uint32_t __fastcall CGameData_UpdateSettlers(CGameData* world, void*) {
    FrameSlots frame;
    for (std::uint32_t n = 1; n <= world->settler_high_water; ++n) {
        Settler& settler = SettlerAt(world, n);
        if (settler.owner == kFree) {
            continue;
        }
        if (settler.counter != 0) {
            --settler.counter;
            continue;
        }
        const std::uint32_t type = Value(settler.art);
        // The class table has 48 entries; larger types read past it, as in the original.
        const std::int32_t typeClass = (&g_settlerTypeClass[0])[type];
        if (typeClass >= 1 && typeClass <= 9 && (settler.flags & kSettlerFlagWaits) != 0) {
            settler.counter = 0;  // 0x4f91fb
            continue;
        }
        const std::uint32_t job = Value(settler.job);
        if (job > kLastJob) {
            continue;
        }
        SettlerContext ctx{world, n, settler, job, type, typeClass, frame};
        const JobResult result = RunJob(ctx);
        if (result == JobResult::Again) {
            --n;  // 0x4f9214
        }
    }
    return world->settler_high_water;
}

using UpdateSettlersFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx);
S3RE_HOOK(0x004e9670, CGameData_UpdateSettlers, UpdateSettlersFn, Original_CGameData_UpdateSettlers,
          CGameData_UpdateSettlers);

}  // namespace s3re::game
