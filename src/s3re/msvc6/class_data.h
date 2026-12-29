// What stands for the class data the original's compiler made (RTTI, throw infos), by original address.

#pragma once

#include <cstdint>
#include <typeinfo>

// The compiler's type_info or throw info of the C++ type.
#define S3RE_CLASS_DATA(address) (::s3re::game::ClassData_##address())

namespace s3re::game {
std::uintptr_t ClassData_0x66a698();  // .PAVCDirectDrawException@DirectX@@
std::uintptr_t ClassData_0x66ed88();  // .PAVCEventQueueOverflow@@
std::uintptr_t ClassData_0x674f38();  // .PAVCTimeout@Win32@@
std::uintptr_t ClassData_0x67aee8();  // .PAVCAppNotActiveException@DirectX@@
std::uintptr_t ClassData_0x67b828();  // .PAVCFileNotFound@Win32@@
std::uintptr_t ClassData_0x67ef00();  // .?AVout_of_range@std@@
std::uintptr_t ClassData_0x67ef78();  // .?AVlogic_error@std@@
std::uintptr_t ClassData_0x680a10();  // .?AVException@exceptions@cmy@@
std::uintptr_t ClassData_0x680e88();  // .?AVCTextException@@
std::uintptr_t ClassData_0x681ac0();  // .PAVCDirectInputException@DirectX@@
std::uintptr_t ClassData_0x681e60();  // .PAVCDirectPlayException@DirectX@@
std::uintptr_t ClassData_0x682dc8();  // .PAVCDirectSoundException@DirectX@@
std::uintptr_t ClassData_0x682f58();  // .PAVCOutOfMemory@Win32@@
std::uintptr_t ClassData_0x682f68();  // .PAVCMMException@Win32@@
std::uintptr_t ClassData_0x683540();  // .PAVCLobbyClientError@LobbyClient@@
std::uintptr_t ClassData_0x689b98();  // .PAVCSocketError@Lobby@@
std::uintptr_t ClassData_0x68bfd0();  // .PAVCDataError@priv@Lobby@@
std::uintptr_t ClassData_0x68c170();  // .PAVCSyncError@priv@Lobby@@
std::uintptr_t ClassData_0x68d148();  // .PAVCReparseError@priv@Lobby@@
std::uintptr_t ClassData_0x68e708();  // .D
std::uintptr_t ClassData_0x68e718();  // .H
std::uintptr_t ClassData_0x68e728();  // .PAVCException@Win32@@
std::uintptr_t ClassData_0x68e880();  // .?AVCStructuredException@Win32@@
std::uintptr_t ClassData_0x68ea98();  // .PAVCHResult@Win32@@
std::uintptr_t ClassData_0x68ec98();  // .PAVCMCIException@Win32@@
std::uintptr_t ClassData_0x68edf0();  // .PAVCAssertmentFailed@Win32@@
std::uintptr_t ClassData_0x690650();  // .?AVlength_error@std@@
std::uintptr_t ClassData_0x690750();  // .?AV__non_rtti_object@@
std::uintptr_t ClassData_0x690770();  // .?AVbad_typeid@@
std::uintptr_t ClassData_0x6907b0();  // .?AVbad_cast@@
std::uintptr_t ClassData_0x695b18();  // .?AVCMessagedThread@Win32@@
std::uintptr_t ClassData_0x695bd0();  // .?AVCThread@Win32@@
std::uintptr_t ClassData_0x695ce8();  // .PAVCDirectInputException@DirectX@@
std::uintptr_t ClassData_0x695e30();  // .PAVCException@Win32@@
std::uintptr_t ClassData_0x695e78();  // .PAVCDirectDrawException@DirectX@@
std::uintptr_t ClassData_0x6968d8();  // .PAVCHResult@Win32@@
std::uintptr_t ClassData_0x697510();  // .PAVCDirectSoundException@DirectX@@
std::uintptr_t ClassData_0x697540();  // .PAVCDirectPlayException@DirectX@@
std::uintptr_t ClassData_0x697570();  // .PAVCSocketError@Lobby@@
std::uintptr_t ClassData_0x6976a0();  // .?AVCScreenElement@@
std::uintptr_t ClassData_0x697960();  // .?AVCScreenGroup@@
std::uintptr_t ClassData_0x697cb8();  // .?AVCControl@@
std::uintptr_t ClassData_0x697ce0();  // .?AVCEditControl@@
std::uintptr_t ClassData_0x697e48();  // .?AVCButton@@
std::uintptr_t ClassData_0x697e60();  // .?AVCImageButton@@
std::uintptr_t ClassData_0x697eb0();  // .?AVCTextButton@@
std::uintptr_t ClassData_0x697fa8();  // .?AVCStaticText@@
std::uintptr_t ClassData_0x698210();  // .?AVCStaticImage@@
std::uintptr_t ClassData_0x698230();  // .?AVCStaticFrame@@
std::uintptr_t ClassData_0x698250();  // .?AVCStaticColorIndexedFrame@@
std::uintptr_t ClassData_0x698298();  // .?AVCDirectDraw@DirectX@@
std::uintptr_t ClassData_0x6982c0();  // .?AVCGameDrawer@DirectX@@
std::uintptr_t ClassData_0x6985a8();  // .?AVCDropdown@@
std::uintptr_t ClassData_0x698750();  // .?AVCUpDown@@
std::uintptr_t ClassData_0x6987f0();  // .?AVCProgressBar@@
std::uintptr_t ClassData_0x698dd0();  // .PAVCAppNotActiveException@DirectX@@
std::uintptr_t ClassData_0x698e98();  // .PAVCTimeout@Win32@@
std::uintptr_t ClassData_0x699168();  // .?AVCSimpleSurface@DirectX@@
std::uintptr_t ClassData_0x699190();  // .?AVCOffscreenSurface@DirectX@@
std::uintptr_t ClassData_0x6998d8();  // .PAVCLobbyClientError@LobbyClient@@
std::uintptr_t ClassData_0x69a4b0();  // .?AVCTextException@@
std::uintptr_t ClassData_0x69c3a0();  // .PAPAVCAppNotActiveException@DirectX@@
std::uintptr_t ClassData_0x69d010();  // .?AVCPlayer@DirectX@@
std::uintptr_t ClassData_0x69d030();  // .?AVCRemotePlayer@DirectX@@
std::uintptr_t ClassData_0x69d608();  // .?AVCGameRemotePlayer@DirectX@@
std::uintptr_t ClassData_0x69f640();  // .?AVCDrawer@priv@Menus@@
std::uintptr_t ClassData_0x69f908();  // .PAVCFileNotFound@Win32@@
std::uintptr_t ClassData_0x7313f0();  // .?AVexception@@
std::uintptr_t ClassData_0x7a1ce0();  // .?AVCAddress@Lobby@@
std::uintptr_t ClassData_0x7a1d00();  // .?AVCSocketAddress@Lobby@@
std::uintptr_t ClassData_0x7a3380();  // .PAVCDataError@priv@Lobby@@
std::uintptr_t ClassData_0x7a33a8();  // .PAVCSyncError@priv@Lobby@@
std::uintptr_t ClassData_0x7a3cc8();  // .PAVCReparseError@priv@Lobby@@
std::uintptr_t ClassData_0x7a4320();  // .I
std::uintptr_t ClassData_0x7a4330();  // .?AVCStructuredException@Win32@@
std::uintptr_t ClassData_0x7a45a0();  // .PAVCMCIException@Win32@@
}  // namespace s3re::game
