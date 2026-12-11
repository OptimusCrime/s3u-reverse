#pragma once

// Strings in S3.EXE's data that our replacements pass on: DebugLog format
// strings, exception texts, source file names. One declaration per string,
// the only place its address appears (game/global_access.h); the text is in
// the comment (German ones translated in re/source_files.md where useful).
// The original passes these pointers, so our code passes the same ones.

#include "game/global_access.h"

namespace s3re::game::texts {

// ------------------------------------------------------------ general
inline constexpr GameText kEmpty{0x7a7868};      // "" (assigned instead of a null C string)
inline constexpr GameText kNewline{0x699000};    // "\n"
inline constexpr GameText kFullStop{0x6974a4};   // "."
inline constexpr GameText kCommaLine{0x7a2a34};  // ", line "
inline constexpr GameText kCommaFile{0x7a2a3c};  // ", file "
inline constexpr GameText kAssertmentFailed{0x7a4758};  // "Assertment failed: "
inline constexpr GameText kNotEnoughMemoryAt{0x7a4694};  // "Not enough memory at "

// ------------------------------------------------------------ Win32\*.cpp
// The VERIFY expressions and files Win32\Mapping.cpp and Win32\Detach.cpp
// pass to Win32::ThrowWin32Error / ThrowHResult.
inline constexpr GameText kMappingFile{0x7a4f7c};           // "E:\Siedler3\Win32\Mapping.cpp"
inline constexpr GameText kDetachFile{0x7a5080};            // "E:\Siedler3\Win32\Detach.cpp"
inline constexpr GameText kFileHandleValid{0x7a4f5c};       // "hFile != INVALID_HANDLE_VALUE"
inline constexpr GameText kRetvalNotFalse{0x7a4f9c};        // "bRetval != FALSE"
inline constexpr GameText kRetvalValid{0x7a4fec};           // "dwRetval != 0xffffffff"
// "(dwRetval != 0xffffffff) && (GetLastError () != NO_ERROR)"
inline constexpr GameText kRetvalValidHigh{0x7a4fb0};
inline constexpr GameText kMappingNotNull{0x7a5054};        // "hMapping != NULL"
inline constexpr GameText kBaseAddressNotNull{0x7a5068};    // "lpBaseAddress != NULL"
inline constexpr GameText kFalse{0x7a2b50};                 // "false"
inline constexpr GameText kErrorCheck{0x697024};            // "error check"

// ------------------------------------------------------------ Dirk\*.cpp
inline constexpr GameText kClanPackLog{0x69f898};       // "CLAN-Pack %i %s"
inline constexpr GameText kPathingFile{0x69f9dc};       // "E:\Siedler3\Dirk\Pathing.cpp"
inline constexpr GameText kShouldManage{0x69f9bc};      // "Das solltest du schon schaffen"
inline constexpr GameText kUnsupportedSectorType{0x69f9fc};  // "Unsupported SectorType"
inline constexpr GameText kInvalidArea{0x69fb04};       // "Invalid area"
inline constexpr GameText kInvalidAngle{0x69fb2c};      // "Invalid angle selection"
inline constexpr GameText kRightWallNoDirection{0x69fad8};  // "PATH: Rightwall, No Direction %i %i %i %i"
inline constexpr GameText kRightWallNoWay{0x69fab4};        // "PATH: Rightwall, No way %i %i %i %i"
inline constexpr GameText kRightWallNoAngle{0x69fa8c};      // "PATH: Right wall, no angle %i %i %i %i"
inline constexpr GameText kLeftWallNoDirection{0x69fa60};   // "PATH: Leftwall, no direction %i %i %i %i"
inline constexpr GameText kLeftWallNoWay{0x69fa3c};         // "PATH: Leftwall, no way  %i %i %i %i"
inline constexpr GameText kLeftWallNoAngle{0x69fa14};       // "PATH: Leftwall, no angle %i %i %i %i"
inline constexpr GameText kSaveGamesFile{0x69fcd4};     // "E:\Siedler3\Dirk\SaveGames.cpp"
inline constexpr GameText kChunkName{0x69fccc};         // "lpChunk" (CMapFile::GetChunk's allocation)
inline constexpr GameText kNewChunkName{0x69fcf4};      // "newchunk" (CMapFile::AddChunk's allocation)
inline constexpr GameText kTempName{0x69fd00};          // "lpTemp" (CMapFile::WriteChunk*'s allocations)
inline constexpr GameText kInvalidFileType{0x69fc38};   // "LOAD: Invalid filetype %i %i"
// CGameData::LoadMap (0x4fd540)
inline constexpr GameText kLoadingMap{0x6a5dbc};            // "Loading map..."
inline constexpr GameText kWorldsize{0x6a5dac};             // "Worldsize: %u"
inline constexpr GameText kDeletingBuildingBits{0x6a5d90};  // "Deleting Building-Bits..."
inline constexpr GameText kSettingAllSectors{0x6a5d6c};     // "Setting all sectors for loaded Map"
inline constexpr GameText kLoadingBuildings{0x6a5d54};      // "Loading buildings..."
inline constexpr GameText kAmountOfBuildings{0x6a5d3c};     // "Amount of buildings: %u"
// "Gebäude Typ %u    x,y  %u %u    mapowner %u gameowner %u" (building type, position, map and game owner)
inline constexpr GameText kBuildingTypeAt{0x6a5d00};
inline constexpr GameText kLoadingSettlers{0x6a5cec};       // "Loading settlers..."
inline constexpr GameText kAmountOfSettlers{0x6a5cd4};      // "Amount of settlers: %u"
inline constexpr GameText kLoadingPiles{0x6a5cc0};          // "Loading piles..."
inline constexpr GameText kAmountOfPiles{0x6a5cac};         // "Amount of piles: %u"
inline constexpr GameText kRaceChanged{0x6a5c84};           // "xxx race changed #%u - BuildingType %u"
inline constexpr GameText kRaceNotChanged{0x6a5c58};        // "xxx race NOT changed #%u - BuildingType %u"
// CGameData::PlaceTown (0x506cf0) and AddPlayerTowns (0x5074b0)
inline constexpr GameText kPlacingTown{0x6a6250};           // "placing town: %u at: %u,%u"
inline constexpr GameText kPlacingPlayer{0x6a6390};         // "Placing player %u"
inline constexpr GameText kPositionFound{0x6a636c};         // "Position gefunden nach %u Versuchen" (found after %u attempts)
inline constexpr GameText kMirrorPositionFound{0x6a62d0};   // "Mirror-Position gefunden nach %u Versuchen"
inline constexpr GameText kQuadMirrorPositionFound{0x6a62a0};    // "Quad-Mirror Position gefunden nach %u Versuchen"
inline constexpr GameText kTripleMirrorPositionFound{0x6a626c};  // "Triple-Mirror-Position gefunden nach %u Versuchen"
// "fct AddPlayerTowns: Konnte keine Zufallsposition finden" (could not find a random position)
inline constexpr GameText kNoRandomPosition{0x6a6334};
// "fct AddPlayerTowns: Konnte keine Kreisposition finden" (could not find a circle position)
inline constexpr GameText kNoCirclePosition{0x6a62fc};
// CLogicThread::LoadSaveGame (0x508fa0)
inline constexpr GameText kSavefileVersion{0x6a659c};         // "Savefile Version : %d"
inline constexpr GameText kLoadingVictoryConditions{0x6a6574};  // "LoadGame: loading VictoryConditions..."
inline constexpr GameText kLoadingPlayerColors{0x6a6550};     // "LoadGame: loading PlayerColors..."
inline constexpr GameText kClearingPlayerColors{0x6a652c};    // "LoadGame: clearing PlayerColors..."
inline constexpr GameText kLoadingProdStat{0x6a6508};         // "LoadGame: loading ProdStatArray..."
inline constexpr GameText kClearingProdStat{0x6a64e4};        // "LoadGame: clearing ProdStatArray..."
inline constexpr GameText kLoadingObjective{0x6a64bc};        // "LoadGame: loading NewGameObjective..."
inline constexpr GameText kClearingObjective{0x6a6494};       // "LoadGame: clearing NewGameObjective..."
inline constexpr GameText kLoadingObjectiveTimeout{0x6a6464};   // "LoadGame: loading NewGameObjectiveTimeout..."
inline constexpr GameText kClearingObjectiveTimeout{0x6a6434};  // "LoadGame: clearing NewGameObjectiveTimeout..."
inline constexpr GameText kDroppedEco{0x6a641c};              // "LOAD: Dropped eco %i"
// CLogicThread::SaveGame (0x509980): the folders, the source file and the
// out-of-memory labels of the chunk buffers (the chunks' original names).
inline constexpr GameText kSaveFolder{0x6a66bc};              // "Save"
inline constexpr GameText kSaveMultiFolder{0x69e6dc};         // "Save\Multi"
inline constexpr GameText kSaveFolderPrefix{0x69ec30};        // "Save\"
inline constexpr GameText kSaveGamePattern{0x69ec44};         // "Save\*.sav" (CLoadGameDialog::FillSaveGameList)
inline constexpr GameText kGameDataSaveFile{0x6a6698};        // "E:\Siedler3\Volker\GameDataSave.cpp"
inline constexpr GameText kSaveLabelDesc{0x6a6690};           // "desc" (chunk 0)
inline constexpr GameText kSaveLabelGeneral{0x6a6688};        // "general" (1)
inline constexpr GameText kSaveLabelEvents{0x6a6680};         // "events" (2)
inline constexpr GameText kSaveLabelSectors{0x6a6678};        // "sectors" (4)
inline constexpr GameText kSaveLabelPlayer{0x6a6670};         // "player" (6)
inline constexpr GameText kSaveLabelSettler{0x6a6668};        // "settler" (7)
inline constexpr GameText kSaveLabelBuildings{0x6a665c};      // "buildings" (8)
inline constexpr GameText kSaveLabelPiles{0x6a6654};          // "piles" (9)
inline constexpr GameText kSaveLabelDiggerTab{0x6a6648};      // "diggertab" (10)
inline constexpr GameText kSaveLabelActiveSettlers{0x6a6638};  // "activesettlers" (12)
inline constexpr GameText kSaveLabelTrade{0x6a6630};          // "trade" (13)
inline constexpr GameText kSaveLabelTimer{0x6a6628};          // "timer" (14)
inline constexpr GameText kSaveLabelMessages{0x6a661c};       // "messages" (15)
inline constexpr GameText kSaveLabelWarMap{0x6a6614};         // "warmap" (16)
inline constexpr GameText kSaveLabelVictoryConditions{0x6a6600};  // "GCVictoryConditions" (0x18)
inline constexpr GameText kSaveLabelPlayerColors{0x6a65f0};   // "GCPlayerColors" (0x19)
inline constexpr GameText kSaveLabelProdStat{0x6a65e4};       // "GCProdStat" (0x1c)
inline constexpr GameText kSaveLabelObjective{0x6a65d0};      // "GCNewGameObjective" (0x1d)
inline constexpr GameText kSaveLabelObjectiveTimeout{0x6a65b4};  // "GCNewGameObjectiveTimeout" (0x1f)
// CLogicThread::SaveGameToSlot (0x50ac40): the savegame names.
inline constexpr GameText kSlotSaveName{0x6a66d4};            // "slot%2i.sav"
inline constexpr GameText kMultiplayerSaveName{0x6a66c4};     // "Multi	emp.mps"
// GameSettings::SaveSetup (0x433490)
inline constexpr GameText kSavingLocalPlayerId{0x6995bc};     // "CFG: Saving local player id %i"
// CGameData::ChooseNewGameObjectives (0x4ffbc0)
inline constexpr GameText kNgoTimeoutNew{0x6a5f38};  // "*** NGO TimeOut: %u min (new) ***"
// Dirk::CPlayer::LogSlot (0x4a01c0)
inline constexpr GameText kSlotLog{0x69f974};  // "SLOT: Ids: %i %x Version: %i Team: %i Type: %i Nation: %i Clan: %i %s"
inline constexpr GameText kProtocolFile{0x7a34fc};      // "E:\Siedler3\Dirk\protocol.cpp"
inline constexpr GameText kNewDataName{0x7a3570};       // "lpNewData"
inline constexpr GameText kDuringResize{0x7a355c};      // "PROT: During Resize"
inline constexpr GameText kDuringAppend{0x7a3548};      // "PROT: During Append"
// r21-part4: CLobbyProtocol's receive side (net/protocol_receive.cpp)
inline constexpr GameText kProtocolNotClosed{0x7a3fdc};      // "! GetPlayerProtocol (lpFrom).ConnectionClosed ()"
inline constexpr GameText kFilterMessageBegin{0x7a3fb8};     // "MsgHandler.FilterMessageBegin (msg)"
inline constexpr GameText kNeedsExistingProtocol{0x7a3f8c};  // "Message type requires existing protocol %i"
inline constexpr GameText kFilterMessage{0x7a3f60};          // "MsgHandler.FilterMessage (msg, vMsgs [i])"
inline constexpr GameText kFilterMessageEnd{0x7a3f3c};       // "MsgHandler.FilterMessageEnd (msg)"
inline constexpr GameText kMsgIdGuaranteed{0x7a3f1c};        // "iMsgId != iMsgIdUnguaranteed"
inline constexpr GameText kMsgIdIs1{0x7a3f10};               // "iMsgId == 1"
// "PROT: OpenConnection can only be delivered in message with id 1, got id %i"
inline constexpr GameText kOpenConnectionNeedsId1{0x7a3ec4};
inline constexpr GameText kGotDataError{0x7a3e94};           // "Got an data error from %s. Message parsed to %u"
// wip/lobby-r14: Dirk\Lobby.cpp (net/lobby_message_handler.cpp, net/lobby_winsock.cpp)
inline constexpr GameText kLobbyFile{0x7a2358};  // "E:\Siedler3\Dirk\Lobby.cpp"
// wip/lobby-r15: the size checks of the lobby messages' field getters (net/lobby_message_fields.cpp)
// "GetSize () == sizeof (MsgHeader) + sizeof (int) + sizeof (unsigned int)"
inline constexpr GameText kSizeIsHeaderIntUint{0x7a23b8};
// "GetSize () > sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (DPID)"
inline constexpr GameText kSizeAboveHeaderUintDpid{0x7a2420};
// "GetSize () > sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int)"
inline constexpr GameText kSizeAboveHeaderTwoUints{0x7a2468};
// "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int)"
inline constexpr GameText kSizeIsHeaderTwoUints{0x7a2584};
// "GetSize () > sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int) " (with a trailing space)
inline constexpr GameText kSizeAboveHeaderTwoUintsSpace{0x7a2600};
// "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (DPID)"
inline constexpr GameText kSizeIsHeaderUintDpid{0x7a26a0};
// "GetSize () > sizeof (MsgHeader) + 3*sizeof (unsigned int)"
inline constexpr GameText kSizeAboveHeaderThreeUints{0x7a2750};
// Lobby::CSocketError (net/lobby_socket_error.cpp)
inline constexpr GameText kHostNotNull{0x7a29f0};   // "host != NULL"
inline constexpr GameText kWinsockError{0x7a2a24};  // "Winsock Error #"
// Lobby::CUDPSession (net/lobby_udp_session.cpp)
inline constexpr GameText kRetvalZero{0x7a2adc};            // "retval == 0"
inline constexpr GameText kSocketValid{0x7a2ae8};           // "sock != INVALID_SOCKET"
inline constexpr GameText kRetvalNotSocketError{0x7a2b00};  // "retval != SOCKET_ERROR"
inline constexpr GameText kNoDataReady{0x7a2b2c};           // "No data ready for read on socket"
inline constexpr GameText kWsock32Dll{0x7a29e4};  // "wsock32.dll"
// Lobby::CWinsockLoader's entry point names (GetProcAddress), in load order.
inline constexpr GameText kWsSocket{0x7a29dc};           // "socket"
inline constexpr GameText kWsBind{0x7a29d4};             // "bind"
inline constexpr GameText kWsGetSockName{0x7a29c8};      // "getsockname"
inline constexpr GameText kWsHtonl{0x7a29c0};            // "htonl"
inline constexpr GameText kWsHtons{0x7a29b8};            // "htons"
inline constexpr GameText kWsInetAddr{0x7a29ac};         // "inet_addr"
inline constexpr GameText kWsNtohs{0x7a29a4};            // "ntohs"
inline constexpr GameText kWsInetNtoa{0x7a2998};         // "inet_ntoa"
inline constexpr GameText kWsWSAGetLastError{0x7a2988};  // "WSAGetLastError"
inline constexpr GameText kWsGetHostByName{0x7a2978};    // "gethostbyname"
inline constexpr GameText kWsWSAStartup{0x7a296c};       // "WSAStartup"
inline constexpr GameText kWsWSACleanup{0x7a2960};       // "WSACleanup"
inline constexpr GameText kWsCloseSocket{0x7a2954};      // "closesocket"
inline constexpr GameText kWsShutdown{0x7a2948};         // "shutdown"
inline constexpr GameText kWsSendTo{0x7a2940};           // "sendto"
inline constexpr GameText kWsRecvFrom{0x7a2934};         // "recvfrom"
inline constexpr GameText kWsSelect{0x7a292c};           // "select"
// The protocol messages' checks (net/protocol_messages.cpp)
inline constexpr GameText kDataAccessError{0x7a351c};    // "LOB: Data access error! iIndex %i iUsed %i"
inline constexpr GameText kIndexBelowUsed{0x7a34ec};     // "iIndex < iUsed"
inline constexpr GameText kDataLengthAtLeast4{0x7a37d4};  // "data.Length () >= 4"
// "PROT: Die Nachricht umfaßt nicht mindestens den Header. %i" (the message is shorter than its header)
inline constexpr GameText kMessageWithoutHeader{0x7a3844};
inline constexpr GameText kHeaderSizeAtLeast4{0x7a37bc};  // "GetHeader ().Size >= 4"
inline constexpr GameText kSizeCoversRead{0x7a37e8};      // "GetSize () >= pos + iSize"
inline constexpr GameText kDatasizeWithinMax{0x7a37a4};   // "iDatasize <= iMaxSize"
inline constexpr GameText kInvalidMessageLength{0x7a3710};  // "Ungültige Länge der Nachricht %i %i" (invalid message length)
// "(GetSize () - sizeof (MsgHeader)) == sizeof (unsigned int)"
inline constexpr GameText kMessageIdPayloadSize{0x7a38a4};
// "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int)"
inline constexpr GameText kDwordPayloadSize{0x7a26ec};
// "GetSize () >= pos + (retval.length () + 1) * sizeof (_TCHAR)"
inline constexpr GameText kSizeCoversString{0x7a3804};
inline constexpr GameText kAnimationNotFound{0x7a2e9c};  // "GFX: Animation not found %u:%u"
inline constexpr GameText kColorIndexedAnimationNotFound{0x7a2ebc};  // "GFX: ColorIndexedAnimation not found %u:%u"
inline constexpr GameText kShadowAnimationNotFound{0x7a2ee8};  // "GFX: ShadowAnimation not found %u:%u"
inline constexpr GameText kGraphicsDataFile{0x7a2ca4};   // "E:\Siedler3\Dirk\graphicsdata.cpp"
// CGraphicsData (Dirk\graphicsdata.cpp; the loader, gfx_loader.cpp)
inline constexpr GameText kLpMapping{0x7a2c94};          // "lpMapping [i]" (the constructor's out-of-memory check)
inline constexpr GameText kLpFile{0x7a2d5c};             // "lpFile" (Open's out-of-memory check)
inline constexpr GameText kDwResultNotZero{0x7a2cc8};    // "dwResult != 0" (GetCurrentDirectoryA)
inline constexpr GameText kBResult{0x696fec};            // "bResult" (SetCurrentDirectoryA, FindClose)
inline constexpr GameText kSiedler3Prefix{0x7a2d98};     // "siedler3_"
inline constexpr GameText kSiedler3Pattern{0x7a2dac};    // "siedler3_??."
inline constexpr GameText kDatExtension{0x7a2da4};       // ".dat"
inline constexpr GameText kGfxFolder{0x7a2d94};          // "Gfx"
inline constexpr GameText kDotGfxFolder{0x7a2d8c};       // ".\Gfx"
inline constexpr GameText kParentFolder{0x7a2d88};       // ".."
inline constexpr GameText kGfxPreparingDetach{0x7a2d64};  // "GFX: Preparing DAT files for detach"
inline constexpr GameText kGfxDetaching{0x7a2e70};       // "GFX: Detaching DAT files from medium ..."
inline constexpr GameText kWrongGfxFile{0x7a2d44};       // "Falsche Gfx-Datei %i" (wrong graphics file)
// "Wenn man Ctrl-C beim Assemblerlauf drückt, bekommt man halt ungültige
// DAT-Dateien" (press Ctrl-C while the assembler runs and you get invalid
// DAT files): the assertion text of a file whose magic is 0x1404.
inline constexpr GameText kGfxHeaderAssert{0x7a2cf0};
inline constexpr GameText kGfxPixelFormatAssert{0x7a2cd8};  // "Unsupported Pixelformat"
inline constexpr GameText kInvalidShadowMethod{0x7a2f10};  // "GFX: Invalid shadow method"
inline constexpr GameText kDDBltName{0x7a01e0};         // "CSurface::DDBlt"
inline constexpr GameText kDDBltFastName{0x7a01f0};     // "CSurface::DDBltFast"

// DirectX::CDirectSound and its buffers (directx_sound.cpp): DLL names and
// the "where" names CheckDSResult puts into the exceptions.
inline constexpr GameText kDsoundDll{0x7a0e58};             // "dsound.dll"
inline constexpr GameText kDirectSoundCreate{0x7a0e2c};     // "DirectSoundCreate"
inline constexpr GameText kDSConnect1{0x7a0e40};            // "CDirectSound::Connect.1"
inline constexpr GameText kDSConnect2{0x7a0e14};            // "CDirectSound::Connect.2"
inline constexpr GameText kDSConnect3{0x7a0dfc};            // "CDirectSound::Connect.3"
inline constexpr GameText kDSCreateSoundBuffer{0x7a0ebc};   // "CDirectSound::DSCreateSoundBuffer"
inline constexpr GameText kDSDuplicateSoundBuffer{0x7a0e64};  // "CDirectSound::DSDuplicateSoundBuffer"
inline constexpr GameText kDSGetStatus{0x7a0ee0};           // "CDirectSoundBuffer::DSGetStatus"
inline constexpr GameText kDSRestore{0x7a0f00};             // "CDirectSoundBuffer::DSRestore"
inline constexpr GameText kDSGetVolume{0x7a0f20};           // "CDirectSoundBuffer::DSGetVolume"
inline constexpr GameText kDSUnknownError{0x7a0d90};        // "Unknown Error Code"
// DirectX\Dsound.cpp: the effect classes (framework/directx_sound_effect.cpp,
// directx_sound_files.cpp)
inline constexpr GameText kMemoryMappedFile{0x7a0fe0};      // "memory mapped file" (CMemorySoundFile's name)
inline constexpr GameText kDirectSoundError{0x7a0d6c};      // "DirectSound Error "
inline constexpr GameText kOcurredAt{0x7a0d80};             // " ocurred at "
inline constexpr GameText kTempBuffer{0x7a1178};            // "TempBuffer"
inline constexpr GameText kDsoundCppFile{0x7a1184};         // "E:\Siedler3\DirectX\Dsound.cpp"
inline constexpr GameText kDSLock{0x7a115c};                // "CDirectSoundBuffer::DSLock"
inline constexpr GameText kDSUnlock{0x7a113c};              // "CDirectSoundBuffer::DSUnlock"
inline constexpr GameText kDSSetPan{0x7a128c};              // "CDirectSoundBuffer::DSSetPan"
// Win32\cdaudio.cpp (framework/win32_cdaudio.cpp)
inline constexpr GameText kCDSetTimeFormatError{0x7a4ad0};  // "CD: Error during SetTimeFormat: %u"
inline constexpr GameText kCDStopError{0x7a4b10};           // "CD: Error during stop: %u"
inline constexpr GameText kCDGetTrackCountError{0x7a4b2c};  // "CD: Error during GetTrackCount: %u"
// session 58 (wip/framework-errors)
inline constexpr GameText kCDPlayError{0x7a4af4};   // "CD: Error during play: %u"
inline constexpr GameText kCDAudioFile{0x7a4a60};   // "E:\Siedler3\Win32\cdaudio.cpp"
inline constexpr GameText kCDAudioDevice{0x7a4a80};  // "cdaudio" (the MCI device type)
inline constexpr GameText kCDOpenError{0x7a4a48};     // "CD: Error during open: " (r18-part7)

// CSoundData (Dirk\SoundData.cpp; the sound loader, sound/sound_data.cpp)
inline constexpr GameText kSoundDataFile{0x7a3120};        // "E:\Siedler3\Dirk\SoundData.cpp"
inline constexpr GameText kSndFolder{0x7a3230};            // "Snd"
inline constexpr GameText kDotSndFolder{0x7a3228};         // ".\Snd"
inline constexpr GameText kSndPreparingDetach{0x7a3204};   // "SND: Preparing DAT files for detach"
inline constexpr GameText kSndDetaching{0x7a3314};         // "SND: Detaching DAT files from medium ..."
inline constexpr GameText kDSCannotCreate{0x7a32f0};       // "DSOUND: Cannot create DSound object"
inline constexpr GameText kDSSetCooperativeLevel{0x7a32cc};  // "CDirectSound::DSSetCooperativeLevel"
inline constexpr GameText kDSNoPriorityLevel{0x7a32a0};    // "DSOUND: Cannot optain priority coop level"
inline constexpr GameText kDSSetFormat{0x7a3270};          // "CPrimaryBuffer::DSSetFormat"
// "DSOUND: PrimaryBuffer is not capable of requested format"
inline constexpr GameText kDSFormatNotCapable{0x7a3234};
inline constexpr GameText kDSPlay{0x7a1250};                // "CDirectSoundBuffer::DSPlay"
inline constexpr GameText kDSSetVolume{0x7a126c};           // "CDirectSoundBuffer::DSSetVolume"
inline constexpr GameText kInvalidSoundFormat{0x7a328c};    // "Invalid soundformat"
inline constexpr GameText kLpPrimary{0x6991c0};             // "lpPrimary"
inline constexpr GameText kDSCannotRestore{0x7a31dc};       // "DSOUND: Cannot restore DSound object"
inline constexpr GameText kLpEffectBuffer{0x7a336c};        // "lpEffectBuffer"
inline constexpr GameText kGetEffectException{0x7a3340};    // "Exception during CSoundData::GetEffect (%x)"

// ------------------------------------------------------------ simulation (DebugLog formats)
inline constexpr GameText kGameDataInitialisingDone{0x6a5c38};  // "*** GAMEDATA Initialising done" (CGameData::FinishInitialising)
inline constexpr GameText kSectorsDone{0x72ff08};               // "sectors done" (CGameData::InitTileShadesAndMapEdge)
// Buildings
inline constexpr GameText kStartCrushing{0x6a5824};     // "Start crushing nr. %u art %u"
inline constexpr GameText kCampaign70NoCrush{0x6a57f8};  // "Campaign 70: Building must not be crushed!"
inline constexpr GameText kCrush1{0x6a57f0};            // "crush1"
inline constexpr GameText kCrush2{0x6a57e8};            // "crush2"
inline constexpr GameText kCrush3{0x6a57e0};            // "crush3"
inline constexpr GameText kCrush4{0x6a57d8};            // "crush4"
inline constexpr GameText kCrush5{0x6a57d0};            // "crush5"
inline constexpr GameText kEndOfCrushing{0x6a57c0};     // "End of Crushing"
inline constexpr GameText kDigger{0x6a67d4};            // "digger!"
inline constexpr GameText kBuilder{0x6a67c8};           // "builder!"
inline constexpr GameText kBuildingNotInRange{0x6a5844};  // "DestroyBuilding: Can't find building in range (%u,%u)"
inline constexpr GameText kCannotFindBringers{0x6a6060};  // "TROUBLE: cannot find all people that wanted to bring goods"
inline constexpr GameText kPushingPileInEmptyList{0x6a609c};  // "RemoveStorage: Pushing pile in EmptyList!"
inline constexpr GameText kGoodsOnTheirWay{0x6a5990};   // "%u Waren hierher unterwegs"
inline constexpr GameText kResultAfterReduction{0x6a5970};  // "Ergebnis nach Reduzierung %u"
inline constexpr GameText kBuildingDoneProductionPile{0x6a5908};  // "BuildingDone: Storage.ProductionPile Good = %u"
inline constexpr GameText kPileFoundAtBuilding{0x6a58d8};  // "%u. Warenstapel an Gebaude gefunden! Typ = %u"
inline constexpr GameText kAddBuilding{0x6a58a0};       // "AddBuilding: y = %u - OP1 = %u - OP2 = %u - OP3 = %u"
inline constexpr GameText kIllegalGoodCheck1{0x6a59ac};  // "TROUBLE: illegal goodcheck 1 at building %u %u"
inline constexpr GameText kIllegalGoodCheck2{0x6a59dc};  // "TROUBLE: illegal goodcheck 2 at building %u %u"
inline constexpr GameText kIllegalGoodCheck3{0x6a5a0c};  // "TROUBLE: illegal goodcheck 3 at building %u %u"
inline constexpr GameText kIllegalGoodCheck4{0x6a5a3c};  // "TROUBLE: illegal goodcheck 4 at building %u %u"
inline constexpr GameText kIllegalBuildingOffset{0x6a587c};  // "illegal building offset %u %u %u %u"
inline constexpr GameText kShipProduction{0x6a5950};    // "Schiffsproduktion %u owner %u"
inline constexpr GameText kCentreXY{0x6a5938};          // "centerx,centery = %u,%u"
inline constexpr GameText kBuildGong{0x6a5a6c};         // "Gong bauen - nach SecureProduction (254 wahr gut) byte8 = %u"
// Piles and land
inline constexpr GameText kPileTaken{0x6a6138};         // "Pile %u Taken , eco %u"
inline constexpr GameText kPileDetails{0x6a6150};       // "nr %u  art %u, good %u  x %u y %u"
inline constexpr GameText kPileIncAmountLeaving{0x6a61bc};  // "PileIncAmountLeaving: art = %u - pilno = %u - ..."
inline constexpr GameText kPileIncAmountLeavingBuilding{0x6a6174};  // "PileIncAmountLeaving: Building[i].art = %u - ..."
inline constexpr GameText kPileLost{0x6a6120};          // "Pile %u Lost, eco %u"
inline constexpr GameText kIllegalPileInChangingLand{0x6a60d8};  // "illegal pile in changing land: nr.: %u  amount: %u ..."
inline constexpr GameText kPositionXY{0x6a60c8};        // "(x,y) = (%u,%u)"
inline constexpr GameText kOrderPileFull{0x6a6224};     // "StealGoodFromPile: OrderPile nix mehr frei!"
inline constexpr GameText kPlayerLand{0x6a63a4};        // "Player %u   Land %u  Trees %u  Stone %u ..."
// Settlers
inline constexpr GameText kStepAsideOnSectorZero{0x6a6784};  // "JobNothing/StepAside auf economysector 0   art %u  (x,y) = (%u,%u)"
inline constexpr GameText kTileOwnerDetails{0x6a6740};  // "Owner %u, world[x][y].owner %u, object %u  ecosec %u    worldart %u"
inline constexpr GameText kSettlerOnSectorZero{0x6a6704};  // "Siedler steht auf sector 0, art %u  x,y %u,%u   oldjob %u"
inline constexpr GameText kSpotOutOfMap{0x6a5ffc};      // "Settler tries to reach spot out of map"
inline constexpr GameText kFiveNumbers{0x6a5fec};       // "%u %u %u %u %u"
inline constexpr GameText kNotThere{0x6a5fbc};          // "SnotThere nr: %u  owner %u   art %u   job  %u"
inline constexpr GameText kIllegalSwap{0x6a5f84};       // "TROUBLE: wollte auf illegals Feld wechseln %i %i %i %i"
inline constexpr GameText kIllegalWalkCount{0x6a5f5c};  // "Illegal walkcount vorher %u, Ship %u"
inline constexpr GameText kSearchTarget{0x6a6048};      // "suche Ziel bei %u %u"
inline constexpr GameText kAttackBuilding{0x6a6038};    // "Angriff Gebaeude"
inline constexpr GameText kAttackCatapult{0x6a6024};    // "Angriff Katapult"
inline constexpr GameText kSoldiersLeft{0x6a67fc};      // "TROUBLE ????   Soviele sind ubrig: %u"
inline constexpr GameText kWinsTower{0x6a67dc};         // "Player %u wins tower from %u"
// UpdateSettlers (settler_jobs_*.cpp)
inline constexpr GameText kSettlerOnForeignGround{0x6a5be0};  // "nr. %u art %u owner %u groundowner %u"
inline constexpr GameText kTypeNumber{0x6a5bd0};        // "Typ: %u Nr %u"
inline constexpr GameText kCatapultProduction{0x6a5bb4};  // "Katapultproduktion owner %u"
inline constexpr GameText kShipUnloads{0x6a5ba4};       // "Schiff lädt ab" (ship unloads)
inline constexpr GameText kThiefStealFail{0x6a5b78};    // "Dieb[%u (%u,%u)]: StealGoodFromPile fail!"
inline constexpr GameText kThiefNoPile{0x6a5b34};       // "Dieb[%u (%u,%u)]: SpyTakeGood -> no pile there? so search again! "
inline constexpr GameText kGongProduction{0x6a5b1c};    // "Gongproduktion owner %u"
inline constexpr GameText kDiggerTrouble{0x6a5b04};     // "Digger trouble %u %u"
// Environment and effects
inline constexpr GameText kBuildingHit{0x6a5aec};       // "Gebaeude getroffen %u"
inline constexpr GameText kCatapultHit{0x6a5ad4};       // "Katapult getroffen %u"
inline constexpr GameText kShipSinks{0x6a5ac0};         // "Schiff sinkt !!!"
inline constexpr GameText kShipHit{0x6a5aac};           // "Schiff getroffen %u"
inline constexpr GameText kEffectOverflow{0x730ed4};    // "EFFECT: Effect overflow"
inline constexpr GameText kTooManyColours{0x731278};    // "Error ! zu viele Farben"
inline constexpr GameText kLandscapeDivisionByZero{0x731290};  // "Division durch 0 bei %u %u"
inline constexpr GameText kDoFlipCrash{0x698f38};       // "CRASH in DoFlip %i"
// Spells (godly events)
inline constexpr GameText kManaNeeded{0x7311d0};        // "xxx Godevent mana needed: %u at slot: %u"
inline constexpr GameText kRevealMapDone{0x7310c0};     // "xxx GE done: optionviewall SET"
inline constexpr GameText kExecuteConvertGoods{0x730f90};  // "xxx about to execute EventConvertGoods"
inline constexpr GameText kExecuteGodlyGoods{0x730f68};    // "xxx about to execute EventGodlyGoods"
inline constexpr GameText kExecuteGoodsBan{0x730fe0};      // "xxx about to execute EventGoodsBan"
inline constexpr GameText kExecuteGoodsSummon{0x730fb8};   // "xxx about to execute EventGoodsSummon"
inline constexpr GameText kExecuteTreeCurse{0x731004};     // "xxx about to execute EventTreeCurse"
inline constexpr GameText kExecuteRevealMap{0x731028};     // "xxx about to execute EventRevealMap"
inline constexpr GameText kHelp{0x73104c};                 // "HILFE" ("help"), NextTransformTerrain's assertion
inline constexpr GameText kGodlyEventsFile{0x731054};      // "E:\Siedler3\Volker\GodlyEvents.cpp"
inline constexpr GameText kTreeCurseTreesSet{0x731078};    // "xxx GE: TreeCurse: trees set: %u"
inline constexpr GameText kTreeCurseOffsets{0x73109c};     // "xxx GE: TreeCurse iEventOffset: %u"
inline constexpr GameText kGodlyEventsAssert{0x7310e0};    // "bl\xf6dkopf" (Latin-1, "thickhead": the assert text for a race > 3)
inline constexpr GameText kChangeSettler{0x731154};        // "GOD: EventChangeSettler %i %i %i %i"
inline constexpr GameText kConvertGoodsMax{0x73112c};      // "xxx convert goods iEventMaxObjects: %u"
inline constexpr GameText kGoodStolenAndAdded{0x7310ec};   // "xxx good stolen and new one added: %u"
inline constexpr GameText kCannotStealGood{0x731114};      // "xxx cannot steal good"
inline constexpr GameText kGoodsBanMax{0x7311ac};          // "xxx goods ban iEventMaxObjects: %u"
inline constexpr GameText kCannotStealGoodBan{0x731188};   // "xxx cannot steal good (GoodsBan)"
inline constexpr GameText kGoodsPorted{0x731178};          // "xxx ported: %u"
// Random map generator
inline constexpr GameText kCreatingWorld{0x72fef8};     // "creating world"
inline constexpr GameText kErrorTop{0x72fee4};          // "Error top %u %u %u"
inline constexpr GameText kErrorBottom{0x72fecc};       // "Error bottom %u %u %u"
inline constexpr GameText kErrorLeft{0x72feb8};         // "Error left %u %u %u"
inline constexpr GameText kErrorRight{0x72fea0};        // "Error right %u %u %u"
// CLogicThread::ExecuteCommands (Volker\LogicHandleNet.cpp)
inline constexpr GameText kInvalidNetMessage{0x7300fc};  // "Ung\xfcltige Netznachricht: Type: %u" ("invalid network message")
inline constexpr GameText kGodlyEventRange{0x730514};    // "GodlyEvent (ID#)%u GodRange: %u"
inline constexpr GameText kGodlyEventHappened{0x7304cc};  // "Godly Event (ID#)%u happened at %u,%u from priest at %u,%u godrange: %u"
// Formats of the network messages 3..8 (execute_commands_net.cpp)
inline constexpr GameText kMessagePlayerLost{0x730188};      // "Message PlayerLost"
inline constexpr GameText kKillBecauseOfLag{0x730170};       // "LOGIC: Kill wegen lag" ("kill because of lag")
inline constexpr GameText kMessageKillPlayer{0x73015c};      // "Message KillPlayer"
inline constexpr GameText kMessageFilmEnd{0x73014c};         // "Message FilmEnd"
inline constexpr GameText kMessageInGameChat{0x730138};      // "Message InGameChat"
inline constexpr GameText kMessageChecksumFailure{0x730120};  // "Message ChecksumFailure"
// MoveUnits (execute_commands_units.cpp)
inline constexpr GameText kGongAttack{0x730534};         // "GongAttack = true"

// ExecuteCommands: SyncCheck, the multiplayer save, computer players (execute_commands_net.cpp)
inline constexpr GameText kCheckSumPlayer{0x730498};  // "CheckSum player %u = %u - CheckBuffer[%u][%u] = %u"
inline constexpr GameText kDesyncWorld{0x73046c};     // "Desync World!"
inline constexpr GameText kDesyncEconomy{0x73043c};   // "Desync Economy!"
inline constexpr GameText kDesyncTrade{0x730410};     // "Desync Trade!"
inline constexpr GameText kDesyncPile{0x7303e4};      // "Desync Pile!"
inline constexpr GameText kDesyncSettler{0x7303b4};   // "Desync Settler!"
inline constexpr GameText kDesyncBuildings{0x73037c};  // "Desync Buildings!"
inline constexpr GameText kDesync{0x73021c};          // "Desync!"
inline constexpr GameText kStartingMultiplayerSave{0x730360};  // "Starting multiplayersave"
inline constexpr GameText kMultiplayerSaveOk{0x73032c};        // "Multiplayersave was ok! Calling SaveGameCommit()"
inline constexpr GameText kMultiplayerSaveFailed{0x73027c};    // "Multiplayersave failed Calling SaveGameRollBack()"
inline constexpr GameText kDroppedPlayer{0x730200};   // "LOGIC: Dropped player %i %i"
inline constexpr GameText kNewComputer{0x7301e0};     // "Neuer Computer %u bei step %u" ("new computer %u at step %u")
inline constexpr GameText kComputerAssert{0x73019c};  // "lpComputer [r->data [0]]" (assertion text)
inline constexpr GameText kLogicHandleNetFile{0x7301b8};  // "E:\Siedler3\Volker\LogicHandleNet.cpp"
// Wide (UTF-16) texts the logic shows (0x53ba60 builds a wide string from them).
inline constexpr GameText kWideDesyncWorld{0x73047c};      // L"DESYNC World!"
inline constexpr GameText kWideDesyncEconomy{0x73044c};    // L"DESYNC Economy!"
inline constexpr GameText kWideDesyncTrade{0x730420};      // L"DESYNC Trade!"
inline constexpr GameText kWideDesyncPile{0x7303f4};       // L"DESYNC Pile!"
inline constexpr GameText kWideDesyncSettler{0x7303c4};    // L"DESYNC Settler!"
inline constexpr GameText kWideDesyncBuildings{0x730390};  // L"DESYNC Buildings!"
inline constexpr GameText kWideSaveError{0x7302b0};   // L"Error while saving! Check the file attributes and disk space!"
inline constexpr GameText kWideCannotDeleteTemp{0x730224};  // L"Cannot delete the file Save\Multi\Temp.mps!"
// Computer players (Rainer\CompMapWorkerAgent.cpp)
inline constexpr GameText kAiCountResourceDefault{0x733070};  // "RAINER - DEFAULT IN SWITCH CountResourceInOwnersLand"
inline constexpr GameText kAiCountAroundDefault{0x7330a8};  // "RAINER - DEFAULT IN SWITCH CountPlayersResourcesAround"
// Computer players (Rainer\CompDoBuildHouseReq.cpp, the residences condition 0x568890)
inline constexpr GameText kAiResidentialRandom{0x731bf4};  // "RAINER - RESIDENTIAL random wert = %u" (sprintf)
inline constexpr GameText kAiResidentialStage1{0x731bd4};  // "RAINER - RESIDENTIAL Stufe 1 "
inline constexpr GameText kAiResidentialStage2{0x731bb4};  // "RAINER - RESIDENTIAL Stufe 2 "
inline constexpr GameText kAiResidentialStage3{0x731b94};  // "RAINER - RESIDENTIAL Stufe 3 "
// Computer players (Rainer\compGlobs.cpp, CompHouseReq.cpp: ai_force_production.cpp)
inline constexpr GameText kForceProductionOn{0x7325f0};   // "FORCEPRODUCTION AN player: %u, ecosector %u" + newline
inline constexpr GameText kForceProductionOff{0x732620};  // "FORCEPRODUCTION AUS player: %u, ecosector %u" + newline
// "COMP_ForceProduction - EcoSector gehoert nicht dem Spieler !?!" + newline (o-umlaut in the
// binary; the sector isn't the player's)
inline constexpr GameText kForceProductionNotOwner{0x7325b0};
// "COMP_EmergencyPowersActWood - EcoSector gehoert nicht dem Spieler !?!" + newline
inline constexpr GameText kEmergencyWoodNotOwner{0x732698};
// "COMP_EmergencyPowersActStone - EcoSector gehoert nicht dem Spieler !?!" + newline
inline constexpr GameText kEmergencyStoneNotOwner{0x732650};
inline constexpr GameText kAiNoSuitableTool{0x73273c};  // "KEIN PASSENDES WERKZEUG VORHANDEN" + newline (no suitable tool)
inline constexpr GameText kAiNoChildNote{0x731b78};  // "Kein ChildNote gefunden! " + newline (no child note found)
// The out-of-memory checks of the request agents' TakeNote (Win32::ThrowOutOfMemory's text and file).
inline constexpr GameText kNotePtr{0x731b44};                 // "notePtr"
inline constexpr GameText kBuildHouseSourceFile{0x731b4c};    // "E:\Siedler3\Rainer\CompDoBuildHouseReq.cpp"
inline constexpr GameText kHouseRequestSourceFile{0x732718};  // "E:\Siedler3\Rainer\CompHouseReq.cpp"
// GLOBAL_EXPAND_EMPIRE_AGENT::MakeBuildOrders 0x56cd90 (Rainer\CompGExpand.cpp; DebugLog).
inline constexpr GameText kCompGExpandSourceFile{0x731c44};  // "E:\Siedler3\Rainer\CompGExpand.cpp"
inline constexpr GameText kExpandStart{0x732014};          // "RAINER: ***** GLOBAL_EXPAND  AUSDEHNEN *****"
inline constexpr GameText kExpandLongNotExpanded{0x731fe0};  // "RAINER GLOBAL_EXPAND  LANGE NICHT MEHR AUSGEDEHNT"
// Questions (no sites of that kind left): "RAINER: GLOBAL_EXPAND <resource>? "
inline constexpr GameText kExpandTreesQ{0x731fc0};      // "... B<a-umlaut>UME? " (trees)
inline constexpr GameText kExpandStonesQ{0x731fa0};     // "... STEINE? "
inline constexpr GameText kExpandIronQ{0x731f80};       // "... EISEN? "
inline constexpr GameText kExpandCoalQ{0x731f60};       // "... KOHLE? "
inline constexpr GameText kExpandGoldQ{0x731f40};       // "... GOLD? "
inline constexpr GameText kExpandFishQ{0x731f20};       // "... FISCH? "
inline constexpr GameText kExpandWaterQ{0x731f00};      // "... WASSER?"
inline constexpr GameText kExpandFarmlandQ{0x731edc};   // "... FARMLAND? "
inline constexpr GameText kExpandSwampQ{0x731ebc};      // "... SUMPF? " (rice land)
inline constexpr GameText kExpandSulfurQ{0x731e98};     // "... SCHWEFEL? "
inline constexpr GameText kExpandGemsQ{0x731e74};       // "... EDELSTEINE? "
inline constexpr GameText kExpandVineyardQ{0x731e50};   // "... WEINBERG? "
inline constexpr GameText kExpandResources{0x731e2c};   // "RAINER: GLOBAL_EXPAND ROHSTOFFE "
// "RAINER: GLOBAL_EXPANDkeine brauchbare Resource gefunden ES: %i" (no usable resource found; the area)
inline constexpr GameText kExpandNothingFound{0x731dec};
// Found: "RAINER: GLOBAL_EXPAND <resource>!"
inline constexpr GameText kExpandTreesFound{0x731dcc};
inline constexpr GameText kExpandStonesFound{0x731dac};  // "... STEIEN! " (sic)
inline constexpr GameText kExpandWaterFound{0x731d8c};
inline constexpr GameText kExpandFishFound{0x731d6c};
inline constexpr GameText kExpandSwampFound{0x731d54};   // "RAINER: GLOBAL_EXPAND  " (no word)
inline constexpr GameText kExpandSulfurFound{0x731d34};
inline constexpr GameText kExpandGemsFound{0x731d10};
inline constexpr GameText kExpandVineyardFound{0x731cec};
inline constexpr GameText kExpandCoalFound{0x731ccc};
inline constexpr GameText kExpandIronFound{0x731cac};
inline constexpr GameText kExpandGoldFound{0x731c8c};
inline constexpr GameText kExpandFarmlandFound{0x731c68};
// T_MAP_WORKER_AGENT::MakeBuildOrders 0x57ce90 (OutputDebugStringA; Rainer\CompMapWorkerAgent.cpp).
inline constexpr GameText kMapWorkerSourceFile{0x7327d8};  // "E:\Siedler3\Rainer\CompMapWorkerAgent.cpp"
inline constexpr GameText kBuildLargeTowerQ{0x7327b8};     // "ooo RAINER Baue BigTower ???" + newline
inline constexpr GameText kBuildLargeTowerGo{0x732798};    // "ooo RAINER Baue BigTower !!!" + newline
inline constexpr GameText kBuildCastleQ{0x73277c};         // "ooo RAINER Baue Castle ???" + newline
inline constexpr GameText kBuildCastleGo{0x732760};        // "ooo RAINER Baue Castle !!!" + newline
// The credits code's debug reports (ui/credits_debug.cpp; OutputDebugStringA).
inline constexpr GameText kFileLineFormat{0x7330e0};     // "%s %d"
inline constexpr GameText kCaughtUnknown{0x7330e8};      // "catched (...?): "
inline constexpr GameText kCaughtCmy{0x7330fc};          // "catched cmy: "
inline constexpr GameText kColonSpace{0x69a240};         // ": "
inline constexpr GameText kCreatingException{0x73310c};  // "creating exception: "
// "RAINER: Haus das fertig sein soll gibt es nicht mehr!" (the finished house no longer exists; AI::OnBuildingFinished)
inline constexpr GameText kAiFinishedHouseGone{0x7326e0};
// The out-of-memory checks of the land evaluation (CEvaLand::Acquire, Init).
inline constexpr GameText kEvalMap{0x7312e8};            // "pEvalMap"
inline constexpr GameText kEvaLandSourceFile{0x7312f4};  // "E:\Siedler3\Rainer\Cevaland.cpp"
inline constexpr GameText kMapPartListPtr{0x731314};     // "map_part_list_ptr"
// CEvaLand::ProcessPendingEvents 0x554980 (DebugLog texts).
inline constexpr GameText kAiSiteBuildingGone{0x7313b8};     // "RAINER: Haus das Gebaut werden soll gibt es nicht mehr!"
inline constexpr GameText kAiOwnerChangeBuildingGone{0x73137c};  // "RAINER: Haus das Besitzer wechseln soll gibt es nicht mehr!"
inline constexpr GameText kAiSameTypeStillThere{0x73134c};   // "RAINER: Hier ist noch ein Haus dieses Types!"
inline constexpr GameText kAiDemolitionMixup{0x731328};      // "RAINER: Durcheinander bei ABRISS!"
// COMP_FoodForMinesOptimum 0x572a30 (OutputDebugStringA texts; each ends in a line feed).
inline constexpr GameText kFoodForMinesHeader{0x73257c};     // "COMP_FoodForMinesOptimum player: %u, ecosector %u" (sprintf)
inline constexpr GameText kFoodForMinesNotOwned{0x732534};   // "COMP_FoodForMinesOptimum - EcoSector gehört nicht dem Spieler ???????"
inline constexpr GameText kFoodForMinesBread{0x732504};      // "*** COMP_FoodForMinesOptimum - Brot vorhanden"
inline constexpr GameText kFoodForMinesNoBread{0x7324d0};    // "*** COMP_FoodForMinesOptimum - KEIN Brot vorhanden"
inline constexpr GameText kFoodForMinesMeat{0x73249c};       // "*** COMP_FoodForMinesOptimum - Fleisch vorhanden"
inline constexpr GameText kFoodForMinesNoMeat{0x732464};     // "*** COMP_FoodForMinesOptimum - KEIN Fleisch vorhanden"
inline constexpr GameText kFoodForMinesFish{0x732434};       // "*** COMP_FoodForMinesOptimum - Fisch vorhanden"
inline constexpr GameText kFoodForMinesNoFish{0x7323fc};     // "*** COMP_FoodForMinesOptimum - KEIN Fisch vorhanden"
// COMP_FoodForMines 0x5724e0 (OutputDebugStringA texts; each ends in a line feed).
inline constexpr GameText kMineFoodNotOwned{0x7323bc};       // "COMP_FoodForMines - EcoSector gehört nicht dem Spieler ???????"
inline constexpr GameText kMineFoodEntry{0x73239c};          // "*** COMP_FoodForMines entry "
inline constexpr GameText kMineFoodForceProduction{0x732374};  // "*** COMP_FoodForMines ForceProduction"
inline constexpr GameText kMineFoodHeader{0x732334};         // "*** COMP_FoodForMines Food for mines player: %u, ecosector %u" (sprintf)
inline constexpr GameText kMineFoodCoalPercent{0x732300};    // "*** COMP_FoodForMines Food for coalmine percent %i" (sprintf)
inline constexpr GameText kMineFoodIronPercent{0x7322cc};    // "*** COMP_FoodForMines Food for oremine percent %i" (sprintf)
inline constexpr GameText kMineFoodGoldPercent{0x732298};    // "*** COMP_FoodForMines Food for goldmine percent %i" (sprintf)
// The out-of-memory check of AI::CreateAgent 0x56f6d0.
inline constexpr GameText kAgentPtr{0x73228c};              // "agentPtr"
inline constexpr GameText kCompGlobsSourceFile{0x732098};   // "E:\Siedler3\Rainer\compGlobs.cpp"
// Computer players (Rainer\CompMapWorkerAgent.cpp).
inline constexpr GameText kAiCenterGroup{0x732dd8};  // "Center - player: %d, group: %d \n" (OutputDebugStringA)
inline constexpr GameText kRandom55{0x732a84};       // "RANDOM_55 wert = %u" (value, DebugLog of mission 56)
// "Verteidigung building: %d, group: %d, gegner: %d\n" (defence, enemies)
inline constexpr GameText kAiDefence{0x73303c};
// "Verteidigung building: %d, player: %d, group: %d abgebrochen - keine Feinde mehr\n" (defence ended, no enemies)
inline constexpr GameText kAiDefenceOver{0x732fe8};
// "Attack building: %d, player: %d, group: %d abgebrochen - gehoert mir\n" (attack ended, it is mine; o-umlaut in the binary)
inline constexpr GameText kAiAttackOwnBuilding{0x732fa0};
inline constexpr GameText kAiStealTargetDeleted{0x732f64};  // "Tower steal: Attack target %d is deleted for all armys! \n"
// "Reset global Attack - player: %d, group: %d, building: %d ^gegner ist zu stark\n" (the enemy is too strong)
inline constexpr GameText kAiGlobalAttackReset{0x732f14};
// "RESET wegen abgelaufenem Attackdelay player: %d, group: %d\n" (the attack delay ran out; AI::ArmyState::TickAttackDelays 0x594000)
inline constexpr GameText kAiAttackDelayReset{0x732e34};
// "Catapult fight - player: %d, group: %d, settler: %d \n" (AI::Army::AttackEnemyCatapults 0x593180)
inline constexpr GameText kAiCatapultFight{0x732dfc};
// "Gathering: player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
inline constexpr GameText kAiGathering{0x732c9c};
// "Attack or Steal -  player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
inline constexpr GameText kAiAttackOrSteal{0x732c60};
// "RAINER -> Eine Turm ist nicht besetzt : UnoccupiedTowers=true\n" (a tower has no garrison; AI::RunMilitary 0x58f990)
inline constexpr GameText kAiTowerUnoccupied{0x732c20};
// "Renew Patrouillie point 0 -player: %d,  group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
inline constexpr GameText kAiRenewPatrolPoint0{0x732bdc};
// "RAINER -> UnoccupiedTowers - n\xe4chster Turm gefunden!\n" (next tower found; AI::RunMilitary 0x58f990)
inline constexpr GameText kAiUnoccupiedTowerFound{0x732ba4};
// "RAINER -> UnoccupiedTowers - schickt Truppe zum Turm\n" (sends a troop to the tower; AI::RunMilitary 0x58f990)
inline constexpr GameText kAiSendTroopToTower{0x732b6c};
// "Next Step Patrouilie point 0 -player: %d, group: %d, building: %d \n" (both step bits set; AI::RunMilitary 0x58f990)
inline constexpr GameText kAiNextPatrolPoint0Both{0x732b28};
// "Next Step Patrouilie point 0 - player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
inline constexpr GameText kAiNextPatrolPoint0{0x732ae0};
// "Next Step Patrouilie point 1 - player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
inline constexpr GameText kAiNextPatrolPoint1{0x732a98};
// "New Patrouilie point 0 - player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
inline constexpr GameText kAiNewPatrolPoint0{0x732a44};
// "Marcus: FOE ATTACK EXCEPTION!" (DebugLog of T_ATTACK_AGENT::Run 0x55ec10 when RunMilitary throws)
inline constexpr GameText kAiFoeAttackException{0x731464};
// "Start Attack - player: %d, group: %d, building: %d \n" (AI::StartAttack 0x594080)
inline constexpr GameText kAiStartAttack{0x732edc};
// "Start Gather - player: %d, group: %d, building: %d \n" (AI::StartAttack 0x594080)
inline constexpr GameText kAiStartGather{0x732ea4};
// "Start Steal - player: %d, group: %d, building: %d \n" (AI::StartAttack 0x594080)
inline constexpr GameText kAiStartSteal{0x732e70};
// "Delete Catapult nr. %i Iterator: %x start: %x , end: %x, size: %i\n" (AI::ProcessWorldEvents 0x590da0, event 1/5 of a catapult)
inline constexpr GameText kAiDeleteCatapult{0x732d94};
// "player: %d, Army %d ist killed\n" (AI::ProcessWorldEvents 0x590da0)
inline constexpr GameText kAiArmyKilled{0x732d74};
// "Einigeln - player: %d, group: %d, building: %d \n" (dig in; AI::ProcessWorldEvents 0x590da0, event 4)
inline constexpr GameText kAiDigIn{0x732d40};
// "Defend Tower - player: %d, group: %d, building: %d \n" (AI::ProcessWorldEvents 0x590da0, event 4)
inline constexpr GameText kAiDefendTower{0x732d08};
// "WRONG EVENT - readID: %d type: %d data1: %d data2: %d" (DebugLog of AI::ProcessWorldEvents 0x590da0 for an unknown event type)
inline constexpr GameText kAiWrongEvent{0x732cd0};
// ---- wip/ddraw-render: DirectDraw wrapper names (DirectX\Ddraw.cpp), the
// `where` of ThrowIfDDFailed / CSurface::CheckResult.
inline constexpr GameText kDDEnumerate3{0x7a0018};       // "CDirectDraw::DDDirectDrawEnumerate.3"
inline constexpr GameText kDDEnumerate2{0x7a0040};       // "CDirectDraw::DDDirectDrawEnumerate.2"
inline constexpr GameText kDirectDrawEnumerateA{0x7a0068};  // "DirectDrawEnumerateA"
inline constexpr GameText kDDEnumerate1{0x7a0080};       // "CDirectDraw::DDDirectDrawEnumerate.1"
inline constexpr GameText kDDrawDll{0x7a00a8};           // "ddraw.dll"
inline constexpr GameText kDDConnect2{0x7a00b4};         // "CDirectDraw::Connect.2"
inline constexpr GameText kDDConnect1{0x7a00cc};         // "CDirectDraw:Connect.1" (sic)
inline constexpr GameText kDDCreateSurface3{0x7a00e4};   // "CDirectDraw::DDCreateSurface.3"
inline constexpr GameText kDDCreateSurface1{0x7a0104};   // "CDirectDraw::DDCreateSurface.1"
inline constexpr GameText kDDEnumDisplayModes{0x7a0124};     // "CDirectDraw::DDEnumDisplayModes"
inline constexpr GameText kDDRestoreDisplayMode{0x7a0144};   // "CDirectDraw::DDRestoreDisplayMode"
inline constexpr GameText kDDGetDisplayMode{0x7a0168};       // "CDirectDraw::DDGetDisplayMode"
inline constexpr GameText kDDGetCaps{0x7a0188};              // "DirectX::CDirectDraw::DDGetCaps"
inline constexpr GameText kDDWaitForVerticalBlank{0x7a01a8};  // "CDirectDraw::DDWaitForVerticalBlank"
inline constexpr GameText kDDLock{0x7a01cc};             // "CSurface::DDLock"
inline constexpr GameText kDDGetBltStatus{0x7a0204};     // "CSimpleSurface::DDGetBltStatus"
inline constexpr GameText kDDIsLost{0x7a0224};           // "CSurface::IsLost"
inline constexpr GameText kDDWrongMode{0x7a0238};        // "DDRAW: WrongMode oder NoExclusiveMode" (DebugLog)
inline constexpr GameText kDDRestore{0x7a0260};          // "CSurface::DDRestore"
inline constexpr GameText kDdrawCppFile{0x7a029c};       // "E:\Siedler3\DirectX\Ddraw.cpp" (__FILE__)
inline constexpr GameText kLpBackBuffer{0x7a02bc};       // "lpBackBuffer" (ThrowOutOfMemory)
inline constexpr GameText kDDFlip{0x7a02cc};             // "CSurface::DDFlip"
// "mehr als Triplebuffering nicht unterstuetzt" (more than triple buffering is not supported; an assert)
inline constexpr GameText kNoMoreThanTripleBuffering{0x7a0334};
inline constexpr GameText kDDGetAttachedSurface{0x7a0360};  // "CSurface::DDGetAttachedSurface"
inline constexpr GameText kDDUpdateOverlay{0x7a0380};       // "DirectX::COverlaySurface::DDUpdateOverlay"
inline constexpr GameText kDDGetSurfaceDesc{0x697790};      // "CSurface::DDGetSurfaceDesc"

// ------------------------------------------------------------ session 58 (wip/framework-errors)
// Texts of the framework's exception descriptions (Win32\Classes.cpp).
inline constexpr GameText kWindowsErrorText{0x7a47b4};  // "Windows error #%x (%s) occured at %s."
inline constexpr GameText kWindowsError{0x7a4790};      // "Windows error #%x occurred at %s."
inline constexpr GameText kMciError{0x7a483c};          // "MCI Error #"
inline constexpr GameText kOpenParenthesis{0x69ed40};   // " ("
inline constexpr GameText kDirectPlayErrorPrefix{0x69ed44};  // "DirectPlay error: " (CConnectionDialog::OnIdle 0x47e270)
inline constexpr GameText kSaveMultiPath{0x699508};    // "Save\Multi\\" (CMapSelectDialog::OpenSelectedMap 0x483760)
inline constexpr GameText kMapFolder{0x6994d0};        // "Map\\"
inline constexpr GameText kBackslash{0x6994d8};        // "\\"
inline constexpr GameText kMapLogFormat{0x69ef88};     // "MAP: %s %u"
inline constexpr GameText kMapFilePattern{0x69ef80};   // "\*.map" (CMapSelectDialog::FillMapList 0x4821a0)
inline constexpr GameText kSaveFilePattern{0x69ef78};  // "\*.mps" (CMapSelectDialog::FillMapList 0x4821a0)
inline constexpr GameText kDPlaySync{0x69f4fc};          // "DPlay sync" (CGameLaunchDialog::UpdatePlayerList 0x48fb30)
inline constexpr GameText kInvalidPlayerType{0x69f4e8};  // "Invalid Playertype" (CGameLaunchDialog::UpdatePlayerList 0x48fb30)
inline constexpr GameText kCloseParenthesisAt{0x7a4848};  // ") at "
inline constexpr GameText kMultimediaError{0x7a4804};   // "Multimedia Error #"
inline constexpr GameText kSpaceAt{0x79ec70};           // " at "
// The VERIFY expressions and files of the synchronization objects and
// windows (win32_synchronize.cpp).
inline constexpr GameText kSynchronizeIpp{0x698fa0};       // "Win32\synchronize.ipp"
inline constexpr GameText kSynchronizeFile{0x7a4054};      // "E:\Siedler3\Win32\Synchronize.cpp"
inline constexpr GameText kSynchronizeIppFile{0x7a4240};   // "E:\Siedler3\Win32\synchronize.ipp"
inline constexpr GameText kLpHandles{0x69bfe0};            // "lpHandles" (the waitable bag's handle array)
inline constexpr GameText kWaitForXYZ{0x69bfc4};           // "CWin32Waitable::WaitForXYZ" (the bag waits' CTimeout)
inline constexpr GameText kMsgWaitForMessageDetected{0x7a4294};  // "MsgWaitFor: Message detected"
inline constexpr GameText kRegistryFile{0x7a4c3c};        // "E:\Siedler3\Win32\Registry.cpp"
inline constexpr GameText kRegistryName{0x7a4c5c};        // "name" (GetSubKey's buffer)
inline constexpr GameText kRegistryLpName{0x7a4c64};      // "lpName" (GetValueInfo's buffer)
inline constexpr GameText kRegistryLpData{0x7a4c6c};      // "lpData" (QueryString's buffer)
inline constexpr GameText kClassesFile{0x7a42ec};          // "E:\Siedler3\Win32\Classes.cpp"
inline constexpr GameText kVerifySetEvent{0x698f8c};       // "SetEvent (hHandle)"
inline constexpr GameText kVerifyResetEvent{0x72ff74};     // "ResetEvent (hHandle)"
inline constexpr GameText kVerifyPulseEvent{0x69b9f4};     // "PulseEvent (hHandle)"
inline constexpr GameText kVerifyReleaseSemaphore{0x699044};  // "ReleaseSemaphore (hHandle, cReleaseCount, NULL)"
inline constexpr GameText kVerifyEvent{0x7a409c};          // "hEvent != NULL"
inline constexpr GameText kVerifySemaphore{0x7a40d0};      // "hSemaphore != NULL"
inline constexpr GameText kVerifyMutex{0x7a4104};          // "hMutex != NULL"
inline constexpr GameText kVerifyResult{0x7a4440};         // "result != FALSE"
inline constexpr GameText kVerifyRes{0x7a423c};            // "res"
inline constexpr GameText kVerifyDestroyWindow{0x7a4580};  // "DestroyWindow (hWnd)"
inline constexpr GameText kVerifySuccess{0x7a4540};        // "Success"
inline constexpr GameText kWaitForTimeout{0x7a4034};       // "Win32::CWin32Waitable::WaitFor"
// ---- wip/settings-load (session 58): GameSettings::LoadSaveGame and SetupLocalPlayer
inline constexpr GameText kLpMapFile{0x699514};          // "lpMapFile" (LoadSaveGame's out-of-memory check)
inline constexpr GameText kGameParamsFile{0x699498};     // "E:\Siedler3\Dirk\GameParams.cpp"
inline constexpr GameText kCfgCounter{0x6995ac};         // "CFG: Counter %i" (LoadSaveGame, chunk 0x1a's tick)
inline constexpr GameText kNetMapping{0x699594};         // "NET: Mapping %i to %i" (LoadSaveGame)
inline constexpr GameText kSearchingForNetId{0x6995ec};  // "CFG: Searching for NetId %i" (SetupLocalPlayer)
inline constexpr GameText kReadingName{0x69f95c};        // "NET: Reading name %i %s" (AttachNetPlayer)
inline constexpr GameText kOpenParenthesisOnly{0x69a8b0};    // "(" (CGameData::InitPlayerInfo, a type-3 player's name)
inline constexpr GameText kCloseParenthesis{0x69ed3c};   // ")"

// ------------------------------------------------------------ wip/ui-gdi batch
// Dirk\DGlobals.cpp and Dirk\dialog.cpp (GameConfig::PathIndexForFileKind,
// CControl::ShowTooltip).
inline constexpr GameText kDGlobalsFile{0x6975e0};       // "E:\Siedler3\Dirk\DGlobals.cpp"
inline constexpr GameText kUnknownFunction{0x697688};    // "Unknown function"
inline constexpr GameText kDialogFile{0x6976e8};         // "E:\Siedler3\Dirk\dialog.cpp"
inline constexpr GameText kTooltipExpression{0x697cd0};  // "lpTooltip"
inline constexpr GameText kDDGetDC{0x697704};            // "CSurface::DDGetDC"
inline constexpr GameText kDDReleaseDC{0x697718};        // "CSurface::DDReleaseDC"

// ------------------------------------------------------------ wip/menus-r5 batch
// Dirk\dialog.cpp controls (CUpDown).
inline constexpr GameText kIntFormat{0x696c40};       // "%i" (CUpDown::UpdateText)
inline constexpr GameText kInvalidSender{0x6987dc};   // "Invalid sender" (CUpDown::OnButtonClicked assert)
// Win32\Classes.cpp and synchronize.ipp asserts (win32_app_members.cpp).
inline constexpr GameText kNearlyPureVirtual{0x7a4264};   // "A nearly pure virtual function"
// "Applications are created by running them. This one is running. So what?"
inline constexpr GameText kApplicationsAreRun{0x7a44a0};
// "hThread != NULL" (CThread::Start's VERIFY)
inline constexpr GameText kThreadNotNull{0x7a430c};

// ------------------------------------------------------------ wip/images-r4 batch
// libpng 1.0.2's messages (src/s3re/thirdparty/).
inline constexpr GameText kPngErrorFormat{0x733d04};    // "libpng error: %s\n"
inline constexpr GameText kPngWarningFormat{0x733d18};  // "libpng warning: %s\n"
inline constexpr GameText kPngOutOfMemory{0x733d2c};    // "Out of Memory"
inline constexpr GameText kPngNullReadFn{0x733c24};     // "Call to NULL read function"
inline constexpr GameText kPngBothRwFn1{0x733c74};      // "It's an error to set both read_data_fn and write_data_fn in the "
inline constexpr GameText kPngBothRwFn2{0x733c40};      // "same structure.  Resetting write_data_fn to NULL."
inline constexpr GameText kPngReadError{0x733cb8};      // "Read Error"
inline constexpr GameText kPngCrcError{0x733dc8};       // "CRC error"
inline constexpr GameText kPngWidthTooLarge{0x733bf0};
inline constexpr GameText kZlibVersion{0x733754};       // "1.1.3" (ZLIB_VERSION, inflateInit2_ checks its first character)
inline constexpr GameText kPngRowbytesOverflow{0x734868};  // "Width too large to process image data; rowbytes will overflow."  // "Width too large for libpng to process image data."
// png-r6 batch: zlib 1.1.3's inflate messages (thirdparty/zlib_inflate.cpp).
inline constexpr GameText kZlibUnknownMethod{0x733d90};      // "unknown compression method"
inline constexpr GameText kZlibInvalidWindowSize{0x733d7c};  // "invalid window size"
inline constexpr GameText kZlibIncorrectHeader{0x733d64};    // "incorrect header check"
inline constexpr GameText kZlibIncorrectCheck{0x733d4c};     // "incorrect data check"
inline constexpr GameText kZlibNeedDictionary{0x733d3c};     // "need dictionary"
inline constexpr GameText kZlibInvalidBlockType{0x7347bc};   // "invalid block type"
inline constexpr GameText kZlibInvalidStoredLengths{0x73479c};  // "invalid stored block lengths"
inline constexpr GameText kZlibTooManySymbols{0x734778};     // "too many length or distance symbols"
inline constexpr GameText kZlibInvalidRepeat{0x73475c};      // "invalid bit length repeat"
inline constexpr GameText kZlibInvalidLiteralCode{0x7348c0}; // "invalid literal/length code"
inline constexpr GameText kZlibInvalidDistanceCode{0x7348a8};  // "invalid distance code"
inline constexpr GameText kZlibOversubscribedBits{0x735a0c}; // "oversubscribed dynamic bit lengths tree"
inline constexpr GameText kZlibIncompleteBits{0x7359e8};     // "incomplete dynamic bit lengths tree"
inline constexpr GameText kZlibOversubscribedLiterals{0x735a54};  // "oversubscribed literal/length tree"
inline constexpr GameText kZlibIncompleteLiterals{0x735a34}; // "incomplete literal/length tree"
inline constexpr GameText kZlibOversubscribedDistances{0x735ab8};  // "oversubscribed distance tree"
inline constexpr GameText kZlibIncompleteDistances{0x735a9c};  // "incomplete distance tree"
inline constexpr GameText kZlibEmptyDistances{0x735a78};     // "empty distance tree with lengths"
// png-r6 batch: libpng 1.0.2's row reading messages (thirdparty/png_rutil_rows.cpp).
inline constexpr GameText kPngBadFilterType{0x734714};         // "Bad adaptive filter type"
inline constexpr GameText kPngNotEnoughImageData{0x733830};    // "Not enough image data"
inline constexpr GameText kPngDecompressionError{0x734748};    // "Decompression Error"
inline constexpr GameText kPngExtraCompressedData{0x733804};   // "Extra compressed data"
inline constexpr GameText kPngExtraCompressionData{0x734730};  // "Extra compression data"
// png-r6 batch: libpng 1.0.2 chunk handler messages (thirdparty/png_rutil_chunks.cpp).
inline constexpr GameText kPngOutOfPlaceIhdr{0x733ed8};  // "Out of place IHDR"
inline constexpr GameText kPngInvalidIhdrChunk{0x733ec4};  // "Invalid IHDR chunk"
inline constexpr GameText kPngInvalidImageSize{0x733ea8};  // "Invalid image size in IHDR"
inline constexpr GameText kPngInvalidBitDepth{0x733e8c};  // "Invalid bit depth in IHDR"
inline constexpr GameText kPngInvalidColorType{0x733e70};  // "Invalid color type in IHDR"
inline constexpr GameText kPngInvalidColorDepth{0x733e3c};  // "Invalid color type/bit depth combination in IHDR"
inline constexpr GameText kPngUnknownInterlace{0x733e18};  // "Unknown interlace method in IHDR"
inline constexpr GameText kPngUnknownCompression{0x733df4};  // "Unknown compression method in IHDR"
inline constexpr GameText kPngUnknownFilter{0x733dd4};  // "Unknown filter method in IHDR"
inline constexpr GameText kPngNoImageInFile{0x733f94};  // "No image in file"
inline constexpr GameText kPngIncorrectIendLength{0x733f78};  // "Incorrect IEND chunk length"
inline constexpr GameText kPngSbitMissingIhdr{0x7340d4};  // "Missing IHDR before sBIT"
inline constexpr GameText kPngSbitAfterIdat{0x7340bc};  // "Invalid sBIT after IDAT"
inline constexpr GameText kPngSbitOutOfPlace{0x7340a4};  // "Out of place sBIT chunk"
inline constexpr GameText kPngSbitDuplicate{0x73408c};  // "Duplicate sBIT chunk"
inline constexpr GameText kPngSbitLength{0x734070};  // "Incorrect sBIT chunk length"
inline constexpr GameText kPngTrnsMissingIhdr{0x73437c};  // "Missing IHDR before tRNS"
inline constexpr GameText kPngTrnsMissingPlte{0x734360};  // "Missing PLTE before tRNS"
inline constexpr GameText kPngTrnsAfterIdat{0x734348};  // "Invalid tRNS after IDAT"
inline constexpr GameText kPngTrnsDuplicate{0x734330};  // "Duplicate tRNS chunk"
inline constexpr GameText kPngTrnsLength{0x734314};  // "Incorrect tRNS chunk length"
inline constexpr GameText kPngTrnsZeroLength{0x7342fc};  // "Zero length tRNS chunk"
inline constexpr GameText kPngTrnsWithAlpha{0x7342d0};  // "tRNS chunk not allowed with alpha channel"
inline constexpr GameText kPngBkgdMissingIhdr{0x734400};  // "Missing IHDR before bKGD"
inline constexpr GameText kPngBkgdAfterIdat{0x7343e8};  // "Invalid bKGD after IDAT"
inline constexpr GameText kPngBkgdMissingPlte{0x7343cc};  // "Missing PLTE before bKGD"
inline constexpr GameText kPngBkgdDuplicate{0x7343b4};  // "Duplicate bKGD chunk"
inline constexpr GameText kPngBkgdLength{0x734398};  // "Incorrect bKGD chunk length"
inline constexpr GameText kPngHistMissingIhdr{0x734484};  // "Missing IHDR before hIST"
inline constexpr GameText kPngHistLength{0x734468};  // "Incorrect hIST chunk length"
inline constexpr GameText kPngHistAfterIdat{0x734450};  // "Invalid hIST after IDAT"
inline constexpr GameText kPngHistMissingPlte{0x734434};  // "Missing PLTE before hIST"
inline constexpr GameText kPngHistDuplicate{0x73441c};  // "Duplicate hIST chunk"
inline constexpr GameText kPngPhysMissingIhdr{0x7344ec};  // "Missing IHDR before pHYS"
inline constexpr GameText kPngPhysLength{0x7344d0};  // "Incorrect pHYs chunk length"
inline constexpr GameText kPngPhysAfterIdat{0x7344b8};  // "Invalid pHYS after IDAT"
inline constexpr GameText kPngPhysDuplicate{0x7344a0};  // "Duplicate pHYS chunk"
inline constexpr GameText kPngOffsMissingIhdr{0x734554};  // "Missing IHDR before oFFs"
inline constexpr GameText kPngOffsLength{0x734538};  // "Incorrect oFFs chunk length"
inline constexpr GameText kPngOffsAfterIdat{0x734520};  // "Invalid oFFs after IDAT"
inline constexpr GameText kPngOffsDuplicate{0x734508};  // "Duplicate oFFs chunk"
inline constexpr GameText kPngTimeOutOfPlace{0x73465c};  // "Out of place tIME chunk"
inline constexpr GameText kPngTimeLength{0x734640};  // "Incorrect tIME chunk length"
inline constexpr GameText kPngTimeDuplicate{0x734628};  // "Duplicate tIME chunk"
inline constexpr GameText kPngTextMissingIhdr{0x734674};  // "Missing IHDR before tEXt"
inline constexpr GameText kPngInvalidChunkType{0x734700};  // "invalid chunk type"
inline constexpr GameText kPngUnknownCriticalChunk{0x7346e8};  // "unknown critical chunk"
inline constexpr GameText kPngPlteMissingIhdr{0x733f5c};  // "Missing IHDR before PLTE"
inline constexpr GameText kPngPlteAfterIdat{0x733f44};  // "Invalid PLTE after IDAT"
inline constexpr GameText kPngPlteDuplicate{0x733f2c};  // "Duplicate PLTE chunk"
inline constexpr GameText kPngInvalidPalette{0x733f14};  // "Invalid palette chunk"
inline constexpr GameText kPngTruncatingTrns{0x733eec};  // "Truncating incorrect tRNS chunk length"
inline constexpr GameText kPngGamaMissingIhdr{0x734054};  // "Missing IHDR before gAMA"
inline constexpr GameText kPngGamaLength{0x734038};  // "Incorrect gAMA chunk length"
inline constexpr GameText kPngGamaAfterIdat{0x734020};  // "Invalid gAMA after IDAT"
inline constexpr GameText kPngGamaOutOfPlace{0x734008};  // "Out of place gAMA chunk"
inline constexpr GameText kPngGamaDuplicate{0x733ff0};  // "Duplicate gAMA chunk"
inline constexpr GameText kPngGamaWithSrgb{0x733fb8};  // "Ignoring incorrect gAMA value when sRGB is also present"
inline constexpr GameText kPngGamaPrint{0x733fa8};  // "igamma = %lu\n"
// libs-r7 batch: libpng 1.0.2's cHRM, sRGB, zTXt and pCAL handlers (thirdparty/png_rutil_chunks.cpp).
inline constexpr GameText kPngChrmAfterIdat{0x7341fc};    // "Invalid cHRM after IDAT"
inline constexpr GameText kPngChrmMissingPlte{0x7341e0};  // "Missing PLTE before cHRM"
inline constexpr GameText kPngChrmDuplicate{0x7341c8};    // "Duplicate cHRM chunk"
inline constexpr GameText kPngChrmLength{0x734214};       // "Incorrect cHRM chunk length"
inline constexpr GameText kPngChrmWhite{0x7340f0};        // "Invalid cHRM white point"
inline constexpr GameText kPngChrmRed{0x73410c};          // "Invalid cHRM red point"
inline constexpr GameText kPngChrmGreen{0x734124};        // "Invalid cHRM green point"
inline constexpr GameText kPngChrmBlue{0x734140};         // "Invalid cHRM blue point"
inline constexpr GameText kPngChrmWithSrgb{0x734190};     // "Ignoring incorrect cHRM value when sRGB is also present"
inline constexpr GameText kPngChrmPrintWhiteRed{0x734174};   // "wx=%f, wy=%f, rx=%f, ry=%f\n"
inline constexpr GameText kPngChrmPrintGreenBlue{0x734158};  // "gx=%f, gy=%f, bx=%f, by=%f\n"
inline constexpr GameText kPngSrgbMissingIhdr{0x7342b4};  // "Missing IHDR before sRGB"
inline constexpr GameText kPngSrgbAfterIdat{0x734280};    // "Invalid sRGB after IDAT"
inline constexpr GameText kPngSrgbOutOfPlace{0x734268};   // "Out of place sRGB chunk"
inline constexpr GameText kPngSrgbDuplicate{0x734250};    // "Duplicate sRGB chunk"
inline constexpr GameText kPngSrgbLength{0x734298};       // "Incorrect sRGB chunk length"
inline constexpr GameText kPngSrgbUnknownIntent{0x73423c};  // "Unknown sRGB intent"
inline constexpr GameText kPngSrgbPrintGamma{0x734230};   // "gamma=%f\n"
inline constexpr GameText kPngZtxtMissingIhdr{0x7346cc};  // "Missing IHDR before zTXt"
inline constexpr GameText kPngZtxtZeroLength{0x7346b4};   // "Zero length zTXt chunk"
inline constexpr GameText kPngZtxtError{0x733dac};        // "Error decoding zTXt chunk" (also copied into the text)
inline constexpr GameText kPngZtxtUnknownType{0x734690};  // "Unknown zTXt compression type %d"
inline constexpr GameText kPngPcalMissingIhdr{0x73460c};  // "Missing IHDR before pCAL"
inline constexpr GameText kPngPcalAfterIdat{0x7345f4};    // "Invalid pCAL after IDAT"
inline constexpr GameText kPngPcalDuplicate{0x7345dc};    // "Duplicate pCAL chunk"
inline constexpr GameText kPngPcalInvalid{0x7345c8};      // "Invalid pCAL data"
inline constexpr GameText kPngPcalUnknownType{0x734570};  // "Unrecognized equation type for pCAL chunk"
inline constexpr GameText kPngPcalBadParams{0x73459c};    // "Invalid pCAL parameters for equation type"
// libs-r7 batch: png_read_info / png_read_row / png_read_end (thirdparty/png_read.cpp).
inline constexpr GameText kPngNotAPngFile{0x7337f4};       // "Not a PNG file"
inline constexpr GameText kPngAsciiCorrupted{0x7337cc};    // "PNG file corrupted by ASCII conversion"
inline constexpr GameText kPngIdatMissingIhdr{0x7337b0};   // "Missing IHDR before IDAT"
inline constexpr GameText kPngIdatMissingPlte{0x733794};   // "Missing PLTE before IDAT"
inline constexpr GameText kPngTooManyIdats{0x73386c};      // "Too many IDAT's found"
inline constexpr GameText kPngInvalidRowRead{0x733848};    // "Invalid attempt to read row data"
inline constexpr GameText kPngRowDecompressionError{0x73381c};  // "Decompression error" (png_read_row's)
inline constexpr GameText kPngNullRowBuffer{0x733bc8};       // "NULL row buffer for row %ld, pass %d"
inline constexpr GameText kPngDitherRowbytesZero{0x733ba4};  // "png_do_dither returned rowbytes=0"
// ------------------------------------------------------------ wip/logic-r4 batch
// Volker\LogicInit.cpp: the CD music (CLogicThread::PlayNextMusicTrack) and FinishGame.
inline constexpr GameText kPlayOriginalTrack{0x730bd0};  // "xxx CDAUDIOPLAY about to play ORG track #%u"
inline constexpr GameText kPlayAmazonTrack{0x730bfc};    // "xxx CDAUDIOPLAY about to play AMZ track #%u"
inline constexpr GameText kPlayGold1Track{0x730c28};     // "xxx CDAUDIOPLAY about to play Gold CD1 track #%u"
inline constexpr GameText kPlayGold2Track{0x730c5c};     // "xxx CDAUDIOPLAY about to play Gold CD2 track #%u"
inline constexpr GameText kFinishGameCalled{0x730aa4};   // "*** FinishGame() called ***"
inline constexpr GameText kFinishGameCancelled{0x730a78};  // "*** FinishGame cancelled (already called)"
// Volker\LogicInit.cpp: CLogicThread::Step (wip/logic-r8).
inline constexpr GameText kGameEndsInMinutes{0x730a60};  // "Spiel endet in %u min"
inline constexpr GameText kRevealMapTimeout{0x730a30};   // "xxx GE: TimeOut: darkenmap again! at GIC: %u"
// Dirk\Draw.cpp: CDrawer::SetDisplayMode.
inline constexpr GameText kOldDisplayMode{0x698f6c};          // "GFX: Old display mode: %ux%ux%u"
inline constexpr GameText kSkippingSetDisplayMode{0x698f4c};  // "GFX: Skipping SetDisplayMode"
// Volker\landscape.cpp: CLandscapeSurface's constructor (its tables' out-of-memory checks).
inline constexpr GameText kPatternPointer{0x731244};  // "patternpointer" (+0x94)
inline constexpr GameText kPatternData{0x731238};     // "patterndata" (+0x9c)
inline constexpr GameText kPalette{0x731230};         // "palette" (+0xa0)
inline constexpr GameText kPalettenArray{0x731220};   // "palettenarray" (+0xa4)
inline constexpr GameText kLandscapeFile{0x731254};   // "E:\Siedler3\Volker\landscape.cpp"
// CGameData::CGameData (game_data_ctor.cpp).
inline constexpr GameText kInitialisingGlobals{0x6a5c20};  // "Initialising globals"
// The thread destructors (win32_thread_destructors.cpp).
inline constexpr GameText kThreadDestroyedRunning{0x7a42c4};  // "Thread destruction before it's finished"
inline constexpr GameText kGameThreadCoInitOpen{0x79df58};    // "CGameThread::~CGameThread:: iCoInitOpen"

// ------------------------------------------------------------ wip/draw-r5 batch
// Volker\DrawBuilding.cpp (CDrawer::QueueBuilding's assert).
inline constexpr GameText kDrawBuildingFile{0x69ff80};           // "E:\Siedler3\Volker\DrawBuilding.cpp"
inline constexpr GameText kBuildingPhaseUndefined{0x69ff60};     // "Gebäudebauphase nicht definiert" (Latin-1)
inline constexpr GameText kBuildingPhaseUndefinedLog{0x69ffa4};  // "! Gebäudebauphase nicht definiert: %u"
// ------------------------------------------------------------ wip/text-r6 batch
// Dirk\Text.cpp: the VERIFY expressions of CTextSurface::DrawText and Lock.
inline constexpr GameText kTextFile{0x69fdbc};             // "E:\Siedler3\Dirk\Text.cpp"
inline constexpr GameText kGdiFlush{0x69ff54};             // "GdiFlush ()"
inline constexpr GameText kDcNotNull{0x69fdb0};            // "hDC != NULL"
inline constexpr GameText kSelectBitmap{0x69ff2c};         // "::SelectObject (hDC, hBitmap) != NULL"
inline constexpr GameText kSetBkModeOpaque{0x69ff0c};      // "::SetBkMode (hDC, OPAQUE) != 0"
inline constexpr GameText kSetBkColorBlack{0x69fed8};      // "::SetBkColor (hDC, RGB (0, 0, 0)) != CLR_INVALID"
inline constexpr GameText kSetTextColorWhite{0x69fe9c};    // "::SetTextColor (hDC, RGB (255, 255, 255)) != CLR_INVALID"
inline constexpr GameText kSelectFont{0x69fe74};           // "::SelectObject (hDC, vFonts [iFontId])"
inline constexpr GameText kDeleteDc{0x69fe5c};             // "::DeleteDC (hDC) != 0"
inline constexpr GameText kDefaultFontNotNull{0x697778};   // "hDefaultFont != NULL"
inline constexpr GameText kBitmapNotNull{0x69fda0};        // "hBitmap != NULL"
// CMouseSurface::Clear's CSurface::CheckResult name for Unlock (GetSurfaceDesc's is kDDGetSurfaceDesc).
inline constexpr GameText kDDUnlock{0x697e7c};             // "CSurface::DDUnlock"
inline constexpr GameText kRequiringCdLog{0x69f490};       // "DLG: Requiring CD %i" (DebugLog format)
// The panel fonts' faces (CDrawer::InitPanelFonts 0x4c6f60).
inline constexpr GameText kTimesNewRoman{0x69fff0};     // "Times New Roman"
inline constexpr GameText kArial{0x69ffe8};             // "Arial"
inline constexpr GameText kSmallFonts{0x69ffdc};        // "Small Fonts"
inline constexpr GameText kMsSansSerif{0x69742c};       // "MS Sans Serif"
// The panel number formats (CDrawer::PanelNumber, PanelPercent, PanelHundredths; text_panels.cpp).
inline constexpr GameText kFormatUnsigned{0x696ba0};    // "%u"
inline constexpr GameText kFormatPercent{0x6a57b8};     // "%u%%"
inline constexpr GameText kFormatTwoDecimals{0x6a57b0}; // "%2.2f"
inline constexpr GameText kFormatOneDecimal{0x6a57a8};  // "%2.1f"
// ------------------------------------------------------------ wip/cursor-r7 batch
// CGameDrawThread::OnStart's out-of-memory check (DirectX\Gamebase.cpp line 506).
inline constexpr GameText kDrawerNotNull{0x79dfb0};        // "lpDrawer"
inline constexpr GameText kGamebaseFile{0x79df18};         // "E:\Siedler3\DirectX\Gamebase.cpp"
inline constexpr GameText kDrawNoData{0x698e7c};           // "DRAW: Kein Daten %i %i" (CDrawThread::Draw, FetchDrawData)
// CDrawThread::OnStart (wip/dialog-r12, graphics/draw_thread_start.cpp).
inline constexpr GameText kDrawInitDone{0x698e50};         // "CDrawThread::Initialisierung abgeschlossen"
inline constexpr GameText kDrawInitErrorText{0x698e34};    // "DRAW: Error during Init %s"
inline constexpr GameText kDrawNoExclusiveMode{0x698e18};  // "DRAW: DDERR_NOEXCLUSIVEMODE"
inline constexpr GameText kDrawInitError{0x698e00};        // "DRAW: Error during Init"
// CDrawer::CDrawer's out-of-memory checks (Dirk\Draw.cpp lines 204 / 207).
inline constexpr GameText kDrawFile{0x698f1c};             // "E:\Siedler3\Dirk\Draw.cpp"
inline constexpr GameText kGraphicsDataNotNull{0x698f0c};  // "lpGraphicsData"
inline constexpr GameText kSoundDataNotNull{0x698f00};     // "lpSoundData"
// ------------------------------------------------------------ wip/panel-r7 batch
inline constexpr GameText kNoName{0x69ffd0};            // "no name" (the side panel's players, CDrawer::DrawPanel)
inline constexpr GameText kFormatPlusUnsigned{0x69ffd8};  // "+%u" (the build menu's extra costs, CDrawer::DrawPanel)
inline constexpr GameText kArrow{0x69ffcc};             // "-->" (the side panel's trade grid, CDrawer::DrawPanel)
// ------------------------------------------------------------ wip/settlerdraw-r7 batch
// CDrawer::QueueSettler 0x4c85a0's log lines (DebugLog).
inline constexpr GameText kStandsOnLog{0x6a0000};            // "ist auf %u"
inline constexpr GameText kSettlerTypeTodoLog{0x6a000c};     // "Art der Figur: %u   settlertodocount %u"
inline constexpr GameText kIllegalAnimationLog{0x6a0034};    // "Illegale Animation bei Figur, Anim Nr. %u"
inline constexpr GameText kSettlerTodoLog{0x6a0060};         // "art %u, owner %u, todo %u, todocount %u"
inline constexpr GameText kSuspiciousTodoCountLog{0x6a0088}; // "extrem verdächtiger todocount"

// ------------------------------------------------------------ wip/dialog-r8 batch
// Dirk\dialog.cpp (CScreenElement::PostMessage's assert).
inline constexpr GameText kNotConnectedToScreen{0x697730};  // "Not connected to screen"
// ------------------------------------------------------------ wip/console-r8 batch
inline constexpr GameText kNetSendSlotInfosRequested{0x699678};  // "NET: SendSlotInfos requested"
                                                                 // (GameSettings::RequestSlotInfos 0x437060)
inline constexpr GameText kSiedler3Evt{0x6995dc};  // "siedler3.evt" (GameSettings::Reset 0x433810, the text +0x18)
inline constexpr GameText kInvalidGameState{0x695f0c};  // "Invalid GameState" (CConsoleThread::vf07's assert)
inline constexpr GameText kConsoleFile{0x695fc8};       // "E:\Siedler3\Dirk\Console.cpp"
// CConsoleThread::EnterMenus's out-of-memory checks (Console.cpp lines 0x1c8 / 0x1cc / 0x1d2).
inline constexpr GameText kLpMenuSharedData{0x696030};  // "lpMenuSharedData"
inline constexpr GameText kLpMenuDrawThread{0x69601c};  // "lpMenuDrawThread"
inline constexpr GameText kLpMenuNetThread{0x69600c};   // "lpMenuNetThread"
// CConsoleThread::EnterGame's out-of-memory checks and its last log line.
inline constexpr GameText kLpNetToQueue{0x6960d4};         // "lpNetToQueue"
inline constexpr GameText kLpNetFromQueue{0x6960c4};       // "lpNetFromQueue"
inline constexpr GameText kGraphicsDataLockName{0x6960a0};  // "Dirk::Globals::lpGraphicsDataLock"
inline constexpr GameText kLpNetThread{0x696094};          // "lpNetThread"
inline constexpr GameText kLpDrawThread{0x696084};         // "lpDrawThread"
inline constexpr GameText kLpLogicThread{0x696074};        // "lpLogicThread"
inline constexpr GameText kConsoleInitDone{0x696044};      // "CConsoleThread: Initialisierung abgeschlossen"
// wip/console-r13: Win32::priv::CWininetLoader (framework/win32_wininet_loader.cpp)
inline constexpr GameText kWininetDll{0x7a4dfc};                       // "wininet.dll"
inline constexpr GameText kWininetDllNotFound{0x7a4de4};               // "WININET: DLL not found"
inline constexpr GameText kInternetCloseHandle{0x7a4dd0};              // "InternetCloseHandle"
inline constexpr GameText kInternetSetStatusCallback{0x7a4d8c};        // "InternetSetStatusCallback"
inline constexpr GameText kInternetSetStatusCallbackNotFound{0x7a4d5c};
inline constexpr GameText kInternetOpenA{0x7a4d4c};                    // "InternetOpenA"
inline constexpr GameText kInternetOpenANotFound{0x7a4d28};
inline constexpr GameText kInternetConnectA{0x7a4d14};                 // "InternetConnectA"
inline constexpr GameText kInternetConnectANotFound{0x7a4cf0};
inline constexpr GameText kInternetGetLastResponseInfoA{0x7a4cd0};     // "InternetGetLastResponseInfoA"
inline constexpr GameText kInternetGetLastResponseInfoANotFound{0x7a4ca0};  // (sic: "...Respone...")
inline constexpr GameText kFtpGetFileA{0x7a4c94};                      // "FtpGetFileA"
inline constexpr GameText kFtpGetFileANotFound{0x7a4c74};
// session-r14: Win32::CInternetHandle / CInternetConnection / CFTPSession (framework/win32_internet.cpp)
inline constexpr GameText kInternetFile{0x7a4e54};       // "E:\Siedler3\Win32\Internet.cpp"
inline constexpr GameText kOldCallbackValid{0x7a4e74};   // "oldcallback != INTERNET_INVALID_STATUS_CALLBACK"
inline constexpr GameText kVerifyNotNull{0x7a4ed0};      // "result != NULL"
inline constexpr GameText kFtpConnectWhere{0x7a4ee0};    // "CInternetConnection::FTPConnect"
inline constexpr GameText kGetFileWhere{0x7a4f20};       // "CFTPSession::GetFile"
inline constexpr GameText kResultExpression{0x7a4f38};   // "result"
// wip/console-r13: CMenuSharedData (net/menu_shared_data.cpp) and CNetThreadBase (net/net_thread_base.cpp)
inline constexpr GameText kConsoleFolderPlaceholder{0x695cd0};  // "fjkdsfjdskfsdkjfsd" (b3-part4, CConsoleThread constructor)
inline constexpr GameText kLpNetFromEvent{0x69c2b4};         // "lpNetFromEvent" (b3-part4, net/menu_shared_construct.cpp)
inline constexpr GameText kLpNetToEvent{0x69c2c4};           // "lpNetToEvent"
inline constexpr GameText kMenuSharedSourceFile{0x69c2d4};   // "E:\Siedler3\Dirk\MenuShared.cpp"
inline constexpr GameText kNetBufferedNew{0x69c2f4};         // "NET: Buffered %i New %i"
inline constexpr GameText kNetErrorBufferedSelected{0x69c30c};  // "NET: Error buffered %i selected %i"
inline constexpr GameText kNetThreadInitDone{0x69c3f0};      // "CNetThread: Initialisierung abgeschlossen"
// wip/net-r14: Dirk/Net.cpp, Dirk/MenuNetThread.cpp, Dirk/nethelp.cpp (net/net_small.cpp, ...).
inline constexpr GameText kNetSendKillPlayer{0x69d648};  // "NET: Sende KillPlayer reason %i to %i"
inline constexpr GameText kNetOnNetCurrentStep{0x69cdd0};    // "NET: OnNetCurrentStep: %u %u"
inline constexpr GameText kNetCurrentStepRefused{0x69cda4};  // "NET: CurrentStep due to TTP not accepted"
inline constexpr GameText kLpMsg{0x69f954};               // "lpMsg" (CEventFile::ReadEvent's out-of-memory throw)
inline constexpr GameText kNetHelpSourceFile{0x69f8c4};  // "E:\Siedler3\Dirk\nethelp.cpp"
inline constexpr GameText kNetMaxExecuteToReceived{0x69ce0c};  // "NET: MaxExecuteToReceived: %u, %u"
inline constexpr GameText kNetOnNetNewHost{0x69cdf0};  // "NET: OnNetNewHost: %u %i"
inline constexpr GameText kNetSessionDescFlags{0x69d630};  // "NET: dpsd->dwFlags: %u"
inline constexpr GameText kNetSetPlayerDataNoNetId{0x69d52c};  // "NET: SetPlayerData: no netid known for player %x"
inline constexpr GameText kNetCreateRemotePlayer{0x69d560};  // "NET: CreateRemotePlayer mit Id %x"
inline constexpr GameText kLpPlayer{0x69d350};  // "lpPlayer"
inline constexpr GameText kNetSyncEntry{0x69d790};  // "NET: Sync entry %x %u"
inline constexpr GameText kMenuNetThreadFile{0x69b98c};  // "E:\Siedler3\Dirk\MenuNetThread.cpp"
inline constexpr GameText kMenuNetThreadInitDone{0x69b9b0};  // "Menus::CNetThread: Initialisierung abgeschlossen"
inline constexpr GameText kInvalidNetstate{0x69ba0c};  // "Invalid Netstate" (Menus::CNetThread::Step)
inline constexpr GameText kWasSollDas{0x69b9e4};  // "was soll das?" (Menus::CNetThread::Step)
inline constexpr GameText kBlah{0x69e7cc};  // "Blah" (CMainMenu::CMainMenu, the option button's first text)
inline constexpr GameText kVersionFormat{0x69e7bc};  // "Version %i.%2i" (CMainMenu::CMainMenu)
inline constexpr GameText kNetTransferAt{0x69ca30};  // "NET: Transfer at %u"
inline constexpr GameText kNetInvalidLogicMessage{0x69ca44};  // "Ungültige Logiknachricht"
inline constexpr GameText kNetCppFile{0x69c6c4};  // "E:\Siedler3\Dirk\Net.cpp"
inline constexpr GameText kNetInvalidNetMessage{0x69ca60};  // "Invalid NetMessage %i"
inline constexpr GameText kNetReceivedPacket{0x69ca78};  // "NET: Received netpacket at Step: %i From: %i Size: %i"
inline constexpr GameText kNetFillPingInfo{0x69cb4c};  // "NET: FillPingInfo Time: %i LastReceive: %i Diff: %i"

// wip/events-r8 batch: CLogicThread::ProcessEvents (logic/events/).
// --- events-r8 frame ---
inline constexpr GameText kSendingGodlyEvent{0x72ff8c};          // "xxx Sending NetMessage GodlyEvent #%u"
inline constexpr GameGlobal<const wchar_t[3]> kChatPromptSuffix{0x7300f4};   // L": " after the player name in the chat input
inline constexpr GameText kCampaignAmazonsVsOthers{0x7300c4};      // "Activating campaign Amazon vs Others %u (%u)"
inline constexpr GameText kCampaignAmazonsVsOthersLog{0x73008c};   // "xxx Campaign manually enabled: Amazon vs Others %u (%u)"
inline constexpr GameText kCampaignOthersVsAmazons{0x73005c};      // "Activating campaign Others vs Amazons %u (%u)"
inline constexpr GameText kCampaignOthersVsAmazonsLog{0x730020};   // "xxx Campaign manually enabled: Others vs Amazons %u (%u)"
// (end of the part)
//
// --- events-r8 part A (build menu, settler menus) ---
// (end of the part)
//
// --- events-r8 part B (statistics) ---
inline constexpr GameText kGoodsPriorityLog{0x730008};  // "xxx prio 1: %u - %u %u" (DebugLog of the area menu's page 4)
// (end of the part)
//
// --- events-r8 part C (building info) ---
inline constexpr GameText kStorehousePriorityLog{0x72ffb4};  // "xxx prio 2: %u - %u %u" (DebugLog, a storehouse good)
// (end of the part)
//
// --- events-r8 part D (message menus, players, soldiers) ---
inline constexpr GameText kEmptySaveSlot{0x72fff4};   // "-------------" the caption of a save slot without a valid save
inline constexpr GameText kSaveSlotSeparator{0x730004};  // "  " between the two texts of a save slot's second caption line
inline constexpr GameText kSpellChosenLog{0x72ffcc};  // "xxx GE to exec: #%u (LogicHandleInput)" a spell ("godly event") was chosen
// (end of the part)
//
// --- events-r8 end ---
//
// --- small-r9 (thirdparty/exception_handler.cpp): GetExceptionDescription's texts ---
inline constexpr GameText kExceptionControlC{0x7a55f8};  // "a Control-C"
inline constexpr GameText kExceptionControlBreak{0x7a55e8};  // "a Control-Break"
inline constexpr GameText kExceptionMisalignment{0x7a55d0};  // "a Datatype Misalignment"
inline constexpr GameText kExceptionBreakpoint{0x7a55c0};  // "a Breakpoint"
inline constexpr GameText kExceptionAccessViolation{0x7a55ac};  // "an Access Violation"
inline constexpr GameText kExceptionInPageError{0x7a5598};  // "an In Page Error"
inline constexpr GameText kExceptionNoMemory{0x7a558c};  // "a No Memory"
inline constexpr GameText kExceptionIllegalInstruction{0x7a5574};  // "an Illegal Instruction"
inline constexpr GameText kExceptionNoncontinuable{0x7a5558};  // "a Noncontinuable Exception"
inline constexpr GameText kExceptionInvalidDisposition{0x7a5540};  // "an Invalid Disposition"
inline constexpr GameText kExceptionArrayBounds{0x7a5528};  // "a Array Bounds Exceeded"
inline constexpr GameText kExceptionFloatDenormal{0x7a550c};  // "a Float Denormal Operand"
inline constexpr GameText kExceptionFloatDivideByZero{0x7a54f4};  // "a Float Divide by Zero"
inline constexpr GameText kExceptionFloatInexact{0x7a54dc};  // "a Float Inexact Result"
inline constexpr GameText kExceptionFloatInvalid{0x7a54c0};  // "a Float Invalid Operation"
inline constexpr GameText kExceptionFloatOverflow{0x7a54ac};  // "a Float Overflow"
inline constexpr GameText kExceptionFloatStackCheck{0x7a5498};  // "a Float Stack Check"
inline constexpr GameText kExceptionFloatUnderflow{0x7a5484};  // "a Float Underflow"
inline constexpr GameText kExceptionIntegerDivideByZero{0x7a5468};  // "an Integer Divide by Zero"
inline constexpr GameText kExceptionIntegerOverflow{0x7a5454};  // "an Integer Overflow"
inline constexpr GameText kExceptionPrivileged{0x7a5438};  // "a Privileged Instruction"
inline constexpr GameText kExceptionStackOverflow{0x7a5424};  // "a Stack Overflow"
inline constexpr GameText kExceptionDllInitFailed{0x7a5408};  // "a DLL Initialization Failed"
inline constexpr GameText kExceptionCpp{0x7a53ec};  // "a Microsoft C++ Exception"
inline constexpr GameText kExceptionUnknown{0x7a53d4};  // "Unknown exception type"
// (end of the part)
// --- dialog-r9 (Dirk\dialog.cpp) ---
inline constexpr GameText kLpHeading{0x698c6c};  // "lpHeading" (CListView::CColumn::CColumn's out-of-memory check)
inline constexpr GameText kLpGroup{0x698c78};    // "lpGroup" (CListView::CLine::CLine's out-of-memory check)
// --- dialog-r9 end ---
// --- console-r9 ---
inline constexpr GameText kGameParamGameSetup{0x6994b8};  // "GAMEPARAM: GameSetup" (GameSettings::NewGame)
inline constexpr GameText kDDSetCooperativeLevel{0x695f70};  // "CDirectDraw::DDSetCooperativeLevel" (ReleaseDirectDraw)
inline constexpr GameText kDDSetDisplayMode{0x695f50};       // "CDirectDraw::DDSetDisplayMode" (CConsoleThread::SetDisplayMode)
inline constexpr GameText kUnexpectedDeviceData{0x69ab58};   // "Unexpected device data" (CSiedlerMainWindow::OnMouseData)
inline constexpr GameText kMainWindowFile{0x69aac4};         // "E:\Siedler3\Dirk\mainwindow.cpp"
inline constexpr GameText kWindowClassName{0x69aa9c};        // "Siedler3 Window Class"
// (end of the part)
// ------------------------------------------------------------ wip/drawer-r9 batch
// The DirectInput wrappers (framework/directx_input.cpp).
inline constexpr GameText kDirectInputError{0x79ec34};    // "DirectInput Error "
inline constexpr GameText kDirectPlayError{0x7a08dc};     // "DirectPlay Error "
inline constexpr GameText kDirectDrawError{0x7a0004};     // "DirectDraw Error "
// ddraw-r13: the "where" names of the CDirectPlay wrappers (framework/directx_play.cpp)
inline constexpr GameText kDPConnect{0x7a08f0};  // "CDirectPlay::DPConnect"
inline constexpr GameText kDPLConnect{0x7a0908};  // "CDirectPlay::DPLConnect"
inline constexpr GameText kDPEnumConnections{0x7a0920};  // "CDirectPlay::DPEnumConnections"
inline constexpr GameText kDPInitializeConnection{0x7a0940};  // "CDirectPlay::DPInitializeConnection"
inline constexpr GameText kDPGetSessionDesc{0x7a0964};  // "CDirectPlay::DPGetSessionDesc"
inline constexpr GameText kDPSetSessionDesc{0x7a0984};  // "CDirectPlay::DPSetSessionDesc"
inline constexpr GameText kDPDestroyPlayer{0x7a09a4};  // "CDirectPlay::DPDestroyPlayer"
inline constexpr GameText kDPDestroyPlayerLog{0x7a09c4};  // "DPLAY: DestroyPlayer %x"
inline constexpr GameText kDPSetPlayerData{0x7a09dc};  // "CDirectPlay::DPSetPlayerData"
inline constexpr GameText kDPGetPlayerData{0x7a09fc};  // "CDirectPlay::DPGetPlayerData"
inline constexpr GameText kDPGetCaps{0x7a0a1c};  // "CDirectPlay::DPGetCaps"
inline constexpr GameText kDPLCreateCompoundAddress{0x7a0a34};  // "CDirectPlay::DPLCreateCompoundAddress"
inline constexpr GameText kDPLGetConnectionSettings{0x7a0a5c};  // "CDirectPlay::DPLGetConnectionSettings"
inline constexpr GameText kDPLSetConnectionSettings{0x7a0a84};  // "CDirectPlay::DPLSetConnectionSettings"
inline constexpr GameText kDPLConnect1{0x7a0ac8};  // "CDirectPlay::DPLConnect.1"
inline constexpr GameText kDPLConnect2{0x7a0aac};  // "CDirectPlay::DPLConnect.2"
// session-r14: CLocalPlayer / CRemotePlayer (framework/directx_play_players.cpp)
inline constexpr GameText kDPSend{0x7a0ae4};             // "CDirectPlay::DPSend"
inline constexpr GameText kLpMessageEvent{0x7a0af8};     // "lpMessageEvent"
inline constexpr GameText kDplayFile{0x7a0b08};          // "E:\Siedler3\DirectX\Dplay.cpp"
inline constexpr GameText kDPCreatePlayer{0x7a0b28};     // "CDirectPlay::DPCreatePlayer"
inline constexpr GameText kDPReceive{0x7a0b44};          // "CDirectPlay::DPReceive"
inline constexpr GameText kDPGetMessageCount{0x7a0b5c};  // "CDirectPlay::DPGetMessageCount"
inline constexpr GameText kDIOccuredAt{0x79ec48};         // " occured at "
inline constexpr GameText kDIUnknownErrorCode{0x79ec58};  // "Unknown Error Code #"
inline constexpr GameText kDISpecialReturnCode{0x79ec78};  // "Special return code from DirectInput: "
inline constexpr GameText kDInputDll{0x79ed90};           // "dinput.dll"
inline constexpr GameText kDirectInputCreateA{0x79ed5c};  // "DirectInputCreateA"
inline constexpr GameText kDICreate1{0x79ed70};           // "CDirectInputDevice::Create.1"
inline constexpr GameText kDICreate2{0x79ed3c};           // "CDirectInputDevice::Create.2"
inline constexpr GameText kDICreate3{0x79ed1c};           // "CDirectInputDevice::Create.3"
inline constexpr GameText kDICreate4{0x79ecfc};           // "CDirectInputDevice::Create.4"
inline constexpr GameText kDIAcquire{0x79ed9c};           // "CDirectInputDevice::DIAcquire"
inline constexpr GameText kDIUnacquire{0x79edbc};         // "CDirectInputDevice::DIUnacquire"
inline constexpr GameText kDIGetDeviceData{0x79eddc};     // "CDirectInputDevice::DIGetDeviceData"
inline constexpr GameText kDISetCooperativeLevel{0x79ee00};  // "CDirectInputDevice::DISetCooperativeLevel"
inline constexpr GameText kDISetDataFormat{0x79ee2c};     // "CDirectInputFormat::DISetDataFormat"
inline constexpr GameText kDISetEventNotification{0x79ee50};  // "CDirectInputDevice::DISetEventNotification"
inline constexpr GameText kDISetProperty{0x79ee7c};       // "CDirectInputDevice::DISetProperty"
inline constexpr GameText kLpEvent{0x6992c8};             // "lpEvent" (CDIMouse's out-of-memory report)
inline constexpr GameText kDInputCpp{0x79eec0};
// CDrawer::ShowTextScreen 0x42dbb0 (graphics/drawer_init_surfaces.cpp).
inline constexpr GameText kSetBkModeTransparent{0x698fb8};  // "SetBkMode (hDC, TRANSPARENT)"
inline constexpr GameText kDrawInitSurfacesFile{0x698fd8};  // "E:\Siedler3\Dirk\DrawInitSurfaces.cpp"           // "E:\Siedler3\DirectX\dinput.cpp"
// --- logic-r9 ---
// CLogicThread::CommitMultiplayerSave (0x50af70): the multiplayer save's names.
inline constexpr GameText kMultiFolderPrefix{0x6a66e0};          // "Multi\"
inline constexpr GameText kMultiplayerSaveExtension{0x699500};   // ".mps"
// CLogicThread::CLogicThread (0x53c5e0) and OnStart (0x53c9e0): the out-of-memory checks.
inline constexpr GameText kLogicInitFile{0x730564};   // the __FILE__ "E:/Siedler3/Volker/LogicInit.cpp" (backslashes)
inline constexpr GameText kLpTimer{0x69b984};         // "lpTimer"
// CLogicThread::ReadSaveSlotInfo (0x50b670).
inline constexpr GameText kCheckingSaveFile{0x6a66e8};    // "LOGIC: Checking save file " (built, never logged)
inline constexpr GameText kDateFormat{0x69ec40};          // "%c" (strftime of the save time)
inline constexpr GameText kMissionLabelFormat{0x69ec38};  // "%i. %s" (mission number, campaign)
// CLogicThread::OnStart (0x53c9e0).
inline constexpr GameText kLpGameData{0x730a24};          // "lpGameData" (out-of-memory check)
inline constexpr GameText kLpComputer{0x7309ec};          // "lpComputer [i]" (out-of-memory check)
inline constexpr GameText kReadingPlayer{0x7309fc};       // "LOGIC: Reading Player %i, %i, %i, %i"
inline constexpr GameText kCreateRandomWorld{0x7309cc};   // "Erstelle Zufallswelt %i %i %i"
inline constexpr GameText kGameLogicSeed{0x7309ac};       // "LOGIC: GameLogic random seed %u"
inline constexpr GameText kSlotLobbyId{0x730988};         // "LOGIC: Slot %i LobbyId %i Name %s"
inline constexpr GameText kOptionViewAllSet{0x730964};    // "xxx loaded map: optionviewall SET"
inline constexpr GameText kOptionViewAllNot{0x730940};    // "xxx loaded map: optionviewall nixda"
inline constexpr GameText kObjectivesEnabled{0x73091c};   // "*** NGO enabled *** TimeOut: %u min"
inline constexpr GameText kObjectiveGood{0x730904};       // "NGO Good: %u random: %u"
inline constexpr GameText kObjectivesDisabled{0x7308ec};  // "*** NGO disabled ***"
inline constexpr GameText kEverythingFine{0x7308cc};      // "Everything fine, actplayer= %u"
inline constexpr GameText kPlayerTableHeader{0x7308b0};   // "use, alliance, race, x, y"
inline constexpr GameText kPlayerTableRow{0x7308a0};      // " %u %u %u %u %u"
inline constexpr GameText kLogicInitDone{0x730588};       // "CLogicThread: Initialisierung abgeschlossen"
inline constexpr GameText kWideNeedsCd{0x730820};         // L"The Settlers III needs the CD in your CD drive to run properly."
inline constexpr GameText kWideInsertCd1{0x7307c0};       // L"Please insert the CD 1 and restart the mission"
inline constexpr GameText kWideInsertCd2{0x730760};       // L"Please insert the CD 2 and restart the mission"
inline constexpr GameText kWideInsertMissionCd{0x7306f4}; // L"Please insert the Mission CD and restart the mission"
inline constexpr GameText kWideInsertCd{0x730698};        // L"Please insert the CD and restart the mission"
inline constexpr GameText kWideInvalidCd{0x730620};       // L"The Settlers III does not recognize your CD as valid disc."
inline constexpr GameText kWideInsertCorrectCd{0x7305b4}; // L"Please insert the correct CD and restart the mission"
// CGameData::DumpTableToFile (0x4ff6d0).
inline constexpr GameText kPercentS{0x69a5c4};  // "%s"
inline constexpr GameText kWriteMode{0x6a5e2c};  // "w"
inline constexpr GameText kDumpWorldFile{0x6a5f28};  // "d:/Worldump.dmp"
inline constexpr GameText kDumpWorldHeader{0x6a5f18};  // "WorldSize = %u\n"
inline constexpr GameText kDumpEconomyFile{0x6a5f08};  // "d:/EconDump.dmp"
inline constexpr GameText kDumpEconomyHeader{0x6a5eec};  // "maxusedeconomysector = %u\n"
inline constexpr GameText kDumpTradeFile{0x6a5edc};  // "d:/TradDump.dmp"
inline constexpr GameText kDumpTradeHeader{0x6a5ec8};  // "maxusedtrade = %u\n"
inline constexpr GameText kDumpPlayerFile{0x6a5eb8};  // "d:/PlayDump.dmp"
inline constexpr GameText kDumpPlayerHeader{0x6a5ea4};  // "maxplayers = %u\n"
inline constexpr GameText kDumpPileFile{0x6a5e94};  // "d:/PileDump.dmp"
inline constexpr GameText kDumpPileHeader{0x6a5e80};  // "maxusedpile = %u\n"
inline constexpr GameText kDumpSettlerFile{0x6a5e70};  // "d:/SettDump.dmp"
inline constexpr GameText kDumpSettlerHeader{0x6a5e58};  // "maxusedsettler = %u\n"
inline constexpr GameText kDumpBuildingFile{0x6a5e48};  // "d:/BuilDump.dmp"
inline constexpr GameText kDumpBuildingHeader{0x6a5e30};  // "maxusedbuilding = %u\n"
inline constexpr GameText kDumpFirstByte{0x6a5e20};  // "%6u: %5u "
inline constexpr GameText kDumpRecordStart{0x6a5e18};  // "\n%6u: "
inline constexpr GameText kDumpByte{0x6a5e10};  // "%5u "
inline constexpr GameText kDumpTileLine{0x6a5dcc};  // "World[%3u][%3u]: %5u %5u %5u %5u %5u %5u %5u %5u %5u %5u %5u %5u\n"
// CLogicThread::PrepareDrawData (0x51f110).
inline constexpr GameText kLpCurrentDrawData{0x72ff3c};  // "lpCurrentDrawData" (out-of-memory check)
inline constexpr GameText kLogicDrawFile{0x72ff50};      // the __FILE__ "E:/Siedler3/Volker/LogicDraw.cpp" (backslashes)
inline constexpr GameText kWishOrderedLog{0x72ff18};     // "Wunsch, bestellt %u %u %u %u %u %u" (a garrison too big to draw)
// (end of logic-r9)
// libs-r10: std::bitset::_Xran (0x559550 and its copies).
inline constexpr GameText kInvalidBitsetPosition{0x731448};  // "invalid bitset<N> position"
// libs-r10: Dawson's crash report (Win32::RecordExceptionInfo 0x61b990 and its helpers).
inline constexpr GameText kCrashUnknown{0x7a52c4};  // "Unknown"
inline constexpr GameText kCrashLogFile{0x7a52b4};  // "errorlog.txt"
inline constexpr GameText kCrashLogCreateError{0x7a5294};  // "Error creating exception report"
inline constexpr GameText kCrashSeparator{0x7a5288};  // "\r\n\r\n\r\n\r\n"
inline constexpr GameText kCrashCaused{0x7a525c};  // "%s caused %s in module %s at %04x:%08x.\r\n"
inline constexpr GameText kCrashHandlerCalledIn{0x7a5238};  // "Exception handler called in %s.\r\n"
inline constexpr GameText kCrashReadFrom{0x7a522c};  // "Read from"
inline constexpr GameText kCrashWriteTo{0x7a5220};  // "Write to"
inline constexpr GameText kCrashAccessViolation{0x7a51f0};  // "%s location %08x caused an access violation.\r\n"
inline constexpr GameText kCrashNewLine{0x7a51ec};  // "\r\n"
inline constexpr GameText kCrashRegisters{0x7a51dc};  // "Registers:\r\n"
inline constexpr GameText kCrashRegistersEax{0x7a51b4};  // "EAX=%08x CS=%04x EIP=%08x EFLGS=%08x\r\n"
inline constexpr GameText kCrashRegistersEbx{0x7a518c};  // "EBX=%08x SS=%04x ESP=%08x EBP=%08x\r\n"
inline constexpr GameText kCrashRegistersEcx{0x7a5168};  // "ECX=%08x DS=%04x ESI=%08x FS=%04x\r\n"
inline constexpr GameText kCrashRegistersEdx{0x7a5144};  // "EDX=%08x ES=%04x EDI=%08x GS=%04x\r\n"
inline constexpr GameText kCrashCodeBytes{0x7a5130};  // "Bytes at CS:EIP:\r\n"
inline constexpr GameText kCrashCodeByte{0x7a5128};  // "%02x "
inline constexpr GameText kCrashUnreadableByte{0x7a5124};  // "?? "
inline constexpr GameText kCrashStackDump{0x7a5114};  // "\r\nStack dump:\r\n"
inline constexpr GameText kCrashStackAddress{0x7a510c};  // "%08x: "
inline constexpr GameText kSpace{0x6974e0};  // " "
inline constexpr GameText kCrashStackValue{0x7a5104};  // "%08x%s"
inline constexpr GameText kCrashStackDumpFailed{0x7a50d8};  // "Exception encountered during stack dump.\r\n"
inline constexpr GameText kCrashModuleList{0x7a52cc};  // "\r\n\tModule list: names, addresses, sizes, time stamps and file times:\r\n"
inline constexpr GameText kCrashFileDate{0x7a5340};  // " - file date is "
inline constexpr GameText kCrashModuleLine{0x7a5314};  // "%s, loaded at 0x%08x - %d bytes - %08x%s\r\n"
inline constexpr GameText kCrashTime{0x7a5354};  // "%d/%d/%d %02d:%02d:%02d"
inline constexpr GameText kCrashOccurredAt{0x7a53bc};  // "Error occurred at %s.\r\n"
inline constexpr GameText kCrashRunBy{0x7a53a8};  // "%s, run by %s.\r\n"
inline constexpr GameText kCrashProcessors{0x7a538c};  // "%d processor(s), type %d.\r\n"
inline constexpr GameText kCrashMemory{0x7a536c};  // "%d MBytes physical memory.\r\n"
// --- listview-r10 (Dirk\dialog.cpp): CListView::CreateCell's out-of-memory checks ---
inline constexpr GameText kLpCell{0x698b84};    // "lpCell"
inline constexpr GameText kLpUpDown{0x698b8c};  // "lpUpDown"
inline constexpr GameText kLpButton{0x698b98};  // "lpButton"
inline constexpr GameText kLpEdit{0x698ba4};    // "lpEdit"
inline constexpr GameText kLpText{0x698bac};    // "lpText"
// --- listview-r10 end ---
// --- drawer-r10 ---
// DirectX::CGameThread::OnStart / CApplication::OnStart: VERIFY(hKernel != NULL)
// (DirectX\Gamebase.cpp line 369, DirectX\Dxbase.cpp line 75).
inline constexpr GameText kOle32{0x79dfa8};               // "ole32"
inline constexpr GameText kCoInitializeEx{0x79df88};      // "CoInitializeEx"
inline constexpr GameText kVerifyKernelNotNull{0x79df98}; // "hKernel != NULL"
inline constexpr GameText kDxbaseFile{0x79e768};          // "E:\Siedler3\DirectX\Dxbase.cpp"
// Cpu_Detect (0x5c3810): the CPU names it stores in g_cpuName.
inline constexpr GameText kCpuIntelPentium{0x7a1340};  // "Intel Pentium"
inline constexpr GameText kCpuIntelPentiumPro{0x7a132c};  // "Intel Pentium Pro"
inline constexpr GameText kCpuIntelPentiumII{0x7a1318};  // "Intel Pentium II"
inline constexpr GameText kCpuAmd486{0x7a12e8};  // "AMD 486/Am5x86"
inline constexpr GameText kCpuAmdK5Model0{0x7a12f8};  // "AMD K5 Model 0"
inline constexpr GameText kCpuAmdK5Model1{0x7a1308};  // "AMD K5 Model 1"
inline constexpr GameText kCpuAmdK5Model2{0x7a12d8};  // "AMD K5 Model 2"
inline constexpr GameText kCpuAmdK5Model3{0x7a12c0};  // "AMD K5 Model 3"
inline constexpr GameText kCpuAmdK6{0x7a12d0};  // "AMD K6"
// CDrawer::InitSurfaces (0x42e430): its DebugLog formats and out-of-memory texts.
inline constexpr GameText kDrawFlags{0x6991cc};  // "DRAW: Flags %i %i %i %i"
inline constexpr GameText kLpBack{0x6991b8};  // "lpBack"
inline constexpr GameText kLpFlipPrimary{0x699158};  // "lpFlipPrimary"
inline constexpr GameText kDrawReopening{0x699138};  // "DRAW: Reopening graphics files"
inline constexpr GameText kDrawDetachFlags{0x699120};  // "DRAW: DetachFlags %u"
inline constexpr GameText kDrawOpen1{0x699110};  // "DRAW: Open.1"
inline constexpr GameText kDrawOpen2{0x699100};  // "DRAW: Open.2"
inline constexpr GameText kDrawOpen3{0x6990f0};  // "DRAW: Open.3"
inline constexpr GameText kDrawOpen4{0x6990e0};  // "DRAW: Open.4"
inline constexpr GameText kDrawOpen5{0x6990d0};  // "DRAW: Open.5"
inline constexpr GameText kDrawOpen6{0x6990c0};  // "DRAW: Open.6"
inline constexpr GameText kDrawOpen7{0x6990b0};  // "DRAW: Open.7"
inline constexpr GameText kDrawOpen23{0x6990a0};  // "DRAW: Open.23"
inline constexpr GameText kLpMouseSurface{0x699090};  // "lpMouseSurface"
inline constexpr GameText kLpLandscape{0x699084};  // "lpLandscape"
inline constexpr GameText kLpTextSurface{0x699074};  // "lpTextSurface"
inline constexpr GameText kProtectionLog{0x699020};  // "PROTECTION: %i %i %i %i %i %i %i"
inline constexpr GameText kDrawCreationError{0x699004};  // "DRAW: Error during creation"
// (end of drawer-r10)
// --- console-r10: Win32::CTimer, CMessageQueue::ProcessMessage, CCDAudio::CreateCallbackWindow, DetachModule.
inline constexpr GameText kKernel32{0x7a4188};                 // "Kernel32"
inline constexpr GameText kCreateWaitableTimerA{0x7a4170};     // "CreateWaitableTimerA"
inline constexpr GameText kOpenWaitableTimerA{0x7a415c};       // "OpenWaitableTimerA"
inline constexpr GameText kSetWaitableTimer{0x7a4148};         // "SetWaitableTimer"
inline constexpr GameText kCancelWaitableTimer{0x7a4134};      // "CancelWaitableTimer"
inline constexpr GameText kAssertDueTime32Bit{0x7a420c};       // "For due times of more than 32bit use Windows NT"
inline constexpr GameText kAssertDueTimePeriod{0x7a41d8};      // "For different due time and period use Windows NT"
inline constexpr GameText kTimeSetEventLog{0x7a41a8};          // "%u = timeSetEvent (%u, 0, TimeProc, this, %u)"
inline constexpr GameText kVerifyTimerId{0x7a4194};            // "iTimerId != NULL"
inline constexpr GameText kVerifyGetMessage{0x7a4284};         // "retval != -1"
inline constexpr GameText kVerifyRegisterClassEx{0x7a4aa0};    // "RegisterClassEx (&wc)"
inline constexpr GameText kVerifyCDWindow{0x7a4a88};           // "hWnd != NULL"
inline constexpr GameText kCDAudioTitle{0x7a4a98};             // "CDAUDIO"
inline constexpr GameText kCDAudioWindowClass{0x7a4ab8};       // "CDAUDIO CALLBACKWINDOW"
inline constexpr GameText kVerifyRetval{0x6976c0};             // "retval"
inline constexpr GameText kNotDetachingSection{0x7a50a0};      // "Not detaching a section"
inline constexpr GameText kNotDetachingHeader{0x7a50b8};       // "Not detaching the module header"
inline constexpr GameText kVerifyClientToScreen{0x69ab08};     // "::ClientToScreen (hWnd, &p)"
inline constexpr GameText kActivateAppLog{0x69ab44};           // "WM_ACTIVATEAPP %i"
inline constexpr GameText kVerifyGetCursorPos{0x69ab80};       // "GetCursorPos (&p)"
inline constexpr GameText kVerifyClipCursor{0x69ab70};         // "ClipCursor (&r)"
inline constexpr GameText kVerifyUnclipCursor{0x69ab94};       // "ClipCursor (NULL)"
// (end of console-r10)
// ------------------------------------------------------------ wip/dialog-r10 batch
// Dirk\dialog.cpp: the VERIFY expressions of the GDI text code
// (ui_text_draws.cpp, ui_dialog_fonts.cpp, ui_edit_text.cpp).
inline constexpr GameText kRetvalNotError{0x6976c8};     // "retval != ERROR"
inline constexpr GameText kRegionNotNull{0x6976d8};      // "hRGN != NULL"
inline constexpr GameText kDlgFontFailed{0x697748};      // "DLG: Font creation failed. Using default font"
inline constexpr GameText kGetTextMetrics{0x6977ac};     // "::GetTextMetrics (hDC, &tm)"
inline constexpr GameText kSelectListBoxFont{0x6977c8};  // "::SelectObject (hDC, GetFont (iFontTypeListBox)) != NULL"
// "::GetTextExtentExPoint (hDC, sDrawBuffer.c_str (), sDrawBuffer.length (), rExtents.right - ..."
inline constexpr GameText kGetTextExtentExPoint{0x697cfc};
inline constexpr GameText kSelectEditFont{0x697d7c};     // "::SelectObject (hDC, GetFont (iFontTypeEdit)) != NULL"
inline constexpr GameText kSelectPen{0x697db4};          // "::SelectObject (hDC, hPen)"
inline constexpr GameText kPenNotNull{0x697dd0};         // "hPen != NULL"
inline constexpr GameText kEditTextColor{0x697de0};      // "::SetTextColor (hDC, GetFontColor (iFontTypeEdit)) != CLR_INVALID"
inline constexpr GameText kFontIdTextColor{0x697ecc};    // "::SetTextColor (hDC, GetFontColor (iFontId)) != CLR_INVALID"
// "::SetTextColor (hDC, GetFontColor (iFontTypeButtonShadow)) != CLR_INVALID"
inline constexpr GameText kButtonShadowTextColor{0x697f08};
inline constexpr GameText kSelectFontId{0x697f54};       // "::SelectObject (hDC, GetFont (iFontId)) != NULL"
inline constexpr GameText kOwnTextColor{0x697fc4};       // "::SetTextColor (hDC, textcolor) != CLR_INVALID"
inline constexpr GameText kFontTextColor{0x697ff4};      // "::SetTextColor (hDC, GetFontColor (iFont)) != CLR_INVALID"
// "::SetTextColor (hDC, GetFontColor (iFontTypeTooltipShadow)) != CLR_INVALID"
inline constexpr GameText kTooltipShadowTextColor{0x698030};
// "::SetTextColor (hDC, GetFontColor (iFontTypeHeaderShadow)) != CLR_INVALID"
inline constexpr GameText kHeaderShadowTextColor{0x69807c};
inline constexpr GameText kSelectFontType{0x6980c8};         // "::SelectObject (hDC, GetFont (iFont)) != NULL"
// "::SetTextColor (hDC, GetFontColor (iFontTypeStaticText)) != CLR_INVALID"
inline constexpr GameText kStaticTextColor{0x6980f8};
inline constexpr GameText kSelectStaticTextFont{0x698140};  // "::SelectObject (hDC, GetFont (iFontTypeStaticText)) != NULL"
// "::SetTextColor (hDC, GetFontColor (iFontTypeStaticTextSelected)) != CLR_INVALID"
inline constexpr GameText kStaticTextSelectedColor{0x69817c};
// "::SelectObject (hDC, GetFont (iFontTypeStaticTextSelected)) != NULL"
inline constexpr GameText kSelectStaticTextSelectedFont{0x6981cc};
// "::SetTextColor (hDC, GetFontColor (iFontTypeListBox)) != CLR_INVALID"
inline constexpr GameText kListBoxTextColor{0x698498};
inline constexpr GameText kSelectListBoxFontNoScope{0x6984e0};  // "SelectObject (hDC, GetFont (iFontTypeListBox)) != NULL"
// "::SetTextColor (hDC, GetFontColor (iFontTypeListBoxSelected)) != CLR_INVALID"
inline constexpr GameText kListBoxSelectedTextColor{0x698518};
// "SelectObject (hDC, GetFont (iFontTypeListBoxSelected)) != NULL"
inline constexpr GameText kSelectListBoxSelectedFont{0x698568};
// (end of dialog-r10)
// drawer-r11
inline constexpr GameText kEventQueueOverflowAt{0x69926c};  // "CEventQueueOverflow Die Queue ist voll at: "
// wip/dialog-r11
inline constexpr GameText kLpSurface{0x6982e4};  // "lpSurface" (CStaticSurface's out-of-memory check)
inline constexpr GameText kEventQueueFile{0x6992dc};     // "E:\Siedler3\Dirk\eventqueue.cpp"
inline constexpr GameText kLpaQueue{0x6992d0};           // "lpaQueue"
inline constexpr GameText kLpCriticalSection{0x6992b4};  // "lpCriticalSection"
inline constexpr GameText kQueueMaxQueued{0x6992fc};     // "QUEUE: iMaxQueued: %u"
// console-r11:
inline constexpr GameText kCDRootTemplate{0x697684};  // bytes 2e 5c 5c 00 (FindCDDrive's root; its first character replaced)
inline constexpr GameText kMarkerGoldCD2{0x697630};  // "S3GOLD2.DAT" (GameConfig::FindCD)
inline constexpr GameText kMarkerGoldCD1{0x69763c};  // "S3GOLD1.DAT" (GameConfig::FindCD)
inline constexpr GameText kMarkerPlusCD{0x697648};  // "S3PLUS1.DAT" (GameConfig::FindCD)
inline constexpr GameText kMarkerAmazonsCD{0x697654};  // "S3QOTA1.DAT" (GameConfig::FindCD)
inline constexpr GameText kMarkerMissionCD{0x697660};  // "S3MCD1.DAT" (GameConfig::FindCD)
inline constexpr GameText kMarkerCD2{0x69766c};  // "S3CD2.DAT" (GameConfig::FindCD)
inline constexpr GameText kMarkerCD1{0x697678};  // "S3CD1.DAT" (GameConfig::FindCD)
inline constexpr GameText kVerifyCursorNotNull{0x69aab4};  // "hCursor != NULL"
inline constexpr GameText kVerifyLoadedCursor{0x69ab24};   // "vLoadedCursor [wNewId] != NULL" (SetGameCursor)
inline constexpr GameText kDisplayChangeLog{0x69aae4};     // "BASE: OnDisplayChange to %ux%ux%u"
inline constexpr GameText kSetCDDriveLog{0x697594};          // "DGLOB: SetCDDrive %i %s"
inline constexpr GameText kGetCDVideoDirectoryLog{0x6975ac};  // "DGLOB: GetCDVideoDirectory %i %s"
inline constexpr GameText kInvalidVideo{0x6975d0};            // "Invalid Video"
inline constexpr GameText kVideoFolderQuota{0x697600};        // "S3Qota\\Add\\1\\Datap0_"
inline constexpr GameText kVideoFolderAddOn1{0x697618};       // "S3\\Add\\001\\"
inline constexpr GameText kVideoFolderAddOn2{0x697624};       // "S3\\Add\\002\\"
// libs-r11: the credits text (ui/credits_layout.cpp, credits_view.cpp): its tags, entities, fonts and reports.
inline constexpr GameText kTagBody{0x733434};  // "<BODY>"
inline constexpr GameText kTagBr{0x73342c};  // "<BR>"
inline constexpr GameText kTagP{0x733428};  // "<P>"
inline constexpr GameText kTagB{0x733424};  // "<B>"
inline constexpr GameText kTagBEnd{0x73341c};  // "</B>"
inline constexpr GameText kTagI{0x733418};  // "<I>"
inline constexpr GameText kTagIEnd{0x733410};  // "</I>"
inline constexpr GameText kTagU{0x73340c};  // "<U>"
inline constexpr GameText kTagUEnd{0x733404};  // "</U>"
inline constexpr GameText kTagSub{0x7333fc};  // "<SUB>"
inline constexpr GameText kTagSubEnd{0x7333f4};  // "</SUB>"
inline constexpr GameText kTagH2{0x7333ec};  // "<H2>"
inline constexpr GameText kTagH2End{0x7333e4};  // "</H2>"
inline constexpr GameText kTagH3{0x7333dc};  // "<H3>"
inline constexpr GameText kTagH3End{0x7333d4};  // "</H3>"
inline constexpr GameText kTagH1{0x7333cc};  // "<H1>"
inline constexpr GameText kTagH1End{0x7333c4};  // "</H1>"
inline constexpr GameText kTagRed{0x7333bc};  // "<RED>"
inline constexpr GameText kTagGreen{0x7333b4};  // "<GREEN>"
inline constexpr GameText kTagBlue{0x7333ac};  // "<BLUE>"
inline constexpr GameText kTagYellow{0x7333a0};  // "<YELLOW>"
inline constexpr GameText kTagOrange{0x733394};  // "<ORANGE>"
inline constexpr GameText kTagWhite{0x73338c};  // "<WHITE>"
inline constexpr GameText kTagBlack{0x733384};  // "<BLACK>"
inline constexpr GameText kTagHandwriting{0x733374};  // "<HANDSCHRIFT>"
inline constexpr GameText kTagPrint{0x733364};  // "<DRUCKSCHRIFT>"
inline constexpr GameText kTagBodyEnd{0x73335c};  // "</BODY>"
inline constexpr GameText kTagMiddle{0x733354};  // "<MITTE>"
inline constexpr GameText kTagLeftMiddle{0x733344};  // "<LINKS-MITTE>"
inline constexpr GameText kTagCenter{0x733338};  // "<CENTER>"
inline constexpr GameText kTagCenterEnd{0x73332c};  // "</CENTER>"
inline constexpr GameText kTagMax10Frames{0x73331c};  // "<MAX-10-FRAMES>"
inline constexpr GameText kTagMax15Frames{0x73330c};  // "<MAX-15-FRAMES>"
inline constexpr GameText kTagMax20Frames{0x7332fc};  // "<MAX-20-FRAMES>"
inline constexpr GameText kTagMax30Frames{0x7332ec};  // "<MAX-30-FRAMES>"
inline constexpr GameText kTagMax40Frames{0x7332dc};  // "<MAX-40-FRAMES>"
inline constexpr GameText kTagMax60Frames{0x7332cc};  // "<MAX-60-FRAMES>"
inline constexpr GameText kTagMax80Frames{0x7332bc};  // "<MAX-80-FRAMES>"
inline constexpr GameText kTagMaxFrames{0x7332a8};  // "<MAX-IMAL-FRAMES>"
inline constexpr GameText kTagLeft{0x7332a0};  // "<LEFT="
inline constexpr GameText kEntityLt{0x733254};  // "&lt;"
inline constexpr GameText kEntityUumlSmall{0x73324c};  // "&uuml;"
inline constexpr GameText kEntityAumlSmall{0x733244};  // "&auml;"
inline constexpr GameText kEntityOumlSmall{0x73323c};  // "&ouml;"
inline constexpr GameText kEntityUuml{0x733234};  // "&Uuml;"
inline constexpr GameText kEntityAuml{0x73322c};  // "&Auml;"
inline constexpr GameText kEntityOuml{0x733224};  // "&Ouml;"
inline constexpr GameText kEntityNbsp{0x73321c};  // "&nbsp;"
inline constexpr GameText kCreditsTextSource{0x7331f4};  // "E:\Siedler3\Credits\cpp_exo_text.cpp"
inline constexpr GameText kCreditsScanningSource{0x7331ac};  // "E:\Siedler3\Credits\cmy_scanning.cpp"
inline constexpr GameText kCreditsOwnersSource{0x733174};  // "E:\Siedler3\Credits\cmy_owners.h"
inline constexpr GameText kFormatterOverflow{0x7331d8};  // "Formatter bufferüberlauf"
inline constexpr GameText kFileStuckMissing{0x733198};  // "file klemmt(fehlt?)"
inline constexpr GameText kOutOfMemoryText{0x733168};  // "OutOfMemory"
inline constexpr GameText kFileStuckReadError{0x733150};  // "file klemmt, lesefehler"
inline constexpr GameText kReadMode{0x7331d4};  // "r"
inline constexpr GameText kNoFont{0x733448};  // "kein font?!"
inline constexpr GameText kFontTakenTwice{0x733454};  // "font nicht nochmal belegbar!"
inline constexpr GameText kTokenize{0x7334d8};  // "tokenize"
inline constexpr GameText kDecimalFormat{0x73325c};  // "%d"
inline constexpr GameText kTextStueckName{0x73343c};  // "~TextStueck" (its catch report)
inline constexpr GameText kWindowsRefuses{0x7334c8};  // "windows streikt" (a GDI call failed)
inline constexpr GameText kStringTooLong{0x733260};  // "Sring zu lang" (sic)
inline constexpr GameText kCreditsDiversesSource{0x733270};  // "E:\Siedler3\Credits\cpp_exo_text__diverses.h"
inline constexpr GameText kCreditsFileName{0x7334e4};  // "data.dat"
// framework-r11: the exceptions' Describe texts (framework/win32_describe.cpp)
inline constexpr GameText kUnspecifiedExceptionAt{0x7a4618};  // "Unspecified exception occured at "
inline constexpr GameText kRunTimeErrorAt{0x7a4990};          // "CRunTimeError Runtime Error! at: "
inline constexpr GameText kProgrammingErrorAt{0x7a49b4};  // "CProgrammingError A programming error occurred at: "
inline constexpr GameText kTimeoutAt{0x7a4a08};               // "CTimeout Timeout elapsed at: "
inline constexpr GameText kAppNotActiveAt{0x79e730};  // "CAppNotActiveException Application is not active at: "
inline constexpr GameText kDataErrorAt{0x7a33f4};     // "CDataError Data not valid at: "
inline constexpr GameText kSyncErrorAt{0x7a343c};     // "CSyncError Data not valid or not synced at: "
inline constexpr GameText kReparseErrorAt{0x7a3498};  // "CReparseError Message should be reparsed at: "
// "Not enough memory! Please check/increase your virtual memory settings and disk space!"
inline constexpr GameText kNotEnoughMemory{0x7a46ac};
inline constexpr GameText kFileTextHead{0x7a4664};  // "File "
inline constexpr GameText kNotFound{0x7a1ad8};      // " not found!"
inline constexpr GameText kCWindowClassName{0x7a4598};  // "CWindow" (CWindow::GetWindowClass)
inline constexpr GameText kWindowedAppOnException{0x7a4564};  // "CWindowedApp::OnException" (a DebugLog)
inline constexpr GameText kThreadStarted{0x7a4460};  // "Thread gestartet" (a DebugLog)
inline constexpr GameText kThreadEnded{0x7a4450};    // "Thread beendet" (a DebugLog)
inline constexpr GameText kLpMainWindow{0x695fa8};  // "lpMainWindow" (CGameAppDraw::Initialize)
// "another finest directx game by volker und dirk ..." (the game window's title)
inline constexpr GameText kGameWindowTitle{0x79dee4};
inline constexpr GameText kSuppressingTimeout{0x79dea8};  // "GAMEBASE: Suppressing Timeout error during thread shutdown"
inline constexpr GameText kLeavingDanglingThread{0x79de7c};  // "GAMEBASE: Leaving dangling thread behind"
inline constexpr GameText kOnlyOneApplication{0x7a4474};  // "Only one instance of CApplication allowed"
// (end of framework-r11)
// console-r12: the 54-byte buffer the campaign progress is read into starts
// as this text ("1234567890" repeated, 53 digits; GameConfig::ReadCampaigns).
inline constexpr GameText kCampaignBufferTemplate{0x69743c};
inline constexpr GameText kLpBag{0x7a4078};  // "lpBag" (CWin32Waitable's out-of-memory checks)
// framework-r12: Win32::CStructuredException (framework/win32_structured_exception.cpp)
inline constexpr GameText kCouldNotBeSpecified{0x7a4868};  // "could not be specified" (its message)
inline constexpr GameText kStructuredExceptionTitle{0x7a4850};  // "Structured Exception" (the crash report's title)
inline constexpr GameText kStructuredExceptionHead{0x7a4978};  // "Structured Exception "
inline constexpr GameText kOccurredAt{0x7a4968};               // " occurred at "
inline constexpr GameText kPeriodSpace{0x7a4964};              // ". "
inline constexpr GameText kReadFrom{0x7a4958};                 // "Read from "
inline constexpr GameText kWriteTo{0x7a494c};                  // "Write to "
inline constexpr GameText kFailedPeriod{0x7a4940};             // " failed."
inline constexpr GameText kIntegerDivisionByZero{0x7a4924};    // "Integer division by zero."
inline constexpr GameText kStackOverflow{0x7a4914};            // "Stack overflow."
inline constexpr GameText kFloatDivisionByZero{0x7a48fc};      // "Float division by zero"
inline constexpr GameText kFloatDenormalOperand{0x7a48e4};     // "Float denormal operand"
inline constexpr GameText kFloatInvalidOperation{0x7a48cc};    // "Float invalid operation"
inline constexpr GameText kFloatOverflow{0x7a48bc};            // "Float overflow"
inline constexpr GameText kFloatStackCheck{0x7a48a8};          // "Float stack check"
inline constexpr GameText kFloatUnderflow{0x7a4898};           // "Float underflow"
inline constexpr GameText kFloatInexactResult{0x7a4880};       // "Float inexact result"
// framework-r12: the unhandled-exception handlers (framework/win32_unhandled.cpp)
inline constexpr GameText kThreadUnhandledPrefix{0x7a43e4};  // "CThread::HandleUnhandledException: "
inline constexpr GameText kThreadUnknownException{0x7a4408};  // "CThread::HandleUnhandledException: Unknown exception"
inline constexpr GameText kErrorTitle{0x7a43dc};             // "Error!" (MessageBoxA's caption)
inline constexpr GameText kNoMemoryForExceptionHandling{0x7a43b0};  // "Not enough memory for exception handling"
inline constexpr GameText kUnknownExceptionShouldnt{0x7a437c};  // "Got an unknown exception. This shouldn't happen!"
// The C runtime's exception::what 0x621660 for an exception without a text
// (host: msvc6/host_crt_eh.cpp).
inline constexpr GameText kCrtUnknownException{0x65de24};  // "Unknown exception"
inline constexpr GameText kStlExceptionOccurred{0x7a435c};  // "BASE: STL Exception occurred %s" (CThread::Execute)
// "CApplication::HandleUnhandledException: Terminating the process. No destructors called"
inline constexpr GameText kApplicationTerminating{0x7a44e8};
// framework-r12: framework/win32_thread_members.cpp
inline constexpr GameText kLpSigActive{0x79df4c};    // "lpSigActive" (CGameThread's constructor)
inline constexpr GameText kLpSignalGuard{0x79df3c};  // "lpSignalGuard"
// (end of framework-r12)
// libs-r12: the RTTI runtime's errors (msvc6/crt_rtti.cpp)
inline constexpr GameText kBadDynamicCast{0x65dc5c};         // "Bad dynamic_cast!"
inline constexpr GameText kTypeidOfNull{0x65dc2c};           // "Attempted a typeid of NULL pointer!"
inline constexpr GameText kBadReadPointerNoRtti{0x65dc08};   // "Bad read pointer - no RTTI data!"
inline constexpr GameText kAccessViolationNoRtti{0x65dbcc};  // "Access violation - no RTTI data!"
// libs-r12: std::_Xlen / std::_Xran's messages (msvc6/std_xthrow.cpp)
inline constexpr GameText kStdStringTooLong{0x65db60};          // "string too long"
inline constexpr GameText kStdInvalidStringPosition{0x65db70};  // "invalid string position"
// libs-r13: PaintLib's CPicDecoder::raiseError (thirdparty/paintlib_errors.cpp)
inline constexpr GameText kPaintlibDecoderError{0x73358c};  // "Decoder error: %s\n"
inline constexpr GameText kPaintlibTraceMode{0x7335b4};     // "a+t" (fopen mode of the trace file)
// s4: png_create_read_struct (thirdparty/png_create_read.cpp), CPNGDecoder::DoDecode and
// CPicDecoder::MakeBmpFromFile (thirdparty/paintlib_decode.cpp).
inline constexpr GameText kPngLibpngVersion{0x7335d4};       // "1.0.2" (png_libpng_ver)
inline constexpr GameText kPngIncompatibleVersion{0x73375c};  // "Incompatible libpng version in application and library"
inline constexpr GameText kZlibMemoryError{0x733740};        // "zlib memory error"
inline constexpr GameText kZlibVersionError{0x73372c};       // "zlib version error"
inline constexpr GameText kZlibUnknownError{0x733718};       // "Unknown zlib error"
inline constexpr GameText kPaintlibPngVersion{0x733584};     // "1.0.2" (PNG_LIBPNG_VER_STRING, DoDecode's)
inline constexpr GameText kPaintlibDecodingFile{0x7335b8};   // "--- Decoding file %s. ---\n"
inline constexpr GameText kPaintlibOpeningFailed{0x7335a0};  // "Opening %s failed"
// lobbyclient-r14: the out-of-memory check of CLobbyClient::NewSession 0x5dcbd0.
inline constexpr GameText kLpSession{0x7a2310};               // "lpSession"
inline constexpr GameText kLobbyClientSourceFile{0x7a1888};   // "E:\Siedler3\Dirk\lobbyclient.cpp"
// session-r15: DirectX\netsession.cpp (framework/directx_netsession*.cpp)
inline constexpr GameText kLpConnection{0x79ef0c};    // "lpConnection"
inline constexpr GameText kNetsessionFile{0x79ef1c};  // "E:\Siedler3\DirectX\netsession.cpp"
inline constexpr GameText kDPOpen{0x79f0f8};          // "CDirectPlay::DPOpen"
inline constexpr GameText kDPEnumPlayers{0x79f0dc};   // "CDirectPlay::DPEnumPlayers"
inline constexpr GameText kNotSupportedYet{0x79f1cc};  // "Not supported yet"
inline constexpr GameText kDPlayErrorReported{0x79f29c};  // "DPLAY: DPlay error %x reportet"
inline constexpr GameText kDPlayDestroyPlayerError{0x79f310};  // "DPLAY: Error %x occurred during DestroyPlayer %x"
inline constexpr GameText kNetUnknownSender{0x79f344};  // "NET: Message received from unknown player %x"
inline constexpr GameText kDPlaySendToAllError{0x79f374};  // "DPLAY: Error %x occurred during send from %x to all flags %u"
inline constexpr GameText kDPlaySendError{0x79f3b4};  // "DPLAY: Error %x occurred during send from %x to %x flags %u"
inline constexpr GameText kDPlayGetPlayerDataError{0x79f3f0};  // "DPLAY: Error %x occurred during getplayerdata from %x to all flags %u"
inline constexpr GameText kDPlayGetMessageCountError{0x79f438};  // "DPLAY: Error %x occurred during GetMessageCount from %x"
inline constexpr GameText kDPlayKillError{0x79f470};  // "DPLAY: Error %x occurred during Kill %x"
inline constexpr GameText kNetCloseBegin{0x79f150};   // "NET: Close begin"
inline constexpr GameText kDPClose{0x79f138};         // "CDirectPlay::DPClose"
inline constexpr GameText kNetCloseEndException{0x79f10c};  // "NET: Close end exception"
inline constexpr GameText kNetCloseEnd{0x79f128};     // "NET: Close end"
inline constexpr GameText kDPEnumSessions{0x79f164};  // "CDirectPlay::DPEnumSessions"
inline constexpr GameText kNetStopFindSession{0x79f180};   // "NET: Stop find session %i"
inline constexpr GameText kNetStartFindSession{0x79f19c};  // "NET: Starting find session"
inline constexpr GameText kDPSysSessionLost{0x79f280};      // "DPSYS_SESSIONLOST empfangen"
inline constexpr GameText kDPSysDestroyPlayer{0x79f258};    // "DPSYS_DESTROYPLAYERORGROUP empfangen"
inline constexpr GameText kDPSysCreatePlayer{0x79f234};     // "DPSYS_CREATEPLAYERORGROUP empfangen"
inline constexpr GameText kDPSysHost{0x79f21c};             // "DPSYS_HOST empfangen"
inline constexpr GameText kDPSysSetSessionDesc{0x79f1e0};   // "DPSYS_SETSESSIONDESC empfangen"
inline constexpr GameText kDPSysUnsupported{0x79f200};      // "Unsupported DPSYS Message"
// lobbyclient-r15: CHelperThread::OnIdle 0x5c4520.
inline constexpr GameText kLobVeryLongWait{0x7a1380};  // "LOB: Sehr lange 500 Millisekunden %i"
inline constexpr GameText kLobbyClientErrorFormat{0x7a2104};  // "Lobby Client error #%i occurred at %s" (0x5d9cc0)
// lobbydialogs-r16: CLobbyManager::UnlinkGameGroups 0x454c20.
inline constexpr GameText kLobUnlink{0x69a8c4};  // "LOB: Unlink %i %i"
// lobbydialogs-r16: CLobbyManager::JoinStateGroup 0x452160.
inline constexpr GameText kInvalidZone{0x69a7e0};        // "Invalid zone"
inline constexpr GameText kLobbyManagerFile{0x69a7f0};   // "E:\Siedler3\Dirk\LobbyManager.cpp"
// lobbydialogs-r17: CLobbyManager::MoveSelection 0x457330.
inline constexpr GameText kInvalidDirection{0x69a8d8};  // "Invalid direction"
// r20-part2: CLobbyManager::Update 0x4532f0, the message theme groups by language.
inline constexpr GameText kMessageThemesGerman{0x69a898};  // "MessageThemesGerman"
inline constexpr GameText kMessageThemesEnglish{0x69a880};  // "MessageThemesEnglish"
inline constexpr GameText kMessageThemesItalian{0x69a868};  // "MessageThemesItalian"
inline constexpr GameText kMessageThemesFrench{0x69a854};  // "MessageThemesFrench"
inline constexpr GameText kMessageThemesPolish{0x69a840};  // "MessageThemesPolish"
inline constexpr GameText kMessageThemesSpanish{0x69a828};  // "MessageThemesSpanish"
inline constexpr GameText kMessageThemesKorean{0x69a814};  // "MessageThemesKorean"
// lobbydialogs-r16: CLogonStatusDialog::Close 0x43aa30 / RunDownloadDialog 0x43bed0.
inline constexpr GameText kSurvived{0x6998cc};           // "Survived"
inline constexpr GameText kLpDialog{0x699768};           // "lpDialog"
inline constexpr GameText kLobbyDialogsFile{0x699774};   // "E:\Siedler3\Dirk\LobbyDialogs.cpp"
// r20-part1: CDownloadDialog::CDownloadDialog 0x43cad0.
inline constexpr GameText kPatchUsingFtpServer{0x699b3c};        // "PATCH: Using FTP server %s"
inline constexpr GameText kPatchDownloadingPatchfile{0x699b1c};  // "PATCH: Downloading Patchfile %s"
inline constexpr GameText kLpFtp{0x699b14};                      // "lpFTP"
inline constexpr GameText kLogonResult{0x6999a0};                // "LogonResult %u" (CLogonStatusDialog::OnPoll)
// netdialogs-r16: Menus::CDrawThread::CDrawThread 0x492f50 (the timer's out-of-memory check).
inline constexpr GameText kNetdialogsFile{0x69e7e4};     // "E:\Siedler3\Dirk\netdialogs.cpp"
// r20-part4: Menus::CDrawThread::PromptForCD 0x497040's assert and debug log.
inline constexpr GameText kNetdialogsInvalidSwitch{0x69f6fc};  // "Invalid switch"
// b3-part7: CGameSetupDialog::Validate 0x48abd0 (the computer-count assert, the random map).
inline constexpr GameText kWrongComputerCount{0x69f2f4};  // "Falsche Computerzahl"
inline constexpr GameText kRandomMapPath{0x69f2ec};       // "\Random" (one backslash, then Random)
inline constexpr GameText kCdCheck1{0x69f6ec};                // "CHECK.1: %i %i"
inline constexpr GameText kCdCheck2{0x69f6dc};                // "CHECK.2: %i %i"
inline constexpr GameText kCdCheck3{0x69f6c8};                // "CHECK.3: %i %i %i"
inline constexpr GameText kCdCheck4{0x69f6b4};                // "CHECK.4: %i %i %i"
inline constexpr GameText kVideoErrorFormat{0x69f674};          // "%s (Error code %i)" (CDrawThread::OnGameEnded)
inline constexpr GameText kIntroVideoFile{0x69f688};            // "01_00_00.dat" (the intro video, CDrawThread::Update)
inline constexpr GameText kNoDefaultForState{0x69f698};        // "No default for this state" (CDrawThread::SetActualScreen)
inline constexpr GameText kActualScreenPtr{0x69f664};          // "lpActualScreen" (CDrawThread::SetActualScreen)
// lobby-r16: CUDPSession::AddSender 0x5ee8a0 / Receive 0x5ee5d0 (out-of-memory checks).
inline constexpr GameText kLpAddr{0x7a2b24};     // "lpAddr"
inline constexpr GameText kLplpFrom{0x7a2b18};   // "*lplpFrom"
inline constexpr GameText kLpEventFile{0x69c6b8};          // "lpEventFile"
inline constexpr GameText kNetEventRecorded{0x69d1e0};     // "NET: Event recorded at ExecuteStep: %u"
inline constexpr GameText kNetEventQueued{0x69cab0};       // "NET: Event queued for ExecuteStep: %u"
inline constexpr GameText kParamsDestroyPlayer{0x699608};  // "PARAMS: DestroyPlayer %i %i %i"
// netdialogs-r17: the MCI commands of Menus::PlayBriefingAudio / StopBriefingAudio.
inline constexpr GameText kMciOpen{0x69f73c};                // "open "
inline constexpr GameText kMciAliasBriefing{0x69f724};       // " alias siedler3briefing"
inline constexpr GameText kMciPlayBriefing{0x69f70c};        // "play siedler3briefing"
inline constexpr GameText kMciStopBriefing{0x69f75c};        // "stop siedler3briefing"
inline constexpr GameText kMciCloseBriefing{0x69f744};       // "close siedler3briefing"
// netdialogs-r17: Menus::priv::CDrawer::StopVideo 0x498d60.
inline constexpr GameText kVideoAlias{0x69f820};             // "test"
inline constexpr GameText kStopAvi{0x69f868};                // "STOPAVI"
inline constexpr GameText kMciCloseWait{0x69f858};           // "close %s wait"
inline constexpr GameText kStopAviEnd1{0x69f848};            // "STOPAVI end 1"
inline constexpr GameText kStopAviEnd2{0x69f838};            // "STOPAVI end 2"
inline constexpr GameText kStopAviEnd3{0x69f828};            // "STOPAVI end 3"
// b3-part6: Menus::priv::CDrawer::PlayVideo 0x4988d0.
inline constexpr GameText kMciOpenAviVideo{0x69f804};        // "open AVIVideo!%s alias %s"
inline constexpr GameText kMciWindowHandle{0x69f7f0};        // "window %s handle %u"
inline constexpr GameText kMciStatusWindowHandle{0x69f7d8};  // "status %s window handle"
inline constexpr GameText kMciPlayWindowNotify{0x69f7c0};    // "play %s window notify"
inline constexpr GameText kMciResultLog{0x69f7b4};           // "MCI: %i %s"
inline constexpr GameText kMenuDrawInitDone{0x69f608};       // "Menus::CDrawThread: Initialisierung abgeschlossen"
inline constexpr GameText kVerifyGetCursorPosCursor{0x69f774};// "::GetCursorPos (&pCursor)"
inline constexpr GameText kVerifyClientToScreenMain{0x69f790};// "::ClientToScreen (hMainWindow, &p)"
// netdialogs-r17: CMainMenu::OnHelpButton 0x4763c0.
inline constexpr GameText kManualFolder{0x69e85c};           // "Manual"
inline constexpr GameText kManualPage{0x69e84c};             // "Manual\main.htm"
inline constexpr GameText kManualViewer{0x69e838};           // "Manual\iviewp32.exe"
inline constexpr GameText kTipsFolder{0x69e830};             // "Tips"
inline constexpr GameText kTipsPage{0x69e820};               // "Tips\main.htm"
inline constexpr GameText kTipsViewer{0x69e80c};             // "Tips\iviewp32.exe"
inline constexpr GameText kVerbOpen{0x69e804};               // "open"
// session-r17: CPlayerIndex open / answer (net/protocol_lifetime.cpp)
inline constexpr GameText kLpProtocol{0x7a1854};  // "lpProtocol"
// CLMMessageBlock::GetSize 0x601550
inline constexpr GameText kDataLengthAtMostUshrtMax{0x7a35a4};  // "data.Length () <= USHRT_MAX"
// CPlayerProtocol::Close 0x604790
inline constexpr GameText kInvalidProtocolState{0x7a3adc};  // "Invalid state"
// CPlayerProtocol::ReceivedOpenConnection 0x605e90 (the reparse error's message)
inline constexpr GameText kReceivedOpenConnection{0x7a3cf0};  // "CPlayerProtocol::ReceivedOpenConnection"
// CLobbyProtocol::AdjustPlayerTimeout 0x6091c0
inline constexpr GameText kIsPlayerContained{0x7a4010};  // "IsPlayerContained (lpPlayer)"
// CPlayerProtocol::ReceivedCloseConnection 0x606050
inline constexpr GameText kStateOpenOrCloseMe{0x7a3d18};  // "(state == iStateOpen) || (state == iStateCloseMe)"
// lobbyclient-r17: CLobbySession::vf00_sub48 (net/lobby_session_logout.cpp)
inline constexpr GameText kDroppedBytes{0x7a1ca8};         // "Dropped %u bytes to %s"
inline constexpr GameText kSearchingLobbyServer{0x7a1a68};  // "Searching Lobby Server at %s"
inline constexpr GameText kNetCloseSession{0x69d33c};      // "NET: CloseSession"
inline constexpr GameText kNetOnDeletePlayer{0x69d50c};       // "NET: OnDeletePlayer mit Id %x"
inline constexpr GameText kNetDeletingDelSyncEntry{0x69d4e0};  // "NET: Deleting Del-Sync entry for dpid %x"
inline constexpr GameText kLobGetPlayerFromId5{0x69d4c8};     // "LOB: GetPlayerFromId.5"
inline constexpr GameText kNetNames{0x69d35c};             // "NET: Names %s %s"
// netb-r17: ~CNetThread's statistics (padded with spaces in the binary)
inline constexpr GameText kNetStatistics{0x69c9ec};  // "NET: Statistics"
inline constexpr GameText kNetStatPacketsReceived{0x69c9c4};  // "NET: iPacketsReceived: %u"
inline constexpr GameText kNetStatBytesReceived{0x69c99c};  // "NET: iBytesReceived: %u"
inline constexpr GameText kNetStatBytesSent{0x69c974};  // "NET: iBytesSent: %u"
inline constexpr GameText kNetStatChecksumFailures{0x69c94c};  // "NET: iChecksumFailures %u"
inline constexpr GameText kNetStatCurrentStepsSent{0x69c924};  // "NET: iCurrentStepsSents %u"
inline constexpr GameText kNetStatRequestsReceived{0x69c8fc};  // "NET: iRequestsReceived: %u"
inline constexpr GameText kNetStatAnnouncesReceived{0x69c8d4};  // "NET: iAnnouncesReceived: %u"
inline constexpr GameText kNetStatAcknowledgesReceived{0x69c8ac};  // "NET: iAcknowledgesReceived: %u"
inline constexpr GameText kNetStatMultipleRequests{0x69c884};  // "NET: iMultipleRequestsReceived: %u"
inline constexpr GameText kNetStatMultipleAnnounces{0x69c85c};  // "NET: iMultipleAnnouncesReceived: %u"
inline constexpr GameText kNetStatMultipleAcknowledges{0x69c834};  // "NET: iMultipleAcknowledgesReceived: %u"
inline constexpr GameText kNetStatLogicPaused{0x69c80c};  // "NET: iLogicPaused: %u"
inline constexpr GameText kNetStatLogicCurrentSteps{0x69c7e4};  // "NET: iLogicCurrentStepsReceived: %u"
inline constexpr GameText kColon{0x69748c};               // ":" (the lobby's address text, lobby_address_text.cpp)
inline constexpr GameText kDownloadProgressFormat{0x699b58};  // "%s %i %s %i %s" (CDownloadDialog's poll, CLobbyDialog::OnIdle)
inline constexpr GameText kLobbyErrorFormat{0x69a3f0};  // "Lobbyfehler #%i" (CLobbyDialog::OnIdle)
inline constexpr GameText kOptionDebug{0x696464};  // "-debug" (ParseCommandLine)
inline constexpr GameText kOptionNetMon{0x69645c};  // "-netmon" (ParseCommandLine)
inline constexpr GameText kOptionRecord{0x696454};  // "-record" (ParseCommandLine)
inline constexpr GameText kOptionPlay{0x69644c};  // "-play" (ParseCommandLine)
inline constexpr GameText kOptionDemo{0x696444};  // "-demo" (ParseCommandLine)
inline constexpr GameText kOptionDetach{0x69643c};  // "-detach" (ParseCommandLine)
inline constexpr GameText kOptionNoDetach{0x696430};  // "-nodetach" (ParseCommandLine)
inline constexpr GameText kOptionNoPatch{0x696424};  // "-nopatch" (ParseCommandLine)
inline constexpr GameText kOptionHelp{0x69641c};  // "-help" (ParseCommandLine)
inline constexpr GameText kHelpTitle{0x69640c};  // "Siedler3 Hilfe" (ParseCommandLine)
inline constexpr GameText kHelpHelp{0x6963dc};  // "  -help ..." (ParseCommandLine)
inline constexpr GameText kHelpNoPatch{0x696390};  // "  -nopatch ..." (ParseCommandLine)
inline constexpr GameText kHelpDetach{0x696310};  // "  -detach ..." (ParseCommandLine)
inline constexpr GameText kHelpNoDetach{0x6962b0};  // "  -nodetach ..." (ParseCommandLine)
inline constexpr GameText kHelpVersion{0x696278};  // "  -version ..." (ParseCommandLine)
inline constexpr GameText kHelpDemo{0x696234};  // "  -demo ..." (ParseCommandLine)
inline constexpr GameText kHelpPlay{0x696204};  // "  -play ..." (ParseCommandLine)
inline constexpr GameText kHelpRecord{0x6961c0};  // "  -record ..." (ParseCommandLine)
inline constexpr GameText kHelpNetMon{0x696180};  // "  -netmon ..." (ParseCommandLine)
inline constexpr GameText kHelpDebug{0x696144};  // "  -debug ..." (ParseCommandLine)
inline constexpr GameText kHelpCdAudio{0x6960e4};  // "  -cdaudioXY ..." (ParseCommandLine)
inline constexpr GameText kNetOnLogicCurrentStep{0x69cb80};  // "NET: OnLogicCurrentStep: %u max: %u"
inline constexpr GameText kNetOnLogicRequest{0x69cbd4};      // "NET: OnLogicRequest %i %i"
inline constexpr GameText kNetLogicRequestBuffered{0x69cba4};  // "NET: LogicRequest buffered due to TTP"
inline constexpr GameText kLpNew{0x69cbcc};                  // "lpNew" (an out-of-memory assertion text; also OnNetRequest 0x46c8d0)
inline constexpr GameText kNetUnsentAnnounces{0x69cb0c};  // "NET: Did not send %i accounces"
inline constexpr GameText kNetBundleServerLog{0x69cad8};  // "NET: BundleNetDataServer Step: %i Size: %i  TTP: %i"
inline constexpr GameText kNetBundleClientLog{0x69cb2c};  // "NET: BundleNetDataClient %i %i"
// r18-part5: CTCPConnectionShortcut's names
inline constexpr GameText kConfiguredInternetConnection{0x79ef70};  // "Configured Internet Connection"
inline constexpr GameText kInternetConnectionTo{0x79ef90};          // "Internet connection to "
// r18-part2: LobbyDialog_OpenPrivateChat 0x44aba0.
inline constexpr GameText kWaitingForAnswer{0x69a588};   // "Warte auf Antwort"
inline constexpr GameText kNoFreePrivateChat{0x69a56c};  // "No free private chat slot"
// r18-part7: CLMGeneric::ReadDwordList 0x603580 (net/lobby_read_dword_list.cpp)
inline constexpr GameText kSizeIsDwords{0x7a390c};  // "(GetSize () - sizeof (MsgHeader)) % sizeof (unsigned int) == 0"
// r18-part7: Lobby_HideGroup 0x5dbb60 (net/lobby_hide_group.cpp)
inline constexpr GameText kVisibleGroupsContains{0x7a229c};  // "vVisibleGroups.contains (group)"
// r18-part7: CPlayerProtocol::TakeInSequence 0x605a40 (net/protocol_take_in_sequence.cpp)
inline constexpr GameText kMsgIdBelowMax{0x7a3cb0};  // "msgid < UINT_MAX"
// r18-part7: the user description data getters 0x5eae00 / 0x5ebbb0 (net/lobby_user_description_data.cpp)
inline constexpr GameText kUserDescriptionFits{0x7a28ac};  // "GetSize () >= pos + GetUserDescriptionDatasize ()"
// r18-part7: Lobby::CLMIdList::GetIds 0x5e9b70 (net/lobby_read_id_list.cpp)
inline constexpr GameText kIdListHasCount{0x7a280c};  // "GetSize () >= sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int)"
inline constexpr GameText kIdListSizeMatches{0x7a27a0};  // "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (int) + entries * sizeof"
// r18-part7: CLMMessageHandler::OnInvalidMessage 0x603c20 (net/lobby_invalid_message.cpp)
inline constexpr GameText kInvalidMessage{0x7a3a00};  // "Invalid message %u"
// r18-part4: CNetSession::SyncPlayerList (0x471a60)
inline constexpr GameText kNetClearingSyncEntry{0x69d770};  // "NET: Clearing Sync entry %x %u"
inline constexpr GameText kNetAddingAddSync{0x69d730};      // "NET: Adding Add-Sync entry for dpid %x"
inline constexpr GameText kNetAddingDelSync{0x69d708};      // "NET: Adding Del-Sync entry for dpid %x"
// r18-part4: CNetThread::OnNetAcknowledge (0x46d190)
inline constexpr GameText kNetOnNetAcknowledge{0x69cd30};    // "NET: OnNetAcknowledge %i %i %i"
inline constexpr GameText kNetAcknowledgeRefused{0x69cd04};  // "NET: Acknowledge due to TTP not accepted"
// r18-part4: CNetThread::OnNetExecuteTo (0x46d370)
inline constexpr GameText kNetExecuteTo{0x69cd90};          // "NET: ExecuteTo: %u"
inline constexpr GameText kNetReq2Null{0x69cd78};           // "NET: req2 == NULL"
inline constexpr GameText kNetExecuteToRefused{0x69cd50};   // "NET: ExecuteTo due to TTP not accepted"
inline constexpr GameText kReq{0x69cd8c};                   // "req" (its out-of-memory throw)
// r18-part4: CNetThread::OnPingTimeReceived (0x46ec90)
inline constexpr GameText kNetPingTimeReceived{0x69d1a0};  // "NET: Ping time received %u, %u"
inline constexpr GameText kNetTimingsAdapted{0x69d138};    // "NET: Timings angepaßt an Spieler %i mit Ping von %u. Latency: ..."
// r18-part4: CNetThread::OnNetRequest (0x46c8d0)
inline constexpr GameText kNetOnNetRequest{0x69cc30};    // "NET: OnNetRequest %i %i %i"
inline constexpr GameText kNetRequestRefused{0x69cbf0};  // "NET: Request due to TTP not accepted"
inline constexpr GameText kNetAnnounce{0x69cc18};        // "NET: Announce %u, %u"
inline constexpr GameText kLpFromIsServer{0x7a1d78};  // "lpFrom == lpServer" (CLobbySession's handlers' ASSERT)
inline constexpr GameText kNotVisibleGroup{0x7a2278};  // "! vVisibleGroups.contains (group)" (CGroup::AddVisibleGroup's ASSERT)
inline constexpr GameText kIndexFound{0x7a1df4};  // "index != -1" (CLobbySession's handlers' ASSERT)
inline constexpr GameText kLogRemoveGroupFromGroup{0x7a205c};  // "LOB: OnRemoveGroupFromGroup %i %i"
inline constexpr GameText kLogChatPartnerLeftGroup{0x7a2080};  // "LOB: PrivateChat partner left the group %i %i" (OnRemovePlayerFromGroup)
inline constexpr GameText kJoinedGroupsContain{0x7a1f70};  // "vJoinedGroups.contains (lpMsg->GetGroupId ())" (OnChatMessage's ASSERT)
inline constexpr GameText kGroupMemberContains{0x7a1f3c};  // "group.GetMember ().contains (lpMsg->GetPlayerId ())" (OnChatMessage's ASSERT)
inline constexpr GameText kLogDroppingChat{0x7a1f18};  // "LOBBY: Dropping chatmessage from %i" (OnChatMessage)
inline constexpr GameText kPrivateChatsContain{0x7a1ee8};  // "vPrivateChats.contains (lpMsg->GetPlayerId ())" (OnChatMessage's ASSERT)
inline constexpr GameText kChatAddressIsSender{0x7a1ec8};  // "chat.GetAddress () == lpFrom" (OnChatMessage's ASSERT)
inline constexpr GameText kChatPartnerIsSender{0x7a1e8c};  // "chat.GetPlayer ().GetPlayerId () == lpMsg->GetPlayerId ()" (OnChatMessage's ASSERT)
inline constexpr GameText kNotJoinedGroupsContain{0x7a202c};  // "! vJoinedGroups.contains (lpMsg->GetGroupId ())" (OnAddGroupToGroup's ASSERT)
inline constexpr GameText kGroupIdIsZero{0x7a2010};  // "lpMsg->GetGroupId () == 0" (OnAddGroupToGroup's ASSERT)
inline constexpr GameText kMemberIndexValid{0x7a1fec};  // "i < group.GetMember ().entries ()" (OnAddGroupToGroup's ASSERT)
inline constexpr GameText kNotPrivateChatsContain{0x7a1fb8};  // "! vPrivateChats.contains (player.GetPlayerId ())" (OnAddGroupToGroup's ASSERT)
inline constexpr GameText kFoundOrNoServerOrServer{0x7a1e58};  // "found || (lpServer == NULL) || (lpServer == lpFrom)" (OnResult's ASSERT that a result comes from a private chat partner, no server or the server)
inline constexpr GameText kLogResult{0x7a1e48};  // "LOB: Result %i" (OnResult's DebugLog of the result code)
inline constexpr GameText kLogonRetvalPending{0x7a1e2c};  // "LogonRetval == LogonPending" (OnResult's ASSERT that a logon is pending (+0x118 == 3))
inline constexpr GameText kLobbyServer{0x7a1e1c};  // "bLobbyServer" (OnResult's ASSERT that the session talks to a lobby server (+0x115))
inline constexpr GameText kLogAcceptPrivateChat{0x7a1e00};  // "LOB: Accept private chat %i" (OnResult's DebugLog of an accepted private chat)
inline constexpr GameText kChatIndexAddressIsSender{0x7a1dc4};  // "vPrivateChats [index].GetAddress () == lpFrom" (OnResult's ASSERT that the private chat's address is the sender)
inline constexpr GameText kChatIndexNotAccepted{0x7a1da0};  // "! vPrivateChats [index].Accepted ()" (OnResult's ASSERT that the private chat is not accepted yet)
inline constexpr GameText kLogUnknownResult{0x7a1d8c};  // "Unknown result %i" (OnResult's DebugLog of an unknown result code)
inline constexpr GameText kProtocolPending{0x7a1d40};  // "bProtocolPending" (CLobbySession::vf22_sub48's ASSERT)
inline constexpr GameText kNotAnswerReceived{0x7a1d24};  // "! bProtocolAnswerReceived" (vf22_sub48's ASSERT)
inline constexpr GameText kIndexServer{0x7a1d68};  // "bIndexServer" (CLobbySession::vf29_sub48's ASSERT)
inline constexpr GameText kNoServer{0x7a1d54};  // "lpServer == NULL" (vf29_sub48's ASSERT)
inline constexpr GameText kLogChatResponse{0x7a1fa0};  // "LOB: Chat Response: %s" (CLobbySession::vf18_sub48)
inline constexpr GameText kLogConnectionClosed{0x7a1cc0};  // "ConnectionClosed %s %i %i" (CLobbySession::OnConnectionClosed)
inline constexpr GameText kMapSubfolder{0x69e7d4};  // "\Map\" (CMainMenu::OnTutorialButton's map path)
inline constexpr GameText kLpMap{0x69e7dc};         // "lpMap" (CMainMenu::OnTutorialButton's out-of-memory check)
// r19-part7: Lobby::CLMMessageBlock::GetMessages 0x601810 (protocol_block_messages.cpp)
inline constexpr GameText kDataLengthRoomForHeader{0x7a3788};  // "data.Length () - iPos >= 4"
inline constexpr GameText kInvalidMessageLengthNoHeader{0x7a374c};  // "Ungültige Länge der Nachricht (kein Platz für Header) %i %i"
inline constexpr GameText kPosWithinDataLength{0x7a3734};  // "iPos <= data.Length ()"
inline constexpr GameText kLobInvalidMessageLength{0x7a36ec};  // "LOB: Ungültige Länge der Nachricht"
inline constexpr GameText kLobMessageIdSize{0x7a36d4};  // "LOB: Message %i Size %i"
inline constexpr GameText kLobMessageDumpFollows{0x7a36ac};  // "LOB: Nun folgt ein Dump der Nachricht"
inline constexpr GameText kLobDumpByte{0x7a36a0};  // "DUMP: %i %x"
// r19-part7: CPlayerProtocol::ReceivedAcknowledge 0x6051d0 (protocol_received_ack.cpp)
inline constexpr GameText kNonAckContainsMsgid{0x7a3c8c};  // "vNonAckMessages.contains (msgid)"
inline constexpr GameText kInvalidId{0x7a3c7c};  // "Ungültige ID %i"
inline constexpr GameText kMapWildcard{0x69b760};  // "*" (CheckMapChecksum 0x45dff0: a pattern's wildcard)
inline constexpr GameText kInvalidMapChecksum{0x69b72c};  // "DLG: Invalid map checksum. Map: %x  Expected: %x" (0x45dff0)
inline constexpr GameText kCloseParenthesisSpace{0x69a8ac};  // ") " (CLobbyManager::CreateGame 0x4542c0: "(user) name")
inline constexpr GameText kInvalidZoneCapital{0x69a8b4};  // "Invalid Zone" (CLobbyManager::HostGame 0x454780's ASSERT)
// r19-part1: CLogonDialog::LogOn 0x43a130 (the status dialog's out-of-memory check).
inline constexpr GameText kLpStatusDialog{0x699758};  // "lpStatusDialog"
// r19-part5
inline constexpr GameText kLpInput{0x69f5e0};  // "lpInput" (CMessageBox::CMessageBox's ASSERT)
inline constexpr GameText kInvalidDirectory{0x69eec8};  // "Invalid directory" (CMapSelectDialog::SetCurrentMap's ASSERT)
// r20-part5: the lobby message readers (net/lobby_message18_lists.cpp, ...)
inline constexpr GameText kPosBelowSize{0x7a278c};  // "pos < GetSize ()"
inline constexpr GameText kIBelowLength{0x7a234c};  // "i < length"
// r20-part5: CLobbySession::OnMessage14 / OnClanLogon (vf32/vf33_sub48)
inline constexpr GameText kLpPlayerIsNull{0x7a20b0};  // "lpPlayer == NULL" (their ASSERT)
inline constexpr GameText kLogClanLogon{0x7a20c4};    // "CLAN-logon: %i %s"

// r20-part5: CLobbySession::CLobbySession (0x5c4930)
inline constexpr GameText kLpGuard{0x7a1880};         // "lpGuard" (ThrowOutOfMemory)
inline constexpr GameText kLpHelperThread{0x7a1844};  // "lpHelperThread" (ThrowOutOfMemory)
inline constexpr GameText kLogSocketInitFailed{0x7a1860};  // "LOB: Fehler beim SocketInit %i"

// r20-part5: CLobbySession::GetLobbyServer (0x5c5730)
inline constexpr GameText kGetLobbyServer{0x7a1a3c};  // "LobbyClient::CLobbySession::GetLobbyServer"

// r20-part5: CLobbySession::SendChatMessage (0x5c62b0)
inline constexpr GameText kSlash{0x69c014};  // "/" (the chat command prefix in SendChatMessage; the FTP path separator in CFTPThread)
inline constexpr GameText kChatSpaceRun{0x7a1a88};       // "     " (five spaces)

// r21-part2: CLobbySession::IgnorePlayer (0x5c8630, net/lobby_ignore_player.cpp)
inline constexpr GameText kLogIgnoringPlayer{0x7a1c00};      // "LOBBY: Ignoring Player %s"
inline constexpr GameText kLogIgnoringPlayerFlag{0x7a1be0};  // "LOBBY: Ignoring Player %s %i"
inline constexpr GameText kLogIgnoringPlayerId{0x7a1bc0};    // "LOBBY: Ignoring Player %i %s %i"
inline constexpr GameText kIgnoringAllFrom{0x7a1b98};        // "Ignoring all chat messages from player "
inline constexpr GameText kNoLongerIgnoring{0x7a1b68};       // "No longer ignoring chat messages from player "
inline constexpr GameText kIgnorePlayerPrefix{0x7a1b58};     // "Ignore: Player "
// r21-part2: the chat log, AddChatMessage 0x5cbd00 / ToggleChatLog 0x5c8e50 (net/lobby_chat_log.cpp)
inline constexpr GameText kChatNone{0x7a1ca0};          // "None" (a chat line's group / sender before they are known)
inline constexpr GameText kChatLogFile{0x7a1c7c};     // "Chatlog.txt"
inline constexpr GameText kNewChatSession{0x7a1c6c};  // "New Chatsession"
inline constexpr GameText kServerName{0x7a1c44};      // "[Server]" (the sender of a line with sender id 0)
inline constexpr GameText kSpaceBracket{0x7a1c40};    // " ["
inline constexpr GameText kBracketSpace{0x7a1c3c};    // "] "
inline constexpr GameText kPidName{0x7a1c50};         // "[PID %u]"
inline constexpr GameText kBacklogStart{0x7a1c5c};    // "Backlog start: "
inline constexpr GameText kBacklogEnd{0x7a1c30};      // "Backlog end"
inline constexpr GameText kChatLogOff{0x7a1c88};      // "Chat log deactivated"
inline constexpr GameText kChatLogOn{0x7a1c1c};       // "Chat log activated"
// r21-part2: CLobbySession::GetPatchInfos (net/lobby_patch_infos.cpp)
inline constexpr GameText kLobbyGetPatchInfos{0x7a18f8};        // "Lobby::priv::CLobbySession::GetPatchInfos"
inline constexpr GameText kLobbyClientGetPatchInfos{0x7a18c8};  // "LobbyClient::priv::CLobbySession::GetPatchInfos"
inline constexpr GameText kSearchingIndexServer{0x7a18ac};      // "Searching Index Server at "
// r21-part2: CLobbySession::RunChatCommand (net/lobby_chat_command.cpp)
inline constexpr GameText kIgnoreCommand{0x7a1b4c};         // "/IGNORE "
inline constexpr GameText kUnignoreCommand{0x7a1b40};       // "/UNIGNORE "
inline constexpr GameText kChatLogCommand{0x7a1b34};        // "/CHATLOG"
inline constexpr GameText kWhisperCommand{0x7a1b28};        // "/WHISPER"
inline constexpr GameText kWCommand{0x69a23c};              // "/W "
inline constexpr GameText kMsgCommand{0x69a234};            // "/MSG "
inline constexpr GameText kLogWhispering{0x7a1b08};         // "LOBBY: Whispering to [%s]: [%s]"
inline constexpr GameText kWhisperingTo{0x7a1af8};          // "Whispering to "
inline constexpr GameText kWhisperPlayer{0x7a1ae4};         // "Whisper: Player "
inline constexpr GameText kWhisperInvalidSyntax{0x7a1abc};  // "Whisper: Invalid Syntax!"
inline constexpr GameText kWhisperUsage{0x7a1a90};          // "Whisper: Use /whisper [Player]: [Message]"

// r20-part1: GameConfig::ParseCommandLine 0x410da0 (console_config_command_line.cpp)
inline constexpr GameText kOptionMesse{0x697508};    // "-messe"
inline constexpr GameText kOptionMouse{0x697500};    // "-mouse"
inline constexpr GameText kOptionBlit{0x6974f8};     // "-blit"
inline constexpr GameText kOptionNoAlpha{0x6974ec};  // "-noalpha"
inline constexpr GameText kOptionMap{0x6974e4};      // "-map "
inline constexpr GameText kDoubleQuote{0x696b9c};    // "\""
inline constexpr GameText kCfgStartupMap{0x6974cc};  // "CFG: StartupMap %s"
inline constexpr GameText kOptionVersion{0x6974c0};  // "-version "
inline constexpr GameText kVersionInfosTitle{0x6974a8};  // "Siedler3 Version Infos:"
inline constexpr GameText kVersionLabel{0x697498};   // "Version: "
inline constexpr GameText kBuildLabel{0x697490};     // "Build: "
inline constexpr GameText kCfgVersionFilename{0x697474};  // "CFG: VersionFilename %s"
// r20-part1: GameSettings::ResolveTeamRequests 0x4360e0 (game_settings_team_requests.cpp)
inline constexpr GameText kNetPlayerRequest{0x699650};   // "NET: Player %i Request from %i to %i"
inline constexpr GameText kNetPlayerSwitches{0x699628};  // "NET: Player %i Switches from %i to %i"
// r20-part1: CConsoleThread::RenameOldMultiplayerMaps 0x406420 (console_map_renaming.cpp)
inline constexpr GameText kMultiMapFolder{0x6968cc};  // "Map\\Multi\\"
// The renamed maps: (old name, new name) pairs.
inline constexpr GameText kMapRename00{0x6968b8};  // "A256-2_Quick3.map"
inline constexpr GameText kMapRename01{0x6968a4};  // "A256-2-Quick3.map"
inline constexpr GameText kMapRename02{0x696890};  // "A320-2_LowRes.map"
inline constexpr GameText kMapRename03{0x69687c};  // "A320-2-LowRes.map"
inline constexpr GameText kMapRename04{0x696868};  // "A448-2_Final.map"
inline constexpr GameText kMapRename05{0x696854};  // "A448-2-Final.map"
inline constexpr GameText kMapRename06{0x696840};  // "A512-4_TheRock.map"
inline constexpr GameText kMapRename07{0x69682c};  // "A512-4-TheRock.map"
inline constexpr GameText kMapRename08{0x696818};  // "A576-6_Marshy.map"
inline constexpr GameText kMapRename09{0x696804};  // "A576-6-Marshy.map"
inline constexpr GameText kMapRename10{0x6967f0};  // "A640-2_Triumph.map"
inline constexpr GameText kMapRename11{0x6967dc};  // "A640-2-Triumph.map"
inline constexpr GameText kMapRename12{0x6967c4};  // "A640-4_DesertXXL.map"
inline constexpr GameText kMapRename13{0x6967ac};  // "A640-4-DesertXXL.map"
inline constexpr GameText kMapRename14{0x696798};  // "A640-4_River.map"
inline constexpr GameText kMapRename15{0x696784};  // "A640-4-River.map"
inline constexpr GameText kMapRename16{0x696768};  // "A640-6_CentralPoint2.map"
inline constexpr GameText kMapRename17{0x69674c};  // "A640-6-CentralPoint2.map"
inline constexpr GameText kMapRename18{0x696738};  // "A640-8_Vulcan.map"
inline constexpr GameText kMapRename19{0x696724};  // "A640-8-Vulcan.map"
inline constexpr GameText kMapRename20{0x696710};  // "448-2-Island 3.map"
inline constexpr GameText kMapRename21{0x6966fc};  // "448-2-island_3.map"
inline constexpr GameText kMapRename22{0x6966e8};  // "448-3-The Peak.map"
inline constexpr GameText kMapRename23{0x6966d4};  // "448-3-the_peak.map"
inline constexpr GameText kMapRename24{0x6966c0};  // "448-4-Island 2.map"
inline constexpr GameText kMapRename25{0x6966ac};  // "448-4-island_2.map"
inline constexpr GameText kMapRename26{0x696694};  // "448-4-X Mountain.map"
inline constexpr GameText kMapRename27{0x69667c};  // "448-4-x_mountain.map"
inline constexpr GameText kMapRename28{0x696668};  // "512-4-Desert X.map"
inline constexpr GameText kMapRename29{0x696654};  // "512-4-desert_x.map"
inline constexpr GameText kMapRename30{0x696640};  // "512-5-La Isla.map"
inline constexpr GameText kMapRename31{0x69662c};  // "512-5-la_isla.map"
inline constexpr GameText kMapRename32{0x696610};  // "512-6-Treasure Island.map"
inline constexpr GameText kMapRename33{0x6965f4};  // "512-6-treasure_island.map"
inline constexpr GameText kMapRename34{0x6965dc};  // "576-2-Benguns Isle.map"
inline constexpr GameText kMapRename35{0x6965c4};  // "576-2-benguns_isle.map"
inline constexpr GameText kMapRename36{0x6965b0};  // "640-4-Island 1.map"
inline constexpr GameText kMapRename37{0x69659c};  // "640-4-island_1.map"
inline constexpr GameText kMapRenamingStart{0x696564};  // "___ ***   Version 1.58/1.59 Map Renaming Start   ***"
inline constexpr GameText kCheckFileLog{0x696554};  // "CheckFile %s"
inline constexpr GameText kErrorRenamingMap{0x69652c};  // "Error renaming map file %s. Code: %i"
inline constexpr GameText kTargetExistsOrNotCreated{0x6964f8};  // "Target file already exists or could not be created"
inline constexpr GameText kFileNotFoundOrTargetExists{0x6964d8};  // "File not found or target exists"
inline constexpr GameText kRenameErrorReason{0x6964c0};  // "   Error %i. Reason: %s"
inline constexpr GameText kSiedler3Info{0x6964b0};  // "Siedler3 Info"
inline constexpr GameText kRenameOkLog{0x69649c};  // "   ***   OK   ***"
inline constexpr GameText kMapRenamingDone{0x69646c};  // "___ ***   Version 1.58 Map Renaming Done   ***"
// r20-part1: CConsoleThread::InstallMissionCDGraphics 0x409270 (console_mission_cd.cpp), shared with RunPatches
inline constexpr GameText kMissionGfxFile{0x696ff4};  // "Gfx\\Siedler3_60.f8007e01f.dat"
inline constexpr GameText kMissionFilesMissing{0x696f1c};  // "Some files are missing which are needed to play the \"Settlers III..."
inline constexpr GameText kInsertMissionCD{0x696ebc};  // "Please insert the \"Settlers III Mission CD\"!\n\nBitte legen Sie ..."
inline constexpr GameText kMissionCDUpdateFile{0x696ea8};  // "S3Update\\S3_60.dat"
inline constexpr GameText kVerifyCopyMissionFile{0x696df4};  // "::CopyFile ((Dirk::Globals::config.GetCDDrive (2) + _T(\"S3Update\..."
inline constexpr GameText kVerifySetMissionFileAttributes{0x696d74};  // "::SetFileAttributes ((Dirk::Globals::sSiedler3Path + _T (\"Gfx\\\\..."
inline constexpr GameText kPatchStartConvert{0x696c28};  // "PATCH: Starte Convert"
inline constexpr GameText kVerifyDuplicateHandle{0x696ba4};  // "::DuplicateHandle (GetCurrentProcess (), GetCurrentProcess (), Get..."
inline constexpr GameText kConvertMode565to555{0x696b90};  // "565to555"
inline constexpr GameText kFileConvertError{0x696acc};  // "There was an error during execution of FileConvert.exe. Please che..."
inline constexpr GameText kSiedler3PatchInfo{0x696ca4};  // "Siedler3 Patch Info"
inline constexpr GameText kInstallationCorrupt{0x696ccc};  // "Your \"Settlers III\" installation is corrupt! Please reinstall th..."
inline constexpr GameText kTheSettlers3{0x695ed8};  // "The Settlers III"
// r20-part1: CConsoleThread::EnterState 0x404b60 (console_enter_state.cpp)
inline constexpr GameText kNoDirectPlay6{0x695fe8};  // "DirectPlay 6.0 nicht installiert"
inline constexpr GameText kLpConsoleQueue{0x695fb8};  // "lpConsoleQueue"
inline constexpr GameText kMainWindowTitle{0x695fa4};  // "S3"
inline constexpr GameText kLpDirectDraw{0x695f94};  // "lpDirectDraw"
inline constexpr GameText kLpMouse{0x695f48};  // "lpMouse"
inline constexpr GameText kLpLobby{0x695f40};  // "lpLobby"
inline constexpr GameText kLpLobbyManager{0x695f30};  // "lpLobbyManager"
inline constexpr GameText kLpNetSession{0x695f20};  // "lpNetSession"
inline constexpr GameText kNoDirectX3{0x695eec};  // "DirectX 3.0 nicht installiert"
inline constexpr GameText kNeedsDirectX3{0x695ea4};  // "The Settlers III needs at least DirectX 3.0 to run."
// r20-part1: CConsoleThread::RunPatches 0x407c30 (console_patch_runner.cpp)
inline constexpr GameText kZeroText{0x696cc8};  // "0"
inline constexpr GameText kPatchRunLog{0x696cb8};  // "PATCH: Run %i"
inline constexpr GameText kPatchInstallError{0x696c44};  // "There was an error during the installation of the last update. Try..."
inline constexpr GameText kSettlers3PatchInfo{0x696ab4};  // "Settlers III Patch Info"
inline constexpr GameText kRunFileConvert{0x6969bc};  // "There is something wrong with your installation. You must run File..."
inline constexpr GameText kOneText{0x6969b8};  // "1"
inline constexpr GameText kPatchesFolder{0x6969ac};  // "Patches\\"
inline constexpr GameText kPatchStartPatch{0x696994};  // "PATCH: Starte Patch "
inline constexpr GameText kUpdateStartError{0x6968f8};  // "There was an error starting Update.exe. Please check if Settlers I..."
// r20-part1: GameSettings::RemoteSetup 0x4322e0 (game_settings_remote_setup.cpp)
inline constexpr GameText kNetRemoteSetupMap{0x699574};       // "NET: RemoteSetup with Map %s"
inline constexpr GameText kNetRemoteSetupAmazons{0x69954c};   // "NET: RemoteSetup with AmazonsSupport %i"
inline constexpr GameText kNetRemoteSetupAmazons2{0x699520};  // "NET: RemoteSetup with AmazonsSupport %i %i"
inline constexpr GameText kCfgCounter2{0x6994ec};             // "CFG: Counter %i %i"
inline constexpr GameText kCfgThreeValues{0x6994dc};          // "CFG: %i %i %i"
// r20-part1: CConsoleThread::OnStart 0x40b3f0 (console_on_start.cpp)
inline constexpr GameText kLpMouseTypeChanged{0x6970c8};  // "Dirk::Globals::lpMouseTypeChanged"
inline constexpr GameText kConsoleInitFile{0x697030};     // "E:\Siedler3\Dirk\ConsoleInit.cpp"
inline constexpr GameText kTestRunOn{0x6970b0};           // "Siedler3 test run on "
inline constexpr GameText kLogRule{0x697084};             // "==========================================" (42)
inline constexpr GameText kLogVersion{0x697074};          // "VERSION %i.%i"
inline constexpr GameText kLogVersionBuild{0x697054};     // "Siedler3 Version %i.%i: (%x,%x)"
// The lobby's chat buttons and their help texts (CLobbyDialog 0x43e800).
inline constexpr GameText kLobbyHelp{0x69a22c};        // "Help"
inline constexpr GameText kLobbyWhisper{0x69a224};     // "Whisper"
inline constexpr GameText kLobbyIgnore{0x69a21c};      // "Ignore"
inline constexpr GameText kLobbyHelpTip{0x69a1f8};     // "Shows a help about chat commands"
inline constexpr GameText kLobbyWhisperTip{0x69a1dc};  // "/whisper playername: text"
inline constexpr GameText kLobbyIgnoreTip{0x69a1c8};   // "/ignore playername"
// r20-part3
inline constexpr GameText kNetCorrectExecuteTo{0x69cf34};  // "NET: CorrectExecuteTo: %u"
inline constexpr GameText kNetTtpDeactivated{0x69cf1c};  // "NET: TTP deactivated"
inline constexpr GameText kNetRequestsRetransmitted{0x69cefc};  // "NET: %u Requests retransmitted"
inline constexpr GameText kNetLocalPlayerNotActive{0x69d104};  // "NET: ACHTUNG, der lokale Spieler ist nicht aktiv %i"
inline constexpr GameText kNetPlayerHasLeft{0x69d0e0};  // "NET: player %u has left the game"
inline constexpr GameText kNetAnnouncesPending{0x69d0c4};  // "NET: %u announces pending"
inline constexpr GameText kNetNowAnnouncesPending{0x69d0a4};  // "NET: now %u announces pending"
inline constexpr GameText kNetFirstForStep{0x69d08c};  // "NET: first for step %u"
inline constexpr GameText kNetNoAck{0x69d054};  // "NET: NoAck %i: (%i %i) %i %i %i %i %i %i %i %i %i %i"
inline constexpr GameText kNetTtpActivated{0x69cffc};  // "NET: TTP activated"
inline constexpr GameText kNetEventPlaybackStopped{0x69cfc8};  // "NET: EventPlayback stopped due to lost timeserver"
inline constexpr GameText kNetNoPlayersMayJoin{0x69cfa0};  // "Es dürfen keine Spieler hinzustossen"
inline constexpr GameText kNetNoTimeServer{0x69cf88};  // "NET: No TimeServer %i"
inline constexpr GameText kNetNewTimeServer{0x69cf64};  // "NET: Ich bin der neue TimeServer"
inline constexpr GameText kNetNewHostSent{0x69cf50};  // "NET: NewHost sent"
inline constexpr GameText kNetKillPlayerDuringGameStart{0x69d4a0};  // "NET: Sende KillPlayer during GameStart"
inline constexpr GameText kNetGetPlayerFromIdOnAddPlayer1{0x69d478};  // "NET: GetPlayerFromId in OnAddPlayer.1"
inline constexpr GameText kNetOnAddPlayer{0x69d45c};  // "NET: OnAddPlayer mit Id %x"
inline constexpr GameText kNetDeletingAddSync{0x69d430};  // "NET: Deleting Add-Sync entry for dpid %x"
inline constexpr GameText kLobGetPlayerFromId1_5{0x69d414};  // "LOB: GetPlayerFromId.1.5"
inline constexpr GameText kNetSendingGameSetup{0x69d3fc};  // "NET: Sending GameSetup"
inline constexpr GameText kLobGetPlayerFromId3{0x69d3e4};  // "LOB: GetPlayerFromId.3"
inline constexpr GameText kNetKillPlayerGameFull{0x69d3bc};  // "NET: Sende KillPlayer wegen GameFull"
inline constexpr GameText kNetLeavingOnAddPlayer{0x69d3a0};  // "NET: Leaving OnAddPlayer"
inline constexpr GameText kLobGetPlayerFromId4{0x69d388};  // "LOB: GetPlayerFromId.4"
inline constexpr GameText kLobGetPlayerFromId2{0x69d370};  // "LOB: GetPlayerFromId.2"
inline constexpr GameText kNetReceivedGameSetup{0x69d5ec};  // "NET: Received GameSetup"
inline constexpr GameText kNetRequestingNetId{0x69d5d0};  // "NET: Requesting NetId %i"
inline constexpr GameText kNetKillPlayerReceived{0x69d5b4};  // "NET: KillPlayer received"
inline constexpr GameText kNetLoadGameInfoReceived{0x69d598};  // "NET: LoadGameInfo received"
inline constexpr GameText kNetSendSlotinfos{0x69d584};  // "NET: Send Slotinfos"
inline constexpr GameText kFtpNoProblems{0x69c018};  // "No problems so far"
inline constexpr GameText kFtpStartDownloading{0x69c03c};  // "FTP: Start downloading file %s"
inline constexpr GameText kFtpThreeStrings{0x69c02c};  // "FTP: %s %s %s"
// r21-part1: CFTPThread::Main 0x465520
inline constexpr GameText kFtpRunEntered{0x69c1d0};  // "FTP: Run entered"
inline constexpr GameText kVerifyDwRetval{0x69c19c};  // "dwRetval != 0" (CFTPThread::Main's VERIFY)
inline constexpr GameText kMenuPrivToolsFile{0x69c1ac};  // "E:\Siedler3\Dirk\MenuPrivTools.cpp"
inline constexpr GameText kVerifyBRetval{0x69c184};  // "bRetval" (CFTPThread::Main's VERIFYs)
inline constexpr GameText kPatchesFolderName{0x69c194};  // "Patches" (the download folder of patches)
inline constexpr GameText kBannerFolderName{0x69c18c};  // "Banner" (the download folder of the lobby banner)
inline constexpr GameText kSiedler3Agent{0x69c178};  // "Siedler3" (the internet agent name)
inline constexpr GameText kFtpConnectionEstablished{0x69c15c};  // "FTP: Connection established"
inline constexpr GameText kFtpConnecting{0x69c138};  // "FTP: Connecting to ftp-server %s"
inline constexpr GameText kFtpPatchServer{0x69c128};  // the patch server's address (an IP address)
inline constexpr GameText kFtpUsingPassword{0x69c104};  // "FTP: Using password protected site"
inline constexpr GameText kFtpPatchUser{0x69c0e0};  // the patch server's user name
inline constexpr GameText kFtpPatchPassword{0x69c0f4};  // the patch server's password
inline constexpr GameText kFtpSessionOpened{0x69c0cc};  // "FTP: Session opened"
inline constexpr GameText kBannerFileName{0x69c0c0};  // "Banner.png"
inline constexpr GameText kFtpFtpingFrom{0x69c0ac};  // "FTP: FTPing from "
inline constexpr GameText kFtpTo{0x69c0a4};  // " to "
inline constexpr GameText kFtpFileReceived{0x69c090};  // "FTP: File received"
inline constexpr GameText kPatchInstalledLog{0x69c05c};  // "PATCH: File installed in registry with key %i, %s"
inline constexpr GameText kNetCaughtDPlayException{0x69bccc};  // "NET: Caught DPlay-Exception "
inline constexpr GameText kNetCreateSessionBegin{0x69bcec};  // "NET: CreateSession begin"
inline constexpr GameText kNetLobbyGamePassword{0x69bc40};  // "ein13password" (the lobby games' DirectPlay password)
inline constexpr GameText kNetClanCreate{0x69bbd8};  // "CLAN-Create %i %s"
inline constexpr GameText kNetLeaveCreateSession{0x69bca0};  // "NET: Leave CreateSession with result %x: %s"
inline constexpr GameText kNetOpenSessionBegin{0x69bc88};  // "NET: OpenSession begin"
inline constexpr GameText kNetOpenSessionStep1{0x69bc6c};  // "NET: OpenSession begin.1"
inline constexpr GameText kNetOpenSessionStep2{0x69bc50};  // "NET: OpenSession begin.2"
inline constexpr GameText kNetOpenSessionStep3{0x69bc24};  // "NET: OpenSession begin.3"
inline constexpr GameText kNetOpenSessionStep4{0x69bc08};  // "NET: OpenSession begin.4"
inline constexpr GameText kNetOpenSessionStep5{0x69bbec};  // "NET: OpenSession begin.5"
inline constexpr GameText kNetOpenSessionStep6{0x69bbbc};  // "NET: OpenSession begin.6"
inline constexpr GameText kNetOpenSessionStep7{0x69bba0};  // "NET: OpenSession begin.7"
inline constexpr GameText kNetOpenSessionStep8{0x69bb84};  // "NET: OpenSession begin.8"
inline constexpr GameText kNetLeaveOpenSession{0x69bb58};  // "NET: Leave OpenSession with result %x: %s"
// r20-part2
inline constexpr GameText kBannerFile{0x69a4d0};  // "Banner\Banner.png" (CLobbyDialog::LoadBanner)
inline constexpr GameText kLobbyWrongPassword{0x69a490};     // "Das Passwort stimmte nicht"
inline constexpr GameText kLobbyGroupChangeFailed{0x69a460};  // "Der Wechsel in die Gruppe hat nicht geklappt"
inline constexpr GameText kLobbyChatRefused{0x69a430};        // "Der angewählte Spieler wollte nicht quatschen"
inline constexpr GameText kLobbyChatFailed{0x69a400};         // "Es gab Probleme mit dem Aufbau des PrivateChat"
inline constexpr GameText kLobbyPickChatPartner{0x69a28c};   // "Zuerst muß ein Spieler für den Chat ausgewählt werden"
inline constexpr GameText kLobbyChatWithYourself{0x69a25c};  // "Willst Du wirklich mit dir selber quatschen?"
inline constexpr GameText kDash{0x69a548};  // "-" (CLobbyDialog::ShowServerInfo)
inline constexpr GameText kLoadingMessage{0x69a534};  // "Loading message..."
inline constexpr GameText kNoMessageOfTheDay{0x69a514};  // "No message of the day present"
inline constexpr GameText kLobbyBannerLog{0x69a4f0};  // "LOBBY: Banner %i %i %s <-> %i %i %s"
inline constexpr GameText kLpFtpThread{0x69a4e4};  // "lpFtpThread" (ThrowOutOfMemory)
inline constexpr GameText kTwoStrings{0x69a5c8};  // "%s %s" (CLobbyDialog::FillGameList)
inline constexpr GameText kNameAndVersion{0x69a5b8};  // "%s (%i.%2i)" (CLobbyDialog::FillGameList)
inline constexpr GameText kIntSlashInt{0x69a5b0};  // "%i/%i" (CLobbyDialog::FillGameList)
inline constexpr GameText kLeague{0x69a5a8};  // "Liga" (CLobbyDialog::FillGameList)
inline constexpr GameText kClanLeague{0x69a59c};  // "Clanliga" (CLobbyDialog::FillGameList)
inline constexpr GameText kBb{0x69a568};  // "BB" (CLobbyDialog::Refresh)
inline constexpr GameText kServerPrefix{0x69a54c};  // "[Server]: " (CLobbyDialog::Refresh)
inline constexpr GameText kWhispered{0x69a558};  // " [whispered]: " (CLobbyDialog::Refresh)
inline constexpr GameText kChatHelp{0x69a2e8};  // "/help" (CLobbyDialog::OnChatCommandButton)
inline constexpr GameText kChatWhisper{0x69a250};  // "/whisper " (CLobbyDialog::OnChatCommandButton)
inline constexpr GameText kChatIgnore{0x69a2e0};  // "/ignore" (CLobbyDialog::OnChatCommandButton)
inline constexpr GameText kNetFoundSession{0x79f1b8};  // "NET: Found session" (b2-part2: the EnumSessions callback 0x5bc580)
inline constexpr GameText kPaintlibEndOfFile{0x73355c};  // "End of file reached while decoding.\n" (b2-part2: the PNG read callback 0x5a4610)
inline constexpr GameText kWideServerPrefix{0x730ebc};  // L"[Server]: " (b2-part2: PollLobbyChat 0x540f40)
inline constexpr GameText kLobbyStatus{0x730ea8};  // "LOBBY: Status %i %i" (b2-part2: PollLobbyStatus 0x540980)
inline constexpr GameText kLobbyInvalidLadderId{0x730e80};  // "LOBBY: Invalid lobby id in liga game %i" (b2-part2: SendGameStatusToLobby 0x540500)
inline constexpr GameText kLogicSendGameStatus{0x730d88};  // "LOGIC: SendGameStatus %i" (b2-part2: SendGameStatusToLobby 0x540500)
inline constexpr GameText kWideInvalidLadderId{0x730da4};  // L"An invalid player id makes this game not valid for ladder. ..." (b2-part2: 0x540500)
inline constexpr GameText kLobbyWantsToChat{0x69a2c4};  // " will mit Dir reden. Ok?" (CLobbyDialog::OnPrivateChatInvite)
inline constexpr GameText kWhisperCommandSpace{0x69a244};  // "/WHISPER " (CLobbyDialog::OnChatPlayerCell)
// b3-part3: CEventFile::Open (net/event_file_open.cpp).
inline constexpr GameText kWrongEventFileMode{0x69f92c};  // "Falscher EventFileMode" (CEventFile::Open's assertion)
inline constexpr GameText kFilebufText{0x69f94c};          // "filebuf" (CEventFile::Open's out-of-memory throw)
inline constexpr GameText kEventFileSizesLog{0x69f944};    // "%u, %u" (CEventFile::Open's debug log)
inline constexpr GameText kNetTimeServer{0x69ca14};       // "NET: Ich bin der TimeServer" (CNetThread::OnStart)
inline constexpr GameText kNetPlayerCount{0x69c9fc};      // "NET: Spielerzahl: %i" (CNetThread::OnStart)
// c1: Menus::priv::CGameLaunchDialog::OnIdle 0x48e180 (debug log, map label, assert, objective label).
inline constexpr GameText kDlgErrorLog{0x69f4d4};          // "DLG: Error %i %i"
inline constexpr GameText kRandomMapLabelFormat{0x69f4c8};  // "%s %s_%i_%s"
inline constexpr GameText kInvalidResourceType{0x69f4b0};   // "Invalid resourcetype"
inline constexpr GameText kMinutesClose{0x69f4a8};          // " min)"
// c3: CGameSetupDialog::CGameSetupDialog 0x484410 (the map caption, the game name's suffix).
inline constexpr GameText kKarte{0x69f264};             // "Karte" (the map caption of the game setup dialog)
inline constexpr GameText kGameNameSuffixS{0x69f25c};   // "' game" (after a name ending in 's')
inline constexpr GameText kGameNameSuffix{0x69f254};    // "'s game"
// s5: WinMain 0x45a120 (framework/winmain.cpp)
inline constexpr GameText kYear2038Refusal{0x69a8f4};  // "The Settlers III cannot be started after the year 2038 for technical reasons."
inline constexpr GameText kLocaleAnsiCodePage{0x69a8ec};  // ".ACP" (setlocale(LC_ALL, ...))
// s5: CNetThread::OnNetAnnounce 0x46cbd0 (net/net_thread_announce.cpp)
inline constexpr GameText kNetOnNetAnnounce{0x69cce4};    // "NET: OnNetAnnounce %i %i %i %i"
inline constexpr GameText kNetAnnounceRefused{0x69cc4c};  // "NET: Announce due to TTP not accepted"
inline constexpr GameText kNetLpReq{0x69ccdc};            // "lpReq"
inline constexpr GameText kNetExe{0x69ccd8};              // "exe"
inline constexpr GameText kNetTemp1{0x69ccd0};            // "temp1"
inline constexpr GameText kNetMultipleFalse{0x69ccb8};    // "NET: bMultiple == false"
inline constexpr GameText kNetAnnounceRecorded{0x69cc80};    // "NET: OnNetAnnounce: Event recorded at ExecuteStep: %u"
inline constexpr GameText kNetAck{0x69cc7c};              // "ack"
inline constexpr GameText kNetTemp2{0x69cc74};            // "temp2"
// s5: ProtectCD_RunEmbeddedCheck 0x5b2f70 (framework/protect_cd.cpp)
inline constexpr GameText kKernel32DllUpper{0x735b48};     // "KERNEL32.DLL" (the obfuscation's filler)
inline constexpr GameText kUser32DllUpper{0x735b3c};       // "USER32.DLL"
inline constexpr GameText kShell32DllUpper{0x735b30};      // "SHELL32.DLL"
inline constexpr GameText kGdi32DllUpper{0x735b24};        // "GDI32.DLL"
inline constexpr GameText kProtectCdTempPrefix{0x735b20};  // "swp" (GetTempFileNameA's prefix)
// host-ios: the old iostream's number formats and leaders (MSVCIRT).
inline constexpr GameText kIosNoLeader{0x65da38};          // "" (3 zero bytes: an ostream's empty leader)
inline constexpr GameText kFormatUnsignedLong{0x65daec};   // "%lu"
inline constexpr GameText kPointerLeader{0x65daf0};        // "0x"
inline constexpr GameText kFormatPointer{0x65daf4};        // "%p"
// wip/host-crt: the C runtime's texts (msvc6/host_crt_*.cpp).
inline constexpr GameText kCrtRuntimeLibrary{0x65e938};   // "Microsoft Visual C++ Runtime Library"
inline constexpr GameText kCrtRuntimeError{0x65e964};     // "Runtime Error!\n\nProgram: "
inline constexpr GameText kCrtBlankLine{0x65e960};        // "\n\n"
inline constexpr GameText kCrtEllipsis{0x65e980};         // "..."
inline constexpr GameText kCrtUnknownProgram{0x65e984};   // "<program name unknown>"
inline constexpr GameText kCrtAmPm{0x65de10};             // "am/pm" (_store_winword 0x620e0f)
inline constexpr GameText kCrtAP{0x65de0c};               // "a/p"
}  // namespace s3re::game::texts
