// Package roles holds the server roles: the index server (version check,
// lobby server list) and the lobby server (logon). Each is a
// protocol.Handler on its own UDP port (re/lobby_protocol.md 1.2, 3.4).
package roles

import (
	"fmt"
	"net/netip"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// Notef writes a role note to the log (may be nil).
type Notef func(p *protocol.Peer, format string, args ...any)

// Index is the index server role (default UDP 3344).
type Index struct {
	// Servers is the lobby server list (message 6) it hands out.
	Servers []messages.ServerEntry
	Note    Notef
}

func (ix *Index) note(p *protocol.Peer, format string, args ...any) {
	if ix.Note != nil {
		ix.Note(p, format, args...)
	}
}

func (ix *Index) Opened(p *protocol.Peer) {}

func (ix *Index) Deliver(p *protocol.Peer, m protocol.Message) {
	switch m.ID {
	case messages.IDCheckFileVersion:
		v, err := messages.UnpackCheckFileVersion(m.Payload)
		if err != nil {
			ix.note(p, "CheckFileVersion not understood (%v); answering anyway", err)
		}
		// Never announce patches (clients would download and later run
		// files): always "up to date".
		p.Send(messages.Result{Code: messages.ResultUpToDate}.Pack())
		ix.note(p, "version %d edition %d language %d: up to date (no patch)", v.Version, v.Edition, v.Language)
	case messages.IDGetLobbyServerList:
		p.Send(messages.LobbyServerList{Servers: ix.Servers}.Pack())
	default:
		ix.note(p, "no answer for %s at the index server", messages.Name(m.ID))
	}
}

func (ix *Index) Unconnected(from netip.AddrPort, m protocol.Message) {}

func (ix *Index) Closed(p *protocol.Peer, kind protocol.CloseKind) {}

// Player is a logged-on client of the lobby role.
type Player struct {
	ID   uint32
	Name string
}

// Lobby is the lobby server role (default UDP 3345).
type Lobby struct {
	Note Notef
	// FirstPlayerID is the id given to the first logon (default 1); later
	// logons count up.
	FirstPlayerID uint32
	nextID        uint32
	players       map[netip.AddrPort]*Player
}

func (lb *Lobby) note(p *protocol.Peer, format string, args ...any) {
	if lb.Note != nil {
		lb.Note(p, format, args...)
	}
}

// Players returns the logged-on players by address.
func (lb *Lobby) Players() map[netip.AddrPort]*Player { return lb.players }

func (lb *Lobby) Opened(p *protocol.Peer) {}

func (lb *Lobby) Deliver(p *protocol.Peer, m protocol.Message) {
	if lb.players == nil {
		lb.players = map[netip.AddrPort]*Player{}
	}
	switch m.ID {
	case messages.IDLogon:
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
		player := &Player{ID: lb.nextID, Name: logon.Name}
		lb.nextID++
		p.Data = player
		lb.players[p.Addr] = player
		// Any serial and password are accepted; neither is stored or logged.
		// The result must come first: it makes us the client's server, which
		// OwnPlayer requires.
		p.Send(messages.Result{Code: messages.ResultLogonOK}.Pack())
		p.Send(messages.OwnPlayer{PlayerID: player.ID}.Pack())
		lb.note(p, "logon %s accepted as player %d", messages.Text(logon.Name), player.ID)
	case messages.IDLogout:
		if pl, ok := p.Data.(*Player); ok {
			lb.note(p, "player %d logs out", pl.ID)
			delete(lb.players, p.Addr)
			p.Data = nil
		}
	default:
		lb.note(p, "no answer yet for %s", messages.Name(m.ID))
	}
}

func (lb *Lobby) Unconnected(from netip.AddrPort, m protocol.Message) {}

func (lb *Lobby) Closed(p *protocol.Peer, kind protocol.CloseKind) {
	if pl, ok := p.Data.(*Player); ok {
		lb.note(p, "player %d gone (%s)", pl.ID, kind)
		delete(lb.players, p.Addr)
		p.Data = nil
	}
}

// String is for logs.
func (pl *Player) String() string { return fmt.Sprintf("player %d %s", pl.ID, messages.Text(pl.Name)) }
