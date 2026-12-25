package testclient

import (
	"errors"
	"fmt"
	"net"
	"net/netip"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// Player is a simulated player in the lobby: a client that is logged on,
// what it was told since, and the requests the game sends.
type Player struct {
	*Client
	Lobby *Conn
	ID    uint32
	Name  string
	// Seen holds every message since the logon, in order.
	Seen []protocol.Message
	at   int // Wait's place in Seen
}

// flagNewPlayer: the game's "create player" dialog.
const flagNewPlayer = 1

// NewPlayer logs on at the index server's first lobby server; register
// makes the account first.
func NewPlayer(index netip.AddrPort, name, password, serial string, register bool) (*Player, error) {
	c, err := New()
	if err != nil {
		return nil, err
	}
	return c.NewPlayer(index, name, password, serial, register)
}

// NewPlayer logs on with this client, and closes it if that fails.
func (c *Client) NewPlayer(index netip.AddrPort, name, password, serial string, register bool) (*Player, error) {
	l := messages.Logon{Serial: serial, Name: name, Password: password}
	if register {
		l.Flags = flagNewPlayer
	}
	res, err := c.Logon(index, messages.CheckFileVersion{Version: 160, Edition: 1, Language: 1}, l)
	if err != nil {
		c.Close()
		return nil, err
	}
	addr, err := netip.ParseAddrPort(res.Servers[0].Address)
	if err != nil {
		c.Close()
		return nil, err
	}
	return &Player{Client: c, Lobby: c.conns[addr], ID: res.PlayerID, Name: name}, nil
}

// Wait returns the next message, from Wait's last place on, that fits.
func (p *Player) Wait(what string, fits func(protocol.Message) bool) (protocol.Message, error) {
	for {
		for p.at < len(p.Seen) {
			m := p.Seen[p.at]
			p.at++
			if fits(m) {
				return m, nil
			}
		}
		m, err := p.Lobby.Next()
		if err != nil {
			return m, fmt.Errorf("%s waits for %s: %w", p.Name, what, err)
		}
		p.Seen = append(p.Seen, m)
	}
}

// Read takes what arrives until nothing comes for the client's Timeout.
func (p *Player) Read() error {
	for {
		m, err := p.Lobby.Next()
		var ne net.Error
		if errors.As(err, &ne) && ne.Timeout() {
			return nil
		}
		if err != nil {
			return err
		}
		p.Seen = append(p.Seen, m)
	}
}

// Join joins a group and waits for the group itself.
func (p *Player) Join(group uint32, password string) error {
	if err := p.Lobby.Send(messages.JoinGroup{Group: group, Player: p.ID, Addr: anyAddr, Password: password, Name: p.Name}.Pack()); err != nil {
		return err
	}
	m, err := p.Wait(fmt.Sprintf("group %d", group), func(m protocol.Message) bool {
		if m.ID == messages.IDResult {
			r, _ := messages.UnpackResult(m.Payload)
			return r.Code == 10 && r.Value == group
		}
		return (m.ID == messages.IDAddGroupToGroup || m.ID == messages.IDAddGroupToGroup2) &&
			Dword(m, 0) == 0 && Dword(m, 1) == group
	})
	if err == nil && m.ID == messages.IDResult {
		return ErrRefused
	}
	return err
}

// ErrRefused: the server said no.
var ErrRefused = errors.New("refused")

// Say sends a chat line as the game does: once for every member (here n).
func (p *Player) Say(group uint32, text string, n int) error {
	for range n {
		if err := p.Lobby.Send(messages.ChatMessage2{Group: group, Player: p.ID, Text: text}.Pack()); err != nil {
			return err
		}
	}
	return nil
}

// Dword is the n-th dword of a message.
func Dword(m protocol.Message, n int) uint32 {
	r := messages.NewReader(m.Payload)
	var v uint32
	for range n + 1 {
		v = r.Dword()
	}
	return v
}

// anyAddr is the address the game writes for itself.
var anyAddr = messages.SockAddr{Family: 2, Addr: netip.MustParseAddrPort("0.0.0.0:0")}
