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
	ProtocolVersion uint32 // always 14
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
