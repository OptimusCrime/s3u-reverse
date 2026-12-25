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
	// Game: a game group made by a client's AddGroupToGroup2 (32); its
	// record and description are sent along whenever it is described.
	Game *messages.AddGroupToGroup2
	Host *Player // the game's creator
	// IDs: the group's text ids, sent as IdList (20) after a join (the
	// message board's themes; the client asks for the texts,
	// GetTextMessage 22).
	IDs []uint32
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
	GroupFirstGame    uint32 = 5000
)

// ResultGroupCreated answers a group a client created (status (1, 0, id):
// the lobby manager in the game state adopts the id as its game group,
// CLobbyManager::TakeStatusMessage 0x452510; re/lobby_protocol.md 3.3).
const ResultGroupCreated uint32 = 12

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
	// Bot, when set, is a second member of every chat channel (the peer
	// role, its own address BotAddr; server option -features).
	Bot     *Bot
	BotAddr netip.AddrPort
	// ClanLogon answers a logon with ClanLogon (36) instead of OwnPlayer
	// (14) (server option -features).
	ClanLogon bool
	// MessageBoard adds a theme with texts to the message board (group 4)
	// of the default tree (server option -features; features.go).
	MessageBoard bool
	// Banners, when not empty, are the FTP URLs of the lobby banner: the
	// server page (group 1) asks for its image list (flag 0x4000000) and
	// each GetImageList (29) is answered with the next banner as the last
	// image (server option -banner; banner.go).
	Banners []string
	// Plan is the index role's logon plan (a "refuse:N" step refuses the
	// attempt's Logon; logon_plan.go).
	Plan *LogonPlan
	// Vanish, when set, is what the test command "/s3re vanish" calls after
	// its answer went out: the server closes the lobby role's socket, so
	// the client's next datagram finds the port closed (features.go).
	Vanish func()

	nextID     uint32
	nextGameID uint32
	banners    int // GetImageList answers so far
	players    map[netip.AddrPort]*Player
	groups     map[uint32]*Group
	server     *Player
	bot        *Player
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
		if lb.MessageBoard {
			lb.Groups = append(lb.Groups, MessageBoardGroups(lb.Groups)...)
		}
	}
	lb.groups = map[uint32]*Group{}
	for _, g := range lb.Groups {
		lb.groups[g.ID] = g
	}
	if len(lb.Banners) > 0 {
		if g := lb.groups[GroupServerPage]; g != nil {
			g.Flags |= messages.GroupFlagImageList
		}
	}
	if lb.ServerAddr.IsValid() {
		lb.server = &Player{ID: ServerMemberID, Name: lb.ServerName,
			Addr: messages.SockAddr{Family: 2, Addr: lb.ServerAddr}}
	}
	if lb.Bot != nil && lb.BotAddr.IsValid() {
		lb.bot = &Player{ID: lb.Bot.ID, Name: lb.Bot.Name, Addr: messages.SockAddr{Family: 2, Addr: lb.BotAddr}}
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
	case messages.IDAddGroupToGroup2:
		lb.createGame(p, m)
	case messages.IDRemoveGroupFromGroup:
		lb.unlinkGroup(p, m)
	case messages.IDGameStatus:
		lb.gameStatus(p, m)
	case messages.IDGetTextMessage:
		lb.textMessage(p, m)
	case messages.IDGetImageList:
		lb.imageList(p, m)
	case messages.IDChatCommand:
		lb.chatCommand(p, m)
	case messages.IDAddGroupToGroup:
		lb.privateChat(p, m)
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
	if code := RefuseCode(lb.Plan.Current()); code != 0 {
		p.Send(messages.Result{Code: code}.Pack())
		lb.note(p, "logon plan: logon %s refused with result %d", messages.Text(logon.Name), code)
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
	if lb.ClanLogon {
		// OnClanLogon 0x5d7830: the own player with a clan id and text.
		// Every player has a clan of its own: 42, 43, ...
		p.Send(messages.ClanLogon{Player: player.ID, Clan: TestClanID + player.ID - 1, Text: TestClanText}.Pack())
	} else {
		p.Send(messages.OwnPlayer{PlayerID: player.ID}.Pack())
	}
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
	if g.Game != nil {
		d := *g.Game
		d.Parent, d.Group = parent, g.ID
		return d.Pack()
	}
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
		if lb.bot != nil {
			p.Send(addPlayer(g.ID, lb.bot))
		}
		for _, o := range others {
			p.Send(addPlayer(g.ID, o))
		}
		p.Send(addPlayer(g.ID, pl))
		for _, o := range others {
			o.peer.Send(addPlayer(g.ID, pl))
		}
	}
	if len(g.IDs) > 0 {
		p.Send(messages.IDList{Group: g.ID, IDs: g.IDs}.Pack())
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

// createGame answers a client's AddGroupToGroup2 (32) with Group -1: a new
// game group below the channel Parent (CLobbyManager::HostGame 0x454780).
// The host's record gets the IP we see (its own says 0.0.0.0: joiners
// connect DirectPlay to that address, CMenuSharedData::RequestJoinLobbyGame
// 0x467e00); the game becomes a visible subgroup of the channel, which its
// members see as AddGroupToGroup2(channel, game) (their game list), and the
// host gets Result(12, id) (re/lobby_protocol.md 3.5; whether the original
// servers also sent the creator the group itself is unknown).
func (lb *Lobby) createGame(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "AddGroupToGroup2")
	if pl == nil {
		return
	}
	c, err := messages.UnpackAddGroupToGroup2(m.Payload)
	if err != nil {
		lb.note(p, "AddGroupToGroup2 not understood (%v); not answered", err)
		return
	}
	parent := lb.groups[c.Parent]
	if c.Group != 0xffffffff || parent == nil || !parent.has(pl) {
		p.Send(messages.Result{Code: ResultGroupFailed, Value: c.Group}.Pack())
		lb.note(p, "player %d: AddGroupToGroup2 group %d in %d (not a new game in a joined group); refused", pl.ID, int32(c.Group), c.Parent)
		return
	}
	if lb.nextGameID == 0 {
		lb.nextGameID = GroupFirstGame
	}
	id := lb.nextGameID
	lb.nextGameID++
	c.Entry.Addr = c.Entry.Addr.WithObservedAddress(p.Addr)
	g := &Group{ID: id, Name: c.Text1, Text: c.Text2, Flags: c.Flags, Game: &c, Host: pl}
	lb.groups[id] = g
	parent.Children = append(parent.Children, id)
	g.members = append(g.members, pl)
	for _, o := range parent.members {
		if o.peer != nil && o != pl {
			o.peer.Send(describeGroup(parent.ID, g))
		}
	}
	p.Send(messages.Result{Code: ResultGroupCreated, Value: id}.Pack())
	lb.note(p, "player %d creates game %d %s in group %d (host %s)", pl.ID, id, messages.Text(c.Text1), parent.ID, c.Entry.Addr.Addr)
}

// unlinkGroup answers a RemoveGroupFromGroup (16): the host unlinks its
// game from the channel when the game starts (CLobbyManager 0x454c20), so
// later members of the channel don't see it. The game group itself stays
// (its members are in it until the game ends). Nothing is sent: the
// client's handling of a server's 16 is not known yet.
func (lb *Lobby) unlinkGroup(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "RemoveGroupFromGroup")
	if pl == nil {
		return
	}
	r, err := messages.UnpackRemoveGroupFromGroup(m.Payload)
	if err != nil {
		lb.note(p, "RemoveGroupFromGroup not understood (%v)", err)
		return
	}
	parent, g := lb.groups[r.Parent], lb.groups[r.Group]
	if parent == nil || g == nil || g.Host != pl {
		lb.note(p, "player %d: RemoveGroupFromGroup %d from %d (not its game); ignored", pl.ID, r.Group, r.Parent)
		return
	}
	for i, id := range parent.Children {
		if id == g.ID {
			parent.Children = append(parent.Children[:i], parent.Children[i+1:]...)
			break
		}
	}
	lb.note(p, "player %d unlinks game %d from group %d", pl.ID, g.ID, parent.ID)
}

// gameStatus answers a GameStatus (31) with Result(108) "stored"; nothing is
// kept (no ladder).
func (lb *Lobby) gameStatus(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "GameStatus")
	if pl == nil {
		return
	}
	g, err := messages.UnpackGameStatus(m.Payload)
	if err != nil {
		lb.note(p, "GameStatus not understood (%v); not answered", err)
		return
	}
	p.Send(messages.Result{Code: messages.ResultGameStatusStored, Value: 0}.Pack())
	if lb.ClanLogon && g.Tick == 0 {
		// A line from the server during the game (CLogicThread::PollLobbyChat 0x540f40).
		p.Send(messages.ChatCommandResponse{Group: g.Group, Texts: []string{"The game is stored"}}.Pack())
	}
	lb.note(p, "player %d: status of game %d at tick %d (flags %d, winner %d, %d players)", pl.ID, g.Group, g.Tick, g.Flags,
		int32(g.Winner), len(g.Players))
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
