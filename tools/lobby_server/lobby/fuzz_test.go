package lobby

import (
	"encoding/binary"
	"log/slog"
	"net/netip"
	"testing"
	"time"

	"s3re/lobbyserver/accounts"
	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// FuzzMessages: two players on one lobby send what the input says; whatever
// it is, nothing panics and the lobby's lists stay consistent. (The endpoint
// would catch a panic; here it fails.)
func FuzzMessages(f *testing.F) {
	msg := func(who byte, m protocol.Message) []byte {
		b := []byte{who, m.ID, 0, 0}
		binary.LittleEndian.PutUint16(b[2:], uint16(len(m.Payload)))
		return append(b, m.Payload...)
	}
	any4 := messages.SockAddr{Family: 2, Addr: netip.MustParseAddrPort("0.0.0.0:0")}
	d := []byte{0, 0, 18, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 'M', 0}
	game := messages.AddGroupToGroup2{Parent: 1000, Group: newGroup, Flags: 0x840401, D: 4, Text1: "G", Data: d,
		Entry: messages.GroupEntry{Addr: any4}}
	id := groupFirstMade
	var all []byte
	for _, m := range [][]byte{
		msg(0, messages.JoinGroup{Group: 1000, Player: 1, Addr: any4}.Pack()),
		msg(1, messages.JoinGroup{Group: 1000, Player: 2, Addr: any4}.Pack()),
		msg(0, messages.ChatMessage2{Group: 1000, Player: 1, Text: "hello"}.Pack()),
		msg(0, game.Pack()),
		msg(1, messages.JoinGroup{Group: id, Player: 2, Addr: any4}.Pack()),
		msg(0, messages.AddGroupToGroup{Parent: 31, Group: id}.Pack()),
		msg(0, messages.UpdateGroup{Group: id, B: 0x58, D: 6, Data: d, Info: messages.GroupInfo{Addr: any4}}.Pack()),
		msg(0, messages.RemoveGroupFromGroup{Parent: 1000, Group: id}.Pack()),
		msg(1, messages.RemovePlayerFromGroup{Group: id, Player: 2}.Pack()),
		msg(1, messages.AddGroupToGroup2{Group: newGroup, Flags: 0x301073, Text1: "C", Text3: "p"}.Pack()),
		msg(0, protocol.Message{ID: messages.IDChatCommand, Payload: append(make([]byte, 8), "/tell bert: x\x00"...)}),
	} {
		f.Add(m)
		all = append(all, m...)
	}
	f.Add(all)
	bans, err := accounts.NewBans("")
	if err != nil {
		f.Fatal(err)
	}
	f.Fuzz(func(t *testing.T, data []byte) {
		store, _ := accounts.Open("", accounts.Options{Iterations: 1})
		lb := New(Config{Name: "N", Zones: []Zone{{Name: "Z", Channels: []Channel{{Name: "C"}}}}, Admins: []string{"Anna"},
			Address: netip.MustParseAddrPort("127.0.0.1:1"), MaxPlayers: 9, ChannelPlayers: 9, MaxChatGroups: 3, MaxGames: 3},
			store, bans, slog.New(slog.DiscardHandler))
		defer lb.Close()
		now := time.Unix(1e9, 0)
		lb.SetTime(now)
		ep := protocol.NewEndpoint(lb, func(netip.AddrPort, []byte) {}, nil)
		lb.Attach(ep)
		var peers []*protocol.Peer
		for i, name := range []string{"Anna", "Bert"} {
			p := ep.Open(netip.AddrPortFrom(netip.AddrFrom4([4]byte{127, 0, 0, byte(i + 1)}), 5), now)
			p.State = protocol.StateOpen
			pl := &player{id: uint32(i + 1), name: name, peer: p, admin: i == 0, address: any4}
			p.Data = pl
			lb.players[pl.id] = pl
			peers = append(peers, p)
		}
		for len(data) >= 4 {
			n := min(int(binary.LittleEndian.Uint16(data[2:])), len(data)-4)
			lb.SetTime(now)
			lb.Deliver(peers[data[0]&1], protocol.Message{ID: data[1], Payload: data[4 : 4+n]})
			now = now.Add(time.Duration(data[0]>>1) * 20 * time.Millisecond)
			data = data[4+n:]
		}
		chats, games := 0, 0
		for _, g := range lb.groups {
			if !g.made {
				continue
			}
			if len(g.members) == 0 {
				t.Fatalf("group %d is empty", g.id)
			}
			if g.game != nil {
				games++
			} else {
				chats++
			}
			for _, parent := range g.parents {
				if lb.groups[parent.id] != parent {
					t.Fatalf("group %d below a group that is gone", g.id)
				}
			}
		}
		if chats != lb.chatMade || games != lb.games {
			t.Fatalf("%d chat groups (counted %d), %d games (counted %d)", chats, lb.chatMade, games, lb.games)
		}
		for _, p := range peers {
			lb.Closed(p, protocol.CloseClean)
		}
		if len(lb.players) != 0 || lb.chatMade != 0 || lb.games != 0 {
			t.Fatalf("left: %d players, %d chat groups, %d games", len(lb.players), lb.chatMade, lb.games)
		}
	})
}
