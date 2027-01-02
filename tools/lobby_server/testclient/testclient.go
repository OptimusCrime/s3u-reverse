// Package testclient is a minimal lobby client for tests: it speaks the
// protocol the way the S3.EXE client does (block 1 with the open, acks as
// separate blocks, close handshake) over real sockets, enough for the
// minimal logon sequence of re/lobby_protocol.md 3.4. It does not resend
// (loopback does not lose datagrams; the server resends its own blocks).
package testclient

import (
	"crypto/tls"
	"errors"
	"fmt"
	"net"
	"net/netip"
	"slices"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
	"s3re/lobbyserver/secure"
)

// Client talks to any number of servers.
type Client struct {
	net   carrier
	logon uint32 // the logon's protocol version
	conns map[netip.AddrPort]*Conn
	// Timeout bounds every wait.
	Timeout time.Duration
	// Resend makes the client send its blocks again until they are
	// acknowledged, and wait for blocks of the server that are missing, as
	// the game does (without it, a lost datagram ends in an error).
	Resend bool
	// Lose, for tests with Resend, says which datagrams get lost on the way
	// (both directions).
	Lose func() bool
}

const resendAfter = 750 * time.Millisecond

type sentBlock struct {
	data []byte
	at   time.Time
}

// New opens a socket on an ephemeral loopback port, for the unencrypted
// protocol of the test equipment.
func New() (*Client, error) {
	c, err := net.ListenUDP("udp4", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
	if err != nil {
		return nil, err
	}
	return newClient(datagrams{c}, messages.LogonProtocolVersion), nil
}

// NewSecure makes a client of s3lobby, whose key has this fingerprint.
func NewSecure(server secure.Fingerprint) *Client {
	return newClient(&connections{want: server, in: make(chan arrival, 1024), done: make(chan struct{}),
		conns: map[netip.AddrPort]*tls.Conn{}}, messages.SecureLogonProtocolVersion)
}

func newClient(c carrier, logon uint32) *Client {
	return &Client{net: c, logon: logon, conns: map[netip.AddrPort]*Conn{}, Timeout: 5 * time.Second}
}

// Close closes the socket or the connections.
func (c *Client) Close() error { return c.net.Close() }

// Conn is the client's connection to one server address.
type Conn struct {
	c         *Client
	addr      netip.AddrPort
	lastSent  uint32
	ackedUpTo uint32
	lastTaken uint32
	toAck     []uint32
	inbox     []protocol.Message
	Open      bool // the server's open arrived
	Closed    bool // the server's close arrived
	unacked   map[uint32]*sentBlock
	held      map[uint32][]protocol.Message // the server's blocks, until their turn
}

func (cn *Conn) write(data []byte) error {
	if cn.c.Lose != nil && cn.c.Lose() {
		return nil
	}
	return cn.c.net.send(cn.addr, data)
}

// resend sends what the server has not acknowledged in time again.
func (cn *Conn) resend(now time.Time) error {
	for id, b := range cn.unacked {
		if id <= cn.ackedUpTo {
			delete(cn.unacked, id)
		} else if now.Sub(b.at) >= resendAfter {
			b.at = now
			if err := cn.write(b.data); err != nil {
				return err
			}
		}
	}
	return nil
}

// Open sends block 1: MessageId(1), OpenConnection(nonce), msgs, then
// MinMissingAck(1), as the real client does (testdata/README.md: its block 1
// ends with MinMissingAcknowledge(1); the ack list is left out while empty).
func (c *Client) Open(addr netip.AddrPort, nonce uint32, msgs ...protocol.Message) (*Conn, error) {
	cn := &Conn{c: c, addr: addr}
	c.conns[addr] = cn
	block := append([]protocol.Message{protocol.DwordMessage(protocol.IDOpen, nonce)}, msgs...)
	block = append(block, protocol.DwordMessage(protocol.IDMinMissingAck, 1))
	return cn, cn.Send(block...)
}

// Send sends the next guaranteed block.
func (cn *Conn) Send(msgs ...protocol.Message) error {
	cn.lastSent++
	block := append([]protocol.Message{protocol.DwordMessage(protocol.IDMessageID, cn.lastSent)}, msgs...)
	data := protocol.EncodeBlock(block)
	if cn.c.Resend {
		if cn.unacked == nil {
			cn.unacked = map[uint32]*sentBlock{}
		}
		cn.unacked[cn.lastSent] = &sentBlock{data, time.Now()}
	}
	return cn.write(data)
}

// SendAcks sends an ack block like SendAcknowledgements 0x604e70.
func (cn *Conn) SendAcks() error {
	var payload []byte
	for _, id := range cn.toAck {
		payload = append(payload, protocol.DwordMessage(0, id).Payload...)
	}
	block := []protocol.Message{protocol.DwordMessage(protocol.IDMessageID, cn.lastSent),
		{ID: protocol.IDAcknowledge, Payload: payload}, protocol.DwordMessage(protocol.IDMinMissingAck, cn.ackedUpTo+1)}
	return cn.write(protocol.EncodeBlock(block))
}

// pump reads one datagram (or times out) and handles it.
func (c *Client) pump(deadline time.Time) error {
	until := deadline
	if c.Resend {
		now := time.Now()
		for _, cn := range c.conns {
			if err := cn.resend(now); err != nil {
				return err
			}
		}
		if t := now.Add(100 * time.Millisecond); t.Before(until) {
			until = t
		}
	}
	block, from, err := c.net.receive(until)
	if err != nil {
		var ne net.Error
		if errors.As(err, &ne) && ne.Timeout() && time.Now().Before(deadline) {
			return nil
		}
		return err
	}
	if c.Lose != nil && c.Lose() {
		return nil
	}
	cn := c.conns[from]
	if cn == nil {
		return nil
	}
	msgs, err := protocol.ParseBlock(block)
	if err != nil {
		return fmt.Errorf("server sent a bad block: %w", err)
	}
	seq, err := protocol.FirstMessageID(msgs)
	if err != nil {
		return err
	}
	onlyAcks := protocol.OnlyAcks(msgs)
	deliver := false
	if !onlyAcks && seq != 0 {
		if seq == cn.lastTaken+1 || c.Resend {
			if !slices.Contains(cn.toAck, seq) {
				cn.toAck = append(cn.toAck, seq)
			}
			if seq > cn.lastTaken {
				if cn.held == nil {
					cn.held = map[uint32][]protocol.Message{}
				}
				cn.held[seq] = msgs
			}
			deliver = true
		} else if seq > cn.lastTaken+1 {
			return fmt.Errorf("server block %d out of order (have %d)", seq, cn.lastTaken)
		}
	}
	for i, m := range msgs {
		switch {
		case m.ID == protocol.IDMessageID && i == 0:
		case m.ID == protocol.IDAcknowledge:
			ids, err := m.DwordList()
			if err != nil {
				return err
			}
			for _, id := range ids {
				if id == cn.ackedUpTo+1 {
					cn.ackedUpTo = id
				}
				delete(cn.unacked, id)
			}
			if c.Resend {
				for cn.ackedUpTo < cn.lastSent && cn.unacked[cn.ackedUpTo+1] == nil {
					cn.ackedUpTo++
				}
			}
		case m.ID == protocol.IDMinMissingAck:
			v, err := m.Dword()
			if err != nil {
				return err
			}
			keep := cn.toAck[:0]
			for _, id := range cn.toAck {
				if id >= v {
					keep = append(keep, id)
				}
			}
			cn.toAck = keep
		}
	}
	if !deliver {
		return nil
	}
	for msgs := cn.held[cn.lastTaken+1]; msgs != nil; msgs = cn.held[cn.lastTaken+1] {
		cn.lastTaken++
		delete(cn.held, cn.lastTaken)
		if err := cn.take(cn.lastTaken, msgs); err != nil {
			return err
		}
	}
	return cn.SendAcks()
}

// take handles the messages of the next block in order.
func (cn *Conn) take(seq uint32, msgs []protocol.Message) error {
	for _, m := range msgs {
		switch m.ID {
		case protocol.IDMessageID, protocol.IDAcknowledge, protocol.IDMinMissingAck:
		case protocol.IDOpen:
			if seq != 1 {
				return fmt.Errorf("server open in block %d", seq)
			}
			cn.Open = true
		case protocol.IDClose:
			cn.Closed = true
		default:
			if !cn.Open {
				return fmt.Errorf("server message %d before its open", m.ID)
			}
			cn.inbox = append(cn.inbox, m)
		}
	}
	return nil
}

func (cn *Conn) String() string {
	return fmt.Sprintf("sent %d, acknowledged %d, taken %d, held %d, closed %v", cn.lastSent, cn.ackedUpTo, cn.lastTaken, len(cn.held), cn.Closed)
}

// Pending says that the server has not acknowledged everything yet.
func (cn *Conn) Pending() bool { return cn.ackedUpTo < cn.lastSent }

// Next waits for the next lobby message from this server.
func (cn *Conn) Next() (protocol.Message, error) {
	deadline := time.Now().Add(cn.c.Timeout)
	for len(cn.inbox) == 0 {
		if err := cn.c.pump(deadline); err != nil {
			return protocol.Message{}, err
		}
	}
	m := cn.inbox[0]
	cn.inbox = cn.inbox[1:]
	return m, nil
}

// WaitClosed waits for the server's close and for the ack of everything we sent.
func (cn *Conn) WaitClosed() error {
	deadline := time.Now().Add(cn.c.Timeout)
	for !cn.Closed || cn.ackedUpTo < cn.lastSent {
		if err := cn.c.pump(deadline); err != nil {
			return err
		}
	}
	return cn.SendAcks()
}

// Expect waits for the next message and checks its id.
func (cn *Conn) Expect(id uint8) (protocol.Message, error) {
	m, err := cn.Next()
	if err != nil {
		return m, fmt.Errorf("waiting for %s: %w", messages.Name(id), err)
	}
	if m.ID != id {
		return m, fmt.Errorf("got %s, want %s", messages.Describe(m, messages.DescribeOptions{}), messages.Name(id))
	}
	return m, nil
}

// LogonResult is what the minimal logon sequence learned.
type LogonResult struct {
	Servers  []messages.ServerEntry
	PlayerID uint32
}

// Logon runs the minimal logon sequence (re/lobby_protocol.md 3.4): version
// check and server list at the index server, close, then logon at the
// first listed lobby server; it must end in Result 102 and OwnPlayer.
func (c *Client) Logon(index netip.AddrPort, version messages.CheckFileVersion, logon messages.Logon) (LogonResult, error) {
	var res LogonResult
	logon.ProtocolVersion = c.logon
	ix, err := c.Open(index, 17, version.Pack())
	if err != nil {
		return res, err
	}
	m, err := ix.Expect(messages.IDResult)
	if err != nil {
		return res, fmt.Errorf("index: %w", err)
	}
	if r, err := messages.UnpackResult(m.Payload); err != nil || r.Code != messages.ResultUpToDate {
		return res, fmt.Errorf("index: version result %+v %v", r, err)
	}
	if err := ix.Send(messages.PackGetLobbyServerList()); err != nil {
		return res, err
	}
	if m, err = ix.Expect(messages.IDLobbyServerList); err != nil {
		return res, fmt.Errorf("index: %w", err)
	}
	list, err := messages.UnpackLobbyServerList(m.Payload)
	if err != nil || len(list.Servers) == 0 {
		return res, fmt.Errorf("index: server list %+v %v", list, err)
	}
	res.Servers = list.Servers
	// The client closes all its connections after the list (vf22_sub48 0x5cd310).
	if err := ix.Send(protocol.Message{ID: protocol.IDClose}); err != nil {
		return res, err
	}
	if err := ix.WaitClosed(); err != nil {
		return res, fmt.Errorf("index close: %w", err)
	}
	lobbyAddr, err := netip.ParseAddrPort(list.Servers[0].Address)
	if err != nil {
		return res, err
	}
	lb, err := c.Open(lobbyAddr, 18, logon.Pack())
	if err != nil {
		return res, err
	}
	if m, err = lb.Expect(messages.IDResult); err != nil {
		return res, fmt.Errorf("lobby: %w", err)
	}
	if r, err := messages.UnpackResult(m.Payload); err != nil || r.Code != messages.ResultLogonOK {
		return res, fmt.Errorf("lobby: logon result %+v %v", r, err)
	}
	if m, err = lb.Expect(messages.IDOwnPlayer); err != nil {
		return res, fmt.Errorf("lobby: %w", err)
	}
	own, err := messages.UnpackOwnPlayer(m.Payload)
	if err != nil {
		return res, err
	}
	res.PlayerID = own.PlayerID
	return res, nil
}
