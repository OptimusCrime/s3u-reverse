package roles

import (
	"net/netip"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// Bot is the peer role (server option -features): a second member of every
// chat channel ("Bot", BotMemberID) on its own UDP port, which talks to the
// clients peer to peer as another player's game would. The game opens
// private chats directly between players: a request is an AddGroupToGroup
// (15) with group 0 from the other player's address in a block 1 with the
// open (OnAddGroupToGroup 0x5d2790, "from a player"; the sender must be a
// member of the group at that address), the answer a Result (100 / 101)
// from the client (AnswerPrivateChat 0x5ca210), the lines ChatMessage2 (30)
// with group 0 both ways. The bot asks when the lobby role's test command
// "/s3re invite" tells it to (Invite), accepts the client's requests, and
// echoes every private line.
type Bot struct {
	ID   uint32
	Name string
	Note Notef

	requests chan botRequest
}

// BotMemberID is the bot's player id (our choice, next to ServerMemberID).
const BotMemberID uint32 = 999998

type botRequest struct {
	client netip.AddrPort
	group  uint32
	bad    uint8 // non-zero: send a message of this id instead (Bad)
	sync   bool  // send a chat line to group instead (Sync)
}

// NewBot creates the peer role.
func NewBot(name string) *Bot {
	return &Bot{ID: BotMemberID, Name: name, requests: make(chan botRequest, 16)}
}

func (b *Bot) note(p *protocol.Peer, format string, args ...any) {
	if b.Note != nil {
		b.Note(p, format, args...)
	}
}

// Invite asks the bot to open a private chat with the client at addr in
// group (safe from another goroutine; Poll carries it out).
func (b *Bot) Invite(client netip.AddrPort, group uint32) {
	select {
	case b.requests <- botRequest{client: client, group: group}:
	default:
	}
}

// Sync makes the bot open a connection to the client at addr and send a
// chat line (Message11) to group, one the client never joined: its
// ASSERT(vJoinedGroups.contains ...) throws a CSyncError.
func (b *Bot) Sync(client netip.AddrPort, group uint32) {
	select {
	case b.requests <- botRequest{client: client, group: group, sync: true}:
	default:
	}
}

// Bad makes the bot open a connection to the client at addr and send a
// message the client never accepts (id: its handler is the base class's
// ASSERT(false), a data error that closes the connection).
func (b *Bot) Bad(client netip.AddrPort, id uint8) {
	select {
	case b.requests <- botRequest{client: client, bad: id}:
	default:
	}
}

// Poll runs the pending requests on the bot's endpoint (from its goroutine).
func (b *Bot) Poll(ep *protocol.Endpoint, now time.Time) {
	for {
		select {
		case r := <-b.requests:
			if r.sync {
				// On the open connection when there is one (a private
				// chat's), in an unguaranteed block: the client knows the
				// player, and the CSyncError holds the rest of the block
				// back (CPlayerProtocol::HoldBackMessagesFrom); else on a
				// new connection.
				line := messages.ChatMessage11{Group: r.group, Player: b.ID, Text: "Bot line to a group never joined"}.Pack()
				if p := ep.Peer(r.client); p != nil && p.State == protocol.StateOpen {
					// Unguaranteed: the client hands out blocks in sequence
					// with its "take" flag set (a CSyncError then closes the
					// connection); an unguaranteed block is delivered after
					// it, where the catch holds the rest back.
					// First a private line in a block whose id skips one:
					// taken out of order, so the client's protocol has an
					// id ahead of sequence, which the catch requires
					// (IsIdle_606550 0 only then).
					ep.SkipSequenceID(p)
					p.Send(messages.ChatMessage2{Group: 0, Player: b.ID, Text: "Out of order"}.Pack())
					ep.Flush(now)
					ep.SendUnguaranteed(p, line)
					b.note(p, "bot %d sends a chat line to group %d (unguaranteed, open connection)", b.ID, r.group)
					continue
				}
				p := ep.Open(r.client, now)
				p.Send(line)
				b.note(p, "bot %d sends a chat line to group %d", b.ID, r.group)
				continue
			}
			p := ep.Open(r.client, now)
			if r.bad != 0 {
				p.Send(protocol.Message{ID: r.bad, Payload: badPayload(r.bad)})
				b.note(p, "bot %d sends message id %d", b.ID, r.bad)
				continue
			}
			p.Send(messages.AddGroupToGroup{Parent: r.group, Group: 0}.Pack())
			b.note(p, "bot %d asks for a private chat in group %d", b.ID, r.group)
		default:
			return
		}
	}
}

func (b *Bot) Opened(p *protocol.Peer) {}

func (b *Bot) Deliver(p *protocol.Peer, m protocol.Message) {
	switch m.ID {
	case messages.IDAddGroupToGroup:
		// The client asks us for a private chat (OpenPrivateChat 0x5cb0b0:
		// group 0, the channel as parent): accepted (OnResult 100 there).
		r, err := messages.UnpackAddGroupToGroupAny(m.Payload)
		if err != nil || r.Group != 0 {
			b.note(p, "AddGroupToGroup not a private chat request; not answered")
			return
		}
		p.Send(messages.Result{Code: ResultPrivateChatAccepted, Value: b.ID}.Pack())
		b.note(p, "private chat request in group %d accepted", r.Parent)
	case messages.IDResult:
		r, err := messages.UnpackResult(m.Payload)
		if err != nil {
			b.note(p, "Result not understood (%v)", err)
			return
		}
		b.note(p, "private chat answer %d from player %d", r.Code, r.Value)
	case messages.IDChatMessage2:
		c, err := messages.UnpackChatMessage2(m.Payload)
		if err != nil {
			b.note(p, "ChatMessage2 not understood (%v)", err)
			return
		}
		if c.Group != 0 {
			b.note(p, "chat: player %d in group %d (flags %d): %s", c.Player, c.Group, c.Flags, messages.Text(c.Text))
			return
		}
		b.note(p, "private chat: player %d: %s", c.Player, messages.Text(c.Text))
		p.Send(messages.ChatMessage2{Group: 0, Player: b.ID, Text: "Echo: " + c.Text}.Pack())
	default:
		b.note(p, "no answer for %s at the bot", messages.Name(m.ID))
	}
}

// Unconnected logs the group chat lines clients send the bot as a channel
// member before any connection exists (unguaranteed blocks).
func (b *Bot) Unconnected(from netip.AddrPort, m protocol.Message) {
	if m.ID != messages.IDChatMessage2 {
		return
	}
	if c, err := messages.UnpackChatMessage2(m.Payload); err == nil {
		b.note(nil, "chat: player %d in group %d (flags %d): %s", c.Player, c.Group, c.Flags, messages.Text(c.Text))
	}
}

func (b *Bot) Closed(p *protocol.Peer, kind protocol.CloseKind) {
	b.note(p, "private chat connection closed (%s)", kind)
}

// badPayload is a well-formed payload for the client-to-server messages
// the client never accepts (re/lobby_protocol.md 3.1), so that it reaches
// the handler (the base class's ASSERT(false)) instead of failing to parse.
func badPayload(id uint8) []byte {
	var w messages.Writer
	switch id {
	case messages.IDLogout:
	case messages.IDCheckFileVersion:
		w.Dword(160).Dword(4).Dword(1)
	case messages.IDGetTextMessage, messages.IDGetImageList:
		w.Dword(1000)
	case messages.IDGameStatus:
		w.Dword(1000).Dword(0).Dword(0).Dword(0).String("map").Dword(0)
	case messages.IDChatCommand:
		w.Dword(1000).Dword(0).String("/bad")
	default:
		w.Dword(0)
	}
	return w.Bytes()
}
