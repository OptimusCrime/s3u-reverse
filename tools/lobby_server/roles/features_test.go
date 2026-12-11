package roles

import (
	"net/netip"
	"testing"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

func command(group uint32, text string) protocol.Message {
	var w messages.Writer
	w.Dword(group).Dword(0).String(text)
	return protocol.Message{ID: messages.IDChatCommand, Payload: w.Bytes()}
}

func TestLobbyChatCommands(t *testing.T) {
	x := newLobbyHarness(t)
	a := netip.MustParseAddrPort("127.0.0.1:3343")
	x.logon(a, "Alice")
	x.send(a, join(GroupFirstChannel, 1, 3343))
	x.take(a)

	x.send(a, command(GroupFirstChannel, "/help"))
	expect(t, "help", x.take(a), `ChatCommandResponse(35) group=1000 b=0 texts=["Unknown command /help" "Try /s3re chat"]`)

	x.send(a, command(GroupFirstChannel, "/S3RE Chat"))
	expect(t, "chat", x.take(a),
		`ChatMessage(11) group=1000 player=999999 text="Line through message 11"`,
		`ChatMessage2(30) group=1000 player=999999 flags=0 text="Line through message 30"`,
		`ChatMessage2(30) group=1000 player=999999 flags=1 text="Whispered through message 30"`,
		`ChatCommandResponse(35) group=1000 b=0 texts=["done: chat"]`)

	x.send(a, command(GroupFirstChannel, "/s3re groups"))
	got := x.take(a)
	if len(got) != 9 || got[0] != `AddGroupToGroup(15) parent=1000 group=1999 flags=0x0 d=0 texts=["Extra" "Test group" ""]` {
		t.Errorf("groups: %q", got)
	}
	x.send(a, command(GroupFirstChannel, "/s3re ungroup"))
	expect(t, "ungroup", x.take(a), "RemoveGroupFromGroup(16) parent=1000 group=1999",
		`ChatCommandResponse(35) group=1000 b=0 texts=["done: ungroup"]`)

	x.send(a, command(GroupFirstChannel, "/s3re players"))
	expect(t, "players", x.take(a),
		`AddPlayerToGroup37(37) group=1000 player=777 addr=127.0.0.1:3345 name="Rich37" textB="b37" count=3 textC="BB"`,
		`AddPlayerToGroup38(38) group=1000 player=778 addr=127.0.0.1:3345 name="Rich38" textB="b38" count=4 textC="c38" count2=1`,
		`ChatCommandResponse(35) group=1000 b=0 texts=["done: players"]`)

	// Without a bot: invite answers that there is none.
	x.send(a, command(GroupFirstChannel, "/s3re invite"))
	expect(t, "invite", x.take(a), `ChatCommandResponse(35) group=1000 b=0 texts=["no bot (server option -features)"]`)

	// Not a member of the group: not answered.
	x.send(a, command(GroupFirstZone, "/s3re chat"))
	expect(t, "other group", x.take(a))

	// A private chat request to the server's member: accepted.
	var w messages.Writer
	w.Dword(GroupFirstChannel).Dword(0).Dword(0xffffffff).Dword(0).String("").String("").String("").Raw(make([]byte, 0x2c))
	x.send(a, protocol.Message{ID: messages.IDAddGroupToGroup, Payload: w.Bytes()})
	expect(t, "private chat", x.take(a), "Result(9) code=100 value=999999")
	x.send(a, command(GroupFirstChannel, "/s3re private"))
	expect(t, "private line", x.take(a), `ChatMessage2(30) group=0 player=999999 flags=0 text="Private line from the server"`,
		`ChatCommandResponse(35) group=1000 b=0 texts=["done: private"]`)
}

func TestLobbyFeaturesLogonAndBotMember(t *testing.T) {
	x := newLobbyHarness(t)
	x.lb.ClanLogon = true
	x.lb.Bot = NewBot("Bot")
	x.lb.BotAddr = netip.MustParseAddrPort("127.0.0.1:4000")
	a := netip.MustParseAddrPort("127.0.0.1:3343")
	x.logon(a, "Alice")
	expect(t, "clan logon", x.take(a), "Result(9) code=102 value=0", `ClanLogon(36) player=1 clan=42 text="BB"`)
	x.send(a, join(GroupFirstChannel, 1, 3343))
	expect(t, "join channel", x.take(a),
		`AddGroupToGroup(15) parent=0 group=1000 flags=0x0 d=0 texts=["Chat" "Talk here" ""]`,
		`AddPlayerToGroup(12) group=1000 player=999999 addr=127.0.0.1:3345 family=2 name="s3re"`,
		`AddPlayerToGroup(12) group=1000 player=999998 addr=127.0.0.1:4000 family=2 name="Bot"`,
		`AddPlayerToGroup(12) group=1000 player=1 addr=127.0.0.1:3343 family=2 name="Alice"`)
	x.send(a, command(GroupFirstChannel, "/s3re invite"))
	expect(t, "invite", x.take(a), `ChatCommandResponse(35) group=1000 b=0 texts=["done: invite"]`)
	select {
	case r := <-x.lb.Bot.requests:
		if r.client != a || r.group != GroupFirstChannel {
			t.Errorf("invite request %+v", r)
		}
	default:
		t.Errorf("no invite request")
	}
}

func TestBotOpensPrivateChat(t *testing.T) {
	bot := NewBot("Bot")
	var notes []string
	bot.Note = func(p *protocol.Peer, format string, args ...any) { notes = append(notes, format) }
	var sent [][]protocol.Message
	ep := protocol.NewEndpoint(bot, func(to netip.AddrPort, data []byte) {
		msgs, err := protocol.ParseBlock(data)
		if err != nil {
			t.Fatalf("bad block: %v", err)
		}
		sent = append(sent, msgs)
	}, nil)
	ep.Nonce = func() uint32 { return 7 }
	now := time.Date(2026, 12, 11, 12, 0, 0, 0, time.UTC)
	client := netip.MustParseAddrPort("127.0.0.1:3343")
	bot.Invite(client, GroupFirstChannel)
	bot.Poll(ep, now)
	ep.Flush(now)
	if len(sent) != 1 || len(sent[0]) != 3 || sent[0][1].ID != protocol.IDOpen || sent[0][2].ID != messages.IDAddGroupToGroup {
		t.Fatalf("block 1: %+v", sent)
	}
	// The client answers with its block 1 (its open, our block acked) and
	// accepts the chat.
	block := []protocol.Message{protocol.DwordMessage(protocol.IDMessageID, 1), protocol.DwordMessage(protocol.IDOpen, 33),
		protocol.DwordMessage(protocol.IDAcknowledge, 1), messages.Result{Code: 100, Value: 1}.Pack()}
	ep.Receive(client, protocol.EncodeBlock(block), now)
	if p := ep.Peer(client); p == nil || p.State != protocol.StateOpen {
		t.Fatalf("peer after the answer: %+v", p)
	}
	// A private line is echoed.
	block = []protocol.Message{protocol.DwordMessage(protocol.IDMessageID, 2),
		messages.ChatMessage2{Group: 0, Player: 1, Text: "hi"}.Pack()}
	sent = nil
	ep.Receive(client, protocol.EncodeBlock(block), now)
	ep.Flush(now)
	found := false
	for _, b := range sent {
		for _, m := range b {
			if m.ID == messages.IDChatMessage2 {
				c, _ := messages.UnpackChatMessage2(m.Payload)
				found = c.Group == 0 && c.Player == BotMemberID && c.Text == "Echo: hi"
			}
		}
	}
	if !found {
		t.Errorf("no echo: %+v", sent)
	}
}
