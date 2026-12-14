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
	// Patches, when not empty, makes the PatchInfo offer them (dword 1):
	// the logon dialog asks whether to download them and the download
	// dialog fetches them by FTP from PatchURL (server option -patch;
	// re/lobby_protocol.md 1.3). Test equipment only: the clients run
	// registered patches at their next start, so the check's tooling
	// (--ftp-dir) keeps the download out of the game folder and refuses
	// the registration.
	Patches  []messages.PatchFile
	PatchURL string
	// Plan makes the first logon attempts fail in planned ways (server
	// option -logon-plan; logon_plan.go); shared with the lobby role.
	Plan *LogonPlan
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
		switch step := ix.Plan.Start(); step {
		case LogonHold:
			ix.note(p, "logon plan: %s: version check not answered", step)
			return
		case LogonVersion:
			p.Send(messages.Result{Code: messages.ResultRefusedVersion}.Pack())
			ix.note(p, "logon plan: %s: version %d refused", step, v.Version)
			return
		case LogonOK:
		default:
			ix.note(p, "logon plan: %s", step)
		}
		// Never announce patches (clients would download and later run
		// files): always "up to date".
		if len(ix.Patches) > 0 {
			p.Send(messages.PatchInfo{Offer: 1, URLs: []string{ix.PatchURL, "ftp://127.0.0.1/unused/"},
				Files: ix.Patches}.Pack())
			ix.note(p, "version %d edition %d language %d: patch info offering %d file(s) at %s", v.Version, v.Edition,
				v.Language, len(ix.Patches), ix.PatchURL)
			return
		}
		if ix.PatchInfo {
			p.Send(messages.PatchInfo{Offer: 0, URLs: []string{"ftp://127.0.0.1/s3re/", "ftp://127.0.0.1/second/"},
				Files: []messages.PatchFile{{File: "none.exe", Version: 1}, {File: "other.dat", Version: 2}}}.Pack())
			ix.note(p, "version %d edition %d language %d: patch info offering nothing", v.Version, v.Edition, v.Language)
			return
		}
		p.Send(messages.Result{Code: messages.ResultUpToDate}.Pack())
		ix.note(p, "version %d edition %d language %d: up to date (no patch)", v.Version, v.Edition, v.Language)
	case messages.IDGetLobbyServerList:
		if step := ix.Plan.Current(); step == LogonCloseIndex {
			p.Close()
			ix.note(p, "logon plan: %s: the connection closed instead of the lobby server list", step)
			return
		}
		if step := ix.Plan.Current(); step == LogonNoServers {
			p.Send(messages.LobbyServerList{}.Pack())
			ix.note(p, "logon plan: %s: an empty lobby server list", step)
			return
		}
		p.Send(messages.LobbyServerList{Servers: ix.Servers}.Pack())
	default:
		ix.note(p, "no answer for %s at the index server", messages.Name(m.ID))
	}
}

func (ix *Index) Unconnected(from netip.AddrPort, m protocol.Message) {}

func (ix *Index) Closed(p *protocol.Peer, kind protocol.CloseKind) {}
