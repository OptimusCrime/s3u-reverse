#pragma once

// The player's input for the tests of logic/events/ (CLogicThread::ProcessEvents 0x524fa0).

#include "game/enums/commands.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/events/process_events.h"
#include "game/logic/logic_thread_layout.h"
#include "game/settlers/settler_groups.h"
#include "game/ui/game_settings_layout.h"
#include "tests/game_settings.h"
#include "tests/job_world.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

using events::UiEvent;
using events::UiEventType;
using Bytes = std::vector<std::uint8_t>;
using Group = std::vector<std::uint16_t>;

constexpr std::uint8_t kShift = events::kModShift;
constexpr std::uint8_t kAlt = events::kModAlt;
constexpr std::uint8_t kCtrl = events::kModCtrl;

// A player at mouse and keyboard, on a screen of 640 x 480: events go in through the thread's queue, as the window's
// thread puts them there; commands come out of its queue to the network.
class PlayerInput : public JobWorld {
protected:
    static constexpr std::uint16_t kX = 400;  // somewhere on the map
    static constexpr std::uint16_t kY = 300;

    PlayerInput() {
        RenewGameSettings();  // a game alone
        thread.world.reset(world.get());
        thread.ui_events = &input_;
        thread.toNet = &toNet_;
        world->local_player = kPlayer;
        g_gameOutcome = -1;
        // 640 x 480
        g_displayMode = 1;
        g_displayWidth = 640;
        g_displayHeight = 480;
        g_screenWidth = 504;
        g_screenHeight = 480;
        g_sidebarWidth = 136;
        g_minimapBottom = 142;
        world->CenterCameraOnTile(30, 30);
        world->camera_drawn_x = world->camera_x;
        world->camera_drawn_y = world->camera_y;
        g_currentSettlerGroup = -1;
        GlobalSettlerGroups() = {};
        ForgetDrawn();
        PutSettler(1, SettlerType::Swordsman1, kPlayer, 20, 20, SettlerJob::UnitIdle);
        PutSettler(2, SettlerType::Bowman1, kPlayer, 22, 20, SettlerJob::UnitIdle);
        PutSettler(3, SettlerType::Swordsman1, kPlayer, 24, 20, SettlerJob::UnitIdle);
        PutSettler(4, SettlerType::Carrier, kPlayer, 26, 20, SettlerJob::UnitIdle);
        PutSettler(5, SettlerType::Swordsman1, kEnemy, 28, 20, SettlerJob::UnitIdle);
    }
    ~PlayerInput() noexcept override {
        static_cast<void>(thread.world.release());
        RenewGameSettings();
        thread.ui_events = nullptr;
        thread.toNet = nullptr;
        ForgetDrawn();
        g_gameOutcome = 0;
        g_selectedBuilding = 0;
        g_currentSettlerGroup = -1;
    }

    // --- what the draw thread left on the screen

    static void ForgetDrawn() {
        g_hitAreaReadCount = 0;
        g_hitAreaReadHalf = 0;
    }
    static void Drawn(std::uint16_t kind, std::int16_t x, std::int16_t y, std::uint16_t number) {
        const std::int32_t entry = g_hitAreaReadCount;
        g_hitAreas.get()[2 * entry] = {kind, x, y, number, 0};  // (every second entry: two halves in turn)
        g_hitAreaReadCount = entry + 1;
    }

    // --- the player

    void Event(UiEventType type, std::uint8_t modifiers, std::uint16_t x = 0, std::uint16_t y = 0) {
        UiEvent event;
        std::memset(&event, 0, sizeof(event));
        event.type = type;
        event.modifiers = modifiers;
        event.x = x;
        event.y = y;
        input_.Push(event.dwords, 5, false);
        thread.ProcessEvents();
    }
    void Key(std::uint8_t key, std::uint8_t modifiers = 0) {
        UiEvent event;
        std::memset(&event, 0, sizeof(event));
        event.type = UiEventType::KeyDown;
        event.modifiers = modifiers;
        event.key = static_cast<std::int8_t>(key);
        input_.Push(event.dwords, 5, false);
        thread.ProcessEvents();
    }
    void Drag(std::uint16_t fromX, std::uint16_t fromY, std::uint16_t toX, std::uint16_t toY,
              std::uint8_t modifiers = 0) {
        Event(UiEventType::MouseMove, 0, fromX, fromY);
        Event(UiEventType::LeftDown, modifiers);
        Event(UiEventType::MouseMove, 0, toX, toY);
        Event(UiEventType::LeftUp, modifiers);
    }
    void Click(std::uint8_t modifiers = 0) { Drag(kX, kY, kX, kY, modifiers); }
    void RightClick(std::uint8_t modifiers = 0, std::int32_t steps = 0) {
        Event(UiEventType::RightDown, modifiers);
        world->command_attempts += steps;
        Event(UiEventType::RightUp, modifiers, kX, kY);
    }

    static Group Selected() {
        Group group;
        for (std::uint32_t i = 0; i < SettlersInGroup(g_currentSettlerGroup); ++i) {
            group.push_back(GlobalSettlerGroups().lists[g_currentSettlerGroup][i]);
        }
        return group;
    }

    // --- the commands

    Bytes NextCommand() {
        if (toNet_.count == 0) {
            return {};
        }
        Bytes bytes(4);
        std::memcpy(bytes.data(), toNet_.Pop(), 4);
        const std::uint32_t size = bytes[2];
        while (bytes.size() < size) {
            bytes.resize(bytes.size() + 4);
            std::memcpy(bytes.data() + bytes.size() - 4, toNet_.Pop(), 4);
        }
        return bytes;
    }
    std::vector<CommandId> Commands() {
        std::vector<CommandId> ids;
        for (Bytes command = NextCommand(); !command.empty(); command = NextCommand()) {
            ids.push_back(static_cast<CommandId>(command[1]));
        }
        return ids;
    }

    CLogicThread thread;

private:
    MessageQueue input_{256};
    MessageQueue toNet_{256};
};

}  // namespace s3re::game
