package roles

import (
	"encoding/hex"
	"fmt"
	"net/netip"
	"strings"
	"testing"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

var serverAddr = netip.MustParseAddrPort("127.0.0.1:3345")

// lobbyHarness runs the lobby role on an endpoint with a fake transmit; the
// clients are addresses that send guaranteed blocks like the real client.
type lobbyHarness struct {
	t     *testing.T
	lb    *Lobby
	ep    *protocol.Endpoint
	now   time.Time
	seq   map[netip.AddrPort]uint32
	out   map[netip.AddrPort][]protocol.Message // lobby messages we sent, in order
	notes []string
}

func newLobbyHarness(t *testing.T) *lobbyHarness {
	x := &lobbyHarness{t: t, now: time.Date(2026, 12, 9, 12, 0, 0, 0, time.UTC),
		seq: map[netip.AddrPort]uint32{}, out: map[netip.AddrPort][]protocol.Message{}}
	x.lb = &Lobby{ServerAddr: serverAddr, Note: func(p *protocol.Peer, format string, args ...any) {
		x.notes = append(x.notes, fmt.Sprintf(format, args...))
	}}
	x.ep = protocol.NewEndpoint(x.lb, func(to netip.AddrPort, data []byte) {
		msgs, err := protocol.ParseBlock(data)
		if err != nil {
			t.Fatalf("bad block to %s: %v", to, err)
		}
		for _, m := range msgs {
			switch m.ID {
			case protocol.IDAcknowledge, protocol.IDMinMissingAck, protocol.IDMessageID, protocol.IDOpen:
			default:
				x.out[to] = append(x.out[to], m)
			}
		}
	}, nil)
	x.ep.Nonce = func() uint32 { return 9 }
	return x
}

// send delivers one guaranteed block from a client (block 1 with an open).
func (x *lobbyHarness) send(from netip.AddrPort, msgs ...protocol.Message) {
	x.seq[from]++
	n := x.seq[from]
	block := []protocol.Message{protocol.DwordMessage(protocol.IDMessageID, n)}
	if n == 1 {
		block = append(block, protocol.DwordMessage(protocol.IDOpen, 5))
	}
	block = append(block, msgs...)
	x.ep.Receive(from, protocol.EncodeBlock(block), x.now)
	x.ep.Flush(x.now)
}

// chat sends an unguaranteed block (as the client's peer-to-peer chat).
func (x *lobbyHarness) chat(from netip.AddrPort, m protocol.Message) {
	x.ep.Receive(from, protocol.EncodeBlock([]protocol.Message{m}), x.now)
	x.ep.Flush(x.now)
}

// take returns and forgets what was sent to a client, described.
func (x *lobbyHarness) take(to netip.AddrPort) []string {
	var lines []string
	for _, m := range x.out[to] {
		lines = append(lines, messages.Describe(m, messages.DescribeOptions{}))
	}
	x.out[to] = nil
	return lines
}

func (x *lobbyHarness) logon(from netip.AddrPort, name string) {
	x.send(from, messages.Logon{ProtocolVersion: 14, Name: name, Password: "pw", Flags: 5, Serial: "S"}.Pack())
}

func join(group, player uint32, port uint16) protocol.Message {
	return messages.JoinGroup{Group: group, Player: player, Name: "ignored", Password: "",
		Addr: messages.SockAddr{Family: 2, Addr: netip.AddrPortFrom(netip.IPv4Unspecified(), port)}}.Pack()
}

func expect(t *testing.T, what string, got []string, want ...string) {
	t.Helper()
	if strings.Join(got, "\n") != strings.Join(want, "\n") {
		t.Errorf("%s:\ngot:\n  %s\nwant:\n  %s", what, strings.Join(got, "\n  "), strings.Join(want, "\n  "))
	}
}

func TestLobbyJoinZonesAndChannel(t *testing.T) {
	x := newLobbyHarness(t)
	a := netip.MustParseAddrPort("127.0.0.1:3343")
	x.logon(a, "Alice")
	expect(t, "logon", x.take(a), "Result(9) code=102 value=0", "OwnPlayer(14) player=1")

	x.send(a, join(GroupZones, 1, 3343))
	expect(t, "join 2", x.take(a),
		`AddGroupToGroup(15) parent=0 group=2 flags=0x0 d=0 texts=["Zones" "" ""]`,
		`AddGroupToGroup(15) parent=2 group=100 flags=0x0 d=0 texts=["s3re" "Test zone" ""]`)

	x.send(a, join(GroupFirstZone, 1, 3343))
	expect(t, "join zone", x.take(a),
		`AddGroupToGroup(15) parent=0 group=100 flags=0x0 d=0 texts=["s3re" "Test zone" ""]`,
		`AddGroupToGroup(15) parent=100 group=1000 flags=0x0 d=0 texts=["Chat" "Talk here" ""]`,
		`AddGroupToGroup(15) parent=100 group=1001 flags=0x0 d=0 texts=["Quiet" "Second channel" ""]`)

	// A second join of the same group would trip the client's
	// ASSERT(!vJoinedGroups.contains(...)): not answered.
	x.send(a, join(GroupFirstZone, 1, 3343))
	expect(t, "second join", x.take(a))

	// Leaving: the server echoes the removal (the client drops the group then).
	x.send(a, messages.RemovePlayerFromGroup{Group: GroupZones, Player: 1}.Pack())
	x.send(a, messages.RemovePlayerFromGroup{Group: GroupFirstZone, Player: 1}.Pack())
	expect(t, "leave", x.take(a), "RemovePlayerFromGroup(13) group=2 player=1", "RemovePlayerFromGroup(13) group=100 player=1")

	// The channel: the server's member, then the player itself, with the
	// observed IP instead of 0.0.0.0.
	x.send(a, join(GroupFirstChannel, 1, 3343))
	expect(t, "join channel", x.take(a),
		`AddGroupToGroup(15) parent=0 group=1000 flags=0x0 d=0 texts=["Chat" "Talk here" ""]`,
		`AddPlayerToGroup(12) group=1000 player=999999 addr=127.0.0.1:3345 family=2 name="s3re"`,
		`AddPlayerToGroup(12) group=1000 player=1 addr=127.0.0.1:3343 family=2 name="Alice"`)

	// A second client joins the channel: it sees both, the first sees it.
	b := netip.MustParseAddrPort("192.168.1.7:3346")
	x.logon(b, "Bob")
	x.take(b)
	x.send(b, join(GroupFirstChannel, 2, 3346))
	expect(t, "second member", x.take(b),
		`AddGroupToGroup(15) parent=0 group=1000 flags=0x0 d=0 texts=["Chat" "Talk here" ""]`,
		`AddPlayerToGroup(12) group=1000 player=999999 addr=127.0.0.1:3345 family=2 name="s3re"`,
		`AddPlayerToGroup(12) group=1000 player=1 addr=127.0.0.1:3343 family=2 name="Alice"`,
		`AddPlayerToGroup(12) group=1000 player=2 addr=192.168.1.7:3346 family=2 name="Bob"`)
	expect(t, "first member told", x.take(a),
		`AddPlayerToGroup(12) group=1000 player=2 addr=192.168.1.7:3346 family=2 name="Bob"`)

	// Chat reaches the server's member: logged, not relayed.
	x.chat(a, messages.ChatMessage2{Group: GroupFirstChannel, Player: 1, Text: "hi"}.Pack())
	expect(t, "chat relay", append(x.take(a), x.take(b)...))
	if last := x.notes[len(x.notes)-1]; last != `chat: player 1 in group 1000 (flags 0): "hi"` {
		t.Errorf("chat note %q", last)
	}

	// Bob logs out: Alice is told.
	x.send(b, protocol.Message{ID: messages.IDLogout, Payload: []byte{}})
	expect(t, "logout", x.take(a), "RemovePlayerFromGroup(13) group=1000 player=2")
	if got := len(x.lb.Group(GroupFirstChannel).Members()); got != 1 {
		t.Errorf("channel has %d members after the logout", got)
	}
}

func TestLobbyJoinRefusals(t *testing.T) {
	x := newLobbyHarness(t)
	a := netip.MustParseAddrPort("127.0.0.1:3343")
	// Before a logon: ignored.
	x.send(a, join(GroupZones, 1, 3343))
	expect(t, "before logon", x.take(a))
	x.logon(a, "Alice")
	x.take(a)
	// Unknown group: Result 10 with the group's id.
	x.send(a, join(77, 1, 3343))
	expect(t, "unknown group", x.take(a), "Result(9) code=10 value=77")
	// Someone else's player id: ignored.
	x.send(a, join(GroupZones, 5, 3343))
	expect(t, "other player", x.take(a))
	// Leaving a group we are not in: not answered (the client would hold a
	// removal for an unknown group back forever).
	x.send(a, messages.RemovePlayerFromGroup{Group: GroupGames, Player: 1}.Pack())
	expect(t, "leave unjoined", x.take(a))
	// The option groups of the games page answer with an empty group.
	x.send(a, join(GroupOptionFirst+2, 1, 3343))
	expect(t, "option group", x.take(a), `AddGroupToGroup(15) parent=0 group=32 flags=0x0 d=0 texts=["Option 2" "" ""]`)
}

func TestLobbyWithoutServerMember(t *testing.T) {
	x := newLobbyHarness(t)
	x.lb.ServerAddr = netip.AddrPort{}
	a := netip.MustParseAddrPort("127.0.0.1:3343")
	x.logon(a, "Alice")
	x.take(a)
	x.send(a, join(GroupFirstChannel, 1, 3343))
	expect(t, "join channel", x.take(a),
		`AddGroupToGroup(15) parent=0 group=1000 flags=0x0 d=0 texts=["Chat" "Talk here" ""]`,
		`AddPlayerToGroup(12) group=1000 player=1 addr=127.0.0.1:3343 family=2 name="Alice"`)
}

func TestGroupMessagesRoundTrip(t *testing.T) {
	g := messages.AddGroupToGroup{Parent: 2, Group: 100, Flags: 0, D: 0, Text1: "a", Text2: "bc", Text3: ""}
	back, err := messages.UnpackAddGroupToGroup(g.Pack().Payload)
	if err != nil || back != g {
		t.Errorf("AddGroupToGroup round trip: %+v %v", back, err)
	}
	// Payload layout: parent, group, flags, d at 0..15, texts from 0x10
	// (the client's GetText1 cursor).
	p := g.Pack().Payload
	if len(p) != 16+2+3+1 || p[16] != 'a' || p[17] != 0 || p[18] != 'b' {
		t.Errorf("AddGroupToGroup bytes %x", p)
	}
	ap := messages.AddPlayerToGroup{Group: 1000, Player: 1, Name: "N",
		Addr: messages.SockAddr{Family: 2, Addr: netip.MustParseAddrPort("10.1.2.3:3343")}}.Pack()
	// The name is the text field at abs 0x1c (payload 0x18); size > 0x1c.
	want := []byte{0xe8, 3, 0, 0, 1, 0, 0, 0, 2, 0, 0x0d, 0x0f, 10, 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 'N', 0}
	if string(ap.Payload) != string(want) || ap.Size() <= 0x1c {
		t.Errorf("AddPlayerToGroup bytes %x", ap.Payload)
	}
	j := messages.JoinGroup{Group: 3, Player: 1, Addr: messages.SockAddr{Family: 2, Addr: netip.MustParseAddrPort("0.0.0.0:3343")}, Name: "n", Password: "p"}
	jb, err := messages.UnpackJoinGroup(j.Pack().Payload)
	if err != nil || jb != j {
		t.Errorf("JoinGroup round trip: %+v %v", jb, err)
	}
	if s := messages.Describe(j.Pack(), messages.DescribeOptions{}); strings.Contains(s, `"p"`) || !strings.Contains(s, "password=<masked>") {
		t.Errorf("JoinGroup password not masked: %s", s)
	}
	c := messages.ChatMessage2{Group: 1000, Player: 1, Flags: 1, Text: "x"}
	cb, err := messages.UnpackChatMessage2(c.Pack().Payload)
	if err != nil || cb != c {
		t.Errorf("ChatMessage2 round trip: %+v %v", cb, err)
	}
}

// createGamePayload is what our client and the original sent when hosting a
// game in channel 1000 (check_lobby.py --host-game, 2026-12-10): parent
// 1000, group -1, flags 0x840401, d 2, "s3retest's game", the host's record
// (0.0.0.0:3343, the session GUID, version 160, the build info, 1, 1) and
// the 24-byte game description.
const createGamePayload = "e8030000ffffffff0104840002000000733372657465737427732067616d6500000002000d0f" +
	"000000000000000000000000fe22d14272fd3e4d8b6593c0766ac8b5a000000057fe443c219f433d" +
	"010000000100000018000000000018000200000000000000010000005c52616e646f6d00"

func TestAddGroupToGroup2RoundTrip(t *testing.T) {
	raw, err := hex.DecodeString(createGamePayload)
	if err != nil {
		t.Fatal(err)
	}
	m, err := messages.UnpackAddGroupToGroup2(raw)
	if err != nil {
		t.Fatal(err)
	}
	if m.Parent != 1000 || m.Group != 0xffffffff || m.Text1 != "s3retest's game" || m.Entry.Version != 160 ||
		m.Entry.Addr.Addr.Port() != 3343 || len(m.Data) != 24 {
		t.Errorf("unpacked %+v", m)
	}
	if got := hex.EncodeToString(m.Pack().Payload); got != createGamePayload {
		t.Errorf("repacked:\n  %s\nwant\n  %s", got, createGamePayload)
	}
}

func TestLobbyCreateGame(t *testing.T) {
	x := newLobbyHarness(t)
	a := netip.MustParseAddrPort("192.168.1.5:3343")
	x.logon(a, "Host")
	x.send(a, join(GroupFirstChannel, 1, 3343))
	b := netip.MustParseAddrPort("192.168.1.7:3344")
	x.logon(b, "Guest")
	x.send(b, join(GroupFirstChannel, 2, 3344))
	x.take(a)
	x.take(b)

	raw, _ := hex.DecodeString(createGamePayload)
	x.send(a, protocol.Message{ID: messages.IDAddGroupToGroup2, Payload: raw})
	const game = `AddGroupToGroup2(32) parent=1000 group=5000 flags=0x840401 d=2 texts=["s3retest's game" "" ""] ` +
		`host=192.168.1.5:3343 guid=fe22d14272fd3e4d8b6593c0766ac8b5 version=160 build=3c44fe57,3d439f21 values=1,1 ` +
		`data=000018000200000000000000010000005c52616e646f6d00`
	expect(t, "creator", x.take(a), "Result(9) code=12 value=5000")
	expect(t, "channel member", x.take(b), game)

	// A later member of the channel sees the game among its subgroups.
	c := netip.MustParseAddrPort("10.0.0.9:3345")
	x.logon(c, "Late")
	x.take(c)
	x.send(c, join(GroupFirstChannel, 3, 3345))
	got := x.take(c)
	if len(got) < 2 || got[1] != game {
		t.Errorf("late joiner got:\n  %s", strings.Join(got, "\n  "))
	}

	// A game in a group the player is not in is refused.
	x.take(b)
	x.send(b, protocol.Message{ID: messages.IDAddGroupToGroup2, Payload: append([]byte{0xe9, 3, 0, 0}, raw[4:]...)})
	expect(t, "refused", x.take(b), "Result(9) code=10 value=4294967295")
}

// gameStatusPayload is what both clients of a two-player lobby game sent at
// the start (check_multiplayer.py --lobby, 2026-12-10).
const gameStatusPayload = "8813000003000000ffffffff000000005c52616e646f6d0002000000" +
	"040000000000000001000000000000000000000000000000" +
	"040000000000000002000000000000000100000001000000"

func TestLobbyGameStartMessages(t *testing.T) {
	x := newLobbyHarness(t)
	a := netip.MustParseAddrPort("192.168.1.5:3343")
	x.logon(a, "Host")
	x.send(a, join(GroupFirstChannel, 1, 3343))
	raw, _ := hex.DecodeString(createGamePayload)
	x.send(a, protocol.Message{ID: messages.IDAddGroupToGroup2, Payload: raw})
	x.take(a)

	x.send(a, messages.RemoveGroupFromGroup{Parent: GroupFirstChannel, Group: GroupFirstGame}.Pack())
	expect(t, "unlink", x.take(a))
	if c := x.lb.Group(GroupFirstChannel).Children; len(c) != 0 {
		t.Errorf("channel children after the unlink: %v", c)
	}

	status, _ := hex.DecodeString(gameStatusPayload)
	g, err := messages.UnpackGameStatus(status)
	if err != nil || g.Group != 5000 || len(g.Players) != 2 || g.Players[1].Team != 1 || g.Map != "\\Random" {
		t.Errorf("status %+v (%v)", g, err)
	}
	if got := hex.EncodeToString(g.Pack().Payload); got != gameStatusPayload {
		t.Errorf("repacked %s", got)
	}
	x.send(a, protocol.Message{ID: messages.IDGameStatus, Payload: status})
	expect(t, "status", x.take(a), "Result(9) code=108 value=0")
}
