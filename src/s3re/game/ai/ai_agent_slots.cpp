// Small virtual functions of the computer players' agents (re/computer_players.md "Agents"): which kind of note
// a request agent handles, and how it takes one.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

// GetNoteTypes: one type.
std::uint16_t WriteOneType(std::uint16_t* types, NoteType type) {
    *types = Value(type);
    return 1;
}

// A request agent takes a note: it becomes the note's handler, and the note is active.
std::uint32_t TakeAsHandler(const BlackBoardAgent& agent, BlackBoardNote* note) {
    note->handler = agent.kind;
    return g_aiPlayer->ActivateNoteOf(note) & 0xffff0000u;
}

}  // namespace

S3RE_METHOD(0x0056fac0, BlackBoardAgent::~BlackBoardAgent);

// ---------------------------------------------------------------- the classes

BlackBoardAgent::BlackBoardAgent() = default;
// 0x56fac0: The computer-player agent base class's destructor.
BlackBoardAgent::~BlackBoardAgent() noexcept(false) = default;

// The base class's answers.
std::uint32_t BlackBoardAgent::TakeNote(BlackBoardNote* /*note*/) { return 0; }
std::uint32_t BlackBoardAgent::WorkOnNote(BlackBoardNote* /*note*/) { return 0; }
std::uint32_t BlackBoardAgent::IsBusy() { return 0; }
void BlackBoardAgent::Unknown6(std::uint32_t /*a*/, std::uint32_t /*b*/) {}
std::uint32_t BlackBoardAgent::WantsToRun() { return 0; }
void BlackBoardAgent::Run() {}
void BlackBoardAgent::NoteReported(BlackBoardNote* /*parent*/, BlackBoardNote* /*note*/, std::uint32_t /*result*/,
                                   std::uint32_t /*value*/) {}
std::uint32_t BlackBoardAgent::Execute(BlackBoardNote* /*note*/) { return 0; }
void BlackBoardAgent::Unknown11(std::uint32_t /*value*/) {}
void BlackBoardAgent::Unknown12(std::uint32_t /*value*/) {}

std::uint16_t DoBuildHouseAgent::GetNoteTypes(std::uint16_t* types) {
    return WriteOneType(types, NoteType::DoBuildHouse);
}
std::uint16_t HouseGroundRequestAgent::GetNoteTypes(std::uint16_t* types) {
    return WriteOneType(types, NoteType::HouseGroundRequest);
}
std::uint16_t HouseRequestAgent::GetNoteTypes(std::uint16_t* types) {
    return WriteOneType(types, NoteType::HouseRequest);
}
std::uint16_t LocalWareRequestAgent::GetNoteTypes(std::uint16_t* types) {
    return WriteOneType(types, NoteType::LocalWareRequest);
}

std::uint32_t HouseGroundRequestAgent::TakeNote(BlackBoardNote* note) { return TakeAsHandler(*this, note); }
std::uint32_t LocalWareRequestAgent::TakeNote(BlackBoardNote* note) { return TakeAsHandler(*this, note); }

void EconomyAgent::Unknown11(std::uint32_t value) {
    BlackBoardAgent::Unknown11(value);
    unk14[0] = 0;
}

}  // namespace s3re::game
