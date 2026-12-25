package messages

import (
	"fmt"
	"strings"

	"s3re/lobbyserver/protocol"
)

// The server's messages that drive the client's other lobby features
// (chat from other users, chat command answers, group updates, the server
// page data, rich player records, the clan logon, patch infos). Layouts
// from the client's readers (src/s3re/game/net/lobby_message_fields.cpp,
// lobby_message_readers.cpp, lobby_message18_lists.cpp, lobby_read_id_list.cpp;
// re/lobby_protocol.md 3.2). Offsets "abs" count from the message header.

// ChatMessage11 (id 11, the client's CLMMessage11, OnChatMessage 0x5d0800):
// group (0 private), the sender's player id, text. Accepted from any
// sender; the group must be joined and hold the player (else a sync error:
// held back).
type ChatMessage11 struct {
	Group, Player uint32
	Text          string
}

func (m ChatMessage11) Pack() protocol.Message {
	var w Writer
	return protocol.Message{ID: IDChatMessage, Payload: w.Dword(m.Group).Dword(m.Player).String(m.Text).Bytes()}
}

// ChatCommandResponse (id 35, vf18_sub48 0x5d2420, CLMMessage35::GetTexts
// 0x5e2cf0): abs 4 the group the lines are shown in (the CChatMessage's
// group), abs 8 a dword the client does not read, abs 12 a text list. Each
// text becomes a chat line from the server ("[Server]: "). Only from the
// lobby server.
type ChatCommandResponse struct {
	Group, B uint32
	Texts    []string
}

func (m ChatCommandResponse) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(m.B).Dword(uint32(len(m.Texts)))
	for _, t := range m.Texts {
		w.String(t)
	}
	return protocol.Message{ID: IDChatCommandResponse, Payload: w.Bytes()}
}

// GroupInfo is the 0x2c-byte group record of UpdateGroup (25) (the
// client's CGroupInfo): sockaddr, GUID, three dwords.
type GroupInfo struct {
	Addr    SockAddr
	GUID    [16]byte
	A, B, C uint32
}

func (g GroupInfo) write(w *Writer) {
	w.Raw(g.Addr.Bytes()).Raw(g.GUID[:]).Dword(g.A).Dword(g.B).Dword(g.C)
}

// UpdateGroup (id 25, server -> client; vf36_sub48 0x5d8a50): abs 4 group,
// then three dwords, three texts, the group record (0x2c, always), a dword
// n and n bytes (the user description data). Applied to the group wherever
// it is a visible subgroup of a joined group (Lobby_SetSessionFields
// 0x5dbf80 with (group, t1, t2, t3, dword 8, dword 12, record, data, n)).
type UpdateGroup struct {
	Group, B, C, D      uint32
	Text1, Text2, Text3 string
	Info                GroupInfo
	Data                []byte
}

func (m UpdateGroup) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(m.B).Dword(m.C).Dword(m.D).String(m.Text1).String(m.Text2).String(m.Text3)
	m.Info.write(&w)
	w.Dword(uint32(len(m.Data))).Raw(m.Data)
	return protocol.Message{ID: IDUpdateGroup, Payload: w.Bytes()}
}

// GroupUpdate2 (id 33, vf37_sub48 0x5d9090): as UpdateGroup with the
// 0x34-byte group entry (CGroupEntry) instead of the 0x2c record.
type GroupUpdate2 struct {
	Group, B, C, D      uint32
	Text1, Text2, Text3 string
	Entry               GroupEntry
	Data                []byte
}

func (m GroupUpdate2) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(m.B).Dword(m.C).Dword(m.D).String(m.Text1).String(m.Text2).String(m.Text3)
	m.Entry.write(&w)
	w.Dword(uint32(len(m.Data))).Raw(m.Data)
	return protocol.Message{ID: IDGroupUpdate2, Payload: w.Bytes()}
}

// GroupSettings (id 26, vf21_sub48 0x5d8580): abs 4 group, then three
// dwords (CGroup::SetPlayerCounts; bit 0 of the third is GetFlag80, e.g. a
// closed game, text 0x900a6). Applied to the group wherever it is a
// visible subgroup of a joined group.
type GroupSettings struct{ Group, A, B, C uint32 }

func (m GroupSettings) Pack() protocol.Message {
	var w Writer
	return protocol.Message{ID: IDGroupSettings, Payload: w.Dword(m.Group).Dword(m.A).Dword(m.B).Dword(m.C).Bytes()}
}

// ServerNumbers (id 27, vf31_sub48 0x5d96b0, Lobby::ReadGamePlayerStatus
// 0x5ebf10): six dwords at abs 4, stored in every joined group whose flags
// have bit 0x80 (the numbers of the server page).
type ServerNumbers struct{ Values [6]uint32 }

func (m ServerNumbers) Pack() protocol.Message {
	var w Writer
	for _, v := range m.Values {
		w.Dword(v)
	}
	return protocol.Message{ID: IDServerNumbers, Payload: w.Bytes()}
}

// IDList (id 20, vf35_sub48 0x5d7d60, CLMIdList::GetIds 0x5e9b70): abs 4
// a joined group, abs 8 n, n dwords (size == 12 + 4n). The group's text ids
// (+0xd4, sorted).
type IDList struct {
	Group uint32
	IDs   []uint32
}

func (m IDList) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(uint32(len(m.IDs)))
	for _, id := range m.IDs {
		w.Dword(id)
	}
	return protocol.Message{ID: IDIDList, Payload: w.Bytes()}
}

// Image is one entry of an ImageList.
type Image struct {
	ID, Value uint32
	Name      string
}

// ImageList (id 28, vf39_sub48 0x5d4e50, CLMImageList::GetImageList
// 0x5ec000): abs 4 a joined group, abs 8 n, n x (dword, dword, string). The
// last image of the server page group is the lobby banner (an FTP file,
// CLobbyDialog::ShowServerInfo 0x448d20, server page only).
type ImageList struct {
	Group  uint32
	Images []Image
}

func (m ImageList) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(uint32(len(m.Images)))
	for _, im := range m.Images {
		w.Dword(im.ID).Dword(im.Value).String(im.Name)
	}
	return protocol.Message{ID: IDImageList, Payload: w.Bytes()}
}

// TextMessage (id 21, vf34_sub48 0x5d8270): abs 4 text id, abs 8 text, then
// a text list (the arguments). Taken only when the id is the one
// GetTextMessage asked for; otherwise ignored.
type TextMessage struct {
	ID   uint32
	Text string
	Args []string
}

func (m TextMessage) Pack() protocol.Message {
	var w Writer
	w.Dword(m.ID).String(m.Text).Dword(uint32(len(m.Args)))
	for _, a := range m.Args {
		w.String(a)
	}
	return protocol.Message{ID: IDTextMessage, Payload: w.Bytes()}
}

// PatchFile is one entry of a PatchInfo.
type PatchFile struct {
	File    string
	Version uint32
}

// PatchInfo (id 18, the index server's other answer to CheckFileVersion;
// vf29_sub48 0x5ccc50 and the readers GetSortedTexts 0x5e8640,
// GetEntryTexts 0x5e8a40, GetEntryIds 0x5e9220): abs 4 a dword (non-zero:
// the logon dialog offers to download patches), abs 8 n, n texts (FTP
// URLs), a dword m, m x (text, dword). Size must be > 0x10. We only ever
// send Offer 0: the client then logs on as after Result(9).
type PatchInfo struct {
	Offer uint32
	URLs  []string
	Files []PatchFile
}

func (m PatchInfo) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Offer).Dword(uint32(len(m.URLs)))
	for _, u := range m.URLs {
		w.String(u)
	}
	w.Dword(uint32(len(m.Files)))
	for _, f := range m.Files {
		w.String(f.File).Dword(f.Version)
	}
	return protocol.Message{ID: IDPatchInfo, Payload: w.Bytes()}
}

// ClanLogon (id 36, OnClanLogon 0x5d7830): abs 4 the own player id, abs 8
// a dword (the clan id: the own CPlayer's +8, "CLAN-logon: %i %s"), abs 12
// a text (the clan name). The alternative to OwnPlayer (14).
type ClanLogon struct {
	Player, Clan uint32
	Text         string
}

func (m ClanLogon) Pack() protocol.Message {
	var w Writer
	return protocol.Message{ID: IDClanLogon, Payload: w.Dword(m.Player).Dword(m.Clan).String(m.Text).Bytes()}
}

// AddPlayerToGroupRich (ids 37 and 38, vf10_sub48 0x5d5f60 / vf11_sub48
// 0x5d6520): as AddPlayerToGroup (12) with more fields: group, player,
// sockaddr, name (text A, a text field at abs 0x1c), text B, a dword count
// (the CPlayer's +8), text C; id 38 adds a dword count2 (the CPlayer's
// +0x50: bit 0 colours the player in the member list). The CPlayer gets
// (player, count, name, text C, address, count2 or 0); text B is read
// over. Only from the lobby server; the group must be joined.
type AddPlayerToGroupRich struct {
	Group, Player uint32
	Addr          SockAddr
	Name, TextB   string
	Count         uint32
	TextC         string
	Count2        uint32
	With38        bool // id 38 (with Count2)
}

func (m AddPlayerToGroupRich) Pack() protocol.Message {
	var w Writer
	w.Dword(m.Group).Dword(m.Player).Raw(m.Addr.Bytes()).String(m.Name).String(m.TextB).Dword(m.Count).String(m.TextC)
	id := IDAddPlayerToGroupRich
	if m.With38 {
		w.Dword(m.Count2)
		id = IDAddPlayerToGroupRich2
	}
	return protocol.Message{ID: id, Payload: w.Bytes()}
}

// describeFeature writes the messages of this file for the log (ok false:
// not one of them).
func describeFeature(m protocol.Message, r *Reader) (string, bool) {
	switch m.ID {
	case IDChatCommandResponse:
		g, b, n := r.Dword(), r.Dword(), r.Dword()
		return fmt.Sprintf("group=%d b=%d texts=%s", g, b, textList(r, n)), true
	case IDUpdateGroup, IDGroupUpdate2:
		g, b, c, d := r.Dword(), r.Dword(), r.Dword(), r.Dword()
		t1, t2, t3 := r.String(), r.String(), r.String()
		size := 0x2c
		if m.ID == IDGroupUpdate2 {
			size = GroupEntryBytes
		}
		rec := r.Bytes(size)
		n := r.Dword()
		data := r.Bytes(int(n))
		return fmt.Sprintf("group=%d b=%d c=%d d=%d texts=[%s %s %s] record=%s data=%s", g, b, c, d, Text(t1), Text(t2), Text(t3),
			hexBytes(rec), hexBytes(data)), true
	case IDGroupSettings:
		return fmt.Sprintf("group=%d values=%d,%d,%d", r.Dword(), r.Dword(), r.Dword(), r.Dword()), true
	case IDServerNumbers:
		v := make([]string, 6)
		for i := range v {
			v[i] = fmt.Sprint(r.Dword())
		}
		return "values=" + strings.Join(v, ","), true
	case IDIDList:
		g, n := r.Dword(), r.Dword()
		ids := make([]uint32, 0, n)
		for i := uint32(0); i < n && r.Err() == nil; i++ {
			ids = append(ids, r.Dword())
		}
		return fmt.Sprintf("group=%d ids=%v", g, ids), true
	case IDImageList:
		g, n := r.Dword(), r.Dword()
		var parts []string
		for i := uint32(0); i < n && r.Err() == nil; i++ {
			parts = append(parts, fmt.Sprintf("{%d %d %s}", r.Dword(), r.Dword(), Text(r.String())))
		}
		return fmt.Sprintf("group=%d images=[%s]", g, strings.Join(parts, " ")), true
	case IDTextMessage:
		id, t := r.Dword(), r.String()
		n := r.Dword()
		return fmt.Sprintf("id=%d text=%s args=%s", id, Text(t), textList(r, n)), true
	case IDPatchInfo:
		offer, n := r.Dword(), r.Dword()
		urls := textList(r, n)
		m := r.Dword()
		var parts []string
		for i := uint32(0); i < m && r.Err() == nil; i++ {
			parts = append(parts, fmt.Sprintf("{%s %d}", Text(r.String()), r.Dword()))
		}
		return fmt.Sprintf("offer=%d urls=%s files=[%s]", offer, urls, strings.Join(parts, " ")), true
	case IDClanLogon:
		return fmt.Sprintf("player=%d clan=%d text=%s", r.Dword(), r.Dword(), Text(r.String())), true
	case IDAddPlayerToGroupRich, IDAddPlayerToGroupRich2:
		g, p := r.Dword(), r.Dword()
		a := ReadSockAddr(r)
		name, tb := r.String(), r.String()
		count := r.Dword()
		tc := r.String()
		s := fmt.Sprintf("group=%d player=%d addr=%s name=%s textB=%s count=%d textC=%s", g, p, a.Addr, Text(name), Text(tb), count, Text(tc))
		if m.ID == IDAddPlayerToGroupRich2 {
			s += fmt.Sprintf(" count2=%d", r.Dword())
		}
		return s, true
	}
	return "", false
}

func textList(r *Reader, n uint32) string {
	var parts []string
	for i := uint32(0); i < n && r.Err() == nil; i++ {
		parts = append(parts, Text(r.String()))
	}
	return "[" + strings.Join(parts, " ") + "]"
}

// ChatCommand (id 34, client -> lobby; CLMChatCommand 0x5e2c80, sent by
// CLobbySession::RunChatCommand 0x5c67a0 for a "/" line that is not one of
// the client's own commands): the group, a dword (always 0), the whole line.
type ChatCommand struct {
	Group, C uint32
	Text     string
}

func UnpackChatCommand(p []byte) (ChatCommand, error) {
	r := NewReader(p)
	m := ChatCommand{r.Dword(), r.Dword(), r.String()}
	return m, r.End()
}

// UnpackAddGroupToGroupAny reads the head of an AddGroupToGroup (15) and
// ignores what follows the texts (a client's private chat request carries a
// record: CLobbySession::OpenPrivateChat 0x5cb0b0).
func UnpackAddGroupToGroupAny(p []byte) (AddGroupToGroup, error) {
	r := NewReader(p)
	m := AddGroupToGroup{Parent: r.Dword(), Group: r.Dword(), Flags: r.Dword(), D: r.Dword(),
		Text1: r.String(), Text2: r.String(), Text3: r.String()}
	return m, r.Err()
}

// What an UpdateGroup changes: its second dword, B (Lobby_SetSessionFields
// 0x5dbf80). C is the new flags, D the new value (a game's places).
const (
	UpdateText1  uint32 = 0x1
	UpdateText2  uint32 = 0x2
	UpdateFlags  uint32 = 0x8
	UpdateValue  uint32 = 0x10
	UpdateRecord uint32 = 0x20
	UpdateData   uint32 = 0x40
)

// UnpackUpdateGroup reads a client's UpdateGroup (25, CLMUpdateGroup
// 0x5ea320; without its record, which a server must not pass on unchecked).
func UnpackUpdateGroup(p []byte) (UpdateGroup, error) {
	r := NewReader(p)
	m := UpdateGroup{Group: r.Dword(), B: r.Dword(), C: r.Dword(), D: r.Dword(),
		Text1: r.String(), Text2: r.String(), Text3: r.String()}
	r.Bytes(0x2c)
	n := r.Dword()
	if n > uint32(r.Remaining()) {
		return m, fmt.Errorf("data block of %d bytes, %d left", n, r.Remaining())
	}
	m.Data = r.Bytes(int(n))
	return m, r.End()
}
