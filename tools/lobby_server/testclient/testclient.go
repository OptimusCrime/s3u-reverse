// Package testclient is a minimal lobby client for tests: it speaks the
// protocol the way the S3.EXE client does (block 1 with the open, acks as
// separate blocks, close handshake) over a real UDP socket, enough for the
// minimal logon sequence of re/lobby_protocol.md 3.4. It does not resend
// (loopback does not lose datagrams; the server resends its own blocks).
package testclient

import (
	"fmt"
	"net"
	"net/netip"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// Client owns one UDP socket (the game uses one for every server).
type Client struct {
	conn  *net.UDPConn
	conns map[netip.AddrPort]*Conn
	// Timeout bounds every wait.
	Timeout time.Duration
}

// New opens a socket on an ephemeral loopback port.
func New() (*Client, error) {
	c, err := net.ListenUDP("udp4", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
	if err != nil {
		return nil, err
	}
	return &Client{conn: c, conns: map[netip.AddrPort]*Conn{}, Timeout: 5 * time.Second}, nil
}

// Close closes the socket.
func (c *Client) Close() error { return c.conn.Close() }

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
	_, err := cn.c.conn.WriteToUDPAddrPort(protocol.EncodeBlock(block), cn.addr)
	return err
}

// SendAcks sends an ack block like SendAcknowledgements 0x604e70.
func (cn *Conn) SendAcks() error {
	var payload []byte
	for _, id := range cn.toAck {
		payload = append(payload, protocol.DwordMessage(0, id).Payload...)
	}
	block := []protocol.Message{protocol.DwordMessage(protocol.IDMessageID, cn.lastSent),
		{ID: protocol.IDAcknowledge, Payload: payload}, protocol.DwordMessage(protocol.IDMinMissingAck, cn.ackedUpTo+1)}
	_, err := cn.c.conn.WriteToUDPAddrPort(protocol.EncodeBlock(block), cn.addr)
	return err
}

// pump reads one datagram (or times out) and handles it.
func (c *Client) pump(deadline time.Time) error {
	buf := make([]byte, 65536)
	_ = c.conn.SetReadDeadline(deadline)
	n, from, err := c.conn.ReadFromUDPAddrPort(buf)
	if err != nil {
		return err
	}
	from = netip.AddrPortFrom(from.Addr().Unmap(), from.Port())
	cn := c.conns[from]
	if cn == nil {
		return nil
	}
	msgs, err := protocol.ParseBlock(buf[:n])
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
		if seq == cn.lastTaken+1 {
			cn.lastTaken = seq
			cn.toAck = append(cn.toAck, seq)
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
		case !deliver:
		case m.ID == protocol.IDOpen:
			if seq != 1 {
				return fmt.Errorf("server open in block %d", seq)
			}
			cn.Open = true
		case m.ID == protocol.IDClose:
			cn.Closed = true
		default:
			if !cn.Open {
				return fmt.Errorf("server message %d before its open", m.ID)
			}
			cn.inbox = append(cn.inbox, m)
		}
	}
	if deliver {
		return cn.SendAcks()
	}
	return nil
}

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
