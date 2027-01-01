#pragma once

// What win32_mapping.cpp offers the other files.

#include "game/framework/thread_layout.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t Win32_CFile_GetSize(framework::CFile* self, std::uint32_t* high);
void* Win32_CFile_Open(framework::CFile* self, const char* name, std::uint32_t access, std::uint32_t share,
                       void* security, std::uint32_t disposition, std::uint32_t flags, void* templateFile);
std::uint32_t Win32_CFile_Read(framework::CFile* self, void* buffer, std::uint32_t size, std::uint32_t* transferred,
                               void* overlapped);
std::uint32_t Win32_CFile_Write(framework::CFile* self, const void* buffer, std::uint32_t size,
                                std::uint32_t* transferred, void* overlapped);
std::uint32_t Win32_CFile_Seek(framework::CFile* self, std::int32_t low, std::int32_t* high, std::uint32_t method);

}  // namespace s3re::game
