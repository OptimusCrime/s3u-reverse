// Package roles holds the server roles: the index server (version check,
// lobby server list) and the lobby server (logon). Each is a
// protocol.Handler on its own UDP port (re/lobby_protocol.md 1.2, 3.4).
package roles

import (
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
	// PatchInfo answers CheckFileVersion with a PatchInfo (18) that offers
	// nothing (dword 0) instead of Result(9) (server option -features): the
	// client reads its lists (vf29_sub48 0x5ccc50) and logs on as after
	// Result(9).
	PatchInfo bool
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
		if ix.PatchInfo {
			p.Send(messages.PatchInfo{Offer: 0, URLs: []string{"ftp://127.0.0.1/s3re/", "ftp://127.0.0.1/second/"},
				Files: []messages.PatchFile{{File: "none.exe", Version: 1}, {File: "other.dat", Version: 2}}}.Pack())
			ix.note(p, "version %d edition %d language %d: patch info offering nothing", v.Version, v.Edition, v.Language)
			return
		}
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
