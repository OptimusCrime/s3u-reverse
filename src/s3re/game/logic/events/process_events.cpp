// CLogicThread::ProcessEvents: the user interface's input.
//
// Turns the player's input (keys, clicks, mouse moves, the chat input), which the draw thread queues as events, into UI
// state changes (the open panel menu, the selection, the camera, tooltips) and into the commands sent to the network,
// which come back through ExecuteCommands. CLogicThread::Step calls it on every step, not only on ticks.
//
// idle_steps counts the calls since the mouse last moved: above 10 hover_state is 1, at exactly 10 it is 3 (and
// hover_x/y the mouse position), otherwise 0. Then each event on the queue is handled; when the queue is empty and the
// hover is pending, one made-up event of type 0 is handled with hover_state 2 (the panel handlers then only set the
// tooltip). An event goes through: the music event (0x20), the chat character (3), then either the restricted handling
// (g_worldUpdateDisabled) or the normal one: keys, left click / hover, left button up, right button down (ends the
// call), right button up, mouse moves and right drags. After the loop: edge scrolling. The list of events:
// re/process_events.md.

#include "game/logic/logic_thread_layout.h"
#include "game/class_types.h"
#include "game/ui/game_settings_layout.h"
#include "game/logic/events/process_events.h"

#include "game/globals.h"
#include "registration.h"
#include "tooling/wrapped.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace events {

namespace {

constexpr std::uint32_t kHoverDelay = 10;     // calls without a mouse move until the tooltip
constexpr std::uint8_t kMusicTrackEnded = 1;  // UiEvent::arg2 of a Music event

// Pops the next event into frame->event (0x524ffe..0x525054). False when the
// queue is empty and no hover event is due: the loop ends.
bool NextEvent(Run& run) {
    CLogicThread* thread = run.thread;
    if (thread->ui_events->count == 0) {
        if (thread->hover_state != kHoverPending) {
            return false;
        }
        // Only the type is written; the rest stays from the last event (0x525040).
        run.frame->event.type = UiEventType::None;
        thread->hover_state = kHoverEvent;
        return true;
    }
    for (std::uint32_t& dword : run.frame->event.dwords) {
        dword = *thread->ui_events->Pop();
    }
    return true;
}

// The events that are handled in every mode (0x525054).
void MusicAndChatCharacter(Run& run) {
    const UiEvent& event = run.event();
    if (run.type() == UiEventType::Music) {
        if (event.arg2 == kMusicTrackEnded) {
            run.thread->PlayNextMusicTrack();
        }
        return;
    }
    if (run.type() == UiEventType::Char && run.thread->chat_open != 0) {
        run.thread->ChatInputChar(event.character);
    }
}

// What the loop does after an event.
enum class Next { Continue, Stop };

// One event in the normal mode (0x525452).
Next NormalEvent(Run& run) {
    CLogicThread* thread = run.thread;
    const UiEventType type = run.type();
    if (type == UiEventType::KeyDown) {
        // An open chat input takes the key first; Enter is passed on (it sends the line) (0x52545a).
        const bool consumed =
            thread->chat_open != 0 && thread->ChatInputKey(static_cast<std::int32_t>(run.event().key));
        if (!consumed) {
            KeyDown(run);
        }
    }
    // 0x525866: a left click, or the hover event.
    if ((type == UiEventType::LeftDown || type == UiEventType::LeftDouble || thread->hover_state == kHoverEvent) &&
        thread->pause_state == 0) {
        LeftClick(run);
    }
    if (type == UiEventType::LeftUp) {  // 0x5339a1
        if (thread->pause_state != 0) {
            return Next::Continue;
        }
        LeftUp(run);
    }
    if (type == UiEventType::RightDown) {  // 0x534308
        if (thread->pause_state != 0) {
            return Next::Continue;
        }
        // 0x534aa5: remember when; the call ends here (the other events stay queued).
        thread->ClearPendingUiRefresh();
        g_rightDownTime = run.world()->command_attempts;
        return Next::Stop;
    }
    if (type == UiEventType::RightUp) {  // 0x53431f
        if (thread->pause_state != 0) {
            return Next::Continue;
        }
        RightUp(run);
    }
    if (type == UiEventType::MouseMove) {  // 0x5348fa
        MouseMove(run);
    }
    if (type == UiEventType::RightDrag && thread->pause_state == 0) {  // 0x53494c
        RightDrag(run, false);
    }
    return Next::Continue;
}

}  // namespace

void Feedback(Run& run, std::uint32_t value) { run.thread->PushUiFeedback(value); }

std::uint8_t* BeginCommand(Run& run, CommandId id, std::uint8_t size) {
    std::uint8_t* const command = run.frame->command;
    command[0] = static_cast<std::uint8_t>(NetMessage::CommandRequest);
    command[1] = static_cast<std::uint8_t>(id);
    command[2] = size;
    return command;
}

void SendCommand(Run& run, std::uint32_t dwords) {
    if (g_gameOutcome != 0) {
        PushCommand(run, dwords);
    }
}

bool Press(Run& run, std::uint32_t tooltip, std::uint32_t feedback) {
    if (!run.Acting()) {
        run.thread->tooltip = tooltip;
        return false;
    }
    Feedback(run, feedback);
    return true;
}

void PushCommand(Run& run, std::uint32_t dwords) {
    replay::Hooked_MessageQueue_Push(run.thread->toNet, run.frame->command, static_cast<int>(dwords), true);
}

void RefreshUi(Run& run) { run.world()->refresh_ui = 1; }

bool IsMultiplayer() { return g_gameSettings->IsMultiplayer(); }

void Run_(CLogicThread* thread, FrameLocals& frame) {
    // 0x524fc3: the hover state of this call.
    const std::uint32_t idle = ++thread->idle_steps;
    if (idle > kHoverDelay) {
        thread->hover_state = kHoverIdle;
    } else if (idle == kHoverDelay) {
        thread->hover_state = kHoverPending;
        thread->hover_x = thread->mouse_x;
        thread->hover_y = thread->mouse_y;
    } else {
        thread->hover_state = kHoverNone;
    }
    Run run{thread, &frame};
    while (NextEvent(run)) {
        MusicAndChatCharacter(run);
        if (g_worldUpdateDisabled != 0) {
            RestrictedEvent(run);
            continue;
        }
        if (NormalEvent(run) == Next::Stop) {
            break;
        }
    }
    EdgeScroll(thread);
}

}  // namespace events

// Handles the player's input for this step: keys, clicks on the panel and the map, mouse moves and the chat input;
// changes the UI state and sends the resulting commands to the network.
void CLogicThread::ProcessEvents() {
    events::FrameLocals frame;
    std::memset(&frame, 0, sizeof(frame));
    events::Run_(this, frame);
}

S3RE_METHOD(0x00524fa0, CLogicThread::ProcessEvents);

}  // namespace s3re::game
