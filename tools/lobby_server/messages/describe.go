package messages

import (
	"fmt"
	"strconv"
	"strings"

	"s3re/lobbyserver/protocol"
)

// Masked replaces secrets (passwords, serials) in the log.
const Masked = "<masked>"

// DescribeOptions changes how messages are written.
type DescribeOptions struct {
	// MaskNonce replaces OpenConnection nonces (rand() values) by '*' so that
	// logs of two runs can be diffed.
	MaskNonce bool
}

// Text quotes a game string (Windows-1252 bytes) for the log; bytes are
// read as Latin-1 so the line stays valid UTF-8.
func Text(s string) string {
	var b strings.Builder
	for i := 0; i < len(s); i++ {
		b.WriteRune(rune(s[i]))
	}
	return strconv.Quote(b.String())
}

func hexBytes(p []byte) string {
	if len(p) == 0 {
		return "-"
	}
	return fmt.Sprintf("%x", p)
}

// Describe writes one message as "Name(id) field=value ...". Unknown ids and
// payloads that do not match the layout are written as hex. Passwords and
// serials are always masked.
func Describe(m protocol.Message, opt DescribeOptions) string {
	head := fmt.Sprintf("%s(%d)", Name(m.ID), m.ID)
	body, err := describeFields(m, opt)
	if err != nil {
		return fmt.Sprintf("%s size=%d undecoded (%v) hex=%s", head, m.Size(), err, hexBytes(redact(m)))
	}
	if body == "" {
		return head
	}
	return head + " " + body
}

// redact keeps secrets out of hex dumps of messages that carry them.
func redact(m protocol.Message) []byte {
	if m.ID == IDLogon || m.ID == IDAddPlayerToGroup {
		return []byte(Masked)
	}
	return m.Payload
}

func describeFields(m protocol.Message, opt DescribeOptions) (string, error) {
	r := NewReader(m.Payload)
	var s string
	switch m.ID {
	case protocol.IDAcknowledge:
		ids, err := m.DwordList()
		if err != nil {
			return "", err
		}
		return fmt.Sprintf("ids=%v", ids), nil
	case protocol.IDMinMissingAck, protocol.IDMessageID:
		s = fmt.Sprintf("value=%d", r.Dword())
	case protocol.IDClose, IDGetLobbyServerList, IDLogout:
		s = ""
	case protocol.IDAdjustTimeout:
		s = fmt.Sprintf("ms=%d", r.Dword())
	case protocol.IDOpen:
		v := r.Dword()
		if opt.MaskNonce {
			s = "nonce=*"
		} else {
			s = fmt.Sprintf("nonce=%d", v)
		}
	case IDCheckFileVersion:
		s = fmt.Sprintf("version=%d edition=%d language=%d", r.Dword(), r.Dword(), r.Dword())
	case IDResult:
		s = fmt.Sprintf("code=%d value=%d", r.Dword(), r.Dword())
	case IDLobbyServerList:
		var parts []string
		for r.Remaining() > 0 && r.Err() == nil {
			addr, name := r.String(), r.String()
			parts = append(parts, fmt.Sprintf("{%s %s}", Text(addr), Text(name)))
		}
		s = "servers=[" + strings.Join(parts, " ") + "]"
	case IDLogon:
		v := r.Dword()
		name := r.String()
		_ = r.String() // password: never logged
		flags := r.Dword()
		_ = r.String() // serial: never logged
		s = fmt.Sprintf("protocol=%d name=%s password=%s flags=0x%x serial=%s", v, Text(name), Masked, flags, Masked)
	case IDOwnPlayer:
		s = fmt.Sprintf("player=%d", r.Dword())
	case IDAddPlayerToGroup:
		g, p := r.Dword(), r.Dword()
		a := ReadSockAddr(r)
		name := r.String()
		if r.Remaining() > 0 {
			_ = r.String() // the client's join carries a group password: never logged
			s = fmt.Sprintf("group=%d player=%d addr=%s family=%d name=%s password=%s", g, p, a.Addr, a.Family, Text(name), Masked)
		} else {
			s = fmt.Sprintf("group=%d player=%d addr=%s family=%d name=%s", g, p, a.Addr, a.Family, Text(name))
		}
	case IDRemovePlayerFromGroup:
		s = fmt.Sprintf("group=%d player=%d", r.Dword(), r.Dword())
	case IDAddGroupToGroup:
		parent, group, flags, d := r.Dword(), r.Dword(), r.Dword(), r.Dword()
		t1, t2, t3 := r.String(), r.String(), r.String()
		s = fmt.Sprintf("parent=%d group=%d flags=0x%x d=%d texts=[%s %s %s]", parent, group, flags, d, Text(t1), Text(t2), Text(t3))
		if r.Remaining() > 0 {
			s += fmt.Sprintf(" rest=%s", hexBytes(r.Bytes(r.Remaining())))
		}
	case IDAddGroupToGroup2:
		if m, err := UnpackAddGroupToGroup2(m.Payload); err == nil {
			s = fmt.Sprintf("parent=%d group=%d flags=0x%x d=%d texts=[%s %s %s]", int32(m.Parent), int32(m.Group), m.Flags, m.D,
				Text(m.Text1), Text(m.Text2), Text(m.Text3))
			if m.Flags&GroupFlagRecord != 0 {
				e := m.Entry
				s += fmt.Sprintf(" host=%s guid=%x version=%d build=%08x,%08x values=%d,%d", e.Addr.Addr, e.GUID, e.Version,
					e.Build1, e.Build2, e.Value40, e.Value44)
			}
			if m.Flags&GroupFlagData != 0 {
				s += fmt.Sprintf(" data=%s", hexBytes(m.Data))
			}
			r = NewReader(nil)
		}
	case IDRemoveGroupFromGroup:
		s = fmt.Sprintf("parent=%d group=%d", r.Dword(), r.Dword())
	case IDGameStatus:
		if g, err := UnpackGameStatus(m.Payload); err == nil {
			s = fmt.Sprintf("group=%d flags=%d winner=%d tick=%d map=%s players=%d", g.Group, g.Flags, int32(g.Winner), g.Tick,
				Text(g.Map), len(g.Players))
			for _, p := range g.Players {
				s += fmt.Sprintf(" [flags=%d id=%d race=%d %d index=%d team=%d]", p.Flags, p.LobbyID, p.Race, p.Zero, p.Index, p.Team)
			}
			r = NewReader(nil)
		}
	case IDGetTextMessage, IDGetImageList:
		s = fmt.Sprintf("value=%d", r.Dword())
	case IDChatMessage:
		s = fmt.Sprintf("group=%d player=%d text=%s", r.Dword(), r.Dword(), Text(r.String()))
	case IDChatMessage2:
		s = fmt.Sprintf("group=%d player=%d flags=%d text=%s", r.Dword(), r.Dword(), r.Dword(), Text(r.String()))
	case IDChatCommand:
		s = fmt.Sprintf("group=%d c=%d text=%s", r.Dword(), r.Dword(), Text(r.String()))
	default:
		if f, ok := describeFeature(m, r); ok {
			s = f
			break
		}
		return fmt.Sprintf("size=%d hex=%s", m.Size(), hexBytes(m.Payload)), nil
	}
	if err := r.End(); err != nil {
		return "", err
	}
	return s, nil
}
