#pragma once

// The records of C++ exceptions and type information the game's code names: what a throw passes, a catch and a
// dynamic_cast compare with. Each is the original's address for the reader, and at run time the record of our
// own C++ type (msvc6/class_data.h).

#include "common/word_size.h"
#include "msvc6/class_data.h"

#include <cstdint>

// S3RE_CLASS_RECORD(Type, kName, address)
#define S3RE_CLASS_RECORD(type, name, address) inline const type* const name = reinterpret_cast<const type*>(S3RE_CLASS_DATA(address))

namespace s3re::msvc6 {
struct ThrowInfo;  // msvc6/exception_data.h
namespace rtti {
struct TypeDescriptor;  // msvc6/rtti.h
}
}  // namespace s3re::msvc6

namespace s3re::game {

// _ThrowInfo records passed to _CxxThrowException.
namespace throw_info {
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCAssertmentFailed, 0x68edf0);
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCOutOfMemory, 0x682f58);
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCDataError, 0x68bfd0);
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCSyncError, 0x68c170);  // Lobby::priv::CSyncError*
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCSocketError, 0x689b98);  // Lobby::CSocketError*
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kDirectDrawException, 0x66a698);
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kDirectPlayException, 0x681e60);
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kDirectSoundException, 0x682dc8);  // DirectX::CDirectSoundException*
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kAppNotActiveException, 0x67aee8);  // DirectX::CAppNotActiveException*
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCTimeoutPointer, 0x674f38);  // Win32::CTimeout* (thrown by the queue waits)
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCFileNotFoundPointer, 0x67b828);  // Win32::CFileNotFound* (CFile::Open)
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCReparseErrorPointer, 0x68d148);  // Lobby::priv::CReparseError* (session-r17)
// session 58 (wip/framework-errors)
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCHResultPointer, 0x68ea98);       // Win32::CHResult* (ThrowWin32Error, ThrowHResult)
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCMCIExceptionPointer, 0x68ec98);  // Win32::CMCIException* (ThrowMCIError)
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCMMExceptionPointer, 0x682f68);   // Win32::CMMException* (ThrowMMError)
// wip/logic-r8
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCEventQueueOverflowPointer, 0x66ed88);  // CEventQueueOverflow* (MessageQueue::Push)
// wip/console-r9
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kDirectInputException, 0x681ac0);  // DirectX::CDirectInputException* (0x5b9bb0)
// libs-r10: thrown by value by std::bitset::_Xran and the _Doraise virtuals
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kStdOutOfRange, 0x67ef00);  // std::out_of_range
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kStdLogicError, 0x67ef78);  // std::logic_error
// libs-r11: the credits code's cmy::exceptions::Exception, thrown by value (1 byte, never initialized)
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCmyException, 0x680a10);
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kStdLengthError, 0x690650);  // std::length_error (its _Doraise)
// libs-r13: PaintLib's CTextException, thrown by value (CPicDecoder::raiseError)
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCTextException, 0x680e88);
// framework-r11: what CWindowedApp::OnException rethrows (framework/win32_app_start.cpp)
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCExceptionPointer, 0x68e728);  // Win32::CException*
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kInt, 0x68e718);                // int
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kChar, 0x68e708);               // char
// framework-r12: Win32::TranslateStructuredException throws a CStructuredException by value
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCStructuredException, 0x68e880);
// r20-part5: CLobbySession::GetLobbyServer's throw
S3RE_CLASS_RECORD(msvc6::ThrowInfo, kCLobbyClientErrorPointer, 0x683540);  // LobbyClient::CLobbyClientError*
}  // namespace throw_info

// Type descriptors (catch types).
namespace type_descriptor {
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCTimeoutPointer, 0x698e98);  // ".PAVCTimeout@Win32@@" (ExecuteCommands' catch)
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCAppNotActiveExceptionPointer, 0x698dd0);  // ".PAVCAppNotActiveException@DirectX@@" (CGameDrawThread::Step's catch)
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCHResultPointer, 0x6968d8);  // ".PAVCHResult@Win32@@" (CMapFileStream's catches)
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCFileNotFoundPointer, 0x69f908);  // ".PAVCFileNotFound@Win32@@" (CMapFileStream::Open)
// ".PAVCDirectSoundException@DirectX@@" (CSoundData::Open's and Restore's catches)
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCDirectSoundExceptionPointer, 0x697510);
// wip/dialog-r8 batch: dynamic_cast operands of the CListView cell getters and CScreenGroup::PushModal.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCScreenElement, 0x6976a0);  // ".?AVCScreenElement@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCEditControl, 0x697ce0);    // ".?AVCEditControl@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCStaticText, 0x697fa8);     // ".?AVCStaticText@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCImageButton, 0x697e60);    // ".?AVCImageButton@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCStaticFrame, 0x698230);    // ".?AVCStaticFrame@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCUpDown, 0x698750);         // ".?AVCUpDown@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCScreenGroup, 0x697960);    // ".?AVCScreenGroup@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCControl, 0x697cb8);        // ".?AVCControl@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCProgressBar, 0x6987f0);    // ".?AVCProgressBar@@"
// wip/landscape-r8: ".PAVCDirectDrawException@DirectX@@" (CDrawer::DoFlip's catch around the vertical-blank wait)
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCDirectDrawExceptionPointer, 0x695e78);
// wip/dialog-r12: ".PAVCException@Win32@@" (CDrawThread::OnStart's third catch)
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCWin32ExceptionPointer, 0x695e30);
// wip/console-r9: the catches of GameConfig::DetectDirectX 0x411540
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCDirectInputExceptionPointer, 0x695ce8);  // ".PAVCDirectInputException@DirectX@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCDirectPlayExceptionPointer, 0x697540);   // ".PAVCDirectPlayException@DirectX@@"
// wip/drawer-r9: ".PAPAVCAppNotActiveException@DirectX@@" (CMouseSurface::SetPosition's catch)
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCAppNotActiveExceptionPointerPointer, 0x69c3a0);
// wip/listview-r10: dynamic_cast operands of the CListView cell setters.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCTextButton, 0x697eb0);               // ".?AVCTextButton@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCStaticImage, 0x698210);              // ".?AVCStaticImage@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCStaticColorIndexedFrame, 0x698250);  // ".?AVCStaticColorIndexedFrame@@"
// wip/drawer-r10: CDrawer::InitSurfaces' dynamic_cast of its back surface
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCSimpleSurface, 0x699168);     // ".?AVCSimpleSurface@DirectX@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCOffscreenSurface, 0x699190);  // ".?AVCOffscreenSurface@DirectX@@"
// wip/dialog-r11: CStaticSurface's dynamic_cast of the dialog surface's DirectDraw object.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCDirectDraw, 0x698298);  // ".?AVCDirectDraw@DirectX@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCGameDrawer, 0x6982c0);  // ".?AVCGameDrawer@DirectX@@"
// framework-r12: the dynamic_cast of CThread::HandleUnhandledException 0x60e5e0.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCThread, 0x695bd0);               // ".?AVCThread@Win32@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCMessagedThread, 0x695b18);       // ".?AVCMessagedThread@Win32@@"
// wip/net-r14: NetSession::RememberRemotePlayer 0x4714d0's dynamic_cast.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kDirectXCPlayer, 0x69d010);            // ".?AVCPlayer@DirectX@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kDirectXCGameRemotePlayer, 0x69d608);  // ".?AVCGameRemotePlayer@DirectX@@"
// wip/netdialogs-r15: dynamic_cast operand of the menu thread.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kMenusCDrawer, 0x69f640);  // ".?AVCDrawer@priv@Menus@@"
// lobbyclient-r15: the catches of CHelperThread::OnIdle 0x5c4520.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCSocketErrorPointer, 0x697570);  // ".PAVCSocketError@Lobby@@"
// netdialogs-r17: CLoadGameDialog::OnTabButton 0x47a7d0's dynamic_cast.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCButton, 0x697e48);  // ".?AVCButton@@"
// r18-part7
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCMCIExceptionPointer, 0x7a45a0);  // Win32::CMCIException* (catch in CCDAudio::Init)
// r19-part6: CLobbySession::OnConnectionClosed 0x5cc840's dynamic_cast.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kLobbyCAddress, 0x7a1ce0);        // ".?AVCAddress@Lobby@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kLobbyCSocketAddress, 0x7a1d00);  // ".?AVCSocketAddress@Lobby@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCLobbyClientErrorPointer, 0x6998d8);  // ".PAVCLobbyClientError@LobbyClient@@" (CLogonStatusDialog::OnPoll)
// r20-part3: CNetThread::UpdatePlayerPresence 0x46e290's dynamic_cast target.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kDirectXCRemotePlayer, 0x69d030);  // ".?AVCRemotePlayer@DirectX@@"
// r20-part2: CLobbyDialog::LoadBanner 0x4489d0's catch (by value).
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCTextException, 0x69a4b0);  // ".?AVCTextException@@"
// r21-part4: the catches of CLobbyProtocol::ReceiveData 0x6075b0.
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCDataErrorPointer, 0x7a3380);     // ".PAVCDataError@priv@Lobby@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCSyncErrorPointer, 0x7a33a8);     // ".PAVCSyncError@priv@Lobby@@"
S3RE_CLASS_RECORD(msvc6::rtti::TypeDescriptor, kCReparseErrorPointer, 0x7a3cc8);  // ".PAVCReparseError@priv@Lobby@@"
}  // namespace type_descriptor

}  // namespace s3re::game
