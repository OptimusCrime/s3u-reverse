#pragma once

// Handles of the system's objects as the game keeps and passes them: a
// pointer nobody looks behind, with a type of its own per kind, so that two
// kinds can't be mixed up. (Files, threads, events and the like are
// `framework::Win32Handle`, a void*, as in Windows.)

namespace s3re {

struct SystemWindow;
struct SystemDeviceContext;
struct SystemRegistryKey;
struct SystemModule;
struct SystemFont;
struct SystemIcon;

using WindowHandle = SystemWindow*;
using DeviceContext = SystemDeviceContext*;  // what texts are drawn on
using RegistryKeyHandle = SystemRegistryKey*;
using ModuleHandle = SystemModule*;  // a program or library
using FontHandle = SystemFont*;

}  // namespace s3re
