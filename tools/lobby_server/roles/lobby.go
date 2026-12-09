package roles

import (
	"fmt"
	"net/netip"
	"sort"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// Player is a logged-on client of the lobby role.
type Player struct {
	ID   uint32
	Name string
	// Addr is the player's address as the other clients must use it: the
	// port from its joins, the IP we see its datagrams come from (its own
	// record says 0.0.0.0, re/lobby_protocol.md 3.1 "Note on addresses").
	Addr messages.SockAddr
	peer *protocol.Peer // nil for the server's own chat member
}

// String is for logs.
func (pl *Player) String() string { return fmt.Sprintf("player %d %s", pl.ID, messages.Text(pl.Name)) }

// Group is one node of the lobby's group tree (re/lobby_protocol.md 3.4):
// the client hard-codes the top-level ids (1 server page, 2 zones, 3 games,
// 4 message board, 30..38 game option groups); below them the server
// chooses (zones, chat channels).
type Group struct {
	ID       uint32
	Name     string // text 1 (the client's group name)
	Text     string // text 2 (shown next to the name in the lists)
	Flags    uint32
	Children []uint32 // visible subgroups (sent as AddGroupToGroup(this, child))
	// Chat: a chat channel; its members are listed to each other
	// (AddPlayerToGroup) and the server's chat member is one of them.
	Chat    bool
	members []*Player // in join order
}

// Group ids of the default tree. Top level: hard-coded in the client
// (CLobbyManager::EnterState 0x451160, SetOptionMask 0x457030). Zones and
// channels: our choice (outside every id the client uses itself).
const (
	GroupServerPage   uint32 = 1
	GroupZones        uint32 = 2
	GroupGames        uint32 = 3
	GroupMessageBoard uint32 = 4
	GroupOptionFirst  uint32 = 30
	GroupOptionLast   uint32 = 38
	GroupFirstZone    uint32 = 100
	GroupFirstChannel uint32 = 1000
)

// ServerMemberID is the player id of the server's own member of every chat
// channel (our choice; logons count from 1 and never get near it).
const ServerMemberID uint32 = 999999

// ResultGroupFailed answers a join of a group we do not have (status (1, 4,
// id) on the client; re/lobby_protocol.md 3.3, meaning G).
const ResultGroupFailed uint32 = 10

// DefaultGroups is the tree a new lobby serves: the top-level groups, one
// zone with two chat channels.
func DefaultGroups(serverName string) []*Group {
	groups := []*Group{
		{ID: GroupServerPage, Name: serverName, Text: "s3re test lobby server"},
		{ID: GroupZones, Name: "Zones", Children: []uint32{GroupFirstZone}},
		{ID: GroupGames, Name: "Games"},
		{ID: GroupMessageBoard, Name: "Message board"},
		{ID: GroupFirstZone, Name: "s3re", Text: "Test zone", Children: []uint32{GroupFirstChannel, GroupFirstChannel + 1}},
		{ID: GroupFirstChannel, Name: "Chat", Text: "Talk here", Chat: true},
		{ID: GroupFirstChannel + 1, Name: "Quiet", Text: "Second channel", Chat: true},
	}
	for id := GroupOptionFirst; id <= GroupOptionLast; id++ {
		groups = append(groups, &Group{ID: id, Name: fmt.Sprintf("Option %d", id-GroupOptionFirst)})
	}
	return groups
}

// Lobby is the lobby server role (default UDP 3345).
type Lobby struct {
	Note Notef
	// FirstPlayerID is the id given to the first logon (default 1); later
	// logons count up.
	FirstPlayerID uint32
	// ServerName names the server's chat member (default "s3re").
	ServerName string
	// ServerAddr is the address the clients reach the lobby role at (the
	// advertised address). When valid, every chat channel has the server
	// as a member at this address, so the clients' peer-to-peer chat
	// (ChatMessage2 to each member) reaches the server too. Our choice: it
	// lets the server see (and log) chat; the original servers' way is
	// unknown (re/lobby_protocol.md 6, item 8).
	ServerAddr netip.AddrPort
	// Groups is the group tree (default DefaultGroups(ServerName)).
	Groups []*Group

	nextID  uint32
	players map[netip.AddrPort]*Player
	groups  map[uint32]*Group
	server  *Player
}

func (lb *Lobby) note(p *protocol.Peer, format string, args ...any) {
	if lb.Note != nil {
		lb.Note(p, format, args...)
	}
}

func (lb *Lobby) init() {
	if lb.players != nil {
		return
	}
	lb.players = map[netip.AddrPort]*Player{}
	if lb.ServerName == "" {
		lb.ServerName = "s3re"
	}
	if lb.Groups == nil {
		lb.Groups = DefaultGroups(lb.ServerName)
	}
	lb.groups = map[uint32]*Group{}
	for _, g := range lb.Groups {
		lb.groups[g.ID] = g
	}
	if lb.ServerAddr.IsValid() {
		lb.server = &Player{ID: ServerMemberID, Name: lb.ServerName,
			Addr: messages.SockAddr{Family: 2, Addr: lb.ServerAddr}}
	}
}

// Players returns the logged-on players by address.
func (lb *Lobby) Players() map[netip.AddrPort]*Player { lb.init(); return lb.players }

// Group returns a group of the tree (nil if unknown).
func (lb *Lobby) Group(id uint32) *Group { lb.init(); return lb.groups[id] }

// Members returns a group's members in join order (the server's chat member
// not included).
func (g *Group) Members() []*Player { return append([]*Player(nil), g.members...) }

func (g *Group) has(pl *Player) bool {
	for _, m := range g.members {
		if m == pl {
			return true
		}
	}
	return false
}

func (g *Group) remove(pl *Player) {
	for i, m := range g.members {
		if m == pl {
			g.members = append(g.members[:i], g.members[i+1:]...)
			return
		}
	}
}

func (lb *Lobby) Opened(p *protocol.Peer) {}

func (lb *Lobby) Deliver(p *protocol.Peer, m protocol.Message) {
	lb.init()
	switch m.ID {
	case messages.IDLogon:
		lb.logon(p, m)
	case messages.IDLogout:
		if pl, ok := p.Data.(*Player); ok {
			lb.note(p, "player %d logs out", pl.ID)
			lb.drop(p, pl)
		}
	case messages.IDAddPlayerToGroup:
		lb.join(p, m)
	case messages.IDRemovePlayerFromGroup:
		lb.leave(p, m)
	case messages.IDChatMessage2:
		lb.chat(p, m)
	default:
		lb.note(p, "no answer yet for %s", messages.Name(m.ID))
	}
}

func (lb *Lobby) logon(p *protocol.Peer, m protocol.Message) {
	logon, err := messages.UnpackLogon(m.Payload)
	if err != nil {
		lb.note(p, "Logon not understood (%v); not answered", err)
		return
	}
	if _, ok := p.Data.(*Player); ok {
		// The client accepts one OwnPlayer per logon (ASSERT(lpPlayer == NULL)).
		lb.note(p, "second Logon on one connection; not answered")
		return
	}
	if lb.nextID == 0 {
		lb.nextID = lb.FirstPlayerID
		if lb.nextID == 0 {
			lb.nextID = 1
		}
	}
	player := &Player{ID: lb.nextID, Name: logon.Name, peer: p,
		Addr: messages.SockAddr{Family: 2, Addr: p.Addr}}
	lb.nextID++
	p.Data = player
	lb.players[p.Addr] = player
	// Any serial and password are accepted; neither is stored or logged.
	// The result must come first: it makes us the client's server, which
	// OwnPlayer requires.
	p.Send(messages.Result{Code: messages.ResultLogonOK}.Pack())
	p.Send(messages.OwnPlayer{PlayerID: player.ID}.Pack())
	lb.note(p, "logon %s accepted as player %d", messages.Text(logon.Name), player.ID)
}

func (lb *Lobby) player(p *protocol.Peer, what string) *Player {
	pl, ok := p.Data.(*Player)
	if !ok {
		lb.note(p, "%s before a logon; ignored", what)
		return nil
	}
	return pl
}

func describeGroup(parent uint32, g *Group) protocol.Message {
	return messages.AddGroupToGroup{Parent: parent, Group: g.ID, Flags: g.Flags, Text1: g.Name, Text2: g.Text}.Pack()
}

func addPlayer(group uint32, pl *Player) protocol.Message {
	return messages.AddPlayerToGroup{Group: group, Player: pl.ID, Addr: pl.Addr, Name: pl.Name}.Pack()
}

// join answers a JoinGroup (12). What the client needs (re/lobby_protocol.md
// 3.4): AddGroupToGroup(0, G) puts G into its joined groups (it must not be
// there yet: the client's ASSERT would close the connection), then
// AddGroupToGroup(G, child) for each visible subgroup and, for a chat
// channel, AddPlayerToGroup(G, member) for each member including itself.
// No Result: Result 12 (status (1, 0, id)) would make the lobby manager
// leave the group again outside the chat/game states (TakeStatusMessage
// 0x452510); it is the answer to creating a group.
func (lb *Lobby) join(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "JoinGroup")
	if pl == nil {
		return
	}
	j, err := messages.UnpackJoinGroup(m.Payload)
	if err != nil {
		lb.note(p, "JoinGroup not understood (%v); not answered", err)
		return
	}
	if j.Player != pl.ID {
		lb.note(p, "JoinGroup for player %d from player %d; ignored", j.Player, pl.ID)
		return
	}
	g := lb.groups[j.Group]
	if g == nil {
		p.Send(messages.Result{Code: ResultGroupFailed, Value: j.Group}.Pack())
		lb.note(p, "player %d: no group %d; join refused", pl.ID, j.Group)
		return
	}
	if g.has(pl) {
		lb.note(p, "player %d is already in group %d; not answered", pl.ID, g.ID)
		return
	}
	if g.Flags&messages.GroupFlagPassword != 0 && j.Password == "" {
		// (No group of ours has a password yet.)
		p.Send(messages.Result{Code: ResultGroupFailed, Value: j.Group}.Pack())
		lb.note(p, "player %d: group %d needs a password; join refused", pl.ID, g.ID)
		return
	}
	// The address other clients chat to: the port the client gives, the IP
	// we see.
	pl.Addr = j.Addr.WithObservedAddress(p.Addr)
	others := g.Members()
	g.members = append(g.members, pl)
	p.Send(describeGroup(0, g))
	for _, id := range g.Children {
		if c := lb.groups[id]; c != nil {
			p.Send(describeGroup(g.ID, c))
		}
	}
	if g.Chat {
		if lb.server != nil {
			p.Send(addPlayer(g.ID, lb.server))
		}
		for _, o := range others {
			p.Send(addPlayer(g.ID, o))
		}
		p.Send(addPlayer(g.ID, pl))
		for _, o := range others {
			o.peer.Send(addPlayer(g.ID, pl))
		}
	}
	lb.note(p, "player %d joins group %d %s (address %s; %d members)", pl.ID, g.ID, messages.Text(g.Name), pl.Addr.Addr, len(g.members))
}

// leave answers a RemovePlayerFromGroup (13). The client's LeaveGroup
// 0x5ca5e0 only sends it; the group leaves the client's list when the
// server's RemovePlayerFromGroup for its own player arrives
// (OnRemovePlayerFromGroup 0x5d6af0), so the server echoes it (and tells
// the other members of a chat channel).
func (lb *Lobby) leave(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "RemovePlayerFromGroup")
	if pl == nil {
		return
	}
	r, err := messages.UnpackRemovePlayerFromGroup(m.Payload)
	if err != nil {
		lb.note(p, "RemovePlayerFromGroup not understood (%v); not answered", err)
		return
	}
	g := lb.groups[r.Group]
	if g == nil || !g.has(pl) || r.Player != pl.ID {
		lb.note(p, "player %d leaves group %d (player %d), not a member; not answered", pl.ID, r.Group, r.Player)
		return
	}
	lb.removeMember(g, pl, true)
	lb.note(p, "player %d leaves group %d (%d members)", pl.ID, g.ID, len(g.members))
}

func (lb *Lobby) removeMember(g *Group, pl *Player, tellSelf bool) {
	g.remove(pl)
	msg := messages.RemovePlayerFromGroup{Group: g.ID, Player: pl.ID}.Pack()
	if tellSelf {
		pl.peer.Send(msg)
	}
	if g.Chat {
		for _, o := range g.members {
			o.peer.Send(msg)
		}
	}
}

// chat logs a chat line that reached the server's chat member. The other
// members got it from the sender directly (CLobbySession::SendChatMessage
// 0x5c62b0 sends to each member's address), so nothing is relayed.
func (lb *Lobby) chat(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "ChatMessage2")
	if pl == nil {
		return
	}
	c, err := messages.UnpackChatMessage2(m.Payload)
	if err != nil {
		lb.note(p, "ChatMessage2 not understood (%v)", err)
		return
	}
	lb.note(p, "chat: player %d in group %d (flags %d): %s", c.Player, c.Group, c.Flags, messages.Text(c.Text))
}

// drop removes a player that logged out or whose connection is gone from
// every group (the other members of chat channels are told).
func (lb *Lobby) drop(p *protocol.Peer, pl *Player) {
	ids := make([]uint32, 0, len(lb.groups))
	for id := range lb.groups {
		ids = append(ids, id)
	}
	sort.Slice(ids, func(i, j int) bool { return ids[i] < ids[j] })
	for _, id := range ids {
		if g := lb.groups[id]; g.has(pl) {
			lb.removeMember(g, pl, false)
		}
	}
	delete(lb.players, p.Addr)
	p.Data = nil
}

func (lb *Lobby) Unconnected(from netip.AddrPort, m protocol.Message) {}

func (lb *Lobby) Closed(p *protocol.Peer, kind protocol.CloseKind) {
	if pl, ok := p.Data.(*Player); ok {
		lb.note(p, "player %d gone (%s)", pl.ID, kind)
		lb.drop(p, pl)
	}
}
