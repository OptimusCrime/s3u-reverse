package lobby

import (
	"encoding/binary"
	"net/netip"
	"slices"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// A game is a group made by its host. It is listed in the channel (or
// option group) where it was made until the host starts it (or leaves), and
// exists until its last player leaves. The game itself runs between the
// players; the joiners take the host's address and the session's id from
// the group's record.

const maxGameData = 512

// validDescription checks a game's description (CLMGameDescription
// 0x4504e0): the client of everybody who sees the game reads it, and a
// broken one ends its menus. A message with id 0: its header, three dwords,
// the map's name.
func validDescription(d []byte) bool {
	const header, dwords = 4, 12
	return len(d) > header+dwords && len(d) <= maxGameData && d[0] == 0 && d[1] == 0 &&
		int(binary.LittleEndian.Uint16(d[2:])) == len(d) && d[len(d)-1] == 0
}

// gameFlags are the flags a client may give its game: the ones its own code
// uses (HostGame 0x454780) and the password.
const gameFlags = 0x840401 | messages.GroupFlagPassword

func (lb *Lobby) createGame(pl *player, c messages.AddGroupToGroup2, refuse func() error) error {
	parent := lb.groups[c.Parent]
	if !pl.in(parent) || !parent.chat && !isOption(parent) || !validDescription(c.Data) || lb.games >= lb.cfg.MaxGames {
		return refuse()
	}
	lb.closeGame(pl)
	c.Flags &= gameFlags
	// Joiners connect to this address: never one the client chose.
	c.Entry.Addr = messages.SockAddr{Family: 2, Addr: addrWithPort(pl.peer.Addr, c.Entry.Addr.Addr.Port())}
	g := lb.newGroup(&group{name: c.Text1, text: c.Text2, flags: c.Flags, game: &c, host: pl, max: places(c.D)})
	pl.game = g
	pl.groups = append(pl.groups, g)
	g.members = append(g.members, pl)
	lb.games++
	lb.counts.GamesMade++
	lb.link(g, parent)
	pl.send(messages.Result{Code: resultGroupCreated, Value: g.id}.Pack())
	lb.log.Info("game made", "player", pl.id, "game", g.id)
	return nil
}

func isOption(g *group) bool {
	return g != nil && g.id >= groupOptionFirst && g.id <= groupOptionLast
}

// places bounds the number of players a game says it has room for.
func places(d uint32) int { return int(min(max(d, 1), 20)) }

// closeGame takes a game its host leaves out of the lists.
func (lb *Lobby) closeGame(pl *player) {
	if g := pl.game; g != nil {
		lb.unlink(g)
		g.host, pl.game = nil, nil
	}
}

func (lb *Lobby) ownGame(pl *player, id uint32) *group {
	if g := pl.game; g != nil && g.id == id {
		return g
	}
	return nil
}

// linkGame answers an AddGroupToGroup (15) from the host's "Warp" button
// (CLobbyManager::StartGame 0x455340): the game is listed in one of the
// option groups of the games page too.
func (lb *Lobby) linkGame(pl *player, m protocol.Message) error {
	r, err := messages.UnpackAddGroupToGroupAny(m.Payload)
	if err != nil {
		return err
	}
	g, parent := lb.ownGame(pl, r.Group), lb.groups[r.Parent]
	if g != nil && isOption(parent) && !slices.Contains(g.parents, parent) {
		lb.link(g, parent)
	}
	return nil
}

// unlinkGame answers a RemoveGroupFromGroup (16): the host starts the game
// (CLobbyManager::UnlinkGameGroups 0x454c20).
func (lb *Lobby) unlinkGame(pl *player, m protocol.Message) error {
	r, err := messages.UnpackRemoveGroupFromGroup(m.Payload)
	if err != nil {
		return err
	}
	if g, parent := lb.ownGame(pl, r.Group), lb.groups[r.Parent]; g != nil && slices.Contains(g.parents, parent) {
		lb.unlinkFrom(g, parent)
	}
	return nil
}

// updateGame answers an UpdateGroup (25) of the host: its places and
// description (CLobbyManager::UpdateGameGroup 0x454db0) or flags
// (StartGame). Who sees the game gets the same.
func (lb *Lobby) updateGame(pl *player, m protocol.Message) error {
	u, err := messages.UnpackUpdateGroup(m.Payload)
	if err != nil {
		return err
	}
	g := lb.ownGame(pl, u.Group)
	if g == nil {
		return nil
	}
	out := messages.UpdateGroup{Group: g.id, B: u.B & (messages.UpdateFlags | messages.UpdateValue | messages.UpdateData),
		Info: messages.GroupInfo{Addr: g.game.Entry.Addr, GUID: g.game.Entry.GUID}}
	if out.B&messages.UpdateData != 0 && !validDescription(u.Data) {
		out.B &^= messages.UpdateData
	}
	if out.B&messages.UpdateFlags != 0 {
		// (It is a game whatever the update says.)
		g.flags = u.C&gameFlags | messages.GroupFlagRecord | messages.GroupFlagData
		g.game.Flags = g.flags
	}
	if out.B&messages.UpdateValue != 0 {
		g.max = places(u.D)
		g.game.D = uint32(g.max)
	}
	if out.B&messages.UpdateData != 0 {
		g.game.Data = u.Data
	}
	if out.B == 0 {
		return nil
	}
	// (All fields as they are now; B says which the client takes.)
	out.C, out.D, out.Data = g.flags, uint32(g.max), g.game.Data
	for _, parent := range g.parents {
		parent.tell(out.Pack())
	}
	g.countChanged()
	return nil
}

// gameStatus answers a GameStatus (31), sent at the start and the end of a
// game. There is no ladder: nothing is kept, the client is told "stored".
func (lb *Lobby) gameStatus(pl *player, m protocol.Message) error {
	if _, err := messages.UnpackGameStatus(m.Payload); err != nil {
		return err
	}
	lb.counts.GamesReport++
	pl.send(messages.Result{Code: messages.ResultGameStatusStored}.Pack())
	return nil
}

// openGames is the number of games in a list.
func (lb *Lobby) openGames() int {
	n := 0
	for _, pl := range lb.players {
		if pl.game != nil && len(pl.game.parents) > 0 {
			n++
		}
	}
	return n
}

func addrWithPort(a netip.AddrPort, port uint16) netip.AddrPort {
	return netip.AddrPortFrom(a.Addr().Unmap(), port)
}
