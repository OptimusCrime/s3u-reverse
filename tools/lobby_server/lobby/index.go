package lobby

import (
	"net/netip"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// Index is the index server for real players: the game asks it first, for
// a newer version (always "up to date": we offer no downloads, the clients
// would run them) and for the lobby servers.
type Index struct {
	Servers []messages.ServerEntry
	// Asked counts the server lists handed out.
	Asked uint64
}

func (ix *Index) Opened(*protocol.Peer) {}

func (ix *Index) Deliver(p *protocol.Peer, m protocol.Message) {
	switch m.ID {
	case messages.IDCheckFileVersion:
		p.Send(messages.Result{Code: messages.ResultUpToDate}.Pack())
	case messages.IDGetLobbyServerList:
		ix.Asked++
		p.Send(messages.LobbyServerList{Servers: ix.Servers}.Pack())
	}
}

func (ix *Index) Unconnected(netip.AddrPort, protocol.Message) {}

func (ix *Index) Closed(*protocol.Peer, protocol.CloseKind) {}
