#pragma once

// Strings in S3.EXE's data that our replacements pass on: DebugLog format
// strings, exception texts, source file names. One declaration per string,
// the only place its address appears (game/global_access.h; German ones
// translated in re/source_files.md where useful). The original passes these
// pointers, so our code passes the same ones; the direct build uses the
// texts written here. After a change: python tools/game_texts.py gen
// (its check compares every text with S3.EXE).

#include "game/global_access.h"

namespace s3re::game::texts {

// ------------------------------------------------------------ general
S3RE_TEXT(kEmpty, 0x7a7868, "");  // "" (assigned instead of a null C string)
S3RE_TEXT(kNewline, 0x699000, "\n");
S3RE_TEXT(kFullStop, 0x6974a4, ".");
S3RE_TEXT(kCommaLine, 0x7a2a34, ", line ");
S3RE_TEXT(kCommaFile, 0x7a2a3c, ", file ");
S3RE_TEXT(kAssertmentFailed, 0x7a4758, "Assertment failed: ");
S3RE_TEXT(kNotEnoughMemoryAt, 0x7a4694, "Not enough memory at ");

// ------------------------------------------------------------ Win32\*.cpp
// The VERIFY expressions and files Win32\Mapping.cpp and Win32\Detach.cpp
// pass to Win32::ThrowWin32Error / ThrowHResult.
S3RE_TEXT(kMappingFile, 0x7a4f7c, "E:\\Siedler3\\Win32\\Mapping.cpp");
S3RE_TEXT(kDetachFile, 0x7a5080, "E:\\Siedler3\\Win32\\Detach.cpp");
S3RE_TEXT(kFileHandleValid, 0x7a4f5c, "hFile != INVALID_HANDLE_VALUE");
S3RE_TEXT(kRetvalNotFalse, 0x7a4f9c, "bRetval != FALSE");
S3RE_TEXT(kRetvalValid, 0x7a4fec, "dwRetval != 0xffffffff");
S3RE_TEXT(kRetvalValidHigh, 0x7a4fb0, "(dwRetval != 0xffffffff) && (GetLastError () != NO_ERROR)");
S3RE_TEXT(kMappingNotNull, 0x7a5054, "hMapping != NULL");
S3RE_TEXT(kBaseAddressNotNull, 0x7a5068, "lpBaseAddress != NULL");
S3RE_TEXT(kFalse, 0x7a2b50, "false");
S3RE_TEXT(kErrorCheck, 0x697024, "error check");

// ------------------------------------------------------------ Dirk\*.cpp
S3RE_TEXT(kClanPackLog, 0x69f898, "CLAN-Pack %i %s");
S3RE_TEXT(kPathingFile, 0x69f9dc, "E:\\Siedler3\\Dirk\\Pathing.cpp");
S3RE_TEXT(kShouldManage, 0x69f9bc, "Das solltest du schon schaffen");
S3RE_TEXT(kUnsupportedSectorType, 0x69f9fc, "Unsupported SectorType");
S3RE_TEXT(kInvalidArea, 0x69fb04, "Invalid area");
S3RE_TEXT(kInvalidAngle, 0x69fb2c, "Invalid angle selection");
S3RE_TEXT(kRightWallNoDirection, 0x69fad8, "PATH: Rightwall, No Direction %i %i %i %i");
S3RE_TEXT(kRightWallNoWay, 0x69fab4, "PATH: Rightwall, No way %i %i %i %i");
S3RE_TEXT(kRightWallNoAngle, 0x69fa8c, "PATH: Right wall, no angle %i %i %i %i");
S3RE_TEXT(kLeftWallNoDirection, 0x69fa60, "PATH: Leftwall, no direction %i %i %i %i");
S3RE_TEXT(kLeftWallNoWay, 0x69fa3c, "PATH: Leftwall, no way  %i %i %i %i");
S3RE_TEXT(kLeftWallNoAngle, 0x69fa14, "PATH: Leftwall, no angle %i %i %i %i");
S3RE_TEXT(kSaveGamesFile, 0x69fcd4, "E:\\Siedler3\\Dirk\\SaveGames.cpp");
S3RE_TEXT(kChunkName, 0x69fccc, "lpChunk");  // CMapFile::GetChunk's allocation
S3RE_TEXT(kNewChunkName, 0x69fcf4, "newchunk");  // CMapFile::AddChunk's allocation
S3RE_TEXT(kTempName, 0x69fd00, "lpTemp");  // CMapFile::WriteChunk*'s allocations
S3RE_TEXT(kInvalidFileType, 0x69fc38, "LOAD: Invalid filetype %i %i");
// CGameData::LoadMap (0x4fd540)
S3RE_TEXT(kLoadingMap, 0x6a5dbc, "Loading map...");
S3RE_TEXT(kWorldsize, 0x6a5dac, "Worldsize: %u");
S3RE_TEXT(kDeletingBuildingBits, 0x6a5d90, "Deleting Building-Bits...");
S3RE_TEXT(kSettingAllSectors, 0x6a5d6c, "Setting all sectors for loaded Map");
S3RE_TEXT(kLoadingBuildings, 0x6a5d54, "Loading buildings...");
S3RE_TEXT(kAmountOfBuildings, 0x6a5d3c, "Amount of buildings: %u");
// "Gebäude Typ %u    x,y  %u %u    mapowner %u gameowner %u" (building type, position, map and game owner)
S3RE_TEXT(kBuildingTypeAt, 0x6a5d00, "Geb\344ude Typ %u    x,y  %u %u    mapowner %u gameowner %u");
S3RE_TEXT(kLoadingSettlers, 0x6a5cec, "Loading settlers...");
S3RE_TEXT(kAmountOfSettlers, 0x6a5cd4, "Amount of settlers: %u");
S3RE_TEXT(kLoadingPiles, 0x6a5cc0, "Loading piles...");
S3RE_TEXT(kAmountOfPiles, 0x6a5cac, "Amount of piles: %u");
S3RE_TEXT(kRaceChanged, 0x6a5c84, "xxx race changed #%u - BuildingType %u");
S3RE_TEXT(kRaceNotChanged, 0x6a5c58, "xxx race NOT changed #%u - BuildingType %u");
// CGameData::PlaceTown (0x506cf0) and AddPlayerTowns (0x5074b0)
S3RE_TEXT(kPlacingTown, 0x6a6250, "placing town: %u at: %u,%u");
S3RE_TEXT(kPlacingPlayer, 0x6a6390, "Placing player %u");
S3RE_TEXT(kPositionFound, 0x6a636c, "Position gefunden nach %u Versuchen");  // found after %u attempts
S3RE_TEXT(kMirrorPositionFound, 0x6a62d0, "Mirror-Position gefunden nach %u Versuchen");
S3RE_TEXT(kQuadMirrorPositionFound, 0x6a62a0, "Quad-Mirror Position gefunden nach %u Versuchen");
S3RE_TEXT(kTripleMirrorPositionFound, 0x6a626c, "Triple-Mirror-Position gefunden nach %u Versuchen");
// "fct AddPlayerTowns: Konnte keine Zufallsposition finden" (could not find a random position)
S3RE_TEXT(kNoRandomPosition, 0x6a6334, "fct AddPlayerTowns: Konnte keine Zufallsposition finden");
// "fct AddPlayerTowns: Konnte keine Kreisposition finden" (could not find a circle position)
S3RE_TEXT(kNoCirclePosition, 0x6a62fc, "fct AddPlayerTowns: Konnte keine Kreisposition finden");
// CLogicThread::LoadSaveGame (0x508fa0)
S3RE_TEXT(kSavefileVersion, 0x6a659c, "Savefile Version : %d");
S3RE_TEXT(kLoadingVictoryConditions, 0x6a6574, "LoadGame: loading VictoryConditions...");
S3RE_TEXT(kLoadingPlayerColors, 0x6a6550, "LoadGame: loading PlayerColors...");
S3RE_TEXT(kClearingPlayerColors, 0x6a652c, "LoadGame: clearing PlayerColors...");
S3RE_TEXT(kLoadingProdStat, 0x6a6508, "LoadGame: loading ProdStatArray...");
S3RE_TEXT(kClearingProdStat, 0x6a64e4, "LoadGame: clearing ProdStatArray...");
S3RE_TEXT(kLoadingObjective, 0x6a64bc, "LoadGame: loading NewGameObjective...");
S3RE_TEXT(kClearingObjective, 0x6a6494, "LoadGame: clearing NewGameObjective...");
S3RE_TEXT(kLoadingObjectiveTimeout, 0x6a6464, "LoadGame: loading NewGameObjectiveTimeout...");
S3RE_TEXT(kClearingObjectiveTimeout, 0x6a6434, "LoadGame: clearing NewGameObjectiveTimeout...");
S3RE_TEXT(kDroppedEco, 0x6a641c, "LOAD: Dropped eco %i");
// CLogicThread::SaveGame (0x509980): the folders, the source file and the
// out-of-memory labels of the chunk buffers (the chunks' original names).
S3RE_TEXT(kSaveFolder, 0x6a66bc, "Save");
S3RE_TEXT(kSaveMultiFolder, 0x69e6dc, "Save\\Multi");
S3RE_TEXT(kSaveFolderPrefix, 0x69ec30, "Save\\");
S3RE_TEXT(kSaveGamePattern, 0x69ec44, "Save\\*.sav");  // CLoadGameDialog::FillSaveGameList
S3RE_TEXT(kGameDataSaveFile, 0x6a6698, "E:\\Siedler3\\Volker\\GameDataSave.cpp");
S3RE_TEXT(kSaveLabelDesc, 0x6a6690, "desc");  // chunk 0
S3RE_TEXT(kSaveLabelGeneral, 0x6a6688, "general");  // 1
S3RE_TEXT(kSaveLabelEvents, 0x6a6680, "events");  // 2
S3RE_TEXT(kSaveLabelSectors, 0x6a6678, "sectors");  // 4
S3RE_TEXT(kSaveLabelPlayer, 0x6a6670, "player");  // 6
S3RE_TEXT(kSaveLabelSettler, 0x6a6668, "settler");  // 7
S3RE_TEXT(kSaveLabelBuildings, 0x6a665c, "buildings");  // 8
S3RE_TEXT(kSaveLabelPiles, 0x6a6654, "piles");  // 9
S3RE_TEXT(kSaveLabelDiggerTab, 0x6a6648, "diggertab");  // 10
S3RE_TEXT(kSaveLabelActiveSettlers, 0x6a6638, "activesettlers");  // 12
S3RE_TEXT(kSaveLabelTrade, 0x6a6630, "trade");  // 13
S3RE_TEXT(kSaveLabelTimer, 0x6a6628, "timer");  // 14
S3RE_TEXT(kSaveLabelMessages, 0x6a661c, "messages");  // 15
S3RE_TEXT(kSaveLabelWarMap, 0x6a6614, "warmap");  // 16
S3RE_TEXT(kSaveLabelVictoryConditions, 0x6a6600, "GCVictoryConditions");  // 0x18
S3RE_TEXT(kSaveLabelPlayerColors, 0x6a65f0, "GCPlayerColors");  // 0x19
S3RE_TEXT(kSaveLabelProdStat, 0x6a65e4, "GCProdStat");  // 0x1c
S3RE_TEXT(kSaveLabelObjective, 0x6a65d0, "GCNewGameObjective");  // 0x1d
S3RE_TEXT(kSaveLabelObjectiveTimeout, 0x6a65b4, "GCNewGameObjectiveTimeout");  // 0x1f
// CLogicThread::SaveGameToSlot (0x50ac40): the savegame names.
S3RE_TEXT(kSlotSaveName, 0x6a66d4, "slot%2i.sav");
S3RE_TEXT(kMultiplayerSaveName, 0x6a66c4, "Multi\\temp.mps");
// GameSettings::SaveSetup (0x433490)
S3RE_TEXT(kSavingLocalPlayerId, 0x6995bc, "CFG: Saving local player id %i");
// CGameData::ChooseNewGameObjectives (0x4ffbc0)
S3RE_TEXT(kNgoTimeoutNew, 0x6a5f38, "*** NGO TimeOut: %u min (new) ***");
// Dirk::CPlayer::LogSlot (0x4a01c0)
S3RE_TEXT(kSlotLog, 0x69f974, "SLOT: Ids: %i %x Version: %i Team: %i Type: %i Nation: %i Clan: %i %s");
S3RE_TEXT(kProtocolFile, 0x7a34fc, "E:\\Siedler3\\Dirk\\protocol.cpp");
S3RE_TEXT(kNewDataName, 0x7a3570, "lpNewData");
S3RE_TEXT(kDuringResize, 0x7a355c, "PROT: During Resize");
S3RE_TEXT(kDuringAppend, 0x7a3548, "PROT: During Append");
// r21-part4: CLobbyProtocol's receive side (net/protocol_receive.cpp)
S3RE_TEXT(kProtocolNotClosed, 0x7a3fdc, "! GetPlayerProtocol (lpFrom).ConnectionClosed ()");
S3RE_TEXT(kFilterMessageBegin, 0x7a3fb8, "MsgHandler.FilterMessageBegin (msg)");
S3RE_TEXT(kNeedsExistingProtocol, 0x7a3f8c, "Message type requires existing protocol %i");
S3RE_TEXT(kFilterMessage, 0x7a3f60, "MsgHandler.FilterMessage (msg, vMsgs [i])");
S3RE_TEXT(kFilterMessageEnd, 0x7a3f3c, "MsgHandler.FilterMessageEnd (msg)");
S3RE_TEXT(kMsgIdGuaranteed, 0x7a3f1c, "iMsgId != iMsgIdUnguaranteed");
S3RE_TEXT(kMsgIdIs1, 0x7a3f10, "iMsgId == 1");
S3RE_TEXT(kOpenConnectionNeedsId1, 0x7a3ec4,
          "PROT: OpenConnection can only be delivered in message with id 1, got id %i");
S3RE_TEXT(kGotDataError, 0x7a3e94, "Got an data error from %s. Message parsed to %u");
// wip/lobby-r14: Dirk\Lobby.cpp (net/lobby_message_handler.cpp, net/lobby_winsock.cpp)
S3RE_TEXT(kLobbyFile, 0x7a2358, "E:\\Siedler3\\Dirk\\Lobby.cpp");
// wip/lobby-r15: the size checks of the lobby messages' field getters (net/lobby_message_fields.cpp)
S3RE_TEXT(kSizeIsHeaderIntUint, 0x7a23b8,
          "GetSize () == sizeof (MsgHeader) + sizeof (int) + sizeof (unsigned int)");
S3RE_TEXT(kSizeAboveHeaderUintDpid, 0x7a2420,
          "GetSize () > sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (DPID)");
S3RE_TEXT(kSizeAboveHeaderTwoUints, 0x7a2468,
          "GetSize () > sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int)");
S3RE_TEXT(kSizeIsHeaderTwoUints, 0x7a2584,
          "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int)");
// "GetSize () > sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int) " (with a trailing space)
S3RE_TEXT(kSizeAboveHeaderTwoUintsSpace, 0x7a2600,
          "GetSize () > sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int) + sizeof (struct sockaddr_in)");
S3RE_TEXT(kSizeIsHeaderUintDpid, 0x7a26a0,
          "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (DPID)");
S3RE_TEXT(kSizeAboveHeaderThreeUints, 0x7a2750, "GetSize () > sizeof (MsgHeader) + 3*sizeof (unsigned int)");
// Lobby::CSocketError (net/lobby_socket_error.cpp)
S3RE_TEXT(kHostNotNull, 0x7a29f0, "host != NULL");
S3RE_TEXT(kWinsockError, 0x7a2a24, "Winsock Error #");
// Lobby::CUDPSession (net/lobby_udp_session.cpp)
S3RE_TEXT(kRetvalZero, 0x7a2adc, "retval == 0");
S3RE_TEXT(kSocketValid, 0x7a2ae8, "sock != INVALID_SOCKET");
S3RE_TEXT(kRetvalNotSocketError, 0x7a2b00, "retval != SOCKET_ERROR");
S3RE_TEXT(kNoDataReady, 0x7a2b2c, "No data ready for read on socket");
S3RE_TEXT(kWsock32Dll, 0x7a29e4, "wsock32.dll");
// Lobby::CWinsockLoader's entry point names (GetProcAddress), in load order.
S3RE_TEXT(kWsSocket, 0x7a29dc, "socket");
S3RE_TEXT(kWsBind, 0x7a29d4, "bind");
S3RE_TEXT(kWsGetSockName, 0x7a29c8, "getsockname");
S3RE_TEXT(kWsHtonl, 0x7a29c0, "htonl");
S3RE_TEXT(kWsHtons, 0x7a29b8, "htons");
S3RE_TEXT(kWsInetAddr, 0x7a29ac, "inet_addr");
S3RE_TEXT(kWsNtohs, 0x7a29a4, "ntohs");
S3RE_TEXT(kWsInetNtoa, 0x7a2998, "inet_ntoa");
S3RE_TEXT(kWsWSAGetLastError, 0x7a2988, "WSAGetLastError");
S3RE_TEXT(kWsGetHostByName, 0x7a2978, "gethostbyname");
S3RE_TEXT(kWsWSAStartup, 0x7a296c, "WSAStartup");
S3RE_TEXT(kWsWSACleanup, 0x7a2960, "WSACleanup");
S3RE_TEXT(kWsCloseSocket, 0x7a2954, "closesocket");
S3RE_TEXT(kWsShutdown, 0x7a2948, "shutdown");
S3RE_TEXT(kWsSendTo, 0x7a2940, "sendto");
S3RE_TEXT(kWsRecvFrom, 0x7a2934, "recvfrom");
S3RE_TEXT(kWsSelect, 0x7a292c, "select");
// The protocol messages' checks (net/protocol_messages.cpp)
S3RE_TEXT(kDataAccessError, 0x7a351c, "LOB: Data access error! iIndex %i iUsed %i");
S3RE_TEXT(kIndexBelowUsed, 0x7a34ec, "iIndex < iUsed");
S3RE_TEXT(kDataLengthAtLeast4, 0x7a37d4, "data.Length () >= 4");
// "PROT: Die Nachricht umfaßt nicht mindestens den Header. %i" (the message is shorter than its header)
S3RE_TEXT(kMessageWithoutHeader, 0x7a3844, "PROT: Die Nachricht umfa\337t nicht mindestens den Header. %i");
S3RE_TEXT(kHeaderSizeAtLeast4, 0x7a37bc, "GetHeader ().Size >= 4");
S3RE_TEXT(kSizeCoversRead, 0x7a37e8, "GetSize () >= pos + iSize");
S3RE_TEXT(kDatasizeWithinMax, 0x7a37a4, "iDatasize <= iMaxSize");
S3RE_TEXT(kInvalidMessageLength, 0x7a3710, "Ung\374ltige L\344nge der Nachricht %i %i");  // invalid message length
S3RE_TEXT(kMessageIdPayloadSize, 0x7a38a4, "(GetSize () - sizeof (MsgHeader)) == sizeof (unsigned int)");
S3RE_TEXT(kDwordPayloadSize, 0x7a26ec, "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int)");
S3RE_TEXT(kSizeCoversString, 0x7a3804, "GetSize () >= pos + (retval.length () + 1) * sizeof (_TCHAR)");
S3RE_TEXT(kAnimationNotFound, 0x7a2e9c, "GFX: Animation not found %u:%u");
S3RE_TEXT(kColorIndexedAnimationNotFound, 0x7a2ebc, "GFX: ColorIndexedAnimation not found %u:%u");
S3RE_TEXT(kShadowAnimationNotFound, 0x7a2ee8, "GFX: ShadowAnimation not found %u:%u");
S3RE_TEXT(kGraphicsDataFile, 0x7a2ca4, "E:\\Siedler3\\Dirk\\graphicsdata.cpp");
// CGraphicsData (Dirk\graphicsdata.cpp; the loader, gfx_loader.cpp)
S3RE_TEXT(kLpMapping, 0x7a2c94, "lpMapping [i]");  // the constructor's out-of-memory check
S3RE_TEXT(kLpFile, 0x7a2d5c, "lpFile");  // Open's out-of-memory check
S3RE_TEXT(kDwResultNotZero, 0x7a2cc8, "dwResult != 0");  // GetCurrentDirectoryA
S3RE_TEXT(kBResult, 0x696fec, "bResult");  // SetCurrentDirectoryA, FindClose
S3RE_TEXT(kSiedler3Prefix, 0x7a2d98, "siedler3_");
S3RE_TEXT(kSiedler3Pattern, 0x7a2dac, "siedler3_?\?.");
S3RE_TEXT(kDatExtension, 0x7a2da4, ".dat");
S3RE_TEXT(kGfxFolder, 0x7a2d94, "Gfx");
S3RE_TEXT(kDotGfxFolder, 0x7a2d8c, ".\\Gfx");
S3RE_TEXT(kParentFolder, 0x7a2d88, "..");
S3RE_TEXT(kGfxPreparingDetach, 0x7a2d64, "GFX: Preparing DAT files for detach");
S3RE_TEXT(kGfxDetaching, 0x7a2e70, "GFX: Detaching DAT files from medium ...");
S3RE_TEXT(kWrongGfxFile, 0x7a2d44, "Falsche Gfx-Datei %i");  // wrong graphics file
// "Wenn man Ctrl-C beim Assemblerlauf drückt, bekommt man halt ungültige
// DAT-Dateien" (press Ctrl-C while the assembler runs and you get invalid
// DAT files): the assertion text of a file whose magic is 0x1404.
S3RE_TEXT(kGfxHeaderAssert, 0x7a2cf0,
          "Wenn man Ctrl-C beim Assemblerlauf dr\374ckt, bekommt man halt ung\374ltige DAT-Dateien");
S3RE_TEXT(kGfxPixelFormatAssert, 0x7a2cd8, "Unsupported Pixelformat");
S3RE_TEXT(kInvalidShadowMethod, 0x7a2f10, "GFX: Invalid shadow method");
S3RE_TEXT(kDDBltName, 0x7a01e0, "CSurface::DDBlt");
S3RE_TEXT(kDDBltFastName, 0x7a01f0, "CSurface::DDBltFast");

// DirectX::CDirectSound and its buffers (directx_sound.cpp): DLL names and
// the "where" names CheckDSResult puts into the exceptions.
S3RE_TEXT(kDsoundDll, 0x7a0e58, "dsound.dll");
S3RE_TEXT(kDirectSoundCreate, 0x7a0e2c, "DirectSoundCreate");
S3RE_TEXT(kDSConnect1, 0x7a0e40, "CDirectSound::Connect.1");
S3RE_TEXT(kDSConnect2, 0x7a0e14, "CDirectSound::Connect.2");
S3RE_TEXT(kDSConnect3, 0x7a0dfc, "CDirectSound::Connect.3");
S3RE_TEXT(kDSCreateSoundBuffer, 0x7a0ebc, "CDirectSound::DSCreateSoundBuffer");
S3RE_TEXT(kDSDuplicateSoundBuffer, 0x7a0e64, "CDirectSound::DSDuplicateSoundBuffer");
S3RE_TEXT(kDSGetStatus, 0x7a0ee0, "CDirectSoundBuffer::DSGetStatus");
S3RE_TEXT(kDSRestore, 0x7a0f00, "CDirectSoundBuffer::DSRestore");
S3RE_TEXT(kDSGetVolume, 0x7a0f20, "CDirectSoundBuffer::DSGetVolume");
S3RE_TEXT(kDSUnknownError, 0x7a0d90, "Unknown Error Code");
// DirectX\Dsound.cpp: the effect classes (framework/directx_sound_effect.cpp,
// directx_sound_files.cpp)
S3RE_TEXT(kMemoryMappedFile, 0x7a0fe0, "memory mapped file");  // CMemorySoundFile's name
S3RE_TEXT(kDirectSoundError, 0x7a0d6c, "DirectSound Error ");
S3RE_TEXT(kOcurredAt, 0x7a0d80, " ocurred at ");
S3RE_TEXT(kTempBuffer, 0x7a1178, "TempBuffer");
S3RE_TEXT(kDsoundCppFile, 0x7a1184, "E:\\Siedler3\\DirectX\\Dsound.cpp");
S3RE_TEXT(kDSLock, 0x7a115c, "CDirectSoundBuffer::DSLock");
S3RE_TEXT(kDSUnlock, 0x7a113c, "CDirectSoundBuffer::DSUnlock");
S3RE_TEXT(kDSSetPan, 0x7a128c, "CDirectSoundBuffer::DSSetPan");
// Win32\cdaudio.cpp (framework/win32_cdaudio.cpp)
S3RE_TEXT(kCDSetTimeFormatError, 0x7a4ad0, "CD: Error during SetTimeFormat: %u");
S3RE_TEXT(kCDStopError, 0x7a4b10, "CD: Error during stop: %u");
S3RE_TEXT(kCDGetTrackCountError, 0x7a4b2c, "CD: Error during GetTrackCount: %u");
// session 58 (wip/framework-errors)
S3RE_TEXT(kCDPlayError, 0x7a4af4, "CD: Error during play: %u");
S3RE_TEXT(kCDAudioFile, 0x7a4a60, "E:\\Siedler3\\Win32\\cdaudio.cpp");
S3RE_TEXT(kCDAudioDevice, 0x7a4a80, "cdaudio");  // the MCI device type
S3RE_TEXT(kCDOpenError, 0x7a4a48, "CD: Error during open: ");  // r18-part7

// CSoundData (Dirk\SoundData.cpp; the sound loader, sound/sound_data.cpp)
S3RE_TEXT(kSoundDataFile, 0x7a3120, "E:\\Siedler3\\Dirk\\SoundData.cpp");
S3RE_TEXT(kSndFolder, 0x7a3230, "Snd");
S3RE_TEXT(kDotSndFolder, 0x7a3228, ".\\Snd");
S3RE_TEXT(kSndPreparingDetach, 0x7a3204, "SND: Preparing DAT files for detach");
S3RE_TEXT(kSndDetaching, 0x7a3314, "SND: Detaching DAT files from medium ...");
S3RE_TEXT(kDSCannotCreate, 0x7a32f0, "DSOUND: Cannot create DSound object");
S3RE_TEXT(kDSSetCooperativeLevel, 0x7a32cc, "CDirectSound::DSSetCooperativeLevel");
S3RE_TEXT(kDSNoPriorityLevel, 0x7a32a0, "DSOUND: Cannot optain priority coop level");
S3RE_TEXT(kDSSetFormat, 0x7a3270, "CPrimaryBuffer::DSSetFormat");
S3RE_TEXT(kDSFormatNotCapable, 0x7a3234, "DSOUND: PrimaryBuffer is not capable of requested format");
S3RE_TEXT(kDSPlay, 0x7a1250, "CDirectSoundBuffer::DSPlay");
S3RE_TEXT(kDSSetVolume, 0x7a126c, "CDirectSoundBuffer::DSSetVolume");
S3RE_TEXT(kInvalidSoundFormat, 0x7a328c, "Invalid soundformat");
S3RE_TEXT(kLpPrimary, 0x6991c0, "lpPrimary");
S3RE_TEXT(kDSCannotRestore, 0x7a31dc, "DSOUND: Cannot restore DSound object");
S3RE_TEXT(kLpEffectBuffer, 0x7a336c, "lpEffectBuffer");
S3RE_TEXT(kGetEffectException, 0x7a3340, "Exception during CSoundData::GetEffect (%x)");

// ------------------------------------------------------------ simulation (DebugLog formats)
S3RE_TEXT(kGameDataInitialisingDone, 0x6a5c38, "*** GAMEDATA Initialising done");  // CGameData::FinishInitialising
S3RE_TEXT(kSectorsDone, 0x72ff08, "sectors done");  // CGameData::InitTileShadesAndMapEdge
// Buildings
S3RE_TEXT(kStartCrushing, 0x6a5824, "Start crushing nr. %u art %u");
S3RE_TEXT(kCampaign70NoCrush, 0x6a57f8, "Campaign 70: Building must not be crushed!");
S3RE_TEXT(kCrush1, 0x6a57f0, "crush1");
S3RE_TEXT(kCrush2, 0x6a57e8, "crush2");
S3RE_TEXT(kCrush3, 0x6a57e0, "crush3");
S3RE_TEXT(kCrush4, 0x6a57d8, "crush4");
S3RE_TEXT(kCrush5, 0x6a57d0, "crush5");
S3RE_TEXT(kEndOfCrushing, 0x6a57c0, "End of Crushing");
S3RE_TEXT(kDigger, 0x6a67d4, "digger!");
S3RE_TEXT(kBuilder, 0x6a67c8, "builder!");
S3RE_TEXT(kBuildingNotInRange, 0x6a5844, "DestroyBuilding: Can't find building in range (%u,%u)");
S3RE_TEXT(kCannotFindBringers, 0x6a6060, "TROUBLE: cannot find all people that wanted to bring goods");
S3RE_TEXT(kPushingPileInEmptyList, 0x6a609c, "RemoveStorage: Pushing pile in EmptyList!");
S3RE_TEXT(kGoodsOnTheirWay, 0x6a5990, "%u Waren hierher unterwegs");
S3RE_TEXT(kResultAfterReduction, 0x6a5970, "Ergebnis nach Reduzierung %u");
S3RE_TEXT(kBuildingDoneProductionPile, 0x6a5908, "BuildingDone: Storage.ProductionPile Good = %u");
S3RE_TEXT(kPileFoundAtBuilding, 0x6a58d8, "%u. Warenstapel an Geb\344ude gefunden! Typ = %u");
S3RE_TEXT(kAddBuilding, 0x6a58a0, "AddBuilding: y = %u - OP1 = %u - OP2 = %u - OP3 = %u");
S3RE_TEXT(kIllegalGoodCheck1, 0x6a59ac, "TROUBLE: illegal goodcheck 1 at building %u %u");
S3RE_TEXT(kIllegalGoodCheck2, 0x6a59dc, "TROUBLE: illegal goodcheck 2 at building %u %u");
S3RE_TEXT(kIllegalGoodCheck3, 0x6a5a0c, "TROUBLE: illegal goodcheck 3 at building %u %u");
S3RE_TEXT(kIllegalGoodCheck4, 0x6a5a3c, "TROUBLE: illegal goodcheck 4 at building %u %u");
S3RE_TEXT(kIllegalBuildingOffset, 0x6a587c, "illegal building offset %u %u %u %u");
S3RE_TEXT(kShipProduction, 0x6a5950, "Schiffsproduktion %u owner %u");
S3RE_TEXT(kCentreXY, 0x6a5938, "centerx,centery = %u,%u");
S3RE_TEXT(kBuildGong, 0x6a5a6c, "Gong bauen - nach SecureProduction (254 w\344hr gut) byte8 = %u");
// Piles and land
S3RE_TEXT(kPileTaken, 0x6a6138, "Pile %u Taken , eco %u");
S3RE_TEXT(kPileDetails, 0x6a6150, "nr %u  art %u, good %u  x %u y %u");
S3RE_TEXT(kPileIncAmountLeaving, 0x6a61bc,
          "PileIncAmountLeaving: art = %u - pilno = %u - amount = %u - good = %u - leaving = %u  - (x,y) = (%u,%u)");
S3RE_TEXT(kPileIncAmountLeavingBuilding, 0x6a6174,
          "PileIncAmountLeaving: Building[i].art = %u - building[i].buildup = %u");
S3RE_TEXT(kPileLost, 0x6a6120, "Pile %u Lost, eco %u");
S3RE_TEXT(kIllegalPileInChangingLand, 0x6a60d8,
          "illegal pile in changing land: nr.: %u  amount: %u   art: %u   good: %u");
S3RE_TEXT(kPositionXY, 0x6a60c8, "(x,y) = (%u,%u)");
S3RE_TEXT(kOrderPileFull, 0x6a6224, "StealGoodFromPile: OrderPile nix mehr frei!");
S3RE_TEXT(kPlayerLand, 0x6a63a4,
          "Player %u   Land %u  Trees %u  Stone %u  Coal %u  Iron %u  Gold %u  Sulfur %u  Gems %u  Fish %u  Swamp %u  Stream %u");
// Settlers
S3RE_TEXT(kStepAsideOnSectorZero, 0x6a6784,
          "JobNothing/StepAside auf economysector 0   art %u  (x,y) = (%u,%u)");
S3RE_TEXT(kTileOwnerDetails, 0x6a6740, "Owner %u, world[x][y].owner %u, object %u  ecosec %u    worldart %u");
S3RE_TEXT(kSettlerOnSectorZero, 0x6a6704, "Siedler steht auf sector 0, art %u  x,y %u,%u   oldjob %u");
S3RE_TEXT(kSpotOutOfMap, 0x6a5ffc, "Settler tries to reach spot out of map");
S3RE_TEXT(kFiveNumbers, 0x6a5fec, "%u %u %u %u %u");
S3RE_TEXT(kNotThere, 0x6a5fbc, "SnotThere nr: %u  owner %u   art %u   job  %u");
S3RE_TEXT(kIllegalSwap, 0x6a5f84, "TROUBLE: wollte auf illegals Feld wechseln %i %i %i %i");
S3RE_TEXT(kIllegalWalkCount, 0x6a5f5c, "Illegal walkcount vorher %u, Ship %u");
S3RE_TEXT(kSearchTarget, 0x6a6048, "suche Ziel bei %u %u");
S3RE_TEXT(kAttackBuilding, 0x6a6038, "Angriff Geb\344ude");
S3RE_TEXT(kAttackCatapult, 0x6a6024, "Angriff Katapult");
S3RE_TEXT(kSoldiersLeft, 0x6a67fc, "TROUBLE ?\??\?   Soviele sind \374brig: %u");
S3RE_TEXT(kWinsTower, 0x6a67dc, "Player %u wins tower from %u");
// UpdateSettlers (settler_jobs_*.cpp)
S3RE_TEXT(kSettlerOnForeignGround, 0x6a5be0, "nr. %u art %u owner %u groundowner %u");
S3RE_TEXT(kTypeNumber, 0x6a5bd0, "Typ: %u Nr %u");
S3RE_TEXT(kCatapultProduction, 0x6a5bb4, "Katapultproduktion owner %u");
S3RE_TEXT(kShipUnloads, 0x6a5ba4, "Schiff l\344dt ab");  // ship unloads
S3RE_TEXT(kThiefStealFail, 0x6a5b78, "Dieb[%u (%u,%u)]: StealGoodFromPile fail!");
S3RE_TEXT(kThiefNoPile, 0x6a5b34, "Dieb[%u (%u,%u)]: SpyTakeGood -> no pile there? so search again! ");
S3RE_TEXT(kGongProduction, 0x6a5b1c, "Gongproduktion owner %u");
S3RE_TEXT(kDiggerTrouble, 0x6a5b04, "Digger trouble %u %u");
// Environment and effects
S3RE_TEXT(kBuildingHit, 0x6a5aec, "Geb\344ude getroffen %u");
S3RE_TEXT(kCatapultHit, 0x6a5ad4, "Katapult getroffen %u");
S3RE_TEXT(kShipSinks, 0x6a5ac0, "Schiff sinkt !!!");
S3RE_TEXT(kShipHit, 0x6a5aac, "Schiff getroffen %u");
S3RE_TEXT(kEffectOverflow, 0x730ed4, "EFFECT: Effect overflow");
S3RE_TEXT(kTooManyColours, 0x731278, "Error ! zu viele Farben");
S3RE_TEXT(kLandscapeDivisionByZero, 0x731290, "Division durch 0 bei %u %u");
S3RE_TEXT(kDoFlipCrash, 0x698f38, "CRASH in DoFlip %i");
// Spells (godly events)
S3RE_TEXT(kManaNeeded, 0x7311d0, "xxx Godevent mana needed: %u at slot: %u");
S3RE_TEXT(kRevealMapDone, 0x7310c0, "xxx GE done: optionviewall SET");
S3RE_TEXT(kExecuteConvertGoods, 0x730f90, "xxx about to execute EventConvertGoods");
S3RE_TEXT(kExecuteGodlyGoods, 0x730f68, "xxx about to execute EventGodlyGoods");
S3RE_TEXT(kExecuteGoodsBan, 0x730fe0, "xxx about to execute EventGoodsBan");
S3RE_TEXT(kExecuteGoodsSummon, 0x730fb8, "xxx about to execute EventGoodsSummon");
S3RE_TEXT(kExecuteTreeCurse, 0x731004, "xxx about to execute EventTreeCurse");
S3RE_TEXT(kExecuteRevealMap, 0x731028, "xxx about to execute EventRevealMap");
S3RE_TEXT(kHelp, 0x73104c, "HILFE");  // ("help"), NextTransformTerrain's assertion
S3RE_TEXT(kGodlyEventsFile, 0x731054, "E:\\Siedler3\\Volker\\GodlyEvents.cpp");
S3RE_TEXT(kTreeCurseTreesSet, 0x731078, "xxx GE: TreeCurse: trees set: %u");
S3RE_TEXT(kTreeCurseOffsets, 0x73109c, "xxx GE: TreeCurse iEventOffset: %u");
S3RE_TEXT(kGodlyEventsAssert, 0x7310e0, "bl\366dkopf");  // the assert text for a race > 3)
S3RE_TEXT(kChangeSettler, 0x731154, "GOD: EventChangeSettler %i %i %i %i");
S3RE_TEXT(kConvertGoodsMax, 0x73112c, "xxx convert goods iEventMaxObjects: %u");
S3RE_TEXT(kGoodStolenAndAdded, 0x7310ec, "xxx good stolen and new one added: %u");
S3RE_TEXT(kCannotStealGood, 0x731114, "xxx cannot steal good");
S3RE_TEXT(kGoodsBanMax, 0x7311ac, "xxx goods ban iEventMaxObjects: %u");
S3RE_TEXT(kCannotStealGoodBan, 0x731188, "xxx cannot steal good (GoodsBan)");
S3RE_TEXT(kGoodsPorted, 0x731178, "xxx ported: %u");
// Random map generator
S3RE_TEXT(kCreatingWorld, 0x72fef8, "creating world");
S3RE_TEXT(kErrorTop, 0x72fee4, "Error top %u %u %u");
S3RE_TEXT(kErrorBottom, 0x72fecc, "Error bottom %u %u %u");
S3RE_TEXT(kErrorLeft, 0x72feb8, "Error left %u %u %u");
S3RE_TEXT(kErrorRight, 0x72fea0, "Error right %u %u %u");
// CLogicThread::ExecuteCommands (Volker\LogicHandleNet.cpp)
S3RE_TEXT(kInvalidNetMessage, 0x7300fc, "Ung\374ltige Netznachricht: Type: %u");  // )
S3RE_TEXT(kGodlyEventRange, 0x730514, "GodlyEvent (ID#)%u GodRange: %u");
S3RE_TEXT(kGodlyEventHappened, 0x7304cc,
          "Godly Event (ID#)%u happened at %u,%u from priest at %u,%u godrange: %u");
// Formats of the network messages 3..8 (execute_commands_net.cpp)
S3RE_TEXT(kMessagePlayerLost, 0x730188, "Message PlayerLost");
S3RE_TEXT(kKillBecauseOfLag, 0x730170, "LOGIC: Kill wegen lag");  // "kill because of lag"
S3RE_TEXT(kMessageKillPlayer, 0x73015c, "Message KillPlayer");
S3RE_TEXT(kMessageFilmEnd, 0x73014c, "Message FilmEnd");
S3RE_TEXT(kMessageInGameChat, 0x730138, "Message InGameChat");
S3RE_TEXT(kMessageChecksumFailure, 0x730120, "Message ChecksumFailure");
// MoveUnits (execute_commands_units.cpp)
S3RE_TEXT(kGongAttack, 0x730534, "GongAttack = true");

// ExecuteCommands: SyncCheck, the multiplayer save, computer players (execute_commands_net.cpp)
S3RE_TEXT(kCheckSumPlayer, 0x730498, "CheckSum player %u = %u - CheckBuffer[%u][%u] = %u");
S3RE_TEXT(kDesyncWorld, 0x73046c, "Desync World!");
S3RE_TEXT(kDesyncEconomy, 0x73043c, "Desync Economy!");
S3RE_TEXT(kDesyncTrade, 0x730410, "Desync Trade!");
S3RE_TEXT(kDesyncPile, 0x7303e4, "Desync Pile!");
S3RE_TEXT(kDesyncSettler, 0x7303b4, "Desync Settler!");
S3RE_TEXT(kDesyncBuildings, 0x73037c, "Desync Buildings!");
S3RE_TEXT(kDesync, 0x73021c, "Desync!");
S3RE_TEXT(kStartingMultiplayerSave, 0x730360, "Starting multiplayersave");
S3RE_TEXT(kMultiplayerSaveOk, 0x73032c, "Multiplayersave was ok! Calling SaveGameCommit()");
S3RE_TEXT(kMultiplayerSaveFailed, 0x73027c, "Multiplayersave failed Calling SaveGameRollBack()");
S3RE_TEXT(kDroppedPlayer, 0x730200, "LOGIC: Dropped player %i %i");
S3RE_TEXT(kNewComputer, 0x7301e0, "Neuer Computer %u bei step %u");  // "new computer %u at step %u"
S3RE_TEXT(kComputerAssert, 0x73019c, "lpComputer [r->data [0]]");  // assertion text
S3RE_TEXT(kLogicHandleNetFile, 0x7301b8, "E:\\Siedler3\\Volker\\LogicHandleNet.cpp");
// Wide (UTF-16) texts the logic shows (0x53ba60 builds a wide string from them).
S3RE_WIDE_TEXT(kWideDesyncWorld, 0x73047c, u"DESYNC World!");
S3RE_WIDE_TEXT(kWideDesyncEconomy, 0x73044c, u"DESYNC Economy!");
S3RE_WIDE_TEXT(kWideDesyncTrade, 0x730420, u"DESYNC Trade!");
S3RE_WIDE_TEXT(kWideDesyncPile, 0x7303f4, u"DESYNC Pile!");
S3RE_WIDE_TEXT(kWideDesyncSettler, 0x7303c4, u"DESYNC Settler!");
S3RE_WIDE_TEXT(kWideDesyncBuildings, 0x730390, u"DESYNC Buildings!");
S3RE_WIDE_TEXT(kWideSaveError, 0x7302b0, u"Error while saving! Check the file attributes and disk space!");
S3RE_WIDE_TEXT(kWideCannotDeleteTemp, 0x730224, u"Cannot delete the file Save\\Multi\\Temp.mps!");
// Computer players (Rainer\CompMapWorkerAgent.cpp)
S3RE_TEXT(kAiCountResourceDefault, 0x733070, "RAINER - DEFAULT IN SWITCH CountResourceInOwnersLand");
S3RE_TEXT(kAiCountAroundDefault, 0x7330a8, "RAINER - DEFAULT IN SWITCH CountPlayersResourcesAround");
// Computer players (Rainer\CompDoBuildHouseReq.cpp, the residences condition 0x568890)
S3RE_TEXT(kAiResidentialRandom, 0x731bf4, "RAINER - RESIDENTIAL random wert = %u");  // sprintf
S3RE_TEXT(kAiResidentialStage1, 0x731bd4, "RAINER - RESIDENTIAL Stufe 1 ");
S3RE_TEXT(kAiResidentialStage2, 0x731bb4, "RAINER - RESIDENTIAL Stufe 2 ");
S3RE_TEXT(kAiResidentialStage3, 0x731b94, "RAINER - RESIDENTIAL Stufe 3 ");
// Computer players (Rainer\compGlobs.cpp, CompHouseReq.cpp: ai_force_production.cpp)
S3RE_TEXT(kForceProductionOn, 0x7325f0, "FORCEPRODUCTION AN player: %u, ecosector %u\n");  // + newline
S3RE_TEXT(kForceProductionOff, 0x732620, "FORCEPRODUCTION AUS player: %u, ecosector %u\n");  // + newline
// "COMP_ForceProduction - EcoSector gehoert nicht dem Spieler !?!" + newline (o-umlaut in the
// binary; the sector isn't the player's)
S3RE_TEXT(kForceProductionNotOwner, 0x7325b0,
          "COMP_ForceProduction - EcoSector geh\366rt nicht dem Spieler !?!\n");
// "COMP_EmergencyPowersActWood - EcoSector gehoert nicht dem Spieler !?!" + newline
S3RE_TEXT(kEmergencyWoodNotOwner, 0x732698,
          "COMP_EmergencyPowersActWood - EcoSector geh\366rt nicht dem Spieler !?!\n");
// "COMP_EmergencyPowersActStone - EcoSector gehoert nicht dem Spieler !?!" + newline
S3RE_TEXT(kEmergencyStoneNotOwner, 0x732650,
          "COMP_EmergencyPowersActStone - EcoSector geh\366rt nicht dem Spieler !?!\n");
S3RE_TEXT(kAiNoSuitableTool, 0x73273c, "KEIN PASSENDES WERKZEUG VORHANDEN\n");  // + newline (no suitable tool)
S3RE_TEXT(kAiNoChildNote, 0x731b78, "Kein ChildNote gefunden! \n");  // + newline (no child note found)
// The out-of-memory checks of the request agents' TakeNote (Win32::ThrowOutOfMemory's text and file).
S3RE_TEXT(kNotePtr, 0x731b44, "notePtr");
S3RE_TEXT(kBuildHouseSourceFile, 0x731b4c, "E:\\Siedler3\\Rainer\\CompDoBuildHouseReq.cpp");
S3RE_TEXT(kHouseRequestSourceFile, 0x732718, "E:\\Siedler3\\Rainer\\CompHouseReq.cpp");
// GLOBAL_EXPAND_EMPIRE_AGENT::MakeBuildOrders 0x56cd90 (Rainer\CompGExpand.cpp; DebugLog).
S3RE_TEXT(kCompGExpandSourceFile, 0x731c44, "E:\\Siedler3\\Rainer\\CompGExpand.cpp");
S3RE_TEXT(kExpandStart, 0x732014, "RAINER: ***** GLOBAL_EXPAND  AUSDEHNEN *****");
S3RE_TEXT(kExpandLongNotExpanded, 0x731fe0, "RAINER GLOBAL_EXPAND  LANGE NICHT MEHR AUSGEDEHNT");
// Questions (no sites of that kind left): "RAINER: GLOBAL_EXPAND <resource>? "
S3RE_TEXT(kExpandTreesQ, 0x731fc0, "RAINER: GLOBAL_EXPAND B\304UME? ");  // trees
S3RE_TEXT(kExpandStonesQ, 0x731fa0, "RAINER: GLOBAL_EXPAND STEINE? ");
S3RE_TEXT(kExpandIronQ, 0x731f80, "RAINER: GLOBAL_EXPAND EISEN? ");
S3RE_TEXT(kExpandCoalQ, 0x731f60, "RAINER: GLOBAL_EXPAND KOHLE? ");
S3RE_TEXT(kExpandGoldQ, 0x731f40, "RAINER: GLOBAL_EXPAND GOLD? ");
S3RE_TEXT(kExpandFishQ, 0x731f20, "RAINER: GLOBAL_EXPAND FISCH? ");
S3RE_TEXT(kExpandWaterQ, 0x731f00, "RAINER: GLOBAL_EXPAND WASSER?");
S3RE_TEXT(kExpandFarmlandQ, 0x731edc, "RAINER: GLOBAL_EXPAND FARMLAND? ");
S3RE_TEXT(kExpandSwampQ, 0x731ebc, "RAINER: GLOBAL_EXPAND SUMPF? ");  // rice land
S3RE_TEXT(kExpandSulfurQ, 0x731e98, "RAINER: GLOBAL_EXPAND SCHWEFEL? ");
S3RE_TEXT(kExpandGemsQ, 0x731e74, "RAINER: GLOBAL_EXPAND EDELSTEINE? ");
S3RE_TEXT(kExpandVineyardQ, 0x731e50, "RAINER: GLOBAL_EXPAND WEINBERG? ");
S3RE_TEXT(kExpandResources, 0x731e2c, "RAINER: GLOBAL_EXPAND ROHSTOFFE ");
// "RAINER: GLOBAL_EXPANDkeine brauchbare Resource gefunden ES: %i" (no usable resource found; the area)
S3RE_TEXT(kExpandNothingFound, 0x731dec, "RAINER: GLOBAL_EXPANDkeine brauchbare Resource gefunden ES: %i");
// Found: "RAINER: GLOBAL_EXPAND <resource>!"
S3RE_TEXT(kExpandTreesFound, 0x731dcc, "RAINER: GLOBAL_EXPAND  B\304UME!");
S3RE_TEXT(kExpandStonesFound, 0x731dac, "RAINER: GLOBAL_EXPAND STEIEN! ");  // sic
S3RE_TEXT(kExpandWaterFound, 0x731d8c, "RAINER: GLOBAL_EXPAND WASSER! ");
S3RE_TEXT(kExpandFishFound, 0x731d6c, "RAINER: GLOBAL_EXPAND FISCHE! ");
S3RE_TEXT(kExpandSwampFound, 0x731d54, "RAINER: GLOBAL_EXPAND  ");  // no word
S3RE_TEXT(kExpandSulfurFound, 0x731d34, "RAINER: GLOBAL_EXPAND SCHWEFEL ");
S3RE_TEXT(kExpandGemsFound, 0x731d10, "RAINER: GLOBAL_EXPAND  EDELSTEINE!");
S3RE_TEXT(kExpandVineyardFound, 0x731cec, "RAINER: GLOBAL_EXPAND  WEINBERG!");
S3RE_TEXT(kExpandCoalFound, 0x731ccc, "RAINER: GLOBAL_EXPAND KOHLE! ");
S3RE_TEXT(kExpandIronFound, 0x731cac, "RAINER: GLOBAL_EXPAND  EISEN!");
S3RE_TEXT(kExpandGoldFound, 0x731c8c, "RAINER: GLOBAL_EXPAND  GOLD!");
S3RE_TEXT(kExpandFarmlandFound, 0x731c68, "RAINER: GLOBAL_EXPAND  FARMLAND!");
// T_MAP_WORKER_AGENT::MakeBuildOrders 0x57ce90 (OutputDebugStringA; Rainer\CompMapWorkerAgent.cpp).
S3RE_TEXT(kMapWorkerSourceFile, 0x7327d8, "E:\\Siedler3\\Rainer\\CompMapWorkerAgent.cpp");
S3RE_TEXT(kBuildLargeTowerQ, 0x7327b8, "ooo RAINER Baue BigTower ?\??\n");  // + newline
S3RE_TEXT(kBuildLargeTowerGo, 0x732798, "ooo RAINER Baue BigTower !!!\n");  // + newline
S3RE_TEXT(kBuildCastleQ, 0x73277c, "ooo RAINER Baue Castle ?\??\n");  // + newline
S3RE_TEXT(kBuildCastleGo, 0x732760, "ooo RAINER Baue Castle !!!\n");  // + newline
// The credits code's debug reports (ui/credits_debug.cpp; OutputDebugStringA).
S3RE_TEXT(kFileLineFormat, 0x7330e0, "%s %d");
S3RE_TEXT(kCaughtUnknown, 0x7330e8, "catched (...?): ");
S3RE_TEXT(kCaughtCmy, 0x7330fc, "catched cmy: ");
S3RE_TEXT(kColonSpace, 0x69a240, ": ");
S3RE_TEXT(kCreatingException, 0x73310c, "creating exception: ");
// "RAINER: Haus das fertig sein soll gibt es nicht mehr!" (the finished house no longer exists; AI::OnBuildingFinished)
S3RE_TEXT(kAiFinishedHouseGone, 0x7326e0, "RAINER: Haus das fertig sein soll gibt es nicht mehr!");
// The out-of-memory checks of the land evaluation (CEvaLand::Acquire, Init).
S3RE_TEXT(kEvalMap, 0x7312e8, "pEvalMap");
S3RE_TEXT(kEvaLandSourceFile, 0x7312f4, "E:\\Siedler3\\Rainer\\Cevaland.cpp");
S3RE_TEXT(kMapPartListPtr, 0x731314, "map_part_list_ptr");
// CEvaLand::ProcessPendingEvents 0x554980 (DebugLog texts).
S3RE_TEXT(kAiSiteBuildingGone, 0x7313b8, "RAINER: Haus das Gebaut werden soll gibt es nicht mehr!");
S3RE_TEXT(kAiOwnerChangeBuildingGone, 0x73137c,
          "RAINER: Haus das Besitzer wechseln soll gibt es nicht mehr!");
S3RE_TEXT(kAiSameTypeStillThere, 0x73134c, "RAINER: Hier ist noch ein Haus dieses Types!");
S3RE_TEXT(kAiDemolitionMixup, 0x731328, "RAINER: Durcheinander bei ABRISS!");
// COMP_FoodForMinesOptimum 0x572a30 (OutputDebugStringA texts; each ends in a line feed).
S3RE_TEXT(kFoodForMinesHeader, 0x73257c, "COMP_FoodForMinesOptimum player: %u, ecosector %u\n");  // sprintf
S3RE_TEXT(kFoodForMinesNotOwned, 0x732534,
          "COMP_FoodForMinesOptimum - EcoSector geh\366rt nicht dem Spieler ?\??\??\??\n");
S3RE_TEXT(kFoodForMinesBread, 0x732504, "*** COMP_FoodForMinesOptimum - Brot vorhanden\n");
S3RE_TEXT(kFoodForMinesNoBread, 0x7324d0, "*** COMP_FoodForMinesOptimum - KEIN Brot vorhanden\n");
S3RE_TEXT(kFoodForMinesMeat, 0x73249c, "*** COMP_FoodForMinesOptimum - Fleisch vorhanden\n");
S3RE_TEXT(kFoodForMinesNoMeat, 0x732464, "*** COMP_FoodForMinesOptimum - KEIN Fleisch vorhanden\n");
S3RE_TEXT(kFoodForMinesFish, 0x732434, "*** COMP_FoodForMinesOptimum - Fisch vorhanden\n");
S3RE_TEXT(kFoodForMinesNoFish, 0x7323fc, "*** COMP_FoodForMinesOptimum - KEIN Fisch vorhanden\n");
// COMP_FoodForMines 0x5724e0 (OutputDebugStringA texts; each ends in a line feed).
S3RE_TEXT(kMineFoodNotOwned, 0x7323bc,
          "COMP_FoodForMines - EcoSector geh\366rt nicht dem Spieler ?\??\??\??\n");
S3RE_TEXT(kMineFoodEntry, 0x73239c, "*** COMP_FoodForMines entry \n");
S3RE_TEXT(kMineFoodForceProduction, 0x732374, "*** COMP_FoodForMines ForceProduction\n");
S3RE_TEXT(kMineFoodHeader, 0x732334, "*** COMP_FoodForMines Food for mines player: %u, ecosector %u\n");  // sprintf
S3RE_TEXT(kMineFoodCoalPercent, 0x732300, "*** COMP_FoodForMines Food for coalmine percent %i\n");  // sprintf
S3RE_TEXT(kMineFoodIronPercent, 0x7322cc, "*** COMP_FoodForMines Food for oremine percent %i\n");  // sprintf
S3RE_TEXT(kMineFoodGoldPercent, 0x732298, "*** COMP_FoodForMines Food for goldmine percent %i\n");  // sprintf
// The out-of-memory check of AI::CreateAgent 0x56f6d0.
S3RE_TEXT(kAgentPtr, 0x73228c, "agentPtr");
S3RE_TEXT(kCompGlobsSourceFile, 0x732098, "E:\\Siedler3\\Rainer\\compGlobs.cpp");
// Computer players (Rainer\CompMapWorkerAgent.cpp).
S3RE_TEXT(kAiCenterGroup, 0x732dd8, "Center - player: %d, group: %d \n");  // OutputDebugStringA
S3RE_TEXT(kRandom55, 0x732a84, "RANDOM_55 wert = %u");  // value, DebugLog of mission 56
// "Verteidigung building: %d, group: %d, gegner: %d\n" (defence, enemies)
S3RE_TEXT(kAiDefence, 0x73303c, "Verteidigung building: %d, group: %d, gegner: %d\n");
// "Verteidigung building: %d, player: %d, group: %d abgebrochen - keine Feinde mehr\n" (defence ended, no enemies)
S3RE_TEXT(kAiDefenceOver, 0x732fe8,
          "Verteidigung building: %d, player: %d, group: %d abgebrochen - keine Feinde mehr\n");
// "Attack building: %d, player: %d, group: %d abgebrochen - gehoert mir\n" (attack ended, it is mine; o-umlaut in the binary)
S3RE_TEXT(kAiAttackOwnBuilding, 0x732fa0,
          "Attack building: %d, player: %d, group: %d abgebrochen - geh\366rt mir\n");
S3RE_TEXT(kAiStealTargetDeleted, 0x732f64, "Tower steal: Attack target %d is deleted for all armys! \n");
// "Reset global Attack - player: %d, group: %d, building: %d ^gegner ist zu stark\n" (the enemy is too strong)
S3RE_TEXT(kAiGlobalAttackReset, 0x732f14,
          "Reset global Attack - player: %d, group: %d, building: %d ^gegner ist zu stark\n");
// "RESET wegen abgelaufenem Attackdelay player: %d, group: %d\n" (the attack delay ran out; AI::ArmyState::TickAttackDelays 0x594000)
S3RE_TEXT(kAiAttackDelayReset, 0x732e34, "RESET wegen abgelaufenem Attackdelay player: %d, group: %d\n");
// "Catapult fight - player: %d, group: %d, settler: %d \n" (AI::Army::AttackEnemyCatapults 0x593180)
S3RE_TEXT(kAiCatapultFight, 0x732dfc, "Catapult fight - player: %d, group: %d, settler: %d \n");
// "Gathering: player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiGathering, 0x732c9c, "Gathering: player: %d, group: %d, building: %d \n");
// "Attack or Steal -  player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiAttackOrSteal, 0x732c60, "Attack or Steal -  player: %d, group: %d, building: %d \n");
// "RAINER -> Eine Turm ist nicht besetzt : UnoccupiedTowers=true\n" (a tower has no garrison; AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiTowerUnoccupied, 0x732c20, "RAINER -> Eine Turm ist nicht besetzt : UnoccupiedTowers=true\n");
// "Renew Patrouillie point 0 -player: %d,  group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiRenewPatrolPoint0, 0x732bdc,
          "Renew Patrouillie point 0 -player: %d,  group: %d, building: %d \n");
// "RAINER -> UnoccupiedTowers - n\xe4chster Turm gefunden!\n" (next tower found; AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiUnoccupiedTowerFound, 0x732ba4, "RAINER -> UnoccupiedTowers - n\344chster Turm gefunden!\n");
// "RAINER -> UnoccupiedTowers - schickt Truppe zum Turm\n" (sends a troop to the tower; AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiSendTroopToTower, 0x732b6c, "RAINER -> UnoccupiedTowers - schickt Truppe zum Turm\n");
// "Next Step Patrouilie point 0 -player: %d, group: %d, building: %d \n" (both step bits set; AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiNextPatrolPoint0Both, 0x732b28,
          "Next Step Patrouilie point 0 -player: %d, group: %d, building: %d \n");
// "Next Step Patrouilie point 0 - player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiNextPatrolPoint0, 0x732ae0,
          "Next Step Patrouilie point 0 - player: %d, group: %d, building: %d \n");
// "Next Step Patrouilie point 1 - player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiNextPatrolPoint1, 0x732a98,
          "Next Step Patrouilie point 1 - player: %d, group: %d, building: %d \n");
// "New Patrouilie point 0 - player: %d, group: %d, building: %d \n" (AI::RunMilitary 0x58f990)
S3RE_TEXT(kAiNewPatrolPoint0, 0x732a44, "New Patrouilie point 0 - player: %d, group: %d, building: %d \n");
// "Marcus: FOE ATTACK EXCEPTION!" (DebugLog of T_ATTACK_AGENT::Run 0x55ec10 when RunMilitary throws)
S3RE_TEXT(kAiFoeAttackException, 0x731464, "Marcus: FOE ATTACK EXCEPTION!");
// "Start Attack - player: %d, group: %d, building: %d \n" (AI::StartAttack 0x594080)
S3RE_TEXT(kAiStartAttack, 0x732edc, "Start Attack - player: %d, group: %d, building: %d \n");
// "Start Gather - player: %d, group: %d, building: %d \n" (AI::StartAttack 0x594080)
S3RE_TEXT(kAiStartGather, 0x732ea4, "Start Gather - player: %d, group: %d, building: %d \n");
// "Start Steal - player: %d, group: %d, building: %d \n" (AI::StartAttack 0x594080)
S3RE_TEXT(kAiStartSteal, 0x732e70, "Start Steal - player: %d, group: %d, building: %d \n");
// "Delete Catapult nr. %i Iterator: %x start: %x , end: %x, size: %i\n" (AI::ProcessWorldEvents 0x590da0, event 1/5 of a catapult)
S3RE_TEXT(kAiDeleteCatapult, 0x732d94, "Delete Catapult nr. %i Iterator: %x start: %x , end: %x, size: %i\n");
// "player: %d, Army %d ist killed\n" (AI::ProcessWorldEvents 0x590da0)
S3RE_TEXT(kAiArmyKilled, 0x732d74, "player: %d, Army %d ist killed\n");
// "Einigeln - player: %d, group: %d, building: %d \n" (dig in; AI::ProcessWorldEvents 0x590da0, event 4)
S3RE_TEXT(kAiDigIn, 0x732d40, "Einigeln - player: %d, group: %d, building: %d \n");
// "Defend Tower - player: %d, group: %d, building: %d \n" (AI::ProcessWorldEvents 0x590da0, event 4)
S3RE_TEXT(kAiDefendTower, 0x732d08, "Defend Tower - player: %d, group: %d, building: %d \n");
// "WRONG EVENT - readID: %d type: %d data1: %d data2: %d" (DebugLog of AI::ProcessWorldEvents 0x590da0 for an unknown event type)
S3RE_TEXT(kAiWrongEvent, 0x732cd0, "WRONG EVENT - readID: %d type: %d data1: %d data2: %d");
// ---- wip/ddraw-render: DirectDraw wrapper names (DirectX\Ddraw.cpp), the
// `where` of ThrowIfDDFailed / CSurface::CheckResult.
S3RE_TEXT(kDDEnumerate3, 0x7a0018, "CDirectDraw::DDDirectDrawEnumerate.3");
S3RE_TEXT(kDDEnumerate2, 0x7a0040, "CDirectDraw::DDDirectDrawEnumerate.2");
S3RE_TEXT(kDirectDrawEnumerateA, 0x7a0068, "DirectDrawEnumerateA");
S3RE_TEXT(kDDEnumerate1, 0x7a0080, "CDirectDraw::DDDirectDrawEnumerate.1");
S3RE_TEXT(kDDrawDll, 0x7a00a8, "ddraw.dll");
S3RE_TEXT(kDDConnect2, 0x7a00b4, "CDirectDraw::Connect.2");
S3RE_TEXT(kDDConnect1, 0x7a00cc, "CDirectDraw:Connect.1");  // sic
S3RE_TEXT(kDDCreateSurface3, 0x7a00e4, "CDirectDraw::DDCreateSurface.3");
S3RE_TEXT(kDDCreateSurface1, 0x7a0104, "CDirectDraw::DDCreateSurface.1");
S3RE_TEXT(kDDEnumDisplayModes, 0x7a0124, "CDirectDraw::DDEnumDisplayModes");
S3RE_TEXT(kDDRestoreDisplayMode, 0x7a0144, "CDirectDraw::DDRestoreDisplayMode");
S3RE_TEXT(kDDGetDisplayMode, 0x7a0168, "CDirectDraw::DDGetDisplayMode");
S3RE_TEXT(kDDGetCaps, 0x7a0188, "DirectX::CDirectDraw::DDGetCaps");
S3RE_TEXT(kDDWaitForVerticalBlank, 0x7a01a8, "CDirectDraw::DDWaitForVerticalBlank");
S3RE_TEXT(kDDLock, 0x7a01cc, "CSurface::DDLock");
S3RE_TEXT(kDDGetBltStatus, 0x7a0204, "CSimpleSurface::DDGetBltStatus");
S3RE_TEXT(kDDIsLost, 0x7a0224, "CSurface::IsLost");
S3RE_TEXT(kDDWrongMode, 0x7a0238, "DDRAW: WrongMode oder NoExclusiveMode");  // DebugLog
S3RE_TEXT(kDDRestore, 0x7a0260, "CSurface::DDRestore");
S3RE_TEXT(kDdrawCppFile, 0x7a029c, "E:\\Siedler3\\DirectX\\Ddraw.cpp");  // __FILE__
S3RE_TEXT(kLpBackBuffer, 0x7a02bc, "lpBackBuffer");  // ThrowOutOfMemory
S3RE_TEXT(kDDFlip, 0x7a02cc, "CSurface::DDFlip");
// "mehr als Triplebuffering nicht unterstuetzt" (more than triple buffering is not supported; an assert)
S3RE_TEXT(kNoMoreThanTripleBuffering, 0x7a0334, "mehr als Triplebuffering nicht unterst\374tzt");
S3RE_TEXT(kDDGetAttachedSurface, 0x7a0360, "CSurface::DDGetAttachedSurface");
S3RE_TEXT(kDDUpdateOverlay, 0x7a0380, "DirectX::COverlaySurface::DDUpdateOverlay");
S3RE_TEXT(kDDGetSurfaceDesc, 0x697790, "CSurface::DDGetSurfaceDesc");

// ------------------------------------------------------------ session 58 (wip/framework-errors)
// Texts of the framework's exception descriptions (Win32\Classes.cpp).
S3RE_TEXT(kWindowsErrorText, 0x7a47b4, "Windows error #%x (%s) occured at %s.");
S3RE_TEXT(kWindowsError, 0x7a4790, "Windows error #%x occurred at %s.");
S3RE_TEXT(kMciError, 0x7a483c, "MCI Error #");
S3RE_TEXT(kOpenParenthesis, 0x69ed40, " (");
S3RE_TEXT(kDirectPlayErrorPrefix, 0x69ed44, "DirectPlay error: ");  // CConnectionDialog::OnIdle 0x47e270
S3RE_TEXT(kSaveMultiPath, 0x699508, "Save\\Multi\\");  // CMapSelectDialog::OpenSelectedMap 0x483760
S3RE_TEXT(kMapFolder, 0x6994d0, "Map\\");
S3RE_TEXT(kBackslash, 0x6994d8, "\\");
S3RE_TEXT(kMapLogFormat, 0x69ef88, "MAP: %s %u");
S3RE_TEXT(kMapFilePattern, 0x69ef80, "\\*.map");  // CMapSelectDialog::FillMapList 0x4821a0
S3RE_TEXT(kSaveFilePattern, 0x69ef78, "\\*.mps");  // CMapSelectDialog::FillMapList 0x4821a0
S3RE_TEXT(kDPlaySync, 0x69f4fc, "DPlay sync");  // CGameLaunchDialog::UpdatePlayerList 0x48fb30
S3RE_TEXT(kInvalidPlayerType, 0x69f4e8, "Invalid Playertype");  // CGameLaunchDialog::UpdatePlayerList 0x48fb30
S3RE_TEXT(kCloseParenthesisAt, 0x7a4848, ") at ");
S3RE_TEXT(kMultimediaError, 0x7a4804, "Multimedia Error #");
S3RE_TEXT(kSpaceAt, 0x79ec70, " at ");
// The VERIFY expressions and files of the synchronization objects and
// windows (win32_synchronize.cpp).
S3RE_TEXT(kSynchronizeIpp, 0x698fa0, "Win32\\synchronize.ipp");
S3RE_TEXT(kSynchronizeFile, 0x7a4054, "E:\\Siedler3\\Win32\\Synchronize.cpp");
S3RE_TEXT(kSynchronizeIppFile, 0x7a4240, "E:\\Siedler3\\Win32\\synchronize.ipp");
S3RE_TEXT(kLpHandles, 0x69bfe0, "lpHandles");  // the waitable bag's handle array
S3RE_TEXT(kWaitForXYZ, 0x69bfc4, "CWin32Waitable::WaitForXYZ");  // the bag waits' CTimeout
S3RE_TEXT(kMsgWaitForMessageDetected, 0x7a4294, "MsgWaitFor: Message detected");
S3RE_TEXT(kRegistryFile, 0x7a4c3c, "E:\\Siedler3\\Win32\\Registry.cpp");
S3RE_TEXT(kRegistryName, 0x7a4c5c, "name");  // GetSubKey's buffer
S3RE_TEXT(kRegistryLpName, 0x7a4c64, "lpName");  // GetValueInfo's buffer
S3RE_TEXT(kRegistryLpData, 0x7a4c6c, "lpData");  // QueryString's buffer
S3RE_TEXT(kClassesFile, 0x7a42ec, "E:\\Siedler3\\Win32\\Classes.cpp");
S3RE_TEXT(kVerifySetEvent, 0x698f8c, "SetEvent (hHandle)");
S3RE_TEXT(kVerifyResetEvent, 0x72ff74, "ResetEvent (hHandle)");
S3RE_TEXT(kVerifyPulseEvent, 0x69b9f4, "PulseEvent (hHandle)");
S3RE_TEXT(kVerifyReleaseSemaphore, 0x699044, "ReleaseSemaphore (hHandle, cReleaseCount, NULL)");
S3RE_TEXT(kVerifyEvent, 0x7a409c, "hEvent != NULL");
S3RE_TEXT(kVerifySemaphore, 0x7a40d0, "hSemaphore != NULL");
S3RE_TEXT(kVerifyMutex, 0x7a4104, "hMutex != NULL");
S3RE_TEXT(kVerifyResult, 0x7a4440, "result != FALSE");
S3RE_TEXT(kVerifyRes, 0x7a423c, "res");
S3RE_TEXT(kVerifyDestroyWindow, 0x7a4580, "DestroyWindow (hWnd)");
S3RE_TEXT(kVerifySuccess, 0x7a4540, "Success");
S3RE_TEXT(kWaitForTimeout, 0x7a4034, "Win32::CWin32Waitable::WaitFor");
// ---- wip/settings-load (session 58): GameSettings::LoadSaveGame and SetupLocalPlayer
S3RE_TEXT(kLpMapFile, 0x699514, "lpMapFile");  // LoadSaveGame's out-of-memory check
S3RE_TEXT(kGameParamsFile, 0x699498, "E:\\Siedler3\\Dirk\\GameParams.cpp");
S3RE_TEXT(kCfgCounter, 0x6995ac, "CFG: Counter %i");  // LoadSaveGame, chunk 0x1a's tick
S3RE_TEXT(kNetMapping, 0x699594, "NET: Mapping %i to %i");  // LoadSaveGame
S3RE_TEXT(kSearchingForNetId, 0x6995ec, "CFG: Searching for NetId %i");  // SetupLocalPlayer
S3RE_TEXT(kReadingName, 0x69f95c, "NET: Reading name %i %s");  // AttachNetPlayer
S3RE_TEXT(kOpenParenthesisOnly, 0x69a8b0, "(");  // CGameData::InitPlayerInfo, a type-3 player's name
S3RE_TEXT(kCloseParenthesis, 0x69ed3c, ")");

// ------------------------------------------------------------ wip/ui-gdi batch
// Dirk\DGlobals.cpp and Dirk\dialog.cpp (GameConfig::PathIndexForFileKind,
// CControl::ShowTooltip).
S3RE_TEXT(kDGlobalsFile, 0x6975e0, "E:\\Siedler3\\Dirk\\DGlobals.cpp");
S3RE_TEXT(kUnknownFunction, 0x697688, "Unknown function");
S3RE_TEXT(kDialogFile, 0x6976e8, "E:\\Siedler3\\Dirk\\dialog.cpp");
S3RE_TEXT(kTooltipExpression, 0x697cd0, "lpTooltip");
S3RE_TEXT(kDDGetDC, 0x697704, "CSurface::DDGetDC");
S3RE_TEXT(kDDReleaseDC, 0x697718, "CSurface::DDReleaseDC");

// ------------------------------------------------------------ wip/menus-r5 batch
// Dirk\dialog.cpp controls (CUpDown).
S3RE_TEXT(kIntFormat, 0x696c40, "%i");  // CUpDown::UpdateText
S3RE_TEXT(kInvalidSender, 0x6987dc, "Invalid sender");  // CUpDown::OnButtonClicked assert
// Win32\Classes.cpp and synchronize.ipp asserts (win32_app_members.cpp).
S3RE_TEXT(kNearlyPureVirtual, 0x7a4264, "A nearly pure virtual function");
S3RE_TEXT(kApplicationsAreRun, 0x7a44a0,
          "Applications are created by running them. This one is running. So what?");
// "hThread != NULL" (CThread::Start's VERIFY)
S3RE_TEXT(kThreadNotNull, 0x7a430c, "hThread != NULL");

// ------------------------------------------------------------ wip/images-r4 batch
// libpng 1.0.2's messages (src/s3re/thirdparty/).
S3RE_TEXT(kPngErrorFormat, 0x733d04, "libpng error: %s\n");
S3RE_TEXT(kPngWarningFormat, 0x733d18, "libpng warning: %s\n");
S3RE_TEXT(kPngOutOfMemory, 0x733d2c, "Out of Memory");
S3RE_TEXT(kPngNullReadFn, 0x733c24, "Call to NULL read function");
S3RE_TEXT(kPngBothRwFn1, 0x733c74, "It's an error to set both read_data_fn and write_data_fn in the ");
S3RE_TEXT(kPngBothRwFn2, 0x733c40, "same structure.  Resetting write_data_fn to NULL.");
S3RE_TEXT(kPngReadError, 0x733cb8, "Read Error");
S3RE_TEXT(kPngCrcError, 0x733dc8, "CRC error");
S3RE_TEXT(kPngWidthTooLarge, 0x733bf0, "Width too large for libpng to process image data.");
S3RE_TEXT(kZlibVersion, 0x733754, "1.1.3");  // ZLIB_VERSION, inflateInit2_ checks its first character
S3RE_TEXT(kPngRowbytesOverflow, 0x734868, "Width too large to process image data; rowbytes will overflow.");  // // "Width too large for libpng to process image data."
// png-r6 batch: zlib 1.1.3's inflate messages (thirdparty/zlib_inflate.cpp).
S3RE_TEXT(kZlibUnknownMethod, 0x733d90, "unknown compression method");
S3RE_TEXT(kZlibInvalidWindowSize, 0x733d7c, "invalid window size");
S3RE_TEXT(kZlibIncorrectHeader, 0x733d64, "incorrect header check");
S3RE_TEXT(kZlibIncorrectCheck, 0x733d4c, "incorrect data check");
S3RE_TEXT(kZlibNeedDictionary, 0x733d3c, "need dictionary");
S3RE_TEXT(kZlibInvalidBlockType, 0x7347bc, "invalid block type");
S3RE_TEXT(kZlibInvalidStoredLengths, 0x73479c, "invalid stored block lengths");
S3RE_TEXT(kZlibTooManySymbols, 0x734778, "too many length or distance symbols");
S3RE_TEXT(kZlibInvalidRepeat, 0x73475c, "invalid bit length repeat");
S3RE_TEXT(kZlibInvalidLiteralCode, 0x7348c0, "invalid literal/length code");
S3RE_TEXT(kZlibInvalidDistanceCode, 0x7348a8, "invalid distance code");
S3RE_TEXT(kZlibOversubscribedBits, 0x735a0c, "oversubscribed dynamic bit lengths tree");
S3RE_TEXT(kZlibIncompleteBits, 0x7359e8, "incomplete dynamic bit lengths tree");
S3RE_TEXT(kZlibOversubscribedLiterals, 0x735a54, "oversubscribed literal/length tree");
S3RE_TEXT(kZlibIncompleteLiterals, 0x735a34, "incomplete literal/length tree");
S3RE_TEXT(kZlibOversubscribedDistances, 0x735ab8, "oversubscribed distance tree");
S3RE_TEXT(kZlibIncompleteDistances, 0x735a9c, "incomplete distance tree");
S3RE_TEXT(kZlibEmptyDistances, 0x735a78, "empty distance tree with lengths");
// png-r6 batch: libpng 1.0.2's row reading messages (thirdparty/png_rutil_rows.cpp).
S3RE_TEXT(kPngBadFilterType, 0x734714, "Bad adaptive filter type");
S3RE_TEXT(kPngNotEnoughImageData, 0x733830, "Not enough image data");
S3RE_TEXT(kPngDecompressionError, 0x734748, "Decompression Error");
S3RE_TEXT(kPngExtraCompressedData, 0x733804, "Extra compressed data");
S3RE_TEXT(kPngExtraCompressionData, 0x734730, "Extra compression data");
// png-r6 batch: libpng 1.0.2 chunk handler messages (thirdparty/png_rutil_chunks.cpp).
S3RE_TEXT(kPngOutOfPlaceIhdr, 0x733ed8, "Out of place IHDR");
S3RE_TEXT(kPngInvalidIhdrChunk, 0x733ec4, "Invalid IHDR chunk");
S3RE_TEXT(kPngInvalidImageSize, 0x733ea8, "Invalid image size in IHDR");
S3RE_TEXT(kPngInvalidBitDepth, 0x733e8c, "Invalid bit depth in IHDR");
S3RE_TEXT(kPngInvalidColorType, 0x733e70, "Invalid color type in IHDR");
S3RE_TEXT(kPngInvalidColorDepth, 0x733e3c, "Invalid color type/bit depth combination in IHDR");
S3RE_TEXT(kPngUnknownInterlace, 0x733e18, "Unknown interlace method in IHDR");
S3RE_TEXT(kPngUnknownCompression, 0x733df4, "Unknown compression method in IHDR");
S3RE_TEXT(kPngUnknownFilter, 0x733dd4, "Unknown filter method in IHDR");
S3RE_TEXT(kPngNoImageInFile, 0x733f94, "No image in file");
S3RE_TEXT(kPngIncorrectIendLength, 0x733f78, "Incorrect IEND chunk length");
S3RE_TEXT(kPngSbitMissingIhdr, 0x7340d4, "Missing IHDR before sBIT");
S3RE_TEXT(kPngSbitAfterIdat, 0x7340bc, "Invalid sBIT after IDAT");
S3RE_TEXT(kPngSbitOutOfPlace, 0x7340a4, "Out of place sBIT chunk");
S3RE_TEXT(kPngSbitDuplicate, 0x73408c, "Duplicate sBIT chunk");
S3RE_TEXT(kPngSbitLength, 0x734070, "Incorrect sBIT chunk length");
S3RE_TEXT(kPngTrnsMissingIhdr, 0x73437c, "Missing IHDR before tRNS");
S3RE_TEXT(kPngTrnsMissingPlte, 0x734360, "Missing PLTE before tRNS");
S3RE_TEXT(kPngTrnsAfterIdat, 0x734348, "Invalid tRNS after IDAT");
S3RE_TEXT(kPngTrnsDuplicate, 0x734330, "Duplicate tRNS chunk");
S3RE_TEXT(kPngTrnsLength, 0x734314, "Incorrect tRNS chunk length");
S3RE_TEXT(kPngTrnsZeroLength, 0x7342fc, "Zero length tRNS chunk");
S3RE_TEXT(kPngTrnsWithAlpha, 0x7342d0, "tRNS chunk not allowed with alpha channel");
S3RE_TEXT(kPngBkgdMissingIhdr, 0x734400, "Missing IHDR before bKGD");
S3RE_TEXT(kPngBkgdAfterIdat, 0x7343e8, "Invalid bKGD after IDAT");
S3RE_TEXT(kPngBkgdMissingPlte, 0x7343cc, "Missing PLTE before bKGD");
S3RE_TEXT(kPngBkgdDuplicate, 0x7343b4, "Duplicate bKGD chunk");
S3RE_TEXT(kPngBkgdLength, 0x734398, "Incorrect bKGD chunk length");
S3RE_TEXT(kPngHistMissingIhdr, 0x734484, "Missing IHDR before hIST");
S3RE_TEXT(kPngHistLength, 0x734468, "Incorrect hIST chunk length");
S3RE_TEXT(kPngHistAfterIdat, 0x734450, "Invalid hIST after IDAT");
S3RE_TEXT(kPngHistMissingPlte, 0x734434, "Missing PLTE before hIST");
S3RE_TEXT(kPngHistDuplicate, 0x73441c, "Duplicate hIST chunk");
S3RE_TEXT(kPngPhysMissingIhdr, 0x7344ec, "Missing IHDR before pHYS");
S3RE_TEXT(kPngPhysLength, 0x7344d0, "Incorrect pHYs chunk length");
S3RE_TEXT(kPngPhysAfterIdat, 0x7344b8, "Invalid pHYS after IDAT");
S3RE_TEXT(kPngPhysDuplicate, 0x7344a0, "Duplicate pHYS chunk");
S3RE_TEXT(kPngOffsMissingIhdr, 0x734554, "Missing IHDR before oFFs");
S3RE_TEXT(kPngOffsLength, 0x734538, "Incorrect oFFs chunk length");
S3RE_TEXT(kPngOffsAfterIdat, 0x734520, "Invalid oFFs after IDAT");
S3RE_TEXT(kPngOffsDuplicate, 0x734508, "Duplicate oFFs chunk");
S3RE_TEXT(kPngTimeOutOfPlace, 0x73465c, "Out of place tIME chunk");
S3RE_TEXT(kPngTimeLength, 0x734640, "Incorrect tIME chunk length");
S3RE_TEXT(kPngTimeDuplicate, 0x734628, "Duplicate tIME chunk");
S3RE_TEXT(kPngTextMissingIhdr, 0x734674, "Missing IHDR before tEXt");
S3RE_TEXT(kPngInvalidChunkType, 0x734700, "invalid chunk type");
S3RE_TEXT(kPngUnknownCriticalChunk, 0x7346e8, "unknown critical chunk");
S3RE_TEXT(kPngPlteMissingIhdr, 0x733f5c, "Missing IHDR before PLTE");
S3RE_TEXT(kPngPlteAfterIdat, 0x733f44, "Invalid PLTE after IDAT");
S3RE_TEXT(kPngPlteDuplicate, 0x733f2c, "Duplicate PLTE chunk");
S3RE_TEXT(kPngInvalidPalette, 0x733f14, "Invalid palette chunk");
S3RE_TEXT(kPngTruncatingTrns, 0x733eec, "Truncating incorrect tRNS chunk length");
S3RE_TEXT(kPngGamaMissingIhdr, 0x734054, "Missing IHDR before gAMA");
S3RE_TEXT(kPngGamaLength, 0x734038, "Incorrect gAMA chunk length");
S3RE_TEXT(kPngGamaAfterIdat, 0x734020, "Invalid gAMA after IDAT");
S3RE_TEXT(kPngGamaOutOfPlace, 0x734008, "Out of place gAMA chunk");
S3RE_TEXT(kPngGamaDuplicate, 0x733ff0, "Duplicate gAMA chunk");
S3RE_TEXT(kPngGamaWithSrgb, 0x733fb8, "Ignoring incorrect gAMA value when sRGB is also present");
S3RE_TEXT(kPngGamaPrint, 0x733fa8, "igamma = %lu\n");
// libs-r7 batch: libpng 1.0.2's cHRM, sRGB, zTXt and pCAL handlers (thirdparty/png_rutil_chunks.cpp).
S3RE_TEXT(kPngChrmAfterIdat, 0x7341fc, "Invalid cHRM after IDAT");
S3RE_TEXT(kPngChrmMissingPlte, 0x7341e0, "Missing PLTE before cHRM");
S3RE_TEXT(kPngChrmDuplicate, 0x7341c8, "Duplicate cHRM chunk");
S3RE_TEXT(kPngChrmLength, 0x734214, "Incorrect cHRM chunk length");
S3RE_TEXT(kPngChrmWhite, 0x7340f0, "Invalid cHRM white point");
S3RE_TEXT(kPngChrmRed, 0x73410c, "Invalid cHRM red point");
S3RE_TEXT(kPngChrmGreen, 0x734124, "Invalid cHRM green point");
S3RE_TEXT(kPngChrmBlue, 0x734140, "Invalid cHRM blue point");
S3RE_TEXT(kPngChrmWithSrgb, 0x734190, "Ignoring incorrect cHRM value when sRGB is also present");
S3RE_TEXT(kPngChrmPrintWhiteRed, 0x734174, "wx=%f, wy=%f, rx=%f, ry=%f\n");
S3RE_TEXT(kPngChrmPrintGreenBlue, 0x734158, "gx=%f, gy=%f, bx=%f, by=%f\n");
S3RE_TEXT(kPngSrgbMissingIhdr, 0x7342b4, "Missing IHDR before sRGB");
S3RE_TEXT(kPngSrgbAfterIdat, 0x734280, "Invalid sRGB after IDAT");
S3RE_TEXT(kPngSrgbOutOfPlace, 0x734268, "Out of place sRGB chunk");
S3RE_TEXT(kPngSrgbDuplicate, 0x734250, "Duplicate sRGB chunk");
S3RE_TEXT(kPngSrgbLength, 0x734298, "Incorrect sRGB chunk length");
S3RE_TEXT(kPngSrgbUnknownIntent, 0x73423c, "Unknown sRGB intent");
S3RE_TEXT(kPngSrgbPrintGamma, 0x734230, "gamma=%f\n");
S3RE_TEXT(kPngZtxtMissingIhdr, 0x7346cc, "Missing IHDR before zTXt");
S3RE_TEXT(kPngZtxtZeroLength, 0x7346b4, "Zero length zTXt chunk");
S3RE_TEXT(kPngZtxtError, 0x733dac, "Error decoding zTXt chunk");  // also copied into the text
S3RE_TEXT(kPngZtxtUnknownType, 0x734690, "Unknown zTXt compression type %d");
S3RE_TEXT(kPngPcalMissingIhdr, 0x73460c, "Missing IHDR before pCAL");
S3RE_TEXT(kPngPcalAfterIdat, 0x7345f4, "Invalid pCAL after IDAT");
S3RE_TEXT(kPngPcalDuplicate, 0x7345dc, "Duplicate pCAL chunk");
S3RE_TEXT(kPngPcalInvalid, 0x7345c8, "Invalid pCAL data");
S3RE_TEXT(kPngPcalUnknownType, 0x734570, "Unrecognized equation type for pCAL chunk");
S3RE_TEXT(kPngPcalBadParams, 0x73459c, "Invalid pCAL parameters for equation type");
// libs-r7 batch: png_read_info / png_read_row / png_read_end (thirdparty/png_read.cpp).
S3RE_TEXT(kPngNotAPngFile, 0x7337f4, "Not a PNG file");
S3RE_TEXT(kPngAsciiCorrupted, 0x7337cc, "PNG file corrupted by ASCII conversion");
S3RE_TEXT(kPngIdatMissingIhdr, 0x7337b0, "Missing IHDR before IDAT");
S3RE_TEXT(kPngIdatMissingPlte, 0x733794, "Missing PLTE before IDAT");
S3RE_TEXT(kPngTooManyIdats, 0x73386c, "Too many IDAT's found");
S3RE_TEXT(kPngInvalidRowRead, 0x733848, "Invalid attempt to read row data");
S3RE_TEXT(kPngRowDecompressionError, 0x73381c, "Decompression error");  // png_read_row's
S3RE_TEXT(kPngNullRowBuffer, 0x733bc8, "NULL row buffer for row %ld, pass %d");
S3RE_TEXT(kPngDitherRowbytesZero, 0x733ba4, "png_do_dither returned rowbytes=0");
// ------------------------------------------------------------ wip/logic-r4 batch
// Volker\LogicInit.cpp: the CD music (CLogicThread::PlayNextMusicTrack) and FinishGame.
S3RE_TEXT(kPlayOriginalTrack, 0x730bd0, "xxx CDAUDIOPLAY about to play ORG track #%u");
S3RE_TEXT(kPlayAmazonTrack, 0x730bfc, "xxx CDAUDIOPLAY about to play AMZ track #%u");
S3RE_TEXT(kPlayGold1Track, 0x730c28, "xxx CDAUDIOPLAY about to play Gold CD1 track #%u");
S3RE_TEXT(kPlayGold2Track, 0x730c5c, "xxx CDAUDIOPLAY about to play Gold CD2 track #%u");
S3RE_TEXT(kFinishGameCalled, 0x730aa4, "*** FinishGame() called ***");
S3RE_TEXT(kFinishGameCancelled, 0x730a78, "*** FinishGame cancelled (already called)");
// Volker\LogicInit.cpp: CLogicThread::Step (wip/logic-r8).
S3RE_TEXT(kGameEndsInMinutes, 0x730a60, "Spiel endet in %u min");
S3RE_TEXT(kRevealMapTimeout, 0x730a30, "xxx GE: TimeOut: darkenmap again! at GIC: %u");
// Dirk\Draw.cpp: CDrawer::SetDisplayMode.
S3RE_TEXT(kOldDisplayMode, 0x698f6c, "GFX: Old display mode: %ux%ux%u");
S3RE_TEXT(kSkippingSetDisplayMode, 0x698f4c, "GFX: Skipping SetDisplayMode");
// Volker\landscape.cpp: CLandscapeSurface's constructor (its tables' out-of-memory checks).
S3RE_TEXT(kPatternPointer, 0x731244, "patternpointer");  // +0x94
S3RE_TEXT(kPatternData, 0x731238, "patterndata");  // +0x9c
S3RE_TEXT(kPalette, 0x731230, "palette");  // +0xa0
S3RE_TEXT(kPalettenArray, 0x731220, "palettenarray");  // +0xa4
S3RE_TEXT(kLandscapeFile, 0x731254, "E:\\Siedler3\\Volker\\landscape.cpp");
// CGameData::CGameData (game_data_ctor.cpp).
S3RE_TEXT(kInitialisingGlobals, 0x6a5c20, "Initialising globals");
// The thread destructors (win32_thread_destructors.cpp).
S3RE_TEXT(kThreadDestroyedRunning, 0x7a42c4, "Thread destruction before it's finished");
S3RE_TEXT(kGameThreadCoInitOpen, 0x79df58, "CGameThread::~CGameThread:: iCoInitOpen != 0");

// ------------------------------------------------------------ wip/draw-r5 batch
// Volker\DrawBuilding.cpp (CDrawer::QueueBuilding's assert).
S3RE_TEXT(kDrawBuildingFile, 0x69ff80, "E:\\Siedler3\\Volker\\DrawBuilding.cpp");
S3RE_TEXT(kBuildingPhaseUndefined, 0x69ff60, "Geb\344udebauphase nicht definiert");  // Latin-1
S3RE_TEXT(kBuildingPhaseUndefinedLog, 0x69ffa4, "! Geb\344udebauphase nicht definiert: %u");
// ------------------------------------------------------------ wip/text-r6 batch
// Dirk\Text.cpp: the VERIFY expressions of CTextSurface::DrawText and Lock.
S3RE_TEXT(kTextFile, 0x69fdbc, "E:\\Siedler3\\Dirk\\Text.cpp");
S3RE_TEXT(kGdiFlush, 0x69ff54, "GdiFlush ()");
S3RE_TEXT(kDcNotNull, 0x69fdb0, "hDC != NULL");
S3RE_TEXT(kSelectBitmap, 0x69ff2c, "::SelectObject (hDC, hBitmap) != NULL");
S3RE_TEXT(kSetBkModeOpaque, 0x69ff0c, "::SetBkMode (hDC, OPAQUE) != 0");
S3RE_TEXT(kSetBkColorBlack, 0x69fed8, "::SetBkColor (hDC, RGB (0, 0, 0)) != CLR_INVALID");
S3RE_TEXT(kSetTextColorWhite, 0x69fe9c, "::SetTextColor (hDC, RGB (255, 255, 255)) != CLR_INVALID");
S3RE_TEXT(kSelectFont, 0x69fe74, "::SelectObject (hDC, vFonts [iFontId])");
S3RE_TEXT(kDeleteDc, 0x69fe5c, "::DeleteDC (hDC) != 0");
S3RE_TEXT(kDefaultFontNotNull, 0x697778, "hDefaultFont != NULL");
S3RE_TEXT(kBitmapNotNull, 0x69fda0, "hBitmap != NULL");
// CMouseSurface::Clear's CSurface::CheckResult name for Unlock (GetSurfaceDesc's is kDDGetSurfaceDesc).
S3RE_TEXT(kDDUnlock, 0x697e7c, "CSurface::DDUnlock");
S3RE_TEXT(kRequiringCdLog, 0x69f490, "DLG: Requiring CD %i");  // DebugLog format
// The panel fonts' faces (CDrawer::InitPanelFonts 0x4c6f60).
S3RE_TEXT(kTimesNewRoman, 0x69fff0, "Times New Roman");
S3RE_TEXT(kArial, 0x69ffe8, "Arial");
S3RE_TEXT(kSmallFonts, 0x69ffdc, "Small Fonts");
S3RE_TEXT(kMsSansSerif, 0x69742c, "MS Sans Serif");
// The panel number formats (CDrawer::PanelNumber, PanelPercent, PanelHundredths; text_panels.cpp).
S3RE_TEXT(kFormatUnsigned, 0x696ba0, "%u");
S3RE_TEXT(kFormatPercent, 0x6a57b8, "%u%%");
S3RE_TEXT(kFormatTwoDecimals, 0x6a57b0, "%2.2f");
S3RE_TEXT(kFormatOneDecimal, 0x6a57a8, "%2.1f");
// ------------------------------------------------------------ wip/cursor-r7 batch
// CGameDrawThread::OnStart's out-of-memory check (DirectX\Gamebase.cpp line 506).
S3RE_TEXT(kDrawerNotNull, 0x79dfb0, "lpDrawer");
S3RE_TEXT(kGamebaseFile, 0x79df18, "E:\\Siedler3\\DirectX\\Gamebase.cpp");
S3RE_TEXT(kDrawNoData, 0x698e7c, "DRAW: Kein Daten %i %i");  // CDrawThread::Draw, FetchDrawData
// CDrawThread::OnStart (wip/dialog-r12, graphics/draw_thread_start.cpp).
S3RE_TEXT(kDrawInitDone, 0x698e50, "CDrawThread::Initialisierung abgeschlossen");
S3RE_TEXT(kDrawInitErrorText, 0x698e34, "DRAW: Error during Init %s");
S3RE_TEXT(kDrawNoExclusiveMode, 0x698e18, "DRAW: DDERR_NOEXCLUSIVEMODE");
S3RE_TEXT(kDrawInitError, 0x698e00, "DRAW: Error during Init");
// CDrawer::CDrawer's out-of-memory checks (Dirk\Draw.cpp lines 204 / 207).
S3RE_TEXT(kDrawFile, 0x698f1c, "E:\\Siedler3\\Dirk\\Draw.cpp");
S3RE_TEXT(kGraphicsDataNotNull, 0x698f0c, "lpGraphicsData");
S3RE_TEXT(kSoundDataNotNull, 0x698f00, "lpSoundData");
// ------------------------------------------------------------ wip/panel-r7 batch
S3RE_TEXT(kNoName, 0x69ffd0, "no name");  // the side panel's players, CDrawer::DrawPanel
S3RE_TEXT(kFormatPlusUnsigned, 0x69ffd8, "+%u");  // the build menu's extra costs, CDrawer::DrawPanel
S3RE_TEXT(kArrow, 0x69ffcc, "-->");  // the side panel's trade grid, CDrawer::DrawPanel
// ------------------------------------------------------------ wip/settlerdraw-r7 batch
// CDrawer::QueueSettler 0x4c85a0's log lines (DebugLog).
S3RE_TEXT(kStandsOnLog, 0x6a0000, "ist auf %u");
S3RE_TEXT(kSettlerTypeTodoLog, 0x6a000c, "Art der Figur: %u   settlertodocount %u");
S3RE_TEXT(kIllegalAnimationLog, 0x6a0034, "Illegale Animation bei Figur, Anim Nr. %u");
S3RE_TEXT(kSettlerTodoLog, 0x6a0060, "art %u, owner %u, todo %u, todocount %u");
S3RE_TEXT(kSuspiciousTodoCountLog, 0x6a0088, "extrem verd\344chtiger todocount");

// ------------------------------------------------------------ wip/dialog-r8 batch
// Dirk\dialog.cpp (CScreenElement::QueueMessage's assert).
S3RE_TEXT(kNotConnectedToScreen, 0x697730, "Not connected to screen");
// ------------------------------------------------------------ wip/console-r8 batch
S3RE_TEXT(kNetSendSlotInfosRequested, 0x699678, "NET: SendSlotInfos requested");
                                                                 // (GameSettings::RequestSlotInfos 0x437060)
S3RE_TEXT(kSiedler3Evt, 0x6995dc, "siedler3.evt");  // GameSettings::Reset 0x433810, the text +0x18
S3RE_TEXT(kInvalidGameState, 0x695f0c, "Invalid GameState");  // CConsoleThread::vf07's assert
S3RE_TEXT(kConsoleFile, 0x695fc8, "E:\\Siedler3\\Dirk\\Console.cpp");
// CConsoleThread::EnterMenus's out-of-memory checks (Console.cpp lines 0x1c8 / 0x1cc / 0x1d2).
S3RE_TEXT(kLpMenuSharedData, 0x696030, "lpMenuSharedData");
S3RE_TEXT(kLpMenuDrawThread, 0x69601c, "lpMenuDrawThread");
S3RE_TEXT(kLpMenuNetThread, 0x69600c, "lpMenuNetThread");
// CConsoleThread::EnterGame's out-of-memory checks and its last log line.
S3RE_TEXT(kLpNetToQueue, 0x6960d4, "lpNetToQueue");
S3RE_TEXT(kLpNetFromQueue, 0x6960c4, "lpNetFromQueue");
S3RE_TEXT(kGraphicsDataLockName, 0x6960a0, "Dirk::Globals::lpGraphicsDataLock");
S3RE_TEXT(kLpNetThread, 0x696094, "lpNetThread");
S3RE_TEXT(kLpDrawThread, 0x696084, "lpDrawThread");
S3RE_TEXT(kLpLogicThread, 0x696074, "lpLogicThread");
S3RE_TEXT(kConsoleInitDone, 0x696044, "CConsoleThread: Initialisierung abgeschlossen");
// wip/console-r13: Win32::priv::CWininetLoader (framework/win32_wininet_loader.cpp)
S3RE_TEXT(kWininetDll, 0x7a4dfc, "wininet.dll");
S3RE_TEXT(kWininetDllNotFound, 0x7a4de4, "WININET: DLL not found");
S3RE_TEXT(kInternetCloseHandle, 0x7a4dd0, "InternetCloseHandle");
S3RE_TEXT(kInternetSetStatusCallback, 0x7a4d8c, "InternetSetStatusCallback");
S3RE_TEXT(kInternetSetStatusCallbackNotFound, 0x7a4d5c, "WININET: InternetSetStatusCallback not found");
S3RE_TEXT(kInternetOpenA, 0x7a4d4c, "InternetOpenA");
S3RE_TEXT(kInternetOpenANotFound, 0x7a4d28, "WININET: InternetOpenA not found");
S3RE_TEXT(kInternetConnectA, 0x7a4d14, "InternetConnectA");
S3RE_TEXT(kInternetConnectANotFound, 0x7a4cf0, "WININET: InternetConnectA not found");
S3RE_TEXT(kInternetGetLastResponseInfoA, 0x7a4cd0, "InternetGetLastResponseInfoA");
S3RE_TEXT(kInternetGetLastResponseInfoANotFound, 0x7a4ca0, "WININET: InternetGetLastResponeInfoA not found");  // (sic: "...Respone...")
S3RE_TEXT(kFtpGetFileA, 0x7a4c94, "FtpGetFileA");
S3RE_TEXT(kFtpGetFileANotFound, 0x7a4c74, "WININET: FtpGetFileA not found");
// session-r14: Win32::CInternetHandle / CInternetConnection / CFTPSession (framework/win32_internet.cpp)
S3RE_TEXT(kInternetFile, 0x7a4e54, "E:\\Siedler3\\Win32\\Internet.cpp");
S3RE_TEXT(kOldCallbackValid, 0x7a4e74, "oldcallback != INTERNET_INVALID_STATUS_CALLBACK");
S3RE_TEXT(kVerifyNotNull, 0x7a4ed0, "result != NULL");
S3RE_TEXT(kFtpConnectWhere, 0x7a4ee0, "CInternetConnection::FTPConnect");
S3RE_TEXT(kGetFileWhere, 0x7a4f20, "CFTPSession::GetFile");
S3RE_TEXT(kResultExpression, 0x7a4f38, "result");
// wip/console-r13: CMenuSharedData (net/menu_shared_data.cpp) and CNetThreadBase (net/net_thread_base.cpp)
S3RE_TEXT(kConsoleFolderPlaceholder, 0x695cd0, "fjkdsfjdskfsdkjfsd");  // b3-part4, CConsoleThread constructor
S3RE_TEXT(kLpNetFromEvent, 0x69c2b4, "lpNetFromEvent");  // b3-part4, net/menu_shared_construct.cpp
S3RE_TEXT(kLpNetToEvent, 0x69c2c4, "lpNetToEvent");
S3RE_TEXT(kMenuSharedSourceFile, 0x69c2d4, "E:\\Siedler3\\Dirk\\MenuShared.cpp");
S3RE_TEXT(kNetBufferedNew, 0x69c2f4, "NET: Buffered %i New %i");
S3RE_TEXT(kNetErrorBufferedSelected, 0x69c30c, "NET: Error buffered %i selected %i");
S3RE_TEXT(kNetThreadInitDone, 0x69c3f0, "CNetThread: Initialisierung abgeschlossen");
// wip/net-r14: Dirk/Net.cpp, Dirk/MenuNetThread.cpp, Dirk/nethelp.cpp (net/net_small.cpp, ...).
S3RE_TEXT(kNetSendKillPlayer, 0x69d648, "NET: Sende KillPlayer reason %i to %i");
S3RE_TEXT(kNetOnNetCurrentStep, 0x69cdd0, "NET: OnNetCurrentStep: %u %u");
S3RE_TEXT(kNetCurrentStepRefused, 0x69cda4, "NET: CurrentStep due to TTP not accepted");
S3RE_TEXT(kLpMsg, 0x69f954, "lpMsg");  // CEventFile::ReadEvent's out-of-memory throw
S3RE_TEXT(kNetHelpSourceFile, 0x69f8c4, "E:\\Siedler3\\Dirk\\nethelp.cpp");
S3RE_TEXT(kNetMaxExecuteToReceived, 0x69ce0c, "NET: MaxExecuteToReceived: %u, %u");
S3RE_TEXT(kNetOnNetNewHost, 0x69cdf0, "NET: OnNetNewHost: %u %i");
S3RE_TEXT(kNetSessionDescFlags, 0x69d630, "NET: dpsd->dwFlags: %u");
S3RE_TEXT(kNetSetPlayerDataNoNetId, 0x69d52c, "NET: SetPlayerData: no netid known for player %x");
S3RE_TEXT(kNetCreateRemotePlayer, 0x69d560, "NET: CreateRemotePlayer mit Id %x");
S3RE_TEXT(kLpPlayer, 0x69d350, "lpPlayer");
S3RE_TEXT(kNetSyncEntry, 0x69d790, "NET: Sync entry %x %u");
S3RE_TEXT(kMenuNetThreadFile, 0x69b98c, "E:\\Siedler3\\Dirk\\MenuNetThread.cpp");
S3RE_TEXT(kMenuNetThreadInitDone, 0x69b9b0, "Menus::CNetThread: Initialisierung abgeschlossen");
S3RE_TEXT(kInvalidNetstate, 0x69ba0c, "Invalid Netstate");  // Menus::CNetThread::Step
S3RE_TEXT(kWasSollDas, 0x69b9e4, "was soll das?");  // Menus::CNetThread::Step
S3RE_TEXT(kBlah, 0x69e7cc, "Blah");  // CMainMenu::CMainMenu, the option button's first text
S3RE_TEXT(kVersionFormat, 0x69e7bc, "Version %i.%2i");  // CMainMenu::CMainMenu
S3RE_TEXT(kNetTransferAt, 0x69ca30, "NET: Transfer at %u");
S3RE_TEXT(kNetInvalidLogicMessage, 0x69ca44, "Ung\374ltige Logiknachricht");
S3RE_TEXT(kNetCppFile, 0x69c6c4, "E:\\Siedler3\\Dirk\\Net.cpp");
S3RE_TEXT(kNetInvalidNetMessage, 0x69ca60, "Invalid NetMessage %i");
S3RE_TEXT(kNetReceivedPacket, 0x69ca78, "NET: Received netpacket at Step: %i From: %i Size: %i");
S3RE_TEXT(kNetFillPingInfo, 0x69cb4c, "NET: FillPingInfo Time: %i LastReceive: %i Diff: %i");

// wip/events-r8 batch: CLogicThread::ProcessEvents (logic/events/).
// --- events-r8 frame ---
S3RE_TEXT(kSendingGodlyEvent, 0x72ff8c, "xxx Sending NetMessage GodlyEvent #%u");
S3RE_WIDE_TEXT(kChatPromptSuffix, 0x7300f4, u": ");  // after the player name in the chat input
S3RE_TEXT(kCampaignAmazonsVsOthers, 0x7300c4, "Activating campaign Amazon vs Others %u (%u)");
S3RE_TEXT(kCampaignAmazonsVsOthersLog, 0x73008c, "xxx Campaign manually enabled: Amazon vs Others %u (%u)");
S3RE_TEXT(kCampaignOthersVsAmazons, 0x73005c, "Activating campaign Others vs Amazons %u (%u)");
S3RE_TEXT(kCampaignOthersVsAmazonsLog, 0x730020, "xxx Campaign manually enabled: Others vs Amazons %u (%u)");
// (end of the part)
//
// --- events-r8 part A (build menu, settler menus) ---
// (end of the part)
//
// --- events-r8 part B (statistics) ---
S3RE_TEXT(kGoodsPriorityLog, 0x730008, "xxx prio 1: %u - %u %u");  // DebugLog of the area menu's page 4
// (end of the part)
//
// --- events-r8 part C (building info) ---
S3RE_TEXT(kStorehousePriorityLog, 0x72ffb4, "xxx prio 2: %u - %u %u");  // DebugLog, a storehouse good
// (end of the part)
//
// --- events-r8 part D (message menus, players, soldiers) ---
S3RE_TEXT(kEmptySaveSlot, 0x72fff4, "-------------");  // the caption of a save slot without a valid save
S3RE_TEXT(kSaveSlotSeparator, 0x730004, "  ");  // between the two texts of a save slot's second caption line
S3RE_TEXT(kSpellChosenLog, 0x72ffcc, "xxx GE to exec: #%u (LogicHandleInput)");  // a spell ("godly event") was chosen
// (end of the part)
//
// --- events-r8 end ---
//
// --- small-r9 (thirdparty/exception_handler.cpp): GetExceptionDescription's texts ---
S3RE_TEXT(kExceptionControlC, 0x7a55f8, "a Control-C");
S3RE_TEXT(kExceptionControlBreak, 0x7a55e8, "a Control-Break");
S3RE_TEXT(kExceptionMisalignment, 0x7a55d0, "a Datatype Misalignment");
S3RE_TEXT(kExceptionBreakpoint, 0x7a55c0, "a Breakpoint");
S3RE_TEXT(kExceptionAccessViolation, 0x7a55ac, "an Access Violation");
S3RE_TEXT(kExceptionInPageError, 0x7a5598, "an In Page Error");
S3RE_TEXT(kExceptionNoMemory, 0x7a558c, "a No Memory");
S3RE_TEXT(kExceptionIllegalInstruction, 0x7a5574, "an Illegal Instruction");
S3RE_TEXT(kExceptionNoncontinuable, 0x7a5558, "a Noncontinuable Exception");
S3RE_TEXT(kExceptionInvalidDisposition, 0x7a5540, "an Invalid Disposition");
S3RE_TEXT(kExceptionArrayBounds, 0x7a5528, "a Array Bounds Exceeded");
S3RE_TEXT(kExceptionFloatDenormal, 0x7a550c, "a Float Denormal Operand");
S3RE_TEXT(kExceptionFloatDivideByZero, 0x7a54f4, "a Float Divide by Zero");
S3RE_TEXT(kExceptionFloatInexact, 0x7a54dc, "a Float Inexact Result");
S3RE_TEXT(kExceptionFloatInvalid, 0x7a54c0, "a Float Invalid Operation");
S3RE_TEXT(kExceptionFloatOverflow, 0x7a54ac, "a Float Overflow");
S3RE_TEXT(kExceptionFloatStackCheck, 0x7a5498, "a Float Stack Check");
S3RE_TEXT(kExceptionFloatUnderflow, 0x7a5484, "a Float Underflow");
S3RE_TEXT(kExceptionIntegerDivideByZero, 0x7a5468, "an Integer Divide by Zero");
S3RE_TEXT(kExceptionIntegerOverflow, 0x7a5454, "an Integer Overflow");
S3RE_TEXT(kExceptionPrivileged, 0x7a5438, "a Privileged Instruction");
S3RE_TEXT(kExceptionStackOverflow, 0x7a5424, "a Stack Overflow");
S3RE_TEXT(kExceptionDllInitFailed, 0x7a5408, "a DLL Initialization Failed");
S3RE_TEXT(kExceptionCpp, 0x7a53ec, "a Microsoft C++ Exception");
S3RE_TEXT(kExceptionUnknown, 0x7a53d4, "Unknown exception type");
// (end of the part)
// --- dialog-r9 (Dirk\dialog.cpp) ---
S3RE_TEXT(kLpHeading, 0x698c6c, "lpHeading");  // CListView::CColumn::CColumn's out-of-memory check
S3RE_TEXT(kLpGroup, 0x698c78, "lpGroup");  // CListView::CLine::CLine's out-of-memory check
// --- dialog-r9 end ---
// --- console-r9 ---
S3RE_TEXT(kGameParamGameSetup, 0x6994b8, "GAMEPARAM: GameSetup");  // GameSettings::NewGame
S3RE_TEXT(kDDSetCooperativeLevel, 0x695f70, "CDirectDraw::DDSetCooperativeLevel");  // ReleaseDirectDraw
S3RE_TEXT(kDDSetDisplayMode, 0x695f50, "CDirectDraw::DDSetDisplayMode");  // CConsoleThread::SetDisplayMode
S3RE_TEXT(kUnexpectedDeviceData, 0x69ab58, "Unexpected device data");  // CSiedlerMainWindow::OnMouseData
S3RE_TEXT(kMainWindowFile, 0x69aac4, "E:\\Siedler3\\Dirk\\mainwindow.cpp");
S3RE_TEXT(kWindowClassName, 0x69aa9c, "Siedler3 Window Class");
// (end of the part)
// ------------------------------------------------------------ wip/drawer-r9 batch
// The DirectInput wrappers (framework/directx_input.cpp).
S3RE_TEXT(kDirectInputError, 0x79ec34, "DirectInput Error ");
S3RE_TEXT(kDirectPlayError, 0x7a08dc, "DirectPlay Error ");
S3RE_TEXT(kDirectDrawError, 0x7a0004, "DirectDraw Error ");
// ddraw-r13: the "where" names of the CDirectPlay wrappers (framework/directx_play.cpp)
S3RE_TEXT(kDPConnect, 0x7a08f0, "CDirectPlay::DPConnect");
S3RE_TEXT(kDPLConnect, 0x7a0908, "CDirectPlay::DPLConnect");
S3RE_TEXT(kDPEnumConnections, 0x7a0920, "CDirectPlay::DPEnumConnections");
S3RE_TEXT(kDPInitializeConnection, 0x7a0940, "CDirectPlay::DPInitializeConnection");
S3RE_TEXT(kDPGetSessionDesc, 0x7a0964, "CDirectPlay::DPGetSessionDesc");
S3RE_TEXT(kDPSetSessionDesc, 0x7a0984, "CDirectPlay::DPSetSessionDesc");
S3RE_TEXT(kDPDestroyPlayer, 0x7a09a4, "CDirectPlay::DPDestroyPlayer");
S3RE_TEXT(kDPDestroyPlayerLog, 0x7a09c4, "DPLAY: DestroyPlayer %x");
S3RE_TEXT(kDPSetPlayerData, 0x7a09dc, "CDirectPlay::DPSetPlayerData");
S3RE_TEXT(kDPGetPlayerData, 0x7a09fc, "CDirectPlay::DPGetPlayerData");
S3RE_TEXT(kDPGetCaps, 0x7a0a1c, "CDirectPlay::DPGetCaps");
S3RE_TEXT(kDPLCreateCompoundAddress, 0x7a0a34, "CDirectPlay::DPLCreateCompoundAddress");
S3RE_TEXT(kDPLGetConnectionSettings, 0x7a0a5c, "CDirectPlay::DPLGetConnectionSettings");
S3RE_TEXT(kDPLSetConnectionSettings, 0x7a0a84, "CDirectPlay::DPLSetConnectionSettings");
S3RE_TEXT(kDPLConnect1, 0x7a0ac8, "CDirectPlay::DPLConnect.1");
S3RE_TEXT(kDPLConnect2, 0x7a0aac, "CDirectPlay::DPLConnect.2");
// session-r14: CLocalPlayer / CRemotePlayer (framework/directx_play_players.cpp)
S3RE_TEXT(kDPSend, 0x7a0ae4, "CDirectPlay::DPSend");
S3RE_TEXT(kLpMessageEvent, 0x7a0af8, "lpMessageEvent");
S3RE_TEXT(kDplayFile, 0x7a0b08, "E:\\Siedler3\\DirectX\\Dplay.cpp");
S3RE_TEXT(kDPCreatePlayer, 0x7a0b28, "CDirectPlay::DPCreatePlayer");
S3RE_TEXT(kDPReceive, 0x7a0b44, "CDirectPlay::DPReceive");
S3RE_TEXT(kDPGetMessageCount, 0x7a0b5c, "CDirectPlay::DPGetMessageCount");
S3RE_TEXT(kDIOccuredAt, 0x79ec48, " occured at ");
S3RE_TEXT(kDIUnknownErrorCode, 0x79ec58, "Unknown Error Code #");
S3RE_TEXT(kDISpecialReturnCode, 0x79ec78, "Special return code from DirectInput: ");
S3RE_TEXT(kDInputDll, 0x79ed90, "dinput.dll");
S3RE_TEXT(kDirectInputCreateA, 0x79ed5c, "DirectInputCreateA");
S3RE_TEXT(kDICreate1, 0x79ed70, "CDirectInputDevice::Create.1");
S3RE_TEXT(kDICreate2, 0x79ed3c, "CDirectInputDevice::Create.2");
S3RE_TEXT(kDICreate3, 0x79ed1c, "CDirectInputDevice::Create.3");
S3RE_TEXT(kDICreate4, 0x79ecfc, "CDirectInputDevice::Create.4");
S3RE_TEXT(kDIAcquire, 0x79ed9c, "CDirectInputDevice::DIAcquire");
S3RE_TEXT(kDIUnacquire, 0x79edbc, "CDirectInputDevice::DIUnacquire");
S3RE_TEXT(kDIGetDeviceData, 0x79eddc, "CDirectInputDevice::DIGetDeviceData");
S3RE_TEXT(kDISetCooperativeLevel, 0x79ee00, "CDirectInputDevice::DISetCooperativeLevel");
S3RE_TEXT(kDISetDataFormat, 0x79ee2c, "CDirectInputFormat::DISetDataFormat");
S3RE_TEXT(kDISetEventNotification, 0x79ee50, "CDirectInputDevice::DISetEventNotification");
S3RE_TEXT(kDISetProperty, 0x79ee7c, "CDirectInputDevice::DISetProperty");
S3RE_TEXT(kLpEvent, 0x6992c8, "lpEvent");  // CDIMouse's out-of-memory report
S3RE_TEXT(kDInputCpp, 0x79eec0, "E:\\Siedler3\\DirectX\\dinput.cpp");
// CDrawer::ShowTextScreen 0x42dbb0 (graphics/drawer_init_surfaces.cpp).
S3RE_TEXT(kSetBkModeTransparent, 0x698fb8, "SetBkMode (hDC, TRANSPARENT)");
S3RE_TEXT(kDrawInitSurfacesFile, 0x698fd8, "E:\\Siedler3\\Dirk\\DrawInitSurfaces.cpp");  // // "E:\Siedler3\DirectX\dinput.cpp"
// --- logic-r9 ---
// CLogicThread::CommitMultiplayerSave (0x50af70): the multiplayer save's names.
S3RE_TEXT(kMultiFolderPrefix, 0x6a66e0, "Multi\\");
S3RE_TEXT(kMultiplayerSaveExtension, 0x699500, ".mps");
// CLogicThread::CLogicThread (0x53c5e0) and OnStart (0x53c9e0): the out-of-memory checks.
S3RE_TEXT(kLogicInitFile, 0x730564, "E:\\Siedler3\\Volker\\LogicInit.cpp");  // the __FILE__ "E:/Siedler3/Volker/LogicInit.cpp" (backslashes)
S3RE_TEXT(kLpTimer, 0x69b984, "lpTimer");
// CLogicThread::ReadSaveSlotInfo (0x50b670).
S3RE_TEXT(kCheckingSaveFile, 0x6a66e8, "LOGIC: Checking save file ");  // built, never logged
S3RE_TEXT(kDateFormat, 0x69ec40, "%c");  // strftime of the save time
S3RE_TEXT(kMissionLabelFormat, 0x69ec38, "%i. %s");  // mission number, campaign
// CLogicThread::OnStart (0x53c9e0).
S3RE_TEXT(kLpGameData, 0x730a24, "lpGameData");  // out-of-memory check
S3RE_TEXT(kLpComputer, 0x7309ec, "lpComputer [i]");  // out-of-memory check
S3RE_TEXT(kReadingPlayer, 0x7309fc, "LOGIC: Reading Player %i, %i, %i, %i");
S3RE_TEXT(kCreateRandomWorld, 0x7309cc, "Erstelle Zufallswelt %i %i %i");
S3RE_TEXT(kGameLogicSeed, 0x7309ac, "LOGIC: GameLogic random seed %u");
S3RE_TEXT(kSlotLobbyId, 0x730988, "LOGIC: Slot %i LobbyId %i Name %s");
S3RE_TEXT(kOptionViewAllSet, 0x730964, "xxx loaded map: optionviewall SET");
S3RE_TEXT(kOptionViewAllNot, 0x730940, "xxx loaded map: optionviewall nixda");
S3RE_TEXT(kObjectivesEnabled, 0x73091c, "*** NGO enabled *** TimeOut: %u min");
S3RE_TEXT(kObjectiveGood, 0x730904, "NGO Good: %u random: %u");
S3RE_TEXT(kObjectivesDisabled, 0x7308ec, "*** NGO disabled ***");
S3RE_TEXT(kEverythingFine, 0x7308cc, "Everything fine, actplayer= %u");
S3RE_TEXT(kPlayerTableHeader, 0x7308b0, "use, alliance, race, x, y");
S3RE_TEXT(kPlayerTableRow, 0x7308a0, " %u %u %u %u %u");
S3RE_TEXT(kLogicInitDone, 0x730588, "CLogicThread: Initialisierung abgeschlossen");
S3RE_WIDE_TEXT(kWideNeedsCd, 0x730820, u"The Settlers III needs the CD in your CD drive to run properly.");
S3RE_WIDE_TEXT(kWideInsertCd1, 0x7307c0, u"Please insert the CD 1 and restart the mission");
S3RE_WIDE_TEXT(kWideInsertCd2, 0x730760, u"Please insert the CD 2 and restart the mission");
S3RE_WIDE_TEXT(kWideInsertMissionCd, 0x7306f4, u"Please insert the Mission CD and restart the mission");
S3RE_WIDE_TEXT(kWideInsertCd, 0x730698, u"Please insert the CD and restart the mission");
S3RE_WIDE_TEXT(kWideInvalidCd, 0x730620, u"The Settlers III does not recognize your CD as valid disc.");
S3RE_WIDE_TEXT(kWideInsertCorrectCd, 0x7305b4, u"Please insert the correct CD and restart the mission");
// CGameData::DumpTableToFile (0x4ff6d0).
S3RE_TEXT(kPercentS, 0x69a5c4, "%s");
S3RE_TEXT(kWriteMode, 0x6a5e2c, "w");
S3RE_TEXT(kDumpWorldFile, 0x6a5f28, "d:\\Worldump.dmp");
S3RE_TEXT(kDumpWorldHeader, 0x6a5f18, "WorldSize = %u\n");
S3RE_TEXT(kDumpEconomyFile, 0x6a5f08, "d:\\EconDump.dmp");
S3RE_TEXT(kDumpEconomyHeader, 0x6a5eec, "maxusedeconomysector = %u\n");
S3RE_TEXT(kDumpTradeFile, 0x6a5edc, "d:\\TradDump.dmp");
S3RE_TEXT(kDumpTradeHeader, 0x6a5ec8, "maxusedtrade = %u\n");
S3RE_TEXT(kDumpPlayerFile, 0x6a5eb8, "d:\\PlayDump.dmp");
S3RE_TEXT(kDumpPlayerHeader, 0x6a5ea4, "maxplayers = %u\n");
S3RE_TEXT(kDumpPileFile, 0x6a5e94, "d:\\PileDump.dmp");
S3RE_TEXT(kDumpPileHeader, 0x6a5e80, "maxusedpile = %u\n");
S3RE_TEXT(kDumpSettlerFile, 0x6a5e70, "d:\\SettDump.dmp");
S3RE_TEXT(kDumpSettlerHeader, 0x6a5e58, "maxusedsettler = %u\n");
S3RE_TEXT(kDumpBuildingFile, 0x6a5e48, "d:\\BuilDump.dmp");
S3RE_TEXT(kDumpBuildingHeader, 0x6a5e30, "maxusedbuilding = %u\n");
S3RE_TEXT(kDumpFirstByte, 0x6a5e20, "%6u: %5u ");
S3RE_TEXT(kDumpRecordStart, 0x6a5e18, "\n%6u: ");
S3RE_TEXT(kDumpByte, 0x6a5e10, "%5u ");
S3RE_TEXT(kDumpTileLine, 0x6a5dcc, "World[%3u][%3u]: %5u %5u %5u %5u %5u %5u %5u %5u %5u %5u %5u %5u\n");
// CLogicThread::PrepareDrawData (0x51f110).
S3RE_TEXT(kLpCurrentDrawData, 0x72ff3c, "lpCurrentDrawData");  // out-of-memory check
S3RE_TEXT(kLogicDrawFile, 0x72ff50, "E:\\Siedler3\\Volker\\LogicDraw.cpp");  // the __FILE__ "E:/Siedler3/Volker/LogicDraw.cpp" (backslashes)
S3RE_TEXT(kWishOrderedLog, 0x72ff18, "Wunsch, bestellt %u %u %u %u %u %u");  // a garrison too big to draw
// (end of logic-r9)
// libs-r10: std::bitset::_Xran (0x559550 and its copies).
S3RE_TEXT(kInvalidBitsetPosition, 0x731448, "invalid bitset<N> position");
// libs-r10: Dawson's crash report (Win32::RecordExceptionInfo 0x61b990 and its helpers).
S3RE_TEXT(kCrashUnknown, 0x7a52c4, "Unknown");
S3RE_TEXT(kCrashLogFile, 0x7a52b4, "errorlog.txt");
S3RE_TEXT(kCrashLogCreateError, 0x7a5294, "Error creating exception report");
S3RE_TEXT(kCrashSeparator, 0x7a5288, "\r\n\r\n\r\n\r\n");
S3RE_TEXT(kCrashCaused, 0x7a525c, "%s caused %s in module %s at %04x:%08x.\r\n");
S3RE_TEXT(kCrashHandlerCalledIn, 0x7a5238, "Exception handler called in %s.\r\n");
S3RE_TEXT(kCrashReadFrom, 0x7a522c, "Read from");
S3RE_TEXT(kCrashWriteTo, 0x7a5220, "Write to");
S3RE_TEXT(kCrashAccessViolation, 0x7a51f0, "%s location %08x caused an access violation.\r\n");
S3RE_TEXT(kCrashNewLine, 0x7a51ec, "\r\n");
S3RE_TEXT(kCrashRegisters, 0x7a51dc, "Registers:\r\n");
S3RE_TEXT(kCrashRegistersEax, 0x7a51b4, "EAX=%08x CS=%04x EIP=%08x EFLGS=%08x\r\n");
S3RE_TEXT(kCrashRegistersEbx, 0x7a518c, "EBX=%08x SS=%04x ESP=%08x EBP=%08x\r\n");
S3RE_TEXT(kCrashRegistersEcx, 0x7a5168, "ECX=%08x DS=%04x ESI=%08x FS=%04x\r\n");
S3RE_TEXT(kCrashRegistersEdx, 0x7a5144, "EDX=%08x ES=%04x EDI=%08x GS=%04x\r\n");
S3RE_TEXT(kCrashCodeBytes, 0x7a5130, "Bytes at CS:EIP:\r\n");
S3RE_TEXT(kCrashCodeByte, 0x7a5128, "%02x ");
S3RE_TEXT(kCrashUnreadableByte, 0x7a5124, "?\? ");
S3RE_TEXT(kCrashStackDump, 0x7a5114, "\r\nStack dump:\r\n");
S3RE_TEXT(kCrashStackAddress, 0x7a510c, "%08x: ");
S3RE_TEXT(kSpace, 0x6974e0, " ");
S3RE_TEXT(kCrashStackValue, 0x7a5104, "%08x%s");
S3RE_TEXT(kCrashStackDumpFailed, 0x7a50d8, "Exception encountered during stack dump.\r\n");
S3RE_TEXT(kCrashModuleList, 0x7a52cc,
          "\r\n\tModule list: names, addresses, sizes, time stamps and file times:\r\n");
S3RE_TEXT(kCrashFileDate, 0x7a5340, " - file date is ");
S3RE_TEXT(kCrashModuleLine, 0x7a5314, "%s, loaded at 0x%08x - %d bytes - %08x%s\r\n");
S3RE_TEXT(kCrashTime, 0x7a5354, "%d/%d/%d %02d:%02d:%02d");
S3RE_TEXT(kCrashOccurredAt, 0x7a53bc, "Error occurred at %s.\r\n");
S3RE_TEXT(kCrashRunBy, 0x7a53a8, "%s, run by %s.\r\n");
S3RE_TEXT(kCrashProcessors, 0x7a538c, "%d processor(s), type %d.\r\n");
S3RE_TEXT(kCrashMemory, 0x7a536c, "%d MBytes physical memory.\r\n");
// --- listview-r10 (Dirk\dialog.cpp): CListView::CreateCell's out-of-memory checks ---
S3RE_TEXT(kLpCell, 0x698b84, "lpCell");
S3RE_TEXT(kLpUpDown, 0x698b8c, "lpUpDown");
S3RE_TEXT(kLpButton, 0x698b98, "lpButton");
S3RE_TEXT(kLpEdit, 0x698ba4, "lpEdit");
S3RE_TEXT(kLpText, 0x698bac, "lpText");
// --- listview-r10 end ---
// --- drawer-r10 ---
// DirectX::CGameThread::OnStart / CApplication::OnStart: VERIFY(hKernel != NULL)
// (DirectX\Gamebase.cpp line 369, DirectX\Dxbase.cpp line 75).
S3RE_TEXT(kOle32, 0x79dfa8, "ole32");
S3RE_TEXT(kCoInitializeEx, 0x79df88, "CoInitializeEx");
S3RE_TEXT(kVerifyKernelNotNull, 0x79df98, "hKernel != NULL");
S3RE_TEXT(kDxbaseFile, 0x79e768, "E:\\Siedler3\\DirectX\\Dxbase.cpp");
// Cpu_Detect (0x5c3810): the CPU names it stores in g_cpuName.
S3RE_TEXT(kCpuIntelPentium, 0x7a1340, "Intel Pentium");
S3RE_TEXT(kCpuIntelPentiumPro, 0x7a132c, "Intel Pentium Pro");
S3RE_TEXT(kCpuIntelPentiumII, 0x7a1318, "Intel Pentium II");
S3RE_TEXT(kCpuAmd486, 0x7a12e8, "AMD 486/Am5x86");
S3RE_TEXT(kCpuAmdK5Model0, 0x7a12f8, "AMD K5 Model 0");
S3RE_TEXT(kCpuAmdK5Model1, 0x7a1308, "AMD K5 Model 1");
S3RE_TEXT(kCpuAmdK5Model2, 0x7a12d8, "AMD K5 Model 2");
S3RE_TEXT(kCpuAmdK5Model3, 0x7a12c0, "AMD K5 Model 3");
S3RE_TEXT(kCpuAmdK6, 0x7a12d0, "AMD K6");
// CDrawer::InitSurfaces (0x42e430): its DebugLog formats and out-of-memory texts.
S3RE_TEXT(kDrawFlags, 0x6991cc, "DRAW: Flags %i %i %i %i");
S3RE_TEXT(kLpBack, 0x6991b8, "lpBack");
S3RE_TEXT(kLpFlipPrimary, 0x699158, "lpFlipPrimary");
S3RE_TEXT(kDrawReopening, 0x699138, "DRAW: Reopening graphics files");
S3RE_TEXT(kDrawDetachFlags, 0x699120, "DRAW: DetachFlags %u");
S3RE_TEXT(kDrawOpen1, 0x699110, "DRAW: Open.1");
S3RE_TEXT(kDrawOpen2, 0x699100, "DRAW: Open.2");
S3RE_TEXT(kDrawOpen3, 0x6990f0, "DRAW: Open.3");
S3RE_TEXT(kDrawOpen4, 0x6990e0, "DRAW: Open.4");
S3RE_TEXT(kDrawOpen5, 0x6990d0, "DRAW: Open.5");
S3RE_TEXT(kDrawOpen6, 0x6990c0, "DRAW: Open.6");
S3RE_TEXT(kDrawOpen7, 0x6990b0, "DRAW: Open.7");
S3RE_TEXT(kDrawOpen23, 0x6990a0, "DRAW: Open.23");
S3RE_TEXT(kLpMouseSurface, 0x699090, "lpMouseSurface");
S3RE_TEXT(kLpLandscape, 0x699084, "lpLandscape");
S3RE_TEXT(kLpTextSurface, 0x699074, "lpTextSurface");
S3RE_TEXT(kProtectionLog, 0x699020, "PROTECTION: %i %i %i %i %i %i %i");
S3RE_TEXT(kDrawCreationError, 0x699004, "DRAW: Error during creation");
// (end of drawer-r10)
// --- console-r10: Win32::CTimer, CMessageQueue::ProcessMessage, CCDAudio::CreateCallbackWindow, DetachModule.
S3RE_TEXT(kKernel32, 0x7a4188, "Kernel32");
S3RE_TEXT(kCreateWaitableTimerA, 0x7a4170, "CreateWaitableTimerA");
S3RE_TEXT(kOpenWaitableTimerA, 0x7a415c, "OpenWaitableTimerA");
S3RE_TEXT(kSetWaitableTimer, 0x7a4148, "SetWaitableTimer");
S3RE_TEXT(kCancelWaitableTimer, 0x7a4134, "CancelWaitableTimer");
S3RE_TEXT(kAssertDueTime32Bit, 0x7a420c, "For due times of more than 32bit use Windows NT");
S3RE_TEXT(kAssertDueTimePeriod, 0x7a41d8, "For different due time and period use Windows NT");
S3RE_TEXT(kTimeSetEventLog, 0x7a41a8, "%u = timeSetEvent (%u, 0, TimeProc, this, %u)");
S3RE_TEXT(kVerifyTimerId, 0x7a4194, "iTimerId != NULL");
S3RE_TEXT(kVerifyGetMessage, 0x7a4284, "retval != -1");
S3RE_TEXT(kVerifyRegisterClassEx, 0x7a4aa0, "RegisterClassEx (&wc)");
S3RE_TEXT(kVerifyCDWindow, 0x7a4a88, "hWnd != NULL");
S3RE_TEXT(kCDAudioTitle, 0x7a4a98, "CDAUDIO");
S3RE_TEXT(kCDAudioWindowClass, 0x7a4ab8, "CDAUDIO CALLBACKWINDOW");
S3RE_TEXT(kVerifyRetval, 0x6976c0, "retval");
S3RE_TEXT(kNotDetachingSection, 0x7a50a0, "Not detaching a section");
S3RE_TEXT(kNotDetachingHeader, 0x7a50b8, "Not detaching the module header");
S3RE_TEXT(kVerifyClientToScreen, 0x69ab08, "::ClientToScreen (hWnd, &p)");
S3RE_TEXT(kActivateAppLog, 0x69ab44, "WM_ACTIVATEAPP %i");
S3RE_TEXT(kVerifyGetCursorPos, 0x69ab80, "GetCursorPos (&p)");
S3RE_TEXT(kVerifyClipCursor, 0x69ab70, "ClipCursor (&r)");
S3RE_TEXT(kVerifyUnclipCursor, 0x69ab94, "ClipCursor (NULL)");
// (end of console-r10)
// ------------------------------------------------------------ wip/dialog-r10 batch
// Dirk\dialog.cpp: the VERIFY expressions of the GDI text code
// (ui_text_draws.cpp, ui_dialog_fonts.cpp, ui_edit_text.cpp).
S3RE_TEXT(kRetvalNotError, 0x6976c8, "retval != ERROR");
S3RE_TEXT(kRegionNotNull, 0x6976d8, "hRGN != NULL");
S3RE_TEXT(kDlgFontFailed, 0x697748, "DLG: Font creation failed. Using default font");
S3RE_TEXT(kGetTextMetrics, 0x6977ac, "::GetTextMetrics (hDC, &tm)");
S3RE_TEXT(kSelectListBoxFont, 0x6977c8, "::SelectObject (hDC, GetFont (iFontTypeListBox)) != NULL");
// "::GetTextExtentExPoint (hDC, sDrawBuffer.c_str (), sDrawBuffer.length (), rExtents.right - ..."
S3RE_TEXT(kGetTextExtentExPoint, 0x697cfc,
          "::GetTextExtentExPoint (hDC, sDrawBuffer.c_str (), sDrawBuffer.length (), rExtents.right - rExtents.left, &fit, NULL, &size)");
S3RE_TEXT(kSelectEditFont, 0x697d7c, "::SelectObject (hDC, GetFont (iFontTypeEdit)) != NULL");
S3RE_TEXT(kSelectPen, 0x697db4, "::SelectObject (hDC, hPen)");
S3RE_TEXT(kPenNotNull, 0x697dd0, "hPen != NULL");
S3RE_TEXT(kEditTextColor, 0x697de0, "::SetTextColor (hDC, GetFontColor (iFontTypeEdit)) != CLR_INVALID");
S3RE_TEXT(kFontIdTextColor, 0x697ecc, "::SetTextColor (hDC, GetFontColor (iFontId)) != CLR_INVALID");
S3RE_TEXT(kButtonShadowTextColor, 0x697f08,
          "::SetTextColor (hDC, GetFontColor (iFontTypeButtonShadow)) != CLR_INVALID");
S3RE_TEXT(kSelectFontId, 0x697f54, "::SelectObject (hDC, GetFont (iFontId)) != NULL");
S3RE_TEXT(kOwnTextColor, 0x697fc4, "::SetTextColor (hDC, textcolor) != CLR_INVALID");
S3RE_TEXT(kFontTextColor, 0x697ff4, "::SetTextColor (hDC, GetFontColor (iFont)) != CLR_INVALID");
S3RE_TEXT(kTooltipShadowTextColor, 0x698030,
          "::SetTextColor (hDC, GetFontColor (iFontTypeTooltipShadow)) != CLR_INVALID");
S3RE_TEXT(kHeaderShadowTextColor, 0x69807c,
          "::SetTextColor (hDC, GetFontColor (iFontTypeHeaderShadow)) != CLR_INVALID");
S3RE_TEXT(kSelectFontType, 0x6980c8, "::SelectObject (hDC, GetFont (iFont)) != NULL");
S3RE_TEXT(kStaticTextColor, 0x6980f8,
          "::SetTextColor (hDC, GetFontColor (iFontTypeStaticText)) != CLR_INVALID");
S3RE_TEXT(kSelectStaticTextFont, 0x698140, "::SelectObject (hDC, GetFont (iFontTypeStaticText)) != NULL");
S3RE_TEXT(kStaticTextSelectedColor, 0x69817c,
          "::SetTextColor (hDC, GetFontColor (iFontTypeStaticTextSelected)) != CLR_INVALID");
S3RE_TEXT(kSelectStaticTextSelectedFont, 0x6981cc,
          "::SelectObject (hDC, GetFont (iFontTypeStaticTextSelected)) != NULL");
S3RE_TEXT(kListBoxTextColor, 0x698498,
          "::SetTextColor (hDC, GetFontColor (iFontTypeListBox)) != CLR_INVALID");
S3RE_TEXT(kSelectListBoxFontNoScope, 0x6984e0, "SelectObject (hDC, GetFont (iFontTypeListBox)) != NULL");
S3RE_TEXT(kListBoxSelectedTextColor, 0x698518,
          "::SetTextColor (hDC, GetFontColor (iFontTypeListBoxSelected)) != CLR_INVALID");
S3RE_TEXT(kSelectListBoxSelectedFont, 0x698568,
          "SelectObject (hDC, GetFont (iFontTypeListBoxSelected)) != NULL");
// (end of dialog-r10)
// drawer-r11
S3RE_TEXT(kEventQueueOverflowAt, 0x69926c, "CEventQueueOverflow Die Queue ist voll at: ");
// wip/dialog-r11
S3RE_TEXT(kLpSurface, 0x6982e4, "lpSurface");  // CStaticSurface's out-of-memory check
S3RE_TEXT(kEventQueueFile, 0x6992dc, "E:\\Siedler3\\Dirk\\eventqueue.cpp");
S3RE_TEXT(kLpaQueue, 0x6992d0, "lpaQueue");
S3RE_TEXT(kLpCriticalSection, 0x6992b4, "lpCriticalSection");
S3RE_TEXT(kQueueMaxQueued, 0x6992fc, "QUEUE: iMaxQueued: %u");
// console-r11:
S3RE_TEXT(kCDRootTemplate, 0x697684, ".\\\\");  // bytes 2e 5c 5c 00 (FindCDDrive's root; its first character replaced)
S3RE_TEXT(kMarkerGoldCD2, 0x697630, "S3GOLD2.DAT");  // GameConfig::FindCD
S3RE_TEXT(kMarkerGoldCD1, 0x69763c, "S3GOLD1.DAT");  // GameConfig::FindCD
S3RE_TEXT(kMarkerPlusCD, 0x697648, "S3PLUS1.DAT");  // GameConfig::FindCD
S3RE_TEXT(kMarkerAmazonsCD, 0x697654, "S3QOTA1.DAT");  // GameConfig::FindCD
S3RE_TEXT(kMarkerMissionCD, 0x697660, "S3MCD1.DAT");  // GameConfig::FindCD
S3RE_TEXT(kMarkerCD2, 0x69766c, "S3CD2.DAT");  // GameConfig::FindCD
S3RE_TEXT(kMarkerCD1, 0x697678, "S3CD1.DAT");  // GameConfig::FindCD
S3RE_TEXT(kVerifyCursorNotNull, 0x69aab4, "hCursor != NULL");
S3RE_TEXT(kVerifyLoadedCursor, 0x69ab24, "vLoadedCursor [wNewId] != NULL");  // SetGameCursor
S3RE_TEXT(kDisplayChangeLog, 0x69aae4, "BASE: OnDisplayChange to %ux%ux%u");
S3RE_TEXT(kSetCDDriveLog, 0x697594, "DGLOB: SetCDDrive %i %s");
S3RE_TEXT(kGetCDVideoDirectoryLog, 0x6975ac, "DGLOB: GetCDVideoDirectory %i %s");
S3RE_TEXT(kInvalidVideo, 0x6975d0, "Invalid Video");
S3RE_TEXT(kVideoFolderQuota, 0x697600, "S3Qota\\Add\\1\\Datap0_");
S3RE_TEXT(kVideoFolderAddOn1, 0x697618, "S3\\Add\\001\\");
S3RE_TEXT(kVideoFolderAddOn2, 0x697624, "S3\\Add\\002\\");
// libs-r11: the credits text (ui/credits_layout.cpp, credits_view.cpp): its tags, entities, fonts and reports.
S3RE_TEXT(kTagBody, 0x733434, "<BODY>");
S3RE_TEXT(kTagBr, 0x73342c, "<BR>");
S3RE_TEXT(kTagP, 0x733428, "<P>");
S3RE_TEXT(kTagB, 0x733424, "<B>");
S3RE_TEXT(kTagBEnd, 0x73341c, "</B>");
S3RE_TEXT(kTagI, 0x733418, "<I>");
S3RE_TEXT(kTagIEnd, 0x733410, "</I>");
S3RE_TEXT(kTagU, 0x73340c, "<U>");
S3RE_TEXT(kTagUEnd, 0x733404, "</U>");
S3RE_TEXT(kTagSub, 0x7333fc, "<SUB>");
S3RE_TEXT(kTagSubEnd, 0x7333f4, "</SUB>");
S3RE_TEXT(kTagH2, 0x7333ec, "<H2>");
S3RE_TEXT(kTagH2End, 0x7333e4, "</H2>");
S3RE_TEXT(kTagH3, 0x7333dc, "<H3>");
S3RE_TEXT(kTagH3End, 0x7333d4, "</H3>");
S3RE_TEXT(kTagH1, 0x7333cc, "<H1>");
S3RE_TEXT(kTagH1End, 0x7333c4, "</H1>");
S3RE_TEXT(kTagRed, 0x7333bc, "<RED>");
S3RE_TEXT(kTagGreen, 0x7333b4, "<GREEN>");
S3RE_TEXT(kTagBlue, 0x7333ac, "<BLUE>");
S3RE_TEXT(kTagYellow, 0x7333a0, "<YELLOW>");
S3RE_TEXT(kTagOrange, 0x733394, "<ORANGE>");
S3RE_TEXT(kTagWhite, 0x73338c, "<WHITE>");
S3RE_TEXT(kTagBlack, 0x733384, "<BLACK>");
S3RE_TEXT(kTagHandwriting, 0x733374, "<HANDSCHRIFT>");
S3RE_TEXT(kTagPrint, 0x733364, "<DRUCKSCHRIFT>");
S3RE_TEXT(kTagBodyEnd, 0x73335c, "</BODY>");
S3RE_TEXT(kTagMiddle, 0x733354, "<MITTE>");
S3RE_TEXT(kTagLeftMiddle, 0x733344, "<LINKS-MITTE>");
S3RE_TEXT(kTagCenter, 0x733338, "<CENTER>");
S3RE_TEXT(kTagCenterEnd, 0x73332c, "</CENTER>");
S3RE_TEXT(kTagMax10Frames, 0x73331c, "<MAX-10-FRAMES>");
S3RE_TEXT(kTagMax15Frames, 0x73330c, "<MAX-15-FRAMES>");
S3RE_TEXT(kTagMax20Frames, 0x7332fc, "<MAX-20-FRAMES>");
S3RE_TEXT(kTagMax30Frames, 0x7332ec, "<MAX-30-FRAMES>");
S3RE_TEXT(kTagMax40Frames, 0x7332dc, "<MAX-40-FRAMES>");
S3RE_TEXT(kTagMax60Frames, 0x7332cc, "<MAX-60-FRAMES>");
S3RE_TEXT(kTagMax80Frames, 0x7332bc, "<MAX-80-FRAMES>");
S3RE_TEXT(kTagMaxFrames, 0x7332a8, "<MAX-IMAL-FRAMES>");
S3RE_TEXT(kTagLeft, 0x7332a0, "<LEFT=");
S3RE_TEXT(kEntityLt, 0x733254, "&lt;");
S3RE_TEXT(kEntityUumlSmall, 0x73324c, "&uuml;");
S3RE_TEXT(kEntityAumlSmall, 0x733244, "&auml;");
S3RE_TEXT(kEntityOumlSmall, 0x73323c, "&ouml;");
S3RE_TEXT(kEntityUuml, 0x733234, "&Uuml;");
S3RE_TEXT(kEntityAuml, 0x73322c, "&Auml;");
S3RE_TEXT(kEntityOuml, 0x733224, "&Ouml;");
S3RE_TEXT(kEntityNbsp, 0x73321c, "&nbsp;");
S3RE_TEXT(kCreditsTextSource, 0x7331f4, "E:\\Siedler3\\Credits\\cpp_exo_text.cpp");
S3RE_TEXT(kCreditsScanningSource, 0x7331ac, "E:\\Siedler3\\Credits\\cmy_scanning.cpp");
S3RE_TEXT(kCreditsOwnersSource, 0x733174, "E:\\Siedler3\\Credits\\cmy_owners.h");
S3RE_TEXT(kFormatterOverflow, 0x7331d8, "Formatter buffer\374berlauf");
S3RE_TEXT(kFileStuckMissing, 0x733198, "file klemmt(fehlt?)");
S3RE_TEXT(kOutOfMemoryText, 0x733168, "OutOfMemory");
S3RE_TEXT(kFileStuckReadError, 0x733150, "file klemmt, lesefehler");
S3RE_TEXT(kReadMode, 0x7331d4, "r");
S3RE_TEXT(kNoFont, 0x733448, "kein font?!");
S3RE_TEXT(kFontTakenTwice, 0x733454, "font nicht nochmal belegbar!");
S3RE_TEXT(kTokenize, 0x7334d8, "tokenize");
S3RE_TEXT(kDecimalFormat, 0x73325c, "%d");
S3RE_TEXT(kTextStueckName, 0x73343c, "~TextStueck");  // its catch report
S3RE_TEXT(kWindowsRefuses, 0x7334c8, "windows streikt");  // a GDI call failed
S3RE_TEXT(kStringTooLong, 0x733260, "Sring zu lang");  // sic
S3RE_TEXT(kCreditsDiversesSource, 0x733270, "E:\\Siedler3\\Credits\\cpp_exo_text__diverses.h");
S3RE_TEXT(kCreditsFileName, 0x7334e4, "data.dat");
// framework-r11: the exceptions' Describe texts (framework/win32_describe.cpp)
S3RE_TEXT(kUnspecifiedExceptionAt, 0x7a4618, "Unspecified exception occured at ");
S3RE_TEXT(kRunTimeErrorAt, 0x7a4990, "CRunTimeError Runtime Error! at: ");
S3RE_TEXT(kProgrammingErrorAt, 0x7a49b4, "CProgrammingError A programming error occurred at: ");
S3RE_TEXT(kTimeoutAt, 0x7a4a08, "CTimeout Timeout elapsed at: ");
S3RE_TEXT(kAppNotActiveAt, 0x79e730, "CAppNotActiveException Application is not active at: ");
S3RE_TEXT(kDataErrorAt, 0x7a33f4, "CDataError Data not valid at: ");
S3RE_TEXT(kSyncErrorAt, 0x7a343c, "CSyncError Data not valid or not synced at: ");
S3RE_TEXT(kReparseErrorAt, 0x7a3498, "CReparseError Message should be reparsed at: ");
S3RE_TEXT(kNotEnoughMemory, 0x7a46ac,
          "Not enough memory! Please check/increase your virtual memory settings and disk space!");
S3RE_TEXT(kFileTextHead, 0x7a4664, "File ");
S3RE_TEXT(kNotFound, 0x7a1ad8, " not found!");
S3RE_TEXT(kCWindowClassName, 0x7a4598, "CWindow");  // CWindow::GetWindowClass
S3RE_TEXT(kWindowedAppOnException, 0x7a4564, "CWindowedApp::OnException");  // a DebugLog
S3RE_TEXT(kThreadStarted, 0x7a4460, "Thread gestartet");  // a DebugLog
S3RE_TEXT(kThreadEnded, 0x7a4450, "Thread beendet");  // a DebugLog
S3RE_TEXT(kLpMainWindow, 0x695fa8, "lpMainWindow");  // CGameAppDraw::Initialize
// "another finest directx game by volker und dirk ..." (the game window's title)
S3RE_TEXT(kGameWindowTitle, 0x79dee4, "another finest directx game by volker und dirk ...");
S3RE_TEXT(kSuppressingTimeout, 0x79dea8, "GAMEBASE: Suppressing Timeout error during thread shutdown");
S3RE_TEXT(kLeavingDanglingThread, 0x79de7c, "GAMEBASE: Leaving dangling thread behind");
S3RE_TEXT(kOnlyOneApplication, 0x7a4474, "Only one instance of CApplication allowed");
// (end of framework-r11)
// console-r12: the 54-byte buffer the campaign progress is read into starts
// as this text ("1234567890" repeated, 53 digits; GameConfig::ReadCampaigns).
S3RE_TEXT(kCampaignBufferTemplate, 0x69743c, "12345678901234567890123456789012345678901234567890123");
S3RE_TEXT(kLpBag, 0x7a4078, "lpBag");  // CWin32Waitable's out-of-memory checks
// framework-r12: Win32::CStructuredException (framework/win32_structured_exception.cpp)
S3RE_TEXT(kCouldNotBeSpecified, 0x7a4868, "could not be specified");  // its message
S3RE_TEXT(kStructuredExceptionTitle, 0x7a4850, "Structured Exception");  // the crash report's title
S3RE_TEXT(kStructuredExceptionHead, 0x7a4978, "Structured Exception ");
S3RE_TEXT(kOccurredAt, 0x7a4968, " occurred at ");
S3RE_TEXT(kPeriodSpace, 0x7a4964, ". ");
S3RE_TEXT(kReadFrom, 0x7a4958, "Read from ");
S3RE_TEXT(kWriteTo, 0x7a494c, "Write to ");
S3RE_TEXT(kFailedPeriod, 0x7a4940, " failed.");
S3RE_TEXT(kIntegerDivisionByZero, 0x7a4924, "Integer division by zero.");
S3RE_TEXT(kStackOverflow, 0x7a4914, "Stack overflow.");
S3RE_TEXT(kFloatDivisionByZero, 0x7a48fc, "Float division by zero");
S3RE_TEXT(kFloatDenormalOperand, 0x7a48e4, "Float denormal operand");
S3RE_TEXT(kFloatInvalidOperation, 0x7a48cc, "Float invalid operation");
S3RE_TEXT(kFloatOverflow, 0x7a48bc, "Float overflow");
S3RE_TEXT(kFloatStackCheck, 0x7a48a8, "Float stack check");
S3RE_TEXT(kFloatUnderflow, 0x7a4898, "Float underflow");
S3RE_TEXT(kFloatInexactResult, 0x7a4880, "Float inexact result");
// framework-r12: the unhandled-exception handlers (framework/win32_unhandled.cpp)
S3RE_TEXT(kThreadUnhandledPrefix, 0x7a43e4, "CThread::HandleUnhandledException: ");
S3RE_TEXT(kThreadUnknownException, 0x7a4408, "CThread::HandleUnhandledException: Unknown exception");
S3RE_TEXT(kErrorTitle, 0x7a43dc, "Error!");  // MessageBoxA's caption
S3RE_TEXT(kNoMemoryForExceptionHandling, 0x7a43b0, "Not enough memory for exception handling");
S3RE_TEXT(kUnknownExceptionShouldnt, 0x7a437c, "Got an unknown exception. This shouldn't happen!");
// The C runtime's exception::what 0x621660 for an exception without a text
// (host: msvc6/host_crt_eh.cpp).
S3RE_TEXT(kCrtUnknownException, 0x65de24, "Unknown exception");
S3RE_TEXT(kStlExceptionOccurred, 0x7a435c, "BASE: STL Exception occurred %s");  // CThread::Execute
S3RE_TEXT(kApplicationTerminating, 0x7a44e8,
          "CApplication::HandleUnhandledException: Terminating the process. No destructors called");
// framework-r12: framework/win32_thread_members.cpp
S3RE_TEXT(kLpSigActive, 0x79df4c, "lpSigActive");  // CGameThread's constructor
S3RE_TEXT(kLpSignalGuard, 0x79df3c, "lpSignalGuard");
// (end of framework-r12)
// libs-r12: the RTTI runtime's errors (msvc6/crt_rtti.cpp)
S3RE_TEXT(kBadDynamicCast, 0x65dc5c, "Bad dynamic_cast!");
S3RE_TEXT(kTypeidOfNull, 0x65dc2c, "Attempted a typeid of NULL pointer!");
S3RE_TEXT(kBadReadPointerNoRtti, 0x65dc08, "Bad read pointer - no RTTI data!");
S3RE_TEXT(kAccessViolationNoRtti, 0x65dbcc, "Access violation - no RTTI data!");
// libs-r12: std::_Xlen / std::_Xran's messages (msvc6/std_xthrow.cpp)
S3RE_TEXT(kStdStringTooLong, 0x65db60, "string too long");
S3RE_TEXT(kStdInvalidStringPosition, 0x65db70, "invalid string position");
// libs-r13: PaintLib's CPicDecoder::raiseError (thirdparty/paintlib_errors.cpp)
S3RE_TEXT(kPaintlibDecoderError, 0x73358c, "Decoder error: %s\n");
S3RE_TEXT(kPaintlibTraceMode, 0x7335b4, "a+t");  // fopen mode of the trace file
// s4: png_create_read_struct (thirdparty/png_create_read.cpp), CPNGDecoder::DoDecode and
// CPicDecoder::MakeBmpFromFile (thirdparty/paintlib_decode.cpp).
S3RE_TEXT(kPngLibpngVersion, 0x7335d4, "1.0.2");  // png_libpng_ver
S3RE_TEXT(kPngIncompatibleVersion, 0x73375c, "Incompatible libpng version in application and library");
S3RE_TEXT(kZlibMemoryError, 0x733740, "zlib memory error");
S3RE_TEXT(kZlibVersionError, 0x73372c, "zlib version error");
S3RE_TEXT(kZlibUnknownError, 0x733718, "Unknown zlib error");
S3RE_TEXT(kPaintlibPngVersion, 0x733584, "1.0.2");  // PNG_LIBPNG_VER_STRING, DoDecode's
S3RE_TEXT(kPaintlibDecodingFile, 0x7335b8, "--- Decoding file %s. ---\n");
S3RE_TEXT(kPaintlibOpeningFailed, 0x7335a0, "Opening %s failed");
// lobbyclient-r14: the out-of-memory check of CLobbyClient::NewSession 0x5dcbd0.
S3RE_TEXT(kLpSession, 0x7a2310, "lpSession");
S3RE_TEXT(kLobbyClientSourceFile, 0x7a1888, "E:\\Siedler3\\Dirk\\lobbyclient.cpp");
// session-r15: DirectX\netsession.cpp (framework/directx_netsession*.cpp)
S3RE_TEXT(kLpConnection, 0x79ef0c, "lpConnection");
S3RE_TEXT(kNetsessionFile, 0x79ef1c, "E:\\Siedler3\\DirectX\\netsession.cpp");
S3RE_TEXT(kDPOpen, 0x79f0f8, "CDirectPlay::DPOpen");
S3RE_TEXT(kDPEnumPlayers, 0x79f0dc, "CDirectPlay::DPEnumPlayers");
S3RE_TEXT(kNotSupportedYet, 0x79f1cc, "Not supported yet");
S3RE_TEXT(kDPlayErrorReported, 0x79f29c, "DPLAY: DPlay error %x reportet");
S3RE_TEXT(kDPlayDestroyPlayerError, 0x79f310, "DPLAY: Error %x occurred during DestroyPlayer %x");
S3RE_TEXT(kNetUnknownSender, 0x79f344, "NET: Message received from unknown player %x");
S3RE_TEXT(kDPlaySendToAllError, 0x79f374, "DPLAY: Error %x occurred during send from %x to all flags %u");
S3RE_TEXT(kDPlaySendError, 0x79f3b4, "DPLAY: Error %x occurred during send from %x to %x flags %u");
S3RE_TEXT(kDPlayGetPlayerDataError, 0x79f3f0,
          "DPLAY: Error %x occurred during getplayerdata from %x to all flags %u");
S3RE_TEXT(kDPlayGetMessageCountError, 0x79f438, "DPLAY: Error %x occurred during GetMessageCount from %x");
S3RE_TEXT(kDPlayKillError, 0x79f470, "DPLAY: Error %x occurred during Kill %x");
S3RE_TEXT(kNetCloseBegin, 0x79f150, "NET: Close begin");
S3RE_TEXT(kDPClose, 0x79f138, "CDirectPlay::DPClose");
S3RE_TEXT(kNetCloseEndException, 0x79f10c, "NET: Close end exception");
S3RE_TEXT(kNetCloseEnd, 0x79f128, "NET: Close end");
S3RE_TEXT(kDPEnumSessions, 0x79f164, "CDirectPlay::DPEnumSessions");
S3RE_TEXT(kNetStopFindSession, 0x79f180, "NET: Stop find session %i");
S3RE_TEXT(kNetStartFindSession, 0x79f19c, "NET: Starting find session");
S3RE_TEXT(kDPSysSessionLost, 0x79f280, "DPSYS_SESSIONLOST empfangen");
S3RE_TEXT(kDPSysDestroyPlayer, 0x79f258, "DPSYS_DESTROYPLAYERORGROUP empfangen");
S3RE_TEXT(kDPSysCreatePlayer, 0x79f234, "DPSYS_CREATEPLAYERORGROUP empfangen");
S3RE_TEXT(kDPSysHost, 0x79f21c, "DPSYS_HOST empfangen");
S3RE_TEXT(kDPSysSetSessionDesc, 0x79f1e0, "DPSYS_SETSESSIONDESC empfangen");
S3RE_TEXT(kDPSysUnsupported, 0x79f200, "Unsupported DPSYS Message");
// lobbyclient-r15: CHelperThread::OnIdle 0x5c4520.
S3RE_TEXT(kLobVeryLongWait, 0x7a1380, "LOB: Sehr lange 500 Millisekunden %i");
S3RE_TEXT(kLobbyClientErrorFormat, 0x7a2104, "Lobby Client error #%i occurred at %s");  // 0x5d9cc0
// lobbydialogs-r16: CLobbyManager::UnlinkGameGroups 0x454c20.
S3RE_TEXT(kLobUnlink, 0x69a8c4, "LOB: Unlink %i %i");
// lobbydialogs-r16: CLobbyManager::JoinStateGroup 0x452160.
S3RE_TEXT(kInvalidZone, 0x69a7e0, "Invalid zone");
S3RE_TEXT(kLobbyManagerFile, 0x69a7f0, "E:\\Siedler3\\Dirk\\LobbyManager.cpp");
// lobbydialogs-r17: CLobbyManager::MoveSelection 0x457330.
S3RE_TEXT(kInvalidDirection, 0x69a8d8, "Invalid direction");
// r20-part2: CLobbyManager::Update 0x4532f0, the message theme groups by language.
S3RE_TEXT(kMessageThemesGerman, 0x69a898, "MessageThemesGerman");
S3RE_TEXT(kMessageThemesEnglish, 0x69a880, "MessageThemesEnglish");
S3RE_TEXT(kMessageThemesItalian, 0x69a868, "MessageThemesItalian");
S3RE_TEXT(kMessageThemesFrench, 0x69a854, "MessageThemesFrench");
S3RE_TEXT(kMessageThemesPolish, 0x69a840, "MessageThemesPolish");
S3RE_TEXT(kMessageThemesSpanish, 0x69a828, "MessageThemesSpanish");
S3RE_TEXT(kMessageThemesKorean, 0x69a814, "MessageThemesKorean");
// lobbydialogs-r16: CLogonStatusDialog::Close 0x43aa30 / RunDownloadDialog 0x43bed0.
S3RE_TEXT(kSurvived, 0x6998cc, "Survived");
S3RE_TEXT(kLpDialog, 0x699768, "lpDialog");
S3RE_TEXT(kLobbyDialogsFile, 0x699774, "E:\\Siedler3\\Dirk\\LobbyDialogs.cpp");
// r20-part1: CDownloadDialog::CDownloadDialog 0x43cad0.
S3RE_TEXT(kPatchUsingFtpServer, 0x699b3c, "PATCH: Using FTP server %s");
S3RE_TEXT(kPatchDownloadingPatchfile, 0x699b1c, "PATCH: Downloading Patchfile %s");
S3RE_TEXT(kLpFtp, 0x699b14, "lpFTP");
S3RE_TEXT(kLogonResult, 0x6999a0, "LogonResult %u");  // CLogonStatusDialog::OnPoll
// netdialogs-r16: Menus::CDrawThread::CDrawThread 0x492f50 (the timer's out-of-memory check).
S3RE_TEXT(kNetdialogsFile, 0x69e7e4, "E:\\Siedler3\\Dirk\\netdialogs.cpp");
// r20-part4: Menus::CDrawThread::PromptForCD 0x497040's assert and debug log.
S3RE_TEXT(kNetdialogsInvalidSwitch, 0x69f6fc, "Invalid switch");
// b3-part7: CGameSetupDialog::Validate 0x48abd0 (the computer-count assert, the random map).
S3RE_TEXT(kWrongComputerCount, 0x69f2f4, "Falsche Computerzahl");
S3RE_TEXT(kRandomMapPath, 0x69f2ec, "\\Random");  // one backslash, then Random
S3RE_TEXT(kCdCheck1, 0x69f6ec, "CHECK.1: %i %i");
S3RE_TEXT(kCdCheck2, 0x69f6dc, "CHECK.2: %i %i");
S3RE_TEXT(kCdCheck3, 0x69f6c8, "CHECK.3: %i %i %i");
S3RE_TEXT(kCdCheck4, 0x69f6b4, "CHECK.4: %i %i %i");
S3RE_TEXT(kVideoErrorFormat, 0x69f674, "%s (Error code %i)");  // CDrawThread::OnGameEnded
S3RE_TEXT(kIntroVideoFile, 0x69f688, "01_00_00.dat");  // the intro video, CDrawThread::Update
S3RE_TEXT(kNoDefaultForState, 0x69f698, "No default for this state");  // CDrawThread::SetActualScreen
S3RE_TEXT(kActualScreenPtr, 0x69f664, "lpActualScreen");  // CDrawThread::SetActualScreen
// lobby-r16: CUDPSession::AddSender 0x5ee8a0 / Receive 0x5ee5d0 (out-of-memory checks).
S3RE_TEXT(kLpAddr, 0x7a2b24, "lpAddr");
S3RE_TEXT(kLplpFrom, 0x7a2b18, "*lplpFrom");
S3RE_TEXT(kLpEventFile, 0x69c6b8, "lpEventFile");
S3RE_TEXT(kNetEventRecorded, 0x69d1e0, "NET: Event recorded at ExecuteStep: %u");
S3RE_TEXT(kNetEventQueued, 0x69cab0, "NET: Event queued for ExecuteStep: %u");
S3RE_TEXT(kParamsDestroyPlayer, 0x699608, "PARAMS: DestroyPlayer %i %i %i");
// netdialogs-r17: the MCI commands of Menus::PlayBriefingAudio / StopBriefingAudio.
S3RE_TEXT(kMciOpen, 0x69f73c, "open ");
S3RE_TEXT(kMciAliasBriefing, 0x69f724, " alias siedler3briefing");
S3RE_TEXT(kMciPlayBriefing, 0x69f70c, "play siedler3briefing");
S3RE_TEXT(kMciStopBriefing, 0x69f75c, "stop siedler3briefing");
S3RE_TEXT(kMciCloseBriefing, 0x69f744, "close siedler3briefing");
// netdialogs-r17: Menus::priv::CDrawer::StopVideo 0x498d60.
S3RE_TEXT(kVideoAlias, 0x69f820, "test");
S3RE_TEXT(kStopAvi, 0x69f868, "STOPAVI");
S3RE_TEXT(kMciCloseWait, 0x69f858, "close %s wait");
S3RE_TEXT(kStopAviEnd1, 0x69f848, "STOPAVI end 1");
S3RE_TEXT(kStopAviEnd2, 0x69f838, "STOPAVI end 2");
S3RE_TEXT(kStopAviEnd3, 0x69f828, "STOPAVI end 3");
// b3-part6: Menus::priv::CDrawer::PlayVideo 0x4988d0.
S3RE_TEXT(kMciOpenAviVideo, 0x69f804, "open AVIVideo!%s alias %s");
S3RE_TEXT(kMciWindowHandle, 0x69f7f0, "window %s handle %u");
S3RE_TEXT(kMciStatusWindowHandle, 0x69f7d8, "status %s window handle");
S3RE_TEXT(kMciPlayWindowNotify, 0x69f7c0, "play %s window notify");
S3RE_TEXT(kMciResultLog, 0x69f7b4, "MCI: %i %s");
S3RE_TEXT(kMenuDrawInitDone, 0x69f608, "Menus::CDrawThread: Initialisierung abgeschlossen");
S3RE_TEXT(kVerifyGetCursorPosCursor, 0x69f774, "::GetCursorPos (&pCursor)");
S3RE_TEXT(kVerifyClientToScreenMain, 0x69f790, "::ClientToScreen (hMainWindow, &p)");
// netdialogs-r17: CMainMenu::OnHelpButton 0x4763c0.
S3RE_TEXT(kManualFolder, 0x69e85c, "Manual");
S3RE_TEXT(kManualPage, 0x69e84c, "Manual\\main.htm");
S3RE_TEXT(kManualViewer, 0x69e838, "Manual\\iviewp32.exe");
S3RE_TEXT(kTipsFolder, 0x69e830, "Tips");
S3RE_TEXT(kTipsPage, 0x69e820, "Tips\\main.htm");
S3RE_TEXT(kTipsViewer, 0x69e80c, "Tips\\iviewp32.exe");
S3RE_TEXT(kVerbOpen, 0x69e804, "open");
// session-r17: CPlayerIndex open / answer (net/protocol_lifetime.cpp)
S3RE_TEXT(kLpProtocol, 0x7a1854, "lpProtocol");
// CLMMessageBlock::GetSize 0x601550
S3RE_TEXT(kDataLengthAtMostUshrtMax, 0x7a35a4, "data.Length () <= USHRT_MAX");
// CPlayerProtocol::Close 0x604790
S3RE_TEXT(kInvalidProtocolState, 0x7a3adc, "Invalid state");
// CPlayerProtocol::ReceivedOpenConnection 0x605e90 (the reparse error's message)
S3RE_TEXT(kReceivedOpenConnection, 0x7a3cf0, "CPlayerProtocol::ReceivedOpenConnection");
// CLobbyProtocol::AdjustPlayerTimeout 0x6091c0
S3RE_TEXT(kIsPlayerContained, 0x7a4010, "IsPlayerContained (lpPlayer)");
// CPlayerProtocol::ReceivedCloseConnection 0x606050
S3RE_TEXT(kStateOpenOrCloseMe, 0x7a3d18, "(state == iStateOpen) || (state == iStateCloseMe)");
// lobbyclient-r17: CLobbySession::vf00_sub48 (net/lobby_session_logout.cpp)
S3RE_TEXT(kDroppedBytes, 0x7a1ca8, "Dropped %u bytes to %s");
S3RE_TEXT(kSearchingLobbyServer, 0x7a1a68, "Searching Lobby Server at %s");
S3RE_TEXT(kNetCloseSession, 0x69d33c, "NET: CloseSession");
S3RE_TEXT(kNetOnDeletePlayer, 0x69d50c, "NET: OnDeletePlayer mit Id %x");
S3RE_TEXT(kNetDeletingDelSyncEntry, 0x69d4e0, "NET: Deleting Del-Sync entry for dpid %x");
S3RE_TEXT(kLobGetPlayerFromId5, 0x69d4c8, "LOB: GetPlayerFromId.5");
S3RE_TEXT(kNetNames, 0x69d35c, "NET: Names %s %s");
// netb-r17: ~CNetThread's statistics (padded with spaces in the binary)
S3RE_TEXT(kNetStatistics, 0x69c9ec, "NET: Statistics");
S3RE_TEXT(kNetStatPacketsReceived, 0x69c9c4, "NET: iPacketsReceived:              %u");
S3RE_TEXT(kNetStatBytesReceived, 0x69c99c, "NET: iBytesReceived:                %u");
S3RE_TEXT(kNetStatBytesSent, 0x69c974, "NET: iBytesSent:                    %u");
S3RE_TEXT(kNetStatChecksumFailures, 0x69c94c, "NET: iChecksumFailures              %u");
S3RE_TEXT(kNetStatCurrentStepsSent, 0x69c924, "NET: iCurrentStepsSents             %u");
S3RE_TEXT(kNetStatRequestsReceived, 0x69c8fc, "NET: iRequestsReceived:             %u");
S3RE_TEXT(kNetStatAnnouncesReceived, 0x69c8d4, "NET: iAnnouncesReceived:            %u");
S3RE_TEXT(kNetStatAcknowledgesReceived, 0x69c8ac, "NET: iAcknowledgesReceived:         %u");
S3RE_TEXT(kNetStatMultipleRequests, 0x69c884, "NET: iMultipleRequestsReceived:     %u");
S3RE_TEXT(kNetStatMultipleAnnounces, 0x69c85c, "NET: iMultipleAnnouncesReceived:    %u");
S3RE_TEXT(kNetStatMultipleAcknowledges, 0x69c834, "NET: iMultipleAcknowledgesReceived: %u");
S3RE_TEXT(kNetStatLogicPaused, 0x69c80c, "NET: iLogicPaused:                  %u");
S3RE_TEXT(kNetStatLogicCurrentSteps, 0x69c7e4, "NET: iLogicCurrentStepsReceived:    %u");
S3RE_TEXT(kColon, 0x69748c, ":");  // the lobby's address text, lobby_address_text.cpp
S3RE_TEXT(kDownloadProgressFormat, 0x699b58, "%s %i %s %i %s");  // CDownloadDialog's poll, CLobbyDialog::OnIdle
S3RE_TEXT(kLobbyErrorFormat, 0x69a3f0, "Lobbyfehler #%i");  // CLobbyDialog::OnIdle
S3RE_TEXT(kOptionDebug, 0x696464, "-debug");  // ParseCommandLine
S3RE_TEXT(kOptionNetMon, 0x69645c, "-netmon");  // ParseCommandLine
S3RE_TEXT(kOptionRecord, 0x696454, "-record");  // ParseCommandLine
S3RE_TEXT(kOptionPlay, 0x69644c, "-play");  // ParseCommandLine
S3RE_TEXT(kOptionDemo, 0x696444, "-demo");  // ParseCommandLine
S3RE_TEXT(kOptionDetach, 0x69643c, "-detach");  // ParseCommandLine
S3RE_TEXT(kOptionNoDetach, 0x696430, "-nodetach");  // ParseCommandLine
S3RE_TEXT(kOptionNoPatch, 0x696424, "-nopatch");  // ParseCommandLine
S3RE_TEXT(kOptionHelp, 0x69641c, "-help");  // ParseCommandLine
S3RE_TEXT(kHelpTitle, 0x69640c, "Siedler3 Hilfe");  // ParseCommandLine
S3RE_TEXT(kHelpHelp, 0x6963dc, "  -help      : Zeigt diesen Hilfebildschirm an");  // ParseCommandLine
S3RE_TEXT(kHelpNoPatch, 0x696390,
          "  -nopatch   : In der Registry eingetragene Patches werden nicht ausgef\374hrt");  // ParseCommandLine
S3RE_TEXT(kHelpDetach, 0x696310,
          "  -detach    : Kopiert alle Dateien ins Swapfile unabh\344ngig vom Ursprungsmedium (default: nur von CD oder Netzwerk kopieren)");  // ParseCommandLine
S3RE_TEXT(kHelpNoDetach, 0x6962b0,
          "  -nodetach  : Kopiert nie Dateien ins Swapfile (default: nur von CD oder Netzwerk kopieren)");  // ParseCommandLine
S3RE_TEXT(kHelpVersion, 0x696278, "  -version   : Zeigt die Versions- und Buildnummern an");  // ParseCommandLine
S3RE_TEXT(kHelpDemo, 0x696234, "  -demo      : \334berspringt die Men\374s und versteckt den Mauszeiger");  // ParseCommandLine
S3RE_TEXT(kHelpPlay, 0x696204, "  -play      : Spielt den Film Siedler3.evt ab");  // ParseCommandLine
S3RE_TEXT(kHelpRecord, 0x6961c0, "  -record    : Zeichnet einen Film unter dem Namen Siedler3.evt auf");  // ParseCommandLine
S3RE_TEXT(kHelpNetMon, 0x696180, "  -netmon    : Schreibt ziemlich viel Netztraffic in trace.lis");  // ParseCommandLine
S3RE_TEXT(kHelpDebug, 0x696144, "  -debug     : Setzt die wichtigsten Timeouts auf INFINITE");  // ParseCommandLine
S3RE_TEXT(kHelpCdAudio, 0x6960e4,
          "  -cdaudioXY : Spielt den Audiotrack XY ab (Achtung: kein Looping und immer 2-stellig angeben)");  // ParseCommandLine
S3RE_TEXT(kNetOnLogicCurrentStep, 0x69cb80, "NET: OnLogicCurrentStep: %u max: %u");
S3RE_TEXT(kNetOnLogicRequest, 0x69cbd4, "NET: OnLogicRequest %i %i");
S3RE_TEXT(kNetLogicRequestBuffered, 0x69cba4, "NET: LogicRequest buffered due to TTP");
S3RE_TEXT(kLpNew, 0x69cbcc, "lpNew");  // an out-of-memory assertion text; also OnNetRequest 0x46c8d0
S3RE_TEXT(kNetUnsentAnnounces, 0x69cb0c, "NET: Did not send %i accounces");
S3RE_TEXT(kNetBundleServerLog, 0x69cad8, "NET: BundleNetDataServer Step: %i Size: %i  TTP: %i");
S3RE_TEXT(kNetBundleClientLog, 0x69cb2c, "NET: BundleNetDataClient %i %i");
// r18-part5: CTCPConnectionShortcut's names
S3RE_TEXT(kConfiguredInternetConnection, 0x79ef70, "Configured Internet Connection");
S3RE_TEXT(kInternetConnectionTo, 0x79ef90, "Internet connection to ");
// r18-part2: CLobbyDialog::OpenPrivateChat 0x44aba0.
S3RE_TEXT(kWaitingForAnswer, 0x69a588, "Warte auf Antwort");
S3RE_TEXT(kNoFreePrivateChat, 0x69a56c, "No free private chat slot");
// r18-part7: CLMGeneric::ReadDwordList 0x603580 (net/lobby_read_dword_list.cpp)
S3RE_TEXT(kSizeIsDwords, 0x7a390c, "(GetSize () - sizeof (MsgHeader)) % sizeof (unsigned int) == 0");
// r18-part7: Lobby_HideGroup 0x5dbb60 (net/lobby_hide_group.cpp)
S3RE_TEXT(kVisibleGroupsContains, 0x7a229c, "vVisibleGroups.contains (group)");
// r18-part7: CPlayerProtocol::TakeInSequence 0x605a40 (net/protocol_take_in_sequence.cpp)
S3RE_TEXT(kMsgIdBelowMax, 0x7a3cb0, "msgid < UINT_MAX");
// r18-part7: the user description data getters 0x5eae00 / 0x5ebbb0 (net/lobby_user_description_data.cpp)
S3RE_TEXT(kUserDescriptionFits, 0x7a28ac, "GetSize () >= pos + GetUserDescriptionDatasize ()");
// r18-part7: Lobby::CLMIdList::GetIds 0x5e9b70 (net/lobby_read_id_list.cpp)
S3RE_TEXT(kIdListHasCount, 0x7a280c,
          "GetSize () >= sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (unsigned int)");
S3RE_TEXT(kIdListSizeMatches, 0x7a27a0,
          "GetSize () == sizeof (MsgHeader) + sizeof (unsigned int) + sizeof (int) + entries * sizeof (unsigned int)");
// r18-part7: CLMMessageHandler::OnInvalidMessage 0x603c20 (net/lobby_invalid_message.cpp)
S3RE_TEXT(kInvalidMessage, 0x7a3a00, "Invalid message %u");
// r18-part4: CNetSession::SyncPlayerList (0x471a60)
S3RE_TEXT(kNetClearingSyncEntry, 0x69d770, "NET: Clearing Sync entry %x %u");
S3RE_TEXT(kNetAddingAddSync, 0x69d730, "NET: Adding Add-Sync entry for dpid %x");
S3RE_TEXT(kNetAddingDelSync, 0x69d708, "NET: Adding Del-Sync entry for dpid %x");
// r18-part4: CNetThread::OnNetAcknowledge (0x46d190)
S3RE_TEXT(kNetOnNetAcknowledge, 0x69cd30, "NET: OnNetAcknowledge %i %i %i");
S3RE_TEXT(kNetAcknowledgeRefused, 0x69cd04, "NET: Acknowledge due to TTP not accepted");
// r18-part4: CNetThread::OnNetExecuteTo (0x46d370)
S3RE_TEXT(kNetExecuteTo, 0x69cd90, "NET: ExecuteTo: %u");
S3RE_TEXT(kNetReq2Null, 0x69cd78, "NET: req2 == NULL");
S3RE_TEXT(kNetExecuteToRefused, 0x69cd50, "NET: ExecuteTo due to TTP not accepted");
S3RE_TEXT(kReq, 0x69cd8c, "req");  // its out-of-memory throw
// r18-part4: CNetThread::OnPingTimeReceived (0x46ec90)
S3RE_TEXT(kNetPingTimeReceived, 0x69d1a0, "NET: Ping time received %u, %u");
S3RE_TEXT(kNetTimingsAdapted, 0x69d138,
          "NET: Timings angepa\337t an Spieler %i mit Ping von %u. Latency: %u, Stepahead: %u, TransferRate: %u...%u");
// r18-part4: CNetThread::OnNetRequest (0x46c8d0)
S3RE_TEXT(kNetOnNetRequest, 0x69cc30, "NET: OnNetRequest %i %i %i");
S3RE_TEXT(kNetRequestRefused, 0x69cbf0, "NET: Request due to TTP not accepted");
S3RE_TEXT(kNetAnnounce, 0x69cc18, "NET: Announce %u, %u");
S3RE_TEXT(kLpFromIsServer, 0x7a1d78, "lpFrom == lpServer");  // CLobbySession's handlers' ASSERT
S3RE_TEXT(kNotVisibleGroup, 0x7a2278, "! vVisibleGroups.contains (group)");  // CGroup::AddVisibleGroup's ASSERT
S3RE_TEXT(kIndexFound, 0x7a1df4, "index != -1");  // CLobbySession's handlers' ASSERT
S3RE_TEXT(kLogRemoveGroupFromGroup, 0x7a205c, "LOB: OnRemoveGroupFromGroup %i %i");
S3RE_TEXT(kLogChatPartnerLeftGroup, 0x7a2080, "LOB: PrivateChat partner left the group %i %i");  // OnRemovePlayerFromGroup
S3RE_TEXT(kJoinedGroupsContain, 0x7a1f70, "vJoinedGroups.contains (lpMsg->GetGroupId ())");  // OnChatMessage's ASSERT
S3RE_TEXT(kGroupMemberContains, 0x7a1f3c, "group.GetMember ().contains (lpMsg->GetPlayerId ())");  // OnChatMessage's ASSERT
S3RE_TEXT(kLogDroppingChat, 0x7a1f18, "LOBBY: Dropping chatmessage from %i");  // OnChatMessage
S3RE_TEXT(kPrivateChatsContain, 0x7a1ee8, "vPrivateChats.contains (lpMsg->GetPlayerId ())");  // OnChatMessage's ASSERT
S3RE_TEXT(kChatAddressIsSender, 0x7a1ec8, "chat.GetAddress () == lpFrom");  // OnChatMessage's ASSERT
S3RE_TEXT(kChatPartnerIsSender, 0x7a1e8c, "chat.GetPlayer ().GetPlayerId () == lpMsg->GetPlayerId ()");  // OnChatMessage's ASSERT
S3RE_TEXT(kNotJoinedGroupsContain, 0x7a202c, "! vJoinedGroups.contains (lpMsg->GetGroupId ())");  // OnAddGroupToGroup's ASSERT
S3RE_TEXT(kGroupIdIsZero, 0x7a2010, "lpMsg->GetGroupId () == 0");  // OnAddGroupToGroup's ASSERT
S3RE_TEXT(kMemberIndexValid, 0x7a1fec, "i < group.GetMember ().entries ()");  // OnAddGroupToGroup's ASSERT
S3RE_TEXT(kNotPrivateChatsContain, 0x7a1fb8, "! vPrivateChats.contains (player.GetPlayerId ())");  // OnAddGroupToGroup's ASSERT
S3RE_TEXT(kFoundOrNoServerOrServer, 0x7a1e58, "found || (lpServer == NULL) || (lpServer == lpFrom)");  // OnResult's ASSERT that a result comes from a private chat partner, no server or the server
S3RE_TEXT(kLogResult, 0x7a1e48, "LOB: Result %i");  // OnResult's DebugLog of the result code
S3RE_TEXT(kLogonRetvalPending, 0x7a1e2c, "LogonRetval == LogonPending");  // (OnResult's ASSERT that a logon is pending (+0x118 == 3))
S3RE_TEXT(kLobbyServer, 0x7a1e1c, "bLobbyServer");  // (OnResult's ASSERT that the session talks to a lobby server (+0x115))
S3RE_TEXT(kLogAcceptPrivateChat, 0x7a1e00, "LOB: Accept private chat %i");  // OnResult's DebugLog of an accepted private chat
S3RE_TEXT(kChatIndexAddressIsSender, 0x7a1dc4, "vPrivateChats [index].GetAddress () == lpFrom");  // OnResult's ASSERT that the private chat's address is the sender
S3RE_TEXT(kChatIndexNotAccepted, 0x7a1da0, "! vPrivateChats [index].Accepted ()");  // OnResult's ASSERT that the private chat is not accepted yet
S3RE_TEXT(kLogUnknownResult, 0x7a1d8c, "Unknown result %i");  // OnResult's DebugLog of an unknown result code
S3RE_TEXT(kProtocolPending, 0x7a1d40, "bProtocolPending");  // CLobbySession::vf22_sub48's ASSERT
S3RE_TEXT(kNotAnswerReceived, 0x7a1d24, "! bProtocolAnswerReceived");  // vf22_sub48's ASSERT
S3RE_TEXT(kIndexServer, 0x7a1d68, "bIndexServer");  // CLobbySession::vf29_sub48's ASSERT
S3RE_TEXT(kNoServer, 0x7a1d54, "lpServer == NULL");  // vf29_sub48's ASSERT
S3RE_TEXT(kLogChatResponse, 0x7a1fa0, "LOB: Chat Response: %s");  // CLobbySession::vf18_sub48
S3RE_TEXT(kLogConnectionClosed, 0x7a1cc0, "ConnectionClosed %s %i %i");  // CLobbySession::OnConnectionClosed
S3RE_TEXT(kMapSubfolder, 0x69e7d4, "\\Map\\");  // CMainMenu::OnTutorialButton's map path
S3RE_TEXT(kLpMap, 0x69e7dc, "lpMap");  // CMainMenu::OnTutorialButton's out-of-memory check
// r19-part7: Lobby::CLMMessageBlock::GetMessages 0x601810 (protocol_block_messages.cpp)
S3RE_TEXT(kDataLengthRoomForHeader, 0x7a3788, "data.Length () - iPos >= 4");
S3RE_TEXT(kInvalidMessageLengthNoHeader, 0x7a374c,
          "Ung\374ltige L\344nge der Nachricht (kein Platz f\374r Header) %i %i");
S3RE_TEXT(kPosWithinDataLength, 0x7a3734, "iPos <= data.Length ()");
S3RE_TEXT(kLobInvalidMessageLength, 0x7a36ec, "LOB: Ung\374ltige L\344nge der Nachricht");
S3RE_TEXT(kLobMessageIdSize, 0x7a36d4, "LOB: Message %i Size %i");
S3RE_TEXT(kLobMessageDumpFollows, 0x7a36ac, "LOB: Nun folgt ein Dump der Nachricht");
S3RE_TEXT(kLobDumpByte, 0x7a36a0, "DUMP: %i %x");
// r19-part7: CPlayerProtocol::ReceivedAcknowledge 0x6051d0 (protocol_received_ack.cpp)
S3RE_TEXT(kNonAckContainsMsgid, 0x7a3c8c, "vNonAckMessages.contains (msgid)");
S3RE_TEXT(kInvalidId, 0x7a3c7c, "Ung\374ltige ID %i");
S3RE_TEXT(kMapWildcard, 0x69b760, "*");  // CheckMapChecksum 0x45dff0: a pattern's wildcard
S3RE_TEXT(kInvalidMapChecksum, 0x69b72c, "DLG: Invalid map checksum. Map: %x  Expected: %x");  // 0x45dff0
S3RE_TEXT(kCloseParenthesisSpace, 0x69a8ac, ") ");  // (CLobbyManager::CreateChatGroup 0x4542c0: "(user) name")
S3RE_TEXT(kInvalidZoneCapital, 0x69a8b4, "Invalid Zone");  // CLobbyManager::HostGame 0x454780's ASSERT
// r19-part1: CLogonDialog::LogOn 0x43a130 (the status dialog's out-of-memory check).
S3RE_TEXT(kLpStatusDialog, 0x699758, "lpStatusDialog");
// r19-part5
S3RE_TEXT(kLpInput, 0x69f5e0, "lpInput");  // CMessageBox::CMessageBox's ASSERT
S3RE_TEXT(kInvalidDirectory, 0x69eec8, "Invalid directory");  // CMapSelectDialog::SetCurrentMap's ASSERT
// r20-part5: the lobby message readers (net/lobby_message18_lists.cpp, ...)
S3RE_TEXT(kPosBelowSize, 0x7a278c, "pos < GetSize ()");
S3RE_TEXT(kIBelowLength, 0x7a234c, "i < length");
// r20-part5: CLobbySession::OnMessage14 / OnClanLogon (vf32/vf33_sub48)
S3RE_TEXT(kLpPlayerIsNull, 0x7a20b0, "lpPlayer == NULL");  // their ASSERT
S3RE_TEXT(kLogClanLogon, 0x7a20c4, "CLAN-logon: %i %s");

// r20-part5: CLobbySession::CLobbySession (0x5c4930)
S3RE_TEXT(kLpGuard, 0x7a1880, "lpGuard");  // ThrowOutOfMemory
S3RE_TEXT(kLpHelperThread, 0x7a1844, "lpHelperThread");  // ThrowOutOfMemory
S3RE_TEXT(kLogSocketInitFailed, 0x7a1860, "LOB: Fehler beim SocketInit %i");

// r20-part5: CLobbySession::GetLobbyServer (0x5c5730)
S3RE_TEXT(kGetLobbyServer, 0x7a1a3c, "LobbyClient::CLobbySession::GetLobbyServer");

// r20-part5: CLobbySession::SendChatMessage (0x5c62b0)
S3RE_TEXT(kSlash, 0x69c014, "/");  // the chat command prefix in SendChatMessage; the FTP path separator in CFTPThread
S3RE_TEXT(kChatSpaceRun, 0x7a1a88, "     ");  // five spaces

// r21-part2: CLobbySession::IgnorePlayer (0x5c8630, net/lobby_ignore_player.cpp)
S3RE_TEXT(kLogIgnoringPlayer, 0x7a1c00, "LOBBY: Ignoring Player %s");
S3RE_TEXT(kLogIgnoringPlayerFlag, 0x7a1be0, "LOBBY: Ignoring Player %s %i");
S3RE_TEXT(kLogIgnoringPlayerId, 0x7a1bc0, "LOBBY: Ignoring Player %i %s %i");
S3RE_TEXT(kIgnoringAllFrom, 0x7a1b98, "Ignoring all chat messages from player ");
S3RE_TEXT(kNoLongerIgnoring, 0x7a1b68, "No longer ignoring chat messages from player ");
S3RE_TEXT(kIgnorePlayerPrefix, 0x7a1b58, "Ignore: Player ");
// r21-part2: the chat log, AddChatMessage 0x5cbd00 / ToggleChatLog 0x5c8e50 (net/lobby_chat_log.cpp)
S3RE_TEXT(kChatNone, 0x7a1ca0, "None");  // a chat line's group / sender before they are known
S3RE_TEXT(kChatLogFile, 0x7a1c7c, "Chatlog.txt");
S3RE_TEXT(kNewChatSession, 0x7a1c6c, "New Chatsession");
S3RE_TEXT(kServerName, 0x7a1c44, "[Server]");  // the sender of a line with sender id 0
S3RE_TEXT(kSpaceBracket, 0x7a1c40, " [");
S3RE_TEXT(kBracketSpace, 0x7a1c3c, "] ");
S3RE_TEXT(kPidName, 0x7a1c50, "[PID %u]");
S3RE_TEXT(kBacklogStart, 0x7a1c5c, "Backlog start: ");
S3RE_TEXT(kBacklogEnd, 0x7a1c30, "Backlog end");
S3RE_TEXT(kChatLogOff, 0x7a1c88, "Chat log deactivated");
S3RE_TEXT(kChatLogOn, 0x7a1c1c, "Chat log activated");
// r21-part2: CLobbySession::GetPatchInfos (net/lobby_patch_infos.cpp)
S3RE_TEXT(kLobbyGetPatchInfos, 0x7a18f8, "Lobby::priv::CLobbySession::GetPatchInfos");
S3RE_TEXT(kLobbyClientGetPatchInfos, 0x7a18c8, "LobbyClient::priv::CLobbySession::GetPatchInfos");
S3RE_TEXT(kSearchingIndexServer, 0x7a18ac, "Searching Index Server at ");
// r21-part2: CLobbySession::RunChatCommand (net/lobby_chat_command.cpp)
S3RE_TEXT(kIgnoreCommand, 0x7a1b4c, "/IGNORE ");
S3RE_TEXT(kUnignoreCommand, 0x7a1b40, "/UNIGNORE ");
S3RE_TEXT(kChatLogCommand, 0x7a1b34, "/CHATLOG");
S3RE_TEXT(kWhisperCommand, 0x7a1b28, "/WHISPER");
S3RE_TEXT(kWCommand, 0x69a23c, "/W ");
S3RE_TEXT(kMsgCommand, 0x69a234, "/MSG ");
S3RE_TEXT(kLogWhispering, 0x7a1b08, "LOBBY: Whispering to [%s]: [%s]");
S3RE_TEXT(kWhisperingTo, 0x7a1af8, "Whispering to ");
S3RE_TEXT(kWhisperPlayer, 0x7a1ae4, "Whisper: Player ");
S3RE_TEXT(kWhisperInvalidSyntax, 0x7a1abc, "Whisper: Invalid Syntax!");
S3RE_TEXT(kWhisperUsage, 0x7a1a90, "Whisper: Use /whisper [Player]: [Message]");

// r20-part1: GameConfig::ParseCommandLine 0x410da0 (console_config_command_line.cpp)
S3RE_TEXT(kOptionMesse, 0x697508, "-messe");
S3RE_TEXT(kOptionMouse, 0x697500, "-mouse");
S3RE_TEXT(kOptionBlit, 0x6974f8, "-blit");
S3RE_TEXT(kOptionNoAlpha, 0x6974ec, "-noalpha");
S3RE_TEXT(kOptionMap, 0x6974e4, "-map ");
S3RE_TEXT(kDoubleQuote, 0x696b9c, "\"");
S3RE_TEXT(kCfgStartupMap, 0x6974cc, "CFG: StartupMap %s");
S3RE_TEXT(kOptionVersion, 0x6974c0, "-version ");
S3RE_TEXT(kVersionInfosTitle, 0x6974a8, "Siedler3 Version Infos:");
S3RE_TEXT(kVersionLabel, 0x697498, "Version: ");
S3RE_TEXT(kBuildLabel, 0x697490, "Build: ");
S3RE_TEXT(kCfgVersionFilename, 0x697474, "CFG: VersionFilename %s");
// r20-part1: GameSettings::ResolveTeamRequests 0x4360e0 (game_settings_team_requests.cpp)
S3RE_TEXT(kNetPlayerRequest, 0x699650, "NET: Player %i Request from %i to %i");
S3RE_TEXT(kNetPlayerSwitches, 0x699628, "NET: Player %i Switches from %i to %i");
// r20-part1: CConsoleThread::RenameOldMultiplayerMaps 0x406420 (console_map_renaming.cpp)
S3RE_TEXT(kMultiMapFolder, 0x6968cc, "Map\\Multi\\");
// The renamed maps: (old name, new name) pairs.
S3RE_TEXT(kMapRename00, 0x6968b8, "A256-2_Quick3.map");
S3RE_TEXT(kMapRename01, 0x6968a4, "A256-2-Quick3.map");
S3RE_TEXT(kMapRename02, 0x696890, "A320-2_LowRes.map");
S3RE_TEXT(kMapRename03, 0x69687c, "A320-2-LowRes.map");
S3RE_TEXT(kMapRename04, 0x696868, "A448-2_Final.map");
S3RE_TEXT(kMapRename05, 0x696854, "A448-2-Final.map");
S3RE_TEXT(kMapRename06, 0x696840, "A512-4_TheRock.map");
S3RE_TEXT(kMapRename07, 0x69682c, "A512-4-TheRock.map");
S3RE_TEXT(kMapRename08, 0x696818, "A576-6_Marshy.map");
S3RE_TEXT(kMapRename09, 0x696804, "A576-6-Marshy.map");
S3RE_TEXT(kMapRename10, 0x6967f0, "A640-2_Triumph.map");
S3RE_TEXT(kMapRename11, 0x6967dc, "A640-2-Triumph.map");
S3RE_TEXT(kMapRename12, 0x6967c4, "A640-4_DesertXXL.map");
S3RE_TEXT(kMapRename13, 0x6967ac, "A640-4-DesertXXL.map");
S3RE_TEXT(kMapRename14, 0x696798, "A640-4_River.map");
S3RE_TEXT(kMapRename15, 0x696784, "A640-4-River.map");
S3RE_TEXT(kMapRename16, 0x696768, "A640-6_CentralPoint2.map");
S3RE_TEXT(kMapRename17, 0x69674c, "A640-6-CentralPoint2.map");
S3RE_TEXT(kMapRename18, 0x696738, "A640-8_Vulcan.map");
S3RE_TEXT(kMapRename19, 0x696724, "A640-8-Vulcan.map");
S3RE_TEXT(kMapRename20, 0x696710, "448-2-Island 3.map");
S3RE_TEXT(kMapRename21, 0x6966fc, "448-2-island_3.map");
S3RE_TEXT(kMapRename22, 0x6966e8, "448-3-The Peak.map");
S3RE_TEXT(kMapRename23, 0x6966d4, "448-3-the_peak.map");
S3RE_TEXT(kMapRename24, 0x6966c0, "448-4-Island 2.map");
S3RE_TEXT(kMapRename25, 0x6966ac, "448-4-island_2.map");
S3RE_TEXT(kMapRename26, 0x696694, "448-4-X Mountain.map");
S3RE_TEXT(kMapRename27, 0x69667c, "448-4-x_mountain.map");
S3RE_TEXT(kMapRename28, 0x696668, "512-4-Desert X.map");
S3RE_TEXT(kMapRename29, 0x696654, "512-4-desert_x.map");
S3RE_TEXT(kMapRename30, 0x696640, "512-5-La Isla.map");
S3RE_TEXT(kMapRename31, 0x69662c, "512-5-la_isla.map");
S3RE_TEXT(kMapRename32, 0x696610, "512-6-Treasure Island.map");
S3RE_TEXT(kMapRename33, 0x6965f4, "512-6-treasure_island.map");
S3RE_TEXT(kMapRename34, 0x6965dc, "576-2-Benguns Isle.map");
S3RE_TEXT(kMapRename35, 0x6965c4, "576-2-benguns_isle.map");
S3RE_TEXT(kMapRename36, 0x6965b0, "640-4-Island 1.map");
S3RE_TEXT(kMapRename37, 0x69659c, "640-4-island_1.map");
S3RE_TEXT(kMapRenamingStart, 0x696564, "___ ***   Version 1.58/1.59 Map Renaming Start   ***");
S3RE_TEXT(kCheckFileLog, 0x696554, "CheckFile %s");
S3RE_TEXT(kErrorRenamingMap, 0x69652c, "Error renaming map file %s. Code: %i");
S3RE_TEXT(kTargetExistsOrNotCreated, 0x6964f8, "Target file already exists or could not be created");
S3RE_TEXT(kFileNotFoundOrTargetExists, 0x6964d8, "File not found or target exists");
S3RE_TEXT(kRenameErrorReason, 0x6964c0, "   Error %i. Reason: %s");
S3RE_TEXT(kSiedler3Info, 0x6964b0, "Siedler3 Info");
S3RE_TEXT(kRenameOkLog, 0x69649c, "   ***   OK   ***");
S3RE_TEXT(kMapRenamingDone, 0x69646c, "___ ***   Version 1.58 Map Renaming Done   ***");
// r20-part1: CConsoleThread::InstallMissionCDGraphics 0x409270 (console_mission_cd.cpp), shared with RunPatches
S3RE_TEXT(kMissionGfxFile, 0x696ff4, "Gfx\\Siedler3_60.f8007e01f.dat");
S3RE_TEXT(kMissionFilesMissing, 0x696f1c,
          "Some files are missing which are needed to play the \"Settlers III Mission CD\". They will be installed now.\n\nEs fehlen einige Dateien um die \"Siedler III Mission CD\" zu spielen. Sie werden jetzt installiert.");
S3RE_TEXT(kInsertMissionCD, 0x696ebc,
          "Please insert the \"Settlers III Mission CD\"!\n\nBitte legen Sie die \"Siedler III Mission CD\" ein!");
S3RE_TEXT(kMissionCDUpdateFile, 0x696ea8, "S3Update\\S3_60.dat");
S3RE_TEXT(kVerifyCopyMissionFile, 0x696df4,
          "::CopyFile ((Dirk::Globals::config.GetCDDrive (2) + _T(\"S3Update\\\\S3_60.dat\")).c_str (), (Dirk::Globals::sSiedler3Path + _T (\"Gfx\\\\Siedler3_60.f8007e01f.dat\")).c_str (), FALSE)");
S3RE_TEXT(kVerifySetMissionFileAttributes, 0x696d74,
          "::SetFileAttributes ((Dirk::Globals::sSiedler3Path + _T (\"Gfx\\\\Siedler3_60.f8007e01f.dat\")).c_str (), FILE_ATTRIBUTE_NORMAL)");
S3RE_TEXT(kPatchStartConvert, 0x696c28, "PATCH: Starte Convert");
S3RE_TEXT(kVerifyDuplicateHandle, 0x696ba4,
          "::DuplicateHandle (GetCurrentProcess (), GetCurrentProcess (), GetCurrentProcess (), &hProcessHandle, PROCESS_ALL_ACCESS, TRUE, 0)");
S3RE_TEXT(kConvertMode565to555, 0x696b90, "565to555");
S3RE_TEXT(kFileConvertError, 0x696acc,
          "There was an error during execution of FileConvert.exe. Please check if Settlers III is installed correctly (esp. check if there are Update.exe and FileConvert.exe in your Settlers III directory");
S3RE_TEXT(kSiedler3PatchInfo, 0x696ca4, "Siedler3 Patch Info");
S3RE_TEXT(kInstallationCorrupt, 0x696ccc,
          "Your \"Settlers III\" installation is corrupt! Please reinstall the program!\n\nIhre \"Siedler III\" installation ist korrupt. Bitte installieren Sie das Programm erneut!");
S3RE_TEXT(kTheSettlers3, 0x695ed8, "The Settlers III");
// r20-part1: CConsoleThread::EnterState 0x404b60 (console_enter_state.cpp)
S3RE_TEXT(kNoDirectPlay6, 0x695fe8, "DirectPlay 6.0 nicht installiert");
S3RE_TEXT(kLpConsoleQueue, 0x695fb8, "lpConsoleQueue");
S3RE_TEXT(kMainWindowTitle, 0x695fa4, "S3");
S3RE_TEXT(kLpDirectDraw, 0x695f94, "lpDirectDraw");
S3RE_TEXT(kLpMouse, 0x695f48, "lpMouse");
S3RE_TEXT(kLpLobby, 0x695f40, "lpLobby");
S3RE_TEXT(kLpLobbyManager, 0x695f30, "lpLobbyManager");
S3RE_TEXT(kLpNetSession, 0x695f20, "lpNetSession");
S3RE_TEXT(kNoDirectX3, 0x695eec, "DirectX 3.0 nicht installiert");
S3RE_TEXT(kNeedsDirectX3, 0x695ea4, "The Settlers III needs at least DirectX 3.0 to run.");
// r20-part1: CConsoleThread::RunPatches 0x407c30 (console_patch_runner.cpp)
S3RE_TEXT(kZeroText, 0x696cc8, "0");
S3RE_TEXT(kPatchRunLog, 0x696cb8, "PATCH: Run %i");
S3RE_TEXT(kPatchInstallError, 0x696c44,
          "There was an error during the installation of the last update. Try installing the update again?");
S3RE_TEXT(kSettlers3PatchInfo, 0x696ab4, "Settlers III Patch Info");
S3RE_TEXT(kRunFileConvert, 0x6969bc,
          "There is something wrong with your installation. You must run FileConvert.exe to get the update complete.Settlers III is not runnable in the current situation. If you cannot get the situation solved on your own please call the Blue Byte hotline");
S3RE_TEXT(kOneText, 0x6969b8, "1");
S3RE_TEXT(kPatchesFolder, 0x6969ac, "Patches\\");
S3RE_TEXT(kPatchStartPatch, 0x696994, "PATCH: Starte Patch ");
S3RE_TEXT(kUpdateStartError, 0x6968f8,
          "There was an error starting Update.exe. Please check if Settlers III is installed correctly (esp. check if Update.exe is in your Settlers III directory).");
// r20-part1: GameSettings::RemoteSetup 0x4322e0 (game_settings_remote_setup.cpp)
S3RE_TEXT(kNetRemoteSetupMap, 0x699574, "NET: RemoteSetup with Map %s");
S3RE_TEXT(kNetRemoteSetupAmazons, 0x69954c, "NET: RemoteSetup with AmazonsSupport %i");
S3RE_TEXT(kNetRemoteSetupAmazons2, 0x699520, "NET: RemoteSetup with AmazonsSupport %i %i");
S3RE_TEXT(kCfgCounter2, 0x6994ec, "CFG: Counter %i %i");
S3RE_TEXT(kCfgThreeValues, 0x6994dc, "CFG: %i %i %i");
// r20-part1: CConsoleThread::OnStart 0x40b3f0 (console_on_start.cpp)
S3RE_TEXT(kLpMouseTypeChanged, 0x6970c8, "Dirk::Globals::lpMouseTypeChanged");
S3RE_TEXT(kConsoleInitFile, 0x697030, "E:\\Siedler3\\Dirk\\ConsoleInit.cpp");
S3RE_TEXT(kTestRunOn, 0x6970b0, "Siedler3 test run on ");
S3RE_TEXT(kLogRule, 0x697084, "==========================================");  // 42
S3RE_TEXT(kLogVersion, 0x697074, "VERSION %i.%i");
S3RE_TEXT(kLogVersionBuild, 0x697054, "Siedler3 Version %i.%i: (%x,%x)");
// The lobby's chat buttons and their help texts (CLobbyDialog 0x43e800).
S3RE_TEXT(kLobbyHelp, 0x69a22c, "Help");
S3RE_TEXT(kLobbyWhisper, 0x69a224, "Whisper");
S3RE_TEXT(kLobbyIgnore, 0x69a21c, "Ignore");
S3RE_TEXT(kLobbyHelpTip, 0x69a1f8, "Shows a help about chat commands");
S3RE_TEXT(kLobbyWhisperTip, 0x69a1dc, "/whisper playername: text");
S3RE_TEXT(kLobbyIgnoreTip, 0x69a1c8, "/ignore playername");
// r20-part3
S3RE_TEXT(kNetCorrectExecuteTo, 0x69cf34, "NET: CorrectExecuteTo: %u");
S3RE_TEXT(kNetTtpDeactivated, 0x69cf1c, "NET: TTP deactivated");
S3RE_TEXT(kNetRequestsRetransmitted, 0x69cefc, "NET: %u Requests retransmitted");
S3RE_TEXT(kNetLocalPlayerNotActive, 0x69d104, "NET: ACHTUNG, der lokale Spieler ist nicht aktiv %i");
S3RE_TEXT(kNetPlayerHasLeft, 0x69d0e0, "NET: player %u has left the game");
S3RE_TEXT(kNetAnnouncesPending, 0x69d0c4, "NET: %u announces pending");
S3RE_TEXT(kNetNowAnnouncesPending, 0x69d0a4, "NET: now %u announces pending");
S3RE_TEXT(kNetFirstForStep, 0x69d08c, "NET: first for step %u");
S3RE_TEXT(kNetNoAck, 0x69d054, "NET: NoAck %i: (%i %i) %i %i %i %i %i %i %i %i %i %i");
S3RE_TEXT(kNetTtpActivated, 0x69cffc, "NET: TTP activated");
S3RE_TEXT(kNetEventPlaybackStopped, 0x69cfc8, "NET: EventPlayback stopped due to lost timeserver");
S3RE_TEXT(kNetNoPlayersMayJoin, 0x69cfa0, "Es d\374rfen keine Spieler hinzustossen");
S3RE_TEXT(kNetNoTimeServer, 0x69cf88, "NET: No TimeServer %i");
S3RE_TEXT(kNetNewTimeServer, 0x69cf64, "NET: Ich bin der neue TimeServer");
S3RE_TEXT(kNetNewHostSent, 0x69cf50, "NET: NewHost sent");
S3RE_TEXT(kNetKillPlayerDuringGameStart, 0x69d4a0, "NET: Sende KillPlayer during GameStart");
S3RE_TEXT(kNetGetPlayerFromIdOnAddPlayer1, 0x69d478, "NET: GetPlayerFromId in OnAddPlayer.1");
S3RE_TEXT(kNetOnAddPlayer, 0x69d45c, "NET: OnAddPlayer mit Id %x");
S3RE_TEXT(kNetDeletingAddSync, 0x69d430, "NET: Deleting Add-Sync entry for dpid %x");
S3RE_TEXT(kLobGetPlayerFromId1_5, 0x69d414, "LOB: GetPlayerFromId.1.5");
S3RE_TEXT(kNetSendingGameSetup, 0x69d3fc, "NET: Sending GameSetup");
S3RE_TEXT(kLobGetPlayerFromId3, 0x69d3e4, "LOB: GetPlayerFromId.3");
S3RE_TEXT(kNetKillPlayerGameFull, 0x69d3bc, "NET: Sende KillPlayer wegen GameFull");
S3RE_TEXT(kNetLeavingOnAddPlayer, 0x69d3a0, "NET: Leaving OnAddPlayer");
S3RE_TEXT(kLobGetPlayerFromId4, 0x69d388, "LOB: GetPlayerFromId.4");
S3RE_TEXT(kLobGetPlayerFromId2, 0x69d370, "LOB: GetPlayerFromId.2");
S3RE_TEXT(kNetReceivedGameSetup, 0x69d5ec, "NET: Received GameSetup");
S3RE_TEXT(kNetRequestingNetId, 0x69d5d0, "NET: Requesting NetId %i");
S3RE_TEXT(kNetKillPlayerReceived, 0x69d5b4, "NET: KillPlayer received");
S3RE_TEXT(kNetLoadGameInfoReceived, 0x69d598, "NET: LoadGameInfo received");
S3RE_TEXT(kNetSendSlotinfos, 0x69d584, "NET: Send Slotinfos");
S3RE_TEXT(kFtpNoProblems, 0x69c018, "No problems so far");
S3RE_TEXT(kFtpStartDownloading, 0x69c03c, "FTP: Start downloading file %s");
S3RE_TEXT(kFtpThreeStrings, 0x69c02c, "FTP: %s %s %s");
// r21-part1: CFTPThread::Main 0x465520
S3RE_TEXT(kFtpRunEntered, 0x69c1d0, "FTP: Run entered");
S3RE_TEXT(kVerifyDwRetval, 0x69c19c, "dwRetval != 0");  // CFTPThread::Main's VERIFY
S3RE_TEXT(kMenuPrivToolsFile, 0x69c1ac, "E:\\Siedler3\\Dirk\\MenuPrivTools.cpp");
S3RE_TEXT(kVerifyBRetval, 0x69c184, "bRetval");  // CFTPThread::Main's VERIFYs
S3RE_TEXT(kPatchesFolderName, 0x69c194, "Patches");  // the download folder of patches
S3RE_TEXT(kBannerFolderName, 0x69c18c, "Banner");  // the download folder of the lobby banner
S3RE_TEXT(kSiedler3Agent, 0x69c178, "Siedler3");  // the internet agent name
S3RE_TEXT(kFtpConnectionEstablished, 0x69c15c, "FTP: Connection established");
S3RE_TEXT(kFtpConnecting, 0x69c138, "FTP: Connecting to ftp-server %s");
S3RE_TEXT_FROM_GAME(kFtpPatchServer, 0x69c128, 16);  // the patch server's address (an IP address)
S3RE_TEXT(kFtpUsingPassword, 0x69c104, "FTP: Using password protected site");
S3RE_TEXT_FROM_GAME(kFtpPatchUser, 0x69c0e0, 20);  // the patch server's user name
S3RE_TEXT_FROM_GAME(kFtpPatchPassword, 0x69c0f4, 16);  // the patch server's password
S3RE_TEXT(kFtpSessionOpened, 0x69c0cc, "FTP: Session opened");
S3RE_TEXT(kBannerFileName, 0x69c0c0, "Banner.png");
S3RE_TEXT(kFtpFtpingFrom, 0x69c0ac, "FTP: FTPing from ");
S3RE_TEXT(kFtpTo, 0x69c0a4, " to ");
S3RE_TEXT(kFtpFileReceived, 0x69c090, "FTP: File received");
S3RE_TEXT(kPatchInstalledLog, 0x69c05c, "PATCH: File installed in registry with key %i, %s");
S3RE_TEXT(kNetCaughtDPlayException, 0x69bccc, "NET: Caught DPlay-Exception ");
S3RE_TEXT(kNetCreateSessionBegin, 0x69bcec, "NET: CreateSession begin");
S3RE_TEXT(kNetLobbyGamePassword, 0x69bc40, "ein13password");  // the lobby games' DirectPlay password
S3RE_TEXT(kNetClanCreate, 0x69bbd8, "CLAN-Create %i %s");
S3RE_TEXT(kNetLeaveCreateSession, 0x69bca0, "NET: Leave CreateSession with result %x: %s");
S3RE_TEXT(kNetOpenSessionBegin, 0x69bc88, "NET: OpenSession begin");
S3RE_TEXT(kNetOpenSessionStep1, 0x69bc6c, "NET: OpenSession begin.1");
S3RE_TEXT(kNetOpenSessionStep2, 0x69bc50, "NET: OpenSession begin.2");
S3RE_TEXT(kNetOpenSessionStep3, 0x69bc24, "NET: OpenSession begin.3");
S3RE_TEXT(kNetOpenSessionStep4, 0x69bc08, "NET: OpenSession begin.4");
S3RE_TEXT(kNetOpenSessionStep5, 0x69bbec, "NET: OpenSession begin.5");
S3RE_TEXT(kNetOpenSessionStep6, 0x69bbbc, "NET: OpenSession begin.6");
S3RE_TEXT(kNetOpenSessionStep7, 0x69bba0, "NET: OpenSession begin.7");
S3RE_TEXT(kNetOpenSessionStep8, 0x69bb84, "NET: OpenSession begin.8");
S3RE_TEXT(kNetLeaveOpenSession, 0x69bb58, "NET: Leave OpenSession with result %x: %s");
// r20-part2
S3RE_TEXT(kBannerFile, 0x69a4d0, "Banner\\Banner.png");  // CLobbyDialog::LoadBanner
S3RE_TEXT(kLobbyWrongPassword, 0x69a490, "Das Passwort stimmte nicht");
S3RE_TEXT(kLobbyGroupChangeFailed, 0x69a460, "Der Wechsel in die Gruppe hat nicht geklappt");
S3RE_TEXT(kLobbyChatRefused, 0x69a430, "Der angew\344hlte Spieler wollte nicht quatschen");
S3RE_TEXT(kLobbyChatFailed, 0x69a400, "Es gab Probleme mit dem Aufbau des PrivateChat");
S3RE_TEXT(kLobbyPickChatPartner, 0x69a28c, "Zuerst mu\337 ein Spieler f\374r den Chat ausgew\344hlt werden");
S3RE_TEXT(kLobbyChatWithYourself, 0x69a25c, "Willst Du wirklich mit dir selber quatschen?");
S3RE_TEXT(kDash, 0x69a548, "-");  // CLobbyDialog::ShowServerInfo
S3RE_TEXT(kLoadingMessage, 0x69a534, "Loading message...");
S3RE_TEXT(kNoMessageOfTheDay, 0x69a514, "No message of the day present");
S3RE_TEXT(kLobbyBannerLog, 0x69a4f0, "LOBBY: Banner %i %i %s <-> %i %i %s");
S3RE_TEXT(kLpFtpThread, 0x69a4e4, "lpFtpThread");  // ThrowOutOfMemory
S3RE_TEXT(kTwoStrings, 0x69a5c8, "%s %s");  // CLobbyDialog::FillGameList
S3RE_TEXT(kNameAndVersion, 0x69a5b8, "%s (%i.%2i)");  // CLobbyDialog::FillGameList
S3RE_TEXT(kIntSlashInt, 0x69a5b0, "%i/%i");  // CLobbyDialog::FillGameList
S3RE_TEXT(kLeague, 0x69a5a8, "Liga");  // CLobbyDialog::FillGameList
S3RE_TEXT(kClanLeague, 0x69a59c, "Clanliga");  // CLobbyDialog::FillGameList
S3RE_TEXT(kBb, 0x69a568, "BB");  // CLobbyDialog::Refresh
S3RE_TEXT(kServerPrefix, 0x69a54c, "[Server]: ");  // CLobbyDialog::Refresh
S3RE_TEXT(kWhispered, 0x69a558, " [whispered]: ");  // CLobbyDialog::Refresh
S3RE_TEXT(kChatHelp, 0x69a2e8, "/help");  // CLobbyDialog::OnChatCommandButton
S3RE_TEXT(kChatWhisper, 0x69a250, "/whisper ");  // CLobbyDialog::OnChatCommandButton
S3RE_TEXT(kChatIgnore, 0x69a2e0, "/ignore");  // CLobbyDialog::OnChatCommandButton
S3RE_TEXT(kNetFoundSession, 0x79f1b8, "NET: Found session");  // b2-part2: the EnumSessions callback 0x5bc580
S3RE_TEXT(kPaintlibEndOfFile, 0x73355c, "End of file reached while decoding.\n");  // b2-part2: the PNG read callback 0x5a4610
S3RE_WIDE_TEXT(kWideServerPrefix, 0x730ebc, u"[Server]: ");  // b2-part2: PollLobbyChat 0x540f40
S3RE_TEXT(kLobbyStatus, 0x730ea8, "LOBBY: Status %i %i");  // b2-part2: PollLobbyStatus 0x540980
S3RE_TEXT(kLobbyInvalidLadderId, 0x730e80, "LOBBY: Invalid lobby id in liga game %i");  // b2-part2: SendGameStatusToLobby 0x540500
S3RE_TEXT(kLogicSendGameStatus, 0x730d88, "LOGIC: SendGameStatus %i");  // b2-part2: SendGameStatusToLobby 0x540500
S3RE_WIDE_TEXT(kWideInvalidLadderId, 0x730da4,
          u"An invalid player id makes this game not valid for ladder. It will NOT be stored as ladder game on the server");  // b2-part2: 0x540500
S3RE_TEXT(kLobbyWantsToChat, 0x69a2c4, " will mit Dir reden. Ok?");  // CLobbyDialog::OnPrivateChatInvite
S3RE_TEXT(kWhisperCommandSpace, 0x69a244, "/WHISPER ");  // CLobbyDialog::OnChatPlayerCell
// b3-part3: CEventFile::Open (net/event_file_open.cpp).
S3RE_TEXT(kWrongEventFileMode, 0x69f92c, "Falscher EventFileMode");  // CEventFile::Open's assertion
S3RE_TEXT(kFilebufText, 0x69f94c, "filebuf");  // CEventFile::Open's out-of-memory throw
S3RE_TEXT(kEventFileSizesLog, 0x69f944, "%u, %u");  // CEventFile::Open's debug log
S3RE_TEXT(kNetTimeServer, 0x69ca14, "NET: Ich bin der TimeServer");  // CNetThread::OnStart
S3RE_TEXT(kNetPlayerCount, 0x69c9fc, "NET: Spielerzahl: %i");  // CNetThread::OnStart
// c1: Menus::priv::CGameLaunchDialog::OnIdle 0x48e180 (debug log, map label, assert, objective label).
S3RE_TEXT(kDlgErrorLog, 0x69f4d4, "DLG: Error %i %i");
S3RE_TEXT(kRandomMapLabelFormat, 0x69f4c8, "%s %s_%i_%s");
S3RE_TEXT(kInvalidResourceType, 0x69f4b0, "Invalid resourcetype");
S3RE_TEXT(kMinutesClose, 0x69f4a8, " min)");
// c3: CGameSetupDialog::CGameSetupDialog 0x484410 (the map caption, the game name's suffix).
S3RE_TEXT(kKarte, 0x69f264, "Karte");  // the map caption of the game setup dialog
S3RE_TEXT(kGameNameSuffixS, 0x69f25c, "' game");  // after a name ending in 's'
S3RE_TEXT(kGameNameSuffix, 0x69f254, "'s game");
// s5: WinMain 0x45a120 (framework/winmain.cpp)
S3RE_TEXT(kYear2038Refusal, 0x69a8f4,
          "The Settlers III cannot be started after the year 2038 for technical reasons.");
S3RE_TEXT(kLocaleAnsiCodePage, 0x69a8ec, ".ACP");  // (setlocale(LC_ALL, ...))
// s5: CNetThread::OnNetAnnounce 0x46cbd0 (net/net_thread_announce.cpp)
S3RE_TEXT(kNetOnNetAnnounce, 0x69cce4, "NET: OnNetAnnounce %i %i %i %i");
S3RE_TEXT(kNetAnnounceRefused, 0x69cc4c, "NET: Announce due to TTP not accepted");
S3RE_TEXT(kNetLpReq, 0x69ccdc, "lpReq");
S3RE_TEXT(kNetExe, 0x69ccd8, "exe");
S3RE_TEXT(kNetTemp1, 0x69ccd0, "temp1");
S3RE_TEXT(kNetMultipleFalse, 0x69ccb8, "NET: bMultiple == false");
S3RE_TEXT(kNetAnnounceRecorded, 0x69cc80, "NET: OnNetAnnounce: Event recorded at ExecuteStep: %u");
S3RE_TEXT(kNetAck, 0x69cc7c, "ack");
S3RE_TEXT(kNetTemp2, 0x69cc74, "temp2");
// s5: ProtectCD_RunEmbeddedCheck 0x5b2f70 (framework/protect_cd.cpp)
S3RE_TEXT(kKernel32DllUpper, 0x735b48, "KERNEL32.DLL");  // the obfuscation's filler
S3RE_TEXT(kUser32DllUpper, 0x735b3c, "USER32.DLL");
S3RE_TEXT(kShell32DllUpper, 0x735b30, "SHELL32.DLL");
S3RE_TEXT(kGdi32DllUpper, 0x735b24, "GDI32.DLL");
S3RE_TEXT(kProtectCdTempPrefix, 0x735b20, "swp");  // GetTempFileNameA's prefix
// host-ios: the old iostream's number formats and leaders (MSVCIRT).
S3RE_TEXT(kIosNoLeader, 0x65da38, "");  // "" (3 zero bytes: an ostream's empty leader)
S3RE_TEXT(kFormatUnsignedLong, 0x65daec, "%lu");
S3RE_TEXT(kPointerLeader, 0x65daf0, "0x");
S3RE_TEXT(kFormatPointer, 0x65daf4, "%p");
// wip/host-crt: the C runtime's texts (msvc6/host_crt_*.cpp).
S3RE_TEXT(kCrtRuntimeLibrary, 0x65e938, "Microsoft Visual C++ Runtime Library");
S3RE_TEXT(kCrtRuntimeError, 0x65e964, "Runtime Error!\n\nProgram: ");
S3RE_TEXT(kCrtBlankLine, 0x65e960, "\n\n");
S3RE_TEXT(kCrtEllipsis, 0x65e980, "...");
S3RE_TEXT(kCrtUnknownProgram, 0x65e984, "<program name unknown>");
S3RE_TEXT(kCrtAmPm, 0x65de10, "am/pm");  // _store_winword 0x620e0f
S3RE_TEXT(kCrtAP, 0x65de0c, "a/p");
// What the static initializers make string objects from (msvc6/
// static_stub_strings.cpp, static_string_inits.cpp: registry value names,
// file and folder names), used there by address.
S3RE_TEXT(kInitS3Qota1DAT, 0x6959b0, "S3Qota1.DAT");
S3RE_TEXT(kInitSiedler3GameStartEvent, 0x6959bc, "Siedler3GameStartEvent");
S3RE_TEXT(kInitSoftwareBlueByteSiedler310, 0x6959d4, "Software\\BlueByte\\Siedler3\\1.0");
S3RE_TEXT(kInitGeneral, 0x6959f4, "\\General");
S3RE_TEXT(kInitIndexServer, 0x695a00, "\\Index Server");
S3RE_TEXT(kInitPatches, 0x695a10, "\\Patches");
S3RE_TEXT(kInitSingleNumber, 0x695a1c, "SingleNumber");
S3RE_TEXT(kInitPlayername, 0x695a2c, "Playername");
S3RE_TEXT(kInitNoFlip, 0x695a38, "NoFlip");
S3RE_TEXT(kInitNoAlpha, 0x695a40, "NoAlpha");
S3RE_TEXT(kInitWaitVBlank, 0x695a48, "WaitVBlank");
S3RE_TEXT(kInitPatchId, 0x695a54, "PatchId");
S3RE_TEXT(kInitFileName, 0x695a5c, "FileName");
S3RE_TEXT(kInitInstalled, 0x695a68, "Installed");
S3RE_TEXT(kInitInPatch, 0x695a74, "InPatch");
S3RE_TEXT(kInitKeyName, 0x695a7c, "KeyName");
S3RE_TEXT(kInitVersion, 0x695a84, "Version");
S3RE_TEXT(kInitConvert, 0x695a8c, "Convert");
S3RE_TEXT(kInitUpdateExe, 0x695a94, "update.exe");
S3RE_TEXT(kInitS3Exe, 0x695aa0, "s3.exe");
S3RE_TEXT(kInitFileconvertExe, 0x695aa8, "fileconvert.exe");
S3RE_TEXT(kInitGfx, 0x695ab8, "gfx");
S3RE_TEXT(kInitGfxSiedler318F8007e01fDat, 0x695abc, "Gfx\\Siedler3_18.f8007e01f.dat");
S3RE_TEXT(kInitRandom, 0x695adc, "Random");
S3RE_TEXT(kInitSavedGame, 0x695ae4, "Saved Game");
S3RE_TEXT(kInitMutexSiedler3, 0x697014, "MutexSiedler3");
S3RE_TEXT(kInitSystemBackBuffer, 0x697168, "SystemBackBuffer");
S3RE_TEXT(kInitGDIMouse, 0x69717c, "GDIMouse");
S3RE_TEXT(kInitResolution, 0x697188, "Resolution");
S3RE_TEXT(kInitFogSpeed, 0x697194, "FogSpeed");
S3RE_TEXT(kInitScrollMode, 0x6971a0, "ScrollMode");
S3RE_TEXT(kInitScrollSpeed, 0x6971ac, "ScrollSpeed");
S3RE_TEXT(kInitBuildHelp, 0x6971b8, "BuildHelp");
S3RE_TEXT(kInitSoundFormat, 0x6971c4, "SoundFormat");
S3RE_TEXT(kInitCDAudio, 0x6971d0, "CDAudio");
S3RE_TEXT(kInitVideoFormat, 0x6971d8, "VideoFormat");
S3RE_TEXT(kInitIntro, 0x6971e4, "Intro");
S3RE_TEXT(kInitMessageLevel, 0x6971ec, "MessageLevel");
S3RE_TEXT(kInitGameZoneSelection, 0x6971fc, "GameZoneSelection");
S3RE_TEXT(kInitFirstLogon, 0x697210, "FirstLogon");
S3RE_TEXT(kInitFont, 0x69721c, "Font");
S3RE_TEXT(kInitFontSize, 0x697224, "FontSize");
S3RE_TEXT(kInitCLSID, 0x697230, "CLSID\\{0e9f8400-d9a5-11cf-8f4d00804880b189}");
S3RE_TEXT(kInitSeed, 0x69725c, "Seed");
S3RE_TEXT(kInitBannerId, 0x697264, "BannerId");
S3RE_TEXT(kInitBannerSubId, 0x697270, "BannerSubId");
S3RE_TEXT(kInitMission, 0x69727c, "Mission");
S3RE_TEXT(kInitPlus, 0x697284, "Plus");
S3RE_TEXT(kInitGold, 0x69728c, "Gold");
S3RE_TEXT(kInitLanguage, 0x697294, "Language");
S3RE_TEXT(kInitCampaigns, 0x6972a0, "Campaigns");
S3RE_TEXT(kInitCampaignsPlus, 0x6972ac, "CampaignsPlus");
S3RE_TEXT(kInitTipsTricks, 0x6972bc, "Tips&Tricks");
S3RE_TEXT(kInitClanFlag, 0x6972c8, "ClanFlag");
S3RE_TEXT(kInitNewbie, 0x6972d4, "Newbie");
S3RE_TEXT(kInitSiedler3svrBluebyteDe3344, 0x6972dc, "siedler3svr.bluebyte.de:3344");
S3RE_TEXT(kInitSingle, 0x69e6c4, "Single");
S3RE_TEXT(kInitMulti, 0x69e6cc, "Multi");
S3RE_TEXT(kInitUser, 0x69e6d4, "User");
S3RE_TEXT(kInitTutorialT1Map, 0x69e6e8, "Tutorial\\t1.map");
S3RE_TEXT(kInitSingleDemoMap, 0x69e6f8, "Single\\demo.map");

}  // namespace s3re::game::texts
