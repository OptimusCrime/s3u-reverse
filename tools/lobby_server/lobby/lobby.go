// Package lobby is the lobby server for real players: accounts, zones and
// chat channels, chat, the games list and starting games. It is a
// protocol.Handler like the test equipment's lobby role (package roles),
// which stays as it is; what the client expects is in re/lobby_protocol.md.
//
// Everything here runs in the goroutine that drives the endpoint, except the
// password hashes (logon.go). Nothing a client sends is trusted: ids must be
// its own, texts are cleaned, sizes and numbers are bounded.
package lobby

import (
	"net/netip"
	"slices"
	"time"

	"s3re/lobbyserver/accounts"
	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// Registration says who may make an account.
type Registration string

const (
	// RegisterInGame: with the game's "create player" dialog (or a first
	// logon the game marks as a new player's).
	RegisterInGame Registration = "game"
	// RegisterFirstLogon: a logon with an unknown name makes the account too.
	RegisterFirstLogon Registration = "first-logon"
	// RegisterClosed: only the operator (s3lobby account add).
	RegisterClosed Registration = "closed"
)

// Channel is one chat channel of the configuration.
type Channel struct {
	Name       string `json:"name"`
	Text       string `json:"text"`
	MaxPlayers int    `json:"max_players"` // 0: Config.ChannelPlayers
}

// Zone is a group of channels.
type Zone struct {
	Name     string    `json:"name"`
	Text     string    `json:"text"`
	Channels []Channel `json:"channels"`
}

// Config is the lobby's configuration; texts are UTF-8.
type Config struct {
	Name    string
	Zones   []Zone
	Motd    []string // message of the day: title, then lines
	MotdDE  []string // for the German game (empty: Motd)
	Admins  []string // names of the accounts with the operator's commands
	Address netip.AddrPort
	// DirectChat lists the players' own addresses, so the clients send each
	// other their chat as with the original servers. Otherwise every member
	// is listed at our Address: the clients send us their chat and we pass
	// it on.
	DirectChat     bool
	Registration   Registration
	MaxPlayers     int
	ChannelPlayers int
	MaxChatGroups  int
	MaxGames       int
	// Per IP address and hour.
	FailedLogons, NewAccounts int
	// HashWorkers is how many passwords are hashed at once.
	HashWorkers int
}

// Group ids. The client has the top-level ones built in
// (CLobbyManager::EnterState 0x451160, SetOptionMask 0x457030).
const (
	groupServerPage   uint32 = 1
	groupZones        uint32 = 2
	groupGames        uint32 = 3
	groupMessageBoard uint32 = 4
	groupOptionFirst  uint32 = 30
	groupOptionLast   uint32 = 38
	groupFirstZone    uint32 = 100
	groupFirstChannel uint32 = 1000
	groupFirstMade    uint32 = 100000 // chat groups and games made by players
)

// The server page's texts: the client picks the message of the day by its
// language (CLobbyManager::Update 0x4532f0).
const (
	textMotdDE uint32 = 0x91
	textMotd   uint32 = 0x92
)

const newGroup uint32 = 0xffffffff

// Results (re/lobby_protocol.md 3.3).
const (
	resultLogonFailed  uint32 = 1 // "LogonResult", a general refusal
	resultNameRefused  uint32 = 2 // new player: the name can't be used; else as 3
	resultWrongLogon   uint32 = 3
	resultGroupFailed  uint32 = 10
	resultGroupCreated uint32 = 12
)

// player is somebody logged on.
type player struct {
	id      uint32
	name    string // the game's bytes
	admin   bool
	peer    *protocol.Peer
	address messages.SockAddr // where the other members are told to send chat
	groups  []*group
	game    *group // the game it hosts
	since   time.Time

	requests, lines, creations bucket
	muted                      bool // told that it writes too fast
	last                       chatLine
}

type chatLine struct {
	group, flags uint32
	text         string
	at           time.Time
}

// group is a node of the tree the client sees.
type group struct {
	id         uint32
	name, text string // the game's bytes
	flags      uint32
	parents    []*group
	children   []*group
	members    []*player
	chat       bool // its members are listed to each other
	made       bool // by a player: gone when empty
	max        int
	password   string
	game       *messages.AddGroupToGroup2
	host       *player
	texts      []uint32
}

// Counts are the lobby's numbers for the statistics.
type Counts struct {
	Players, ChatGroups, Games                                     int
	Logons, Refused, Registered, ChatLines, GamesMade, GamesReport uint64
}

// Lobby is the handler.
type Lobby struct {
	cfg      Config
	accounts *accounts.Store
	bans     *accounts.Bans
	ep       *protocol.Endpoint
	log      Logger
	now      time.Time

	players  map[uint32]*player // by id
	groups   map[uint32]*group
	zones    []*group
	nextMade uint32
	chatMade int
	games    int
	counts   Counts
	admins   map[string]bool

	waiting   map[*protocol.Peer]time.Time // not logged on yet
	throttles map[netip.Addr]*throttle
	hasher    *hasher
	lastSweep time.Time
	lastBans  time.Time
	closing   bool
}

// Logger gets the lobby's log lines. They hold player ids, never names,
// texts, addresses or anything secret.
type Logger interface {
	Info(msg string, args ...any)
	Warn(msg string, args ...any)
	Debug(msg string, args ...any)
}

// New builds the lobby; Attach must follow before the first datagram.
func New(cfg Config, store *accounts.Store, bans *accounts.Bans, log Logger) *Lobby {
	lb := &Lobby{cfg: cfg, accounts: store, bans: bans, log: log, players: map[uint32]*player{}, groups: map[uint32]*group{},
		nextMade: groupFirstMade, admins: map[string]bool{}, waiting: map[*protocol.Peer]time.Time{},
		throttles: map[netip.Addr]*throttle{}, now: time.Now()}
	for _, name := range cfg.Admins {
		lb.admins[accounts.Key(name)] = true
	}
	lb.hasher = newHasher(max(cfg.HashWorkers, 1), store)
	lb.buildTree()
	return lb
}

// Attach sets the endpoint the lobby is the handler of.
func (lb *Lobby) Attach(ep *protocol.Endpoint) { lb.ep = ep }

// Close stops the workers.
func (lb *Lobby) Close() { lb.hasher.close() }

// Counts returns the numbers of the moment.
func (lb *Lobby) Counts() Counts {
	c := lb.counts
	c.Players, c.ChatGroups, c.Games = len(lb.players), lb.chatMade, lb.games
	return c
}

func (lb *Lobby) buildTree() {
	add := func(parent *group, g *group) *group {
		lb.groups[g.id] = g
		if parent != nil {
			parent.children = append(parent.children, g)
			g.parents = append(g.parents, parent)
		}
		return g
	}
	add(nil, &group{id: groupServerPage, name: accounts.ToGame(lb.cfg.Name), texts: []uint32{textMotdDE, textMotd}})
	zones := add(nil, &group{id: groupZones, name: "Zones"})
	add(nil, &group{id: groupGames, name: "Games"})
	add(nil, &group{id: groupMessageBoard, name: "Message board"})
	for id := groupOptionFirst; id <= groupOptionLast; id++ {
		add(nil, &group{id: id, name: "Games"})
	}
	channel := groupFirstChannel
	for i, z := range lb.cfg.Zones {
		zone := add(zones, &group{id: groupFirstZone + uint32(i), name: accounts.ToGame(z.Name), text: accounts.ToGame(z.Text)})
		lb.zones = append(lb.zones, zone)
		for _, c := range z.Channels {
			places := c.MaxPlayers
			if places == 0 {
				places = lb.cfg.ChannelPlayers
			}
			add(zone, &group{id: channel, name: accounts.ToGame(c.Name), text: accounts.ToGame(c.Text), chat: true, max: places})
			channel++
		}
	}
}

// --- protocol.Handler --------------------------------------------------------

// SetTime is the time of what follows (the endpoint's callbacks have none).
func (lb *Lobby) SetTime(now time.Time) { lb.now = now }

func (lb *Lobby) Opened(p *protocol.Peer) {
	lb.waiting[p] = lb.now
	if lb.closing || lb.bans.IP(p.Addr.Addr(), lb.now) {
		lb.ep.Drop(p)
	}
}

func (lb *Lobby) Unconnected(netip.AddrPort, protocol.Message) {}

func (lb *Lobby) Closed(p *protocol.Peer, kind protocol.CloseKind) {
	delete(lb.waiting, p)
	if pl, ok := p.Data.(*player); ok {
		lb.log.Info("player left", "player", pl.id, "how", kind.String())
		lb.remove(pl)
	}
	p.Data = nil
}

func (lb *Lobby) Deliver(p *protocol.Peer, m protocol.Message) {
	if p.State != protocol.StateOpen && p.State != protocol.StateAnswered {
		return
	}
	if m.ID == messages.IDLogon {
		lb.logon(p, m)
		return
	}
	pl, ok := p.Data.(*player)
	if !ok {
		return
	}
	if m.ID != messages.IDChatMessage2 && !pl.requests.take(lb.now, requestsPerSecond, requestBurst) {
		return
	}
	var err error
	switch m.ID {
	case messages.IDLogout:
		lb.log.Info("player left", "player", pl.id, "how", "logout")
		lb.remove(pl)
		p.Data = nil
		lb.waiting[p] = lb.now
	case messages.IDAddPlayerToGroup:
		err = lb.join(pl, m)
	case messages.IDRemovePlayerFromGroup:
		err = lb.leave(pl, m)
	case messages.IDChatMessage2:
		err = lb.chat(pl, m)
	case messages.IDChatCommand:
		err = lb.command(pl, m)
	case messages.IDAddGroupToGroup:
		err = lb.linkGame(pl, m)
	case messages.IDAddGroupToGroup2:
		err = lb.create(pl, m)
	case messages.IDUpdateGroup:
		err = lb.updateGame(pl, m)
	case messages.IDRemoveGroupFromGroup:
		err = lb.unlinkGame(pl, m)
	case messages.IDGameStatus:
		err = lb.gameStatus(pl, m)
	case messages.IDGetTextMessage:
		err = lb.textMessage(pl, m)
	case messages.IDGetImageList:
		r := messages.NewReader(m.Payload)
		if g := r.Dword(); r.End() == nil && pl.in(lb.groups[g]) {
			p.Send(messages.ImageList{Group: g}.Pack())
		}
	default:
		lb.log.Debug("message not used", "player", pl.id, "message", messages.Name(m.ID))
	}
	if err != nil {
		lb.log.Debug("message not understood", "player", pl.id, "message", messages.Name(m.ID))
	}
}

// Poll does what doesn't wait for a message: finished password hashes,
// connections that never log on, changes of the ban list. Call it often.
func (lb *Lobby) Poll(now time.Time) {
	lb.now = now
	lb.takeHashes()
	if now.Sub(lb.lastSweep) < time.Second {
		return
	}
	lb.lastSweep = now
	for p, since := range lb.waiting {
		if now.Sub(since) >= logonTime {
			delete(lb.waiting, p)
			lb.ep.Drop(p)
		}
	}
	for ip, t := range lb.throttles {
		if now.Sub(t.since) >= time.Hour {
			delete(lb.throttles, ip)
		}
	}
	if now.Sub(lb.lastBans) >= banInterval {
		lb.lastBans = now
		changed, err := lb.bans.Reload()
		if err != nil {
			lb.log.Warn("ban list not taken", "error", err)
		} else if changed {
			lb.log.Info("ban list read")
			for _, pl := range lb.players {
				if lb.bans.IP(pl.peer.Addr.Addr(), now) || lb.bans.Name(accounts.FromGame(pl.name), now) {
					lb.kick(pl, "banned")
				}
			}
		}
	}
}

const (
	logonTime   = 60 * time.Second // from the opening to the logon
	banInterval = 10 * time.Second

	requestsPerSecond, requestBurst = 5, 60
	linesPerSecond, lineBurst       = 1, 8
	creationsPerSecond              = 1.0 / 20
	creationBurst                   = 5
)

// Announce shows a server line in every channel and chat group.
func (lb *Lobby) Announce(text string) {
	for _, pl := range lb.players {
		lb.say(pl, text)
	}
}

// Shutdown closes every connection and takes no new ones; go on driving the
// endpoint until it has none left.
func (lb *Lobby) Shutdown() {
	lb.closing = true
	for _, pl := range lb.players {
		lb.kick(pl, "server stops")
	}
	for p := range lb.waiting {
		lb.ep.Drop(p)
	}
}

func (lb *Lobby) kick(pl *player, why string) {
	lb.log.Info("player removed", "player", pl.id, "why", why)
	p := pl.peer
	lb.remove(pl)
	p.Data = nil
	lb.ep.Drop(p)
}

// remove takes a player out of everything. (Its client is not told: its
// connection ends or it logged out.)
func (lb *Lobby) remove(pl *player) {
	lb.closeGame(pl)
	for len(pl.groups) > 0 {
		lb.takeOut(pl, pl.groups[len(pl.groups)-1], false)
	}
	if lb.players[pl.id] == pl {
		delete(lb.players, pl.id)
	}
}

// --- Groups ------------------------------------------------------------------

func (pl *player) in(g *group) bool { return g != nil && slices.Contains(pl.groups, g) }

func (pl *player) send(m protocol.Message) { pl.peer.Send(m) }

func (g *group) tell(m protocol.Message) {
	for _, pl := range g.members {
		pl.send(m)
	}
}

// describe is the message that shows g below parent (0: as joined).
func describe(parent uint32, g *group) protocol.Message {
	if g.game != nil {
		d := *g.game
		d.Parent, d.Group = parent, g.id
		return d.Pack()
	}
	return messages.AddGroupToGroup{Parent: parent, Group: g.id, Flags: g.flags, Text1: g.name, Text2: g.text}.Pack()
}

// places tells who sees g in a list how full it is.
func (g *group) places() protocol.Message {
	full := uint32(0)
	if g.max > 0 && len(g.members) >= g.max {
		full = 1
	}
	return messages.GroupSettings{Group: g.id, A: uint32(len(g.members)), B: uint32(g.max), C: full}.Pack()
}

func (g *group) countChanged() {
	if g.max == 0 {
		return
	}
	for _, parent := range g.parents {
		parent.tell(g.places())
	}
}

func member(g uint32, pl *player) protocol.Message {
	return messages.AddPlayerToGroup{Group: g, Player: pl.id, Addr: pl.address, Name: pl.name}.Pack()
}

// join answers a JoinGroup (12): the group itself, what is in it, its
// members (chat only), its text ids.
func (lb *Lobby) join(pl *player, m protocol.Message) error {
	j, err := messages.UnpackJoinGroup(m.Payload)
	if err != nil {
		return err
	}
	g := lb.groups[j.Group]
	if j.Player != pl.id || pl.in(g) {
		// (A second AddGroupToGroup(0, G) would break the client's connection.)
		return nil
	}
	if g == nil || g.chat && g.max > 0 && len(g.members) >= g.max || g.password != "" && g.password != j.Password {
		pl.send(messages.Result{Code: resultGroupFailed, Value: j.Group}.Pack())
		return nil
	}
	lb.enter(pl, g)
	return nil
}

func (lb *Lobby) enter(pl *player, g *group) {
	pl.groups = append(pl.groups, g)
	g.members = append(g.members, pl)
	pl.send(describe(0, g))
	for _, c := range g.children {
		pl.send(describe(g.id, c))
		if c.max > 0 {
			pl.send(c.places())
		}
	}
	if g.chat {
		for _, o := range g.members {
			pl.send(member(g.id, o))
			if o != pl {
				o.send(member(g.id, pl))
			}
		}
	}
	if len(g.texts) > 0 {
		pl.send(messages.IDList{Group: g.id, IDs: g.texts}.Pack())
	}
	g.countChanged()
}

// leave answers a RemovePlayerFromGroup (13) by sending it back: the client
// drops a group only then. Only for groups we have it in (the client also
// leaves groups it never joined, and the answer would confuse it).
func (lb *Lobby) leave(pl *player, m protocol.Message) error {
	r, err := messages.UnpackRemovePlayerFromGroup(m.Payload)
	if err != nil {
		return err
	}
	g := lb.groups[r.Group]
	if r.Player != pl.id || !pl.in(g) {
		return nil
	}
	if pl.game == g {
		lb.closeGame(pl)
	}
	lb.takeOut(pl, g, true)
	return nil
}

func (lb *Lobby) takeOut(pl *player, g *group, tell bool) {
	pl.groups = slices.DeleteFunc(pl.groups, func(o *group) bool { return o == g })
	g.members = slices.DeleteFunc(g.members, func(o *player) bool { return o == pl })
	left := messages.RemovePlayerFromGroup{Group: g.id, Player: pl.id}.Pack()
	if tell {
		pl.send(left)
	}
	if g.chat {
		g.tell(left)
	}
	if g.made && len(g.members) == 0 {
		lb.unlink(g)
		delete(lb.groups, g.id)
		if g.game != nil {
			lb.games--
		} else {
			lb.chatMade--
		}
		return
	}
	g.countChanged()
}

// unlink takes g out of every list.
func (lb *Lobby) unlink(g *group) {
	for len(g.parents) > 0 {
		lb.unlinkFrom(g, g.parents[0])
	}
}

func (lb *Lobby) unlinkFrom(g, parent *group) {
	g.parents = slices.DeleteFunc(g.parents, func(o *group) bool { return o == parent })
	parent.children = slices.DeleteFunc(parent.children, func(o *group) bool { return o == g })
	parent.tell(messages.RemoveGroupFromGroup{Parent: parent.id, Group: g.id}.Pack())
}

func (lb *Lobby) link(g, parent *group) {
	parent.children = append(parent.children, g)
	g.parents = append(g.parents, parent)
	parent.tell(describe(parent.id, g))
	if g.max > 0 {
		parent.tell(g.places())
	}
}

// create answers an AddGroupToGroup2 (32) for a new group: a game
// (CLobbyManager::HostGame 0x454780) or a chat group
// (CLobbyManager::CreateChatGroup 0x4542c0).
func (lb *Lobby) create(pl *player, m protocol.Message) error {
	c, err := messages.UnpackAddGroupToGroup2(m.Payload)
	if err != nil {
		return err
	}
	refuse := func() error {
		pl.send(messages.Result{Code: resultGroupFailed, Value: c.Group}.Pack())
		return nil
	}
	c.Text1, c.Text2, c.Text3 = clean(c.Text1, maxGroupName), clean(c.Text2, maxGroupText), ""
	if c.Group != newGroup || c.Text1 == "" || !pl.creations.take(lb.now, creationsPerSecond, creationBurst) {
		return refuse()
	}
	const isGame = messages.GroupFlagRecord | messages.GroupFlagData
	if c.Flags&isGame == isGame {
		return lb.createGame(pl, c, refuse)
	}
	if c.Flags&isGame != 0 || lb.chatMade >= lb.cfg.MaxChatGroups {
		return refuse()
	}
	// The password is the third text (a secret: not passed on).
	zone := lb.groups[c.Parent]
	if !slices.Contains(lb.zones, zone) {
		zone = lb.zones[0]
	}
	g := lb.newGroup(&group{name: c.Text1, text: c.Text2, chat: true, max: lb.cfg.ChannelPlayers})
	if c.Flags&messages.GroupFlagPassword != 0 {
		original, _ := messages.UnpackAddGroupToGroup2(m.Payload)
		g.flags, g.password = messages.GroupFlagPassword, original.Text3
	}
	lb.chatMade++
	lb.link(g, zone)
	lb.enter(pl, g)
	pl.send(messages.Result{Code: resultGroupCreated, Value: g.id}.Pack())
	lb.log.Info("chat group made", "player", pl.id, "group", g.id)
	return nil
}

func (lb *Lobby) newGroup(g *group) *group {
	g.id, g.made = lb.nextMade, true
	lb.nextMade++
	lb.groups[g.id] = g
	return g
}

// textMessage answers a GetTextMessage (22): the message of the day.
func (lb *Lobby) textMessage(pl *player, m protocol.Message) error {
	r := messages.NewReader(m.Payload)
	id := r.Dword()
	if err := r.End(); err != nil {
		return err
	}
	lines := lb.cfg.Motd
	if id == textMotdDE && len(lb.cfg.MotdDE) > 0 {
		lines = lb.cfg.MotdDE
	}
	t := messages.TextMessage{ID: id}
	if id == textMotd || id == textMotdDE {
		for i, line := range lines {
			if i == 0 {
				t.Text = accounts.ToGame(line)
			} else {
				t.Args = append(t.Args, accounts.ToGame(line))
			}
		}
	}
	pl.send(t.Pack())
	return nil
}

const (
	maxGroupName = 40
	maxGroupText = 80
	maxChatText  = 400
)

// clean makes a text of a client fit to be shown by others: no control
// characters, at most n bytes.
func clean(s string, n int) string {
	b := make([]byte, 0, min(len(s), n))
	for i := 0; i < len(s) && len(b) < n; i++ {
		if s[i] >= 0x20 && s[i] != 0x7f {
			b = append(b, s[i])
		}
	}
	return string(b)
}

// bucket limits how often something happens.
type bucket struct {
	tokens float64
	last   time.Time
}

func (b *bucket) take(now time.Time, perSecond, burst float64) bool {
	if b.last.IsZero() {
		b.tokens = burst
	} else {
		b.tokens = min(burst, b.tokens+now.Sub(b.last).Seconds()*perSecond)
	}
	b.last = now
	if b.tokens < 1 {
		return false
	}
	b.tokens--
	return true
}
