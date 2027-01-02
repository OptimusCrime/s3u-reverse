package messages

import (
	"encoding/binary"
	"fmt"
	"net/netip"

	"s3re/lobbyserver/protocol"
)

// Lobby message ids (Lobby::CLMMessageHandler::Dispatch 0x5eec50; the
// catalogue in re/lobby_protocol.md 3.1 and 3.2).
const (
	IDGetLobbyServerList    uint8 = 5  // client -> index: no payload
	IDLobbyServerList       uint8 = 6  // index -> client: pairs (address, name)
	IDLogon                 uint8 = 7  // client -> lobby
	IDResult                uint8 = 9  // both ways: code, value
	IDLogout                uint8 = 10 // client -> lobby: no payload
	IDChatMessage           uint8 = 11 // server -> client (CLMMessage11)
	IDAddPlayerToGroup      uint8 = 12 // both ways (client: join a group)
	IDRemovePlayerFromGroup uint8 = 13 // both ways (client: leave a group)
	IDOwnPlayer             uint8 = 14 // lobby -> client: own player id (CLMMessage14)
	IDAddGroupToGroup       uint8 = 15
	IDRemoveGroupFromGroup  uint8 = 16
	IDCheckFileVersion      uint8 = 17 // client -> index
	IDPatchInfo             uint8 = 18 // index -> client (never sent by us)
	IDIDList                uint8 = 20
	IDTextMessage           uint8 = 21
	IDGetTextMessage        uint8 = 22 // client -> lobby
	IDUpdateGroup           uint8 = 25
	IDGroupSettings         uint8 = 26
	IDServerNumbers         uint8 = 27
	IDImageList             uint8 = 28
	IDGetImageList          uint8 = 29 // client -> lobby
	IDChatMessage2          uint8 = 30
	IDGameStatus            uint8 = 31 // client -> lobby
	IDAddGroupToGroup2      uint8 = 32
	IDGroupUpdate2          uint8 = 33
	IDChatCommand           uint8 = 34 // client -> lobby
	IDChatCommandResponse   uint8 = 35
	IDClanLogon             uint8 = 36
	IDAddPlayerToGroupRich  uint8 = 37
	IDAddPlayerToGroupRich2 uint8 = 38
)

// Result codes (CLMResult, id 9; OnResult 0x5cd820, re/lobby_protocol.md 3.3).
const (
	ResultRefusedVersion uint32 = 8   // index: version refused (client error 10)
	ResultUpToDate       uint32 = 9   // index: ok, no patch
	ResultInvalidSerial  uint32 = 7   // lobby: invalid serial (client forgets it)
	ResultLogonOK        uint32 = 102 // lobby: logon ok
)

// LogonProtocolVersion is the leading dword of every CLMLogon (probably the
// protocol version; CLMLogon 0x5e1d50 always writes 14).
const LogonProtocolVersion uint32 = 14

// SecureLogonProtocolVersion is that of our own program towards s3lobby (package service), since everything is
// encrypted: its logon holds no serial number.
const SecureLogonProtocolVersion uint32 = 15

var names = map[uint8]string{
	protocol.IDAcknowledge:   "Acknowledge",
	protocol.IDMinMissingAck: "MinMissingAck",
	protocol.IDMessageID:     "MessageId",
	protocol.IDClose:         "CloseConnection",
	protocol.IDAdjustTimeout: "AdjustConnectionTimeout",
	protocol.IDOpen:          "OpenConnection",
	IDGetLobbyServerList:     "GetLobbyServerList",
	IDLobbyServerList:        "LobbyServerList",
	IDLogon:                  "Logon",
	IDResult:                 "Result",
	IDLogout:                 "Logout",
	IDChatMessage:            "ChatMessage",
	IDAddPlayerToGroup:       "AddPlayerToGroup",
	IDRemovePlayerFromGroup:  "RemovePlayerFromGroup",
	IDOwnPlayer:              "OwnPlayer",
	IDAddGroupToGroup:        "AddGroupToGroup",
	IDRemoveGroupFromGroup:   "RemoveGroupFromGroup",
	IDCheckFileVersion:       "CheckFileVersion",
	IDPatchInfo:              "PatchInfo",
	IDIDList:                 "IdList",
	IDTextMessage:            "TextMessage",
	IDGetTextMessage:         "GetTextMessage",
	IDUpdateGroup:            "UpdateGroup",
	IDGroupSettings:          "GroupSettings",
	IDServerNumbers:          "ServerNumbers",
	IDImageList:              "ImageList",
	IDGetImageList:           "GetImageList",
	IDChatMessage2:           "ChatMessage2",
	IDGameStatus:             "GameStatus",
	IDAddGroupToGroup2:       "AddGroupToGroup2",
	IDGroupUpdate2:           "GroupUpdate2",
	IDChatCommand:            "ChatCommand",
	IDChatCommandResponse:    "ChatCommandResponse",
	IDClanLogon:              "ClanLogon",
	IDAddPlayerToGroupRich:   "AddPlayerToGroup37",
	IDAddPlayerToGroupRich2:  "AddPlayerToGroup38",
}

// Name is the message's name ("Message<id>" when unknown).
func Name(id uint8) string {
	if n, ok := names[id]; ok {
		return n
	}
	return fmt.Sprintf("Message%d", id)
}

// CheckFileVersion (id 17, CLMCheckFileVersion 0x5e8380): the client's
// version check at the index server.
type CheckFileVersion struct {
	Version  uint32 // g_versionNumber 0x6970f0 (version x100)
	Edition  uint32 // g_gfxGroupSet 0x7a7ff8 (meaning inferred)
	Language uint32 // GameConfig +0x28 (meaning inferred)
}

func (m CheckFileVersion) Pack() protocol.Message {
	var w Writer
	return protocol.Message{ID: IDCheckFileVersion, Payload: w.Dword(m.Version).Dword(m.Edition).Dword(m.Language).Bytes()}
}

func UnpackCheckFileVersion(p []byte) (CheckFileVersion, error) {
	r := NewReader(p)
	m := CheckFileVersion{r.Dword(), r.Dword(), r.Dword()}
	return m, r.End()
}

// Result (id 9, CLMResult 0x5e1dd0); the client requires size == 12.
type Result struct {
	Code  uint32
	Value uint32
}

func (m Result) Pack() protocol.Message {
	var w Writer
	return protocol.Message{ID: IDResult, Payload: w.Dword(m.Code).Dword(m.Value).Bytes()}
}

func UnpackResult(p []byte) (Result, error) {
	r := NewReader(p)
	m := Result{r.Dword(), r.Dword()}
	return m, r.End()
}

// GetLobbyServerList (id 5, CLMGetLobbyServerList 0x5e16f0): no payload.
func PackGetLobbyServerList() protocol.Message {
	return protocol.Message{ID: IDGetLobbyServerList, Payload: []byte{}}
}

// ServerEntry is one lobby server in the index server's list.
type ServerEntry struct {
	Address string // "host:port"
	Name    string // shown in the logon dialog; the client logs on to every address of the first name
}

// LobbyServerList (id 6, read by CLMLobbyServerList::GetServers 0x5e1710):
// from abs 4 to the end, pairs of strings (address, name).
type LobbyServerList struct{ Servers []ServerEntry }

func (m LobbyServerList) Pack() protocol.Message {
	var w Writer
	for _, s := range m.Servers {
		w.String(s.Address).String(s.Name)
	}
	return protocol.Message{ID: IDLobbyServerList, Payload: w.Bytes()}
}

func UnpackLobbyServerList(p []byte) (LobbyServerList, error) {
	r := NewReader(p)
	var m LobbyServerList
	for r.Remaining() > 0 && r.Err() == nil {
		m.Servers = append(m.Servers, ServerEntry{r.String(), r.String()})
	}
	return m, r.End()
}

// Logon (id 7, CLMLogon 0x5e1d50): dword 14, name, password, flags, serial.
// Password and serial are secrets: never log or store them.
type Logon struct {
	ProtocolVersion uint32 // 14, or SecureLogonProtocolVersion
	Name            string
	Password        string
	Flags           uint32 // bit 1 new player (probably), bit 2 edition == 1, bit 4 unknown
	Serial          string
}

func (m Logon) Pack() protocol.Message {
	var w Writer
	w.Dword(m.ProtocolVersion).String(m.Name).String(m.Password).Dword(m.Flags).String(m.Serial)
	return protocol.Message{ID: IDLogon, Payload: w.Bytes()}
}

func UnpackLogon(p []byte) (Logon, error) {
	r := NewReader(p)
	m := Logon{ProtocolVersion: r.Dword(), Name: r.String(), Password: r.String(), Flags: r.Dword(), Serial: r.String()}
	return m, r.End()
}

// OwnPlayer (id 14, CLMMessage14, OnMessage14 0x5d7300): the logged-on
// client's own player id; the client requires size == 8 and exactly one
// per logon, after Result 102.
type OwnPlayer struct{ PlayerID uint32 }

func (m OwnPlayer) Pack() protocol.Message {
	var w Writer
	return protocol.Message{ID: IDOwnPlayer, Payload: w.Dword(m.PlayerID).Bytes()}
}

func UnpackOwnPlayer(p []byte) (OwnPlayer, error) {
	r := NewReader(p)
	m := OwnPlayer{r.Dword()}
	return m, r.End()
}

// SockAddr is a sockaddr_in as the client copies it (16 bytes: family 2
// little-endian, port big-endian, IPv4, 8 zero bytes).
type SockAddr struct {
	Family uint16
	Addr   netip.AddrPort
}

func ReadSockAddr(r *Reader) SockAddr {
	b := r.Bytes(16)
	if b == nil {
		return SockAddr{}
	}
	ip := netip.AddrFrom4([4]byte{b[4], b[5], b[6], b[7]})
	return SockAddr{Family: binary.LittleEndian.Uint16(b), Addr: netip.AddrPortFrom(ip, binary.BigEndian.Uint16(b[2:]))}
}

func (s SockAddr) Bytes() []byte {
	b := make([]byte, 16)
	binary.LittleEndian.PutUint16(b, s.Family)
	binary.BigEndian.PutUint16(b[2:], s.Addr.Port())
	a4 := s.Addr.Addr().Unmap().As4()
	copy(b[4:8], a4[:])
	return b
}

// WithObservedAddress replaces an unspecified IPv4 (the client's own
// getsockname address 0.0.0.0, re/lobby_protocol.md 3.1 "Note on
// addresses") by the address its datagrams come from; the port is kept.
func (s SockAddr) WithObservedAddress(observed netip.AddrPort) SockAddr {
	if s.Addr.Addr().IsUnspecified() || !s.Addr.Addr().IsValid() {
		s.Addr = netip.AddrPortFrom(observed.Addr().Unmap(), s.Addr.Port())
	}
	return s
}

// Group flags (the client's CGroup +0x2c; re/lobby_protocol.md 3.2, 6).
const (
	GroupFlagRecord     uint32 = 0x400     // a group record (0x2c bytes) follows the texts
	GroupFlagPassword   uint32 = 0x1000    // joining asks for a password (CLobbyDialog::JoinGroupAt)
	GroupFlagData       uint32 = 0x40000   // a sized data block follows
	GroupFlagImageList  uint32 = 0x4000000 // the client asks for the image list (29) when it joins
	GroupFlagServerPage uint32 = 0x80      // the group takes the server numbers (27)
)

// AddGroupToGroup (id 15, server -> client; OnAddGroupToGroup 0x5d2790):
// parent 0 = the client joined Group (a top-level group in its list);
// parent != 0 = Group is a visible subgroup of the joined group Parent.
// The texts are read in order at payload offset 0x10 (GetText1 0x5e2e90,
// GetText2 0x5e2fc0, GetText3 0x5e3160); the group's name is the first
// (CGroup_full(id, joined, text1, text2, ...)). We never set the record,
// data or image-list flags, so nothing follows the texts.
type AddGroupToGroup struct {
	Parent, Group, Flags, D uint32
	Text1, Text2, Text3     string
}

func (m AddGroupToGroup) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Parent).Dword(m.Group).Dword(m.Flags).Dword(m.D).String(m.Text1).String(m.Text2).String(m.Text3)
	return protocol.Message{ID: IDAddGroupToGroup, Payload: w.Bytes()}
}

func UnpackAddGroupToGroup(p []byte) (AddGroupToGroup, error) {
	r := NewReader(p)
	m := AddGroupToGroup{Parent: r.Dword(), Group: r.Dword(), Flags: r.Dword(), D: r.Dword(),
		Text1: r.String(), Text2: r.String(), Text3: r.String()}
	if m.Flags&(GroupFlagRecord|GroupFlagData) != 0 {
		return m, fmt.Errorf("flags 0x%x: record/data not supported", m.Flags)
	}
	return m, r.End()
}

// GroupEntry is the 0x34-byte group record of AddGroupToGroup2 (32) and
// Message33 (CGroupEntry; re/lobby_protocol.md 3.1): for a game, the host's
// address (its lobby socket's, 0.0.0.0:port as the client writes it), the
// DirectPlay session's instance GUID, the game version, the build info
// dwords (a joiner compares them with its own, CLobbyDialog::OnJoinGame
// 0x4435f0) and two more dwords (the joiner reads the first's bit 0 as "an
// Amazons game", the second compared with 2).
type GroupEntry struct {
	Addr             SockAddr
	GUID             [16]byte
	Version          uint32
	Build1, Build2   uint32
	Value40, Value44 uint32
}

// GroupEntryBytes is the record's size on the wire.
const GroupEntryBytes = 0x34

func readGroupEntry(r *Reader) GroupEntry {
	e := GroupEntry{Addr: ReadSockAddr(r)}
	if g := r.Bytes(16); g != nil {
		copy(e.GUID[:], g)
	}
	e.Version, e.Build1, e.Build2, e.Value40, e.Value44 = r.Dword(), r.Dword(), r.Dword(), r.Dword(), r.Dword()
	return e
}

func (e GroupEntry) write(w *Writer) {
	w.Raw(e.Addr.Bytes()).Raw(e.GUID[:]).Dword(e.Version).Dword(e.Build1).Dword(e.Build2).Dword(e.Value40).Dword(e.Value44)
}

// AddGroupToGroup2 (id 32) both ways. From the client
// (CLobbySession::CreateGameGroup 0x5ca7d0, by CLobbyManager::HostGame
// 0x454780): Parent = the channel the game is created in, Group = -1 (a
// new group), flags 0x840401 (record, data, ...), D 2, the game's name and
// two empty texts, the host's record and the game description
// (CLMGameDescription 0x4504e0) as the sized block. From the server
// (OnAddGroupToGroup2 0x5d3b50): as AddGroupToGroup (15), with the record
// when Flags has GroupFlagRecord and the sized block (dword n, n bytes)
// when it has GroupFlagData.
type AddGroupToGroup2 struct {
	Parent, Group, Flags, D uint32
	Text1, Text2, Text3     string
	Entry                   GroupEntry
	Data                    []byte
}

func (m AddGroupToGroup2) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Parent).Dword(m.Group).Dword(m.Flags).Dword(m.D).String(m.Text1).String(m.Text2).String(m.Text3)
	if m.Flags&GroupFlagRecord != 0 {
		m.Entry.write(&w)
	}
	if m.Flags&GroupFlagData != 0 {
		w.Dword(uint32(len(m.Data))).Raw(m.Data)
	}
	return protocol.Message{ID: IDAddGroupToGroup2, Payload: w.Bytes()}
}

func UnpackAddGroupToGroup2(p []byte) (AddGroupToGroup2, error) {
	r := NewReader(p)
	m := AddGroupToGroup2{Parent: r.Dword(), Group: r.Dword(), Flags: r.Dword(), D: r.Dword(),
		Text1: r.String(), Text2: r.String(), Text3: r.String()}
	if m.Flags&GroupFlagRecord != 0 {
		m.Entry = readGroupEntry(r)
	}
	if m.Flags&GroupFlagData != 0 {
		n := r.Dword()
		if n > uint32(r.Remaining()) {
			return m, fmt.Errorf("data block of %d bytes, %d left", n, r.Remaining())
		}
		m.Data = append([]byte(nil), r.Bytes(int(n))...)
	}
	return m, r.End()
}

// RemoveGroupFromGroup (id 16, CLMRemoveGroupFromGroup 0x5e4900): parent,
// group. The host sends it at the game's start to unlink its game from the
// channel (and from the option groups; CLobbyManager 0x454c20).
type RemoveGroupFromGroup struct{ Parent, Group uint32 }

func (m RemoveGroupFromGroup) Pack() protocol.Message {
	var w Writer
	return protocol.Message{ID: IDRemoveGroupFromGroup, Payload: w.Dword(m.Parent).Dword(m.Group).Bytes()}
}

func UnpackRemoveGroupFromGroup(p []byte) (RemoveGroupFromGroup, error) {
	r := NewReader(p)
	m := RemoveGroupFromGroup{r.Dword(), r.Dword()}
	return m, r.End()
}

// GamePlayerStatus is one player of a GameStatus, in wire order
// (re/lobby_protocol.md 4): flags (4: no fixed race; 1/2: setup kinds),
// lobby player id, race, 0, player index, team.
type GamePlayerStatus struct {
	Flags, LobbyID, Race, Zero, Index, Team uint32
}

// GameStatus (id 31, CLMGameStatus 0x5ec280, sent by
// CLogicThread::SendGameStatusToLobby 0x540500 at the start and the end of
// a lobby game): the game group, flags (1 ladder, 2 desync or invalid), the
// winning team (-1 none), the game tick, the map name and the players. The
// server answers Result(108) (stored) or Result(106) (inconsistent).
type GameStatus struct {
	Group, Flags, Winner, Tick uint32
	Map                        string
	Players                    []GamePlayerStatus
}

func (m GameStatus) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(m.Flags).Dword(m.Winner).Dword(m.Tick).String(m.Map).Dword(uint32(len(m.Players)))
	for _, p := range m.Players {
		w.Dword(p.Flags).Dword(p.LobbyID).Dword(p.Race).Dword(p.Zero).Dword(p.Index).Dword(p.Team)
	}
	return protocol.Message{ID: IDGameStatus, Payload: w.Bytes()}
}

func UnpackGameStatus(p []byte) (GameStatus, error) {
	r := NewReader(p)
	m := GameStatus{Group: r.Dword(), Flags: r.Dword(), Winner: r.Dword(), Tick: r.Dword(), Map: r.String()}
	n := r.Dword()
	if n > 20 {
		return m, fmt.Errorf("%d players", n)
	}
	for i := uint32(0); i < n; i++ {
		m.Players = append(m.Players, GamePlayerStatus{r.Dword(), r.Dword(), r.Dword(), r.Dword(), r.Dword(), r.Dword()})
	}
	return m, r.End()
}

// ResultGameStatusStored answers a GameStatus ("Game status stored at the
// Lobby server.", text 0x90148).
const ResultGameStatusStored uint32 = 108

// JoinGroup is the client's AddPlayerToGroup (id 12, CLMAddPlayerToGroup
// 0x5e4e10, sent by CLobbySession::JoinGroup 0x5ca430): group, own player
// id, own address (its socket's getsockname: 0.0.0.0:port), own name, the
// group password (a secret: never logged or stored).
type JoinGroup struct {
	Group, Player uint32
	Addr          SockAddr
	Name          string
	Password      string
}

func (m JoinGroup) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(m.Player).Raw(m.Addr.Bytes()).String(m.Name).String(m.Password)
	return protocol.Message{ID: IDAddPlayerToGroup, Payload: w.Bytes()}
}

func UnpackJoinGroup(p []byte) (JoinGroup, error) {
	r := NewReader(p)
	m := JoinGroup{Group: r.Dword(), Player: r.Dword(), Addr: ReadSockAddr(r), Name: r.String(), Password: r.String()}
	return m, r.End()
}

// AddPlayerToGroup is the server's id 12 (OnAddPlayerToGroup 0x5d5990): a
// member of the joined group Group (the client requires size > 0x1c: the
// name is a text field at abs 0x1c).
type AddPlayerToGroup struct {
	Group, Player uint32
	Addr          SockAddr
	Name          string
}

func (m AddPlayerToGroup) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(m.Player).Raw(m.Addr.Bytes()).String(m.Name)
	return protocol.Message{ID: IDAddPlayerToGroup, Payload: w.Bytes()}
}

// RemovePlayerFromGroup (id 13, both ways; the client's LeaveGroup
// 0x5ca5e0, the server's answer OnRemovePlayerFromGroup 0x5d6af0, size
// == 12): group, player.
type RemovePlayerFromGroup struct{ Group, Player uint32 }

func (m RemovePlayerFromGroup) Pack() protocol.Message {
	var w Writer
	return protocol.Message{ID: IDRemovePlayerFromGroup, Payload: w.Dword(m.Group).Dword(m.Player).Bytes()}
}

func UnpackRemovePlayerFromGroup(p []byte) (RemovePlayerFromGroup, error) {
	r := NewReader(p)
	m := RemovePlayerFromGroup{r.Dword(), r.Dword()}
	return m, r.End()
}

// ChatMessage2 (id 30, CLMChatMessage2 0x5e2ad0): group (0 private), the
// sender's player id, flags (1 whisper), text. The client sends it to each
// other member's address directly, unguaranteed.
type ChatMessage2 struct {
	Group, Player, Flags uint32
	Text                 string
}

func (m ChatMessage2) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(m.Player).Dword(m.Flags).String(m.Text)
	return protocol.Message{ID: IDChatMessage2, Payload: w.Bytes()}
}

func UnpackChatMessage2(p []byte) (ChatMessage2, error) {
	r := NewReader(p)
	m := ChatMessage2{r.Dword(), r.Dword(), r.Dword(), r.String()}
	return m, r.End()
}
