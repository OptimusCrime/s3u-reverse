package testclient

import (
	"crypto/tls"
	"encoding/binary"
	"io"
	"net"
	"net/netip"
	"os"
	"sync"
	"time"

	"s3re/lobbyserver/secure"
)

// carrier takes the blocks to the servers and back: as datagrams to the test equipment (package server), as the
// original does, or through encrypted connections to s3lobby, as our own program does.
type carrier interface {
	send(to netip.AddrPort, block []byte) error
	// receive waits for the next block; its error is a net.Error with Timeout when none comes in time.
	receive(until time.Time) ([]byte, netip.AddrPort, error)
	io.Closer
}

// --- Datagrams

type datagrams struct{ *net.UDPConn }

func (d datagrams) send(to netip.AddrPort, block []byte) error {
	_, err := d.WriteToUDPAddrPort(block, to)
	return err
}

func (d datagrams) receive(until time.Time) ([]byte, netip.AddrPort, error) {
	buf := make([]byte, 65536)
	_ = d.SetReadDeadline(until)
	n, from, err := d.ReadFromUDPAddrPort(buf)
	return buf[:n], netip.AddrPortFrom(from.Addr().Unmap(), from.Port()), err
}

// --- Encrypted connections, one for each server; a block goes behind its length (two bytes, the low one first).

type arrival struct {
	block []byte
	from  netip.AddrPort
	err   error
}

type connections struct {
	want  secure.Fingerprint
	in    chan arrival
	done  chan struct{}
	once  sync.Once
	conns map[netip.AddrPort]*tls.Conn
}

func (c *connections) send(to netip.AddrPort, block []byte) error {
	conn := c.conns[to]
	if conn == nil {
		var err error
		if conn, err = secure.Dial(to.String(), c.want, 10*time.Second); err != nil {
			return err
		}
		c.conns[to] = conn
		go c.read(conn, to)
	}
	_, err := conn.Write(append(binary.LittleEndian.AppendUint16(nil, uint16(len(block))), block...))
	return err
}

func (c *connections) read(conn *tls.Conn, from netip.AddrPort) {
	for {
		var length [2]byte
		_, err := io.ReadFull(conn, length[:])
		block := make([]byte, binary.LittleEndian.Uint16(length[:]))
		if err == nil {
			_, err = io.ReadFull(conn, block)
		}
		if err == io.EOF {
			return // the server said that it ends: nothing more comes from there
		}
		select {
		case c.in <- arrival{block, from, err}:
		case <-c.done:
			return
		}
		if err != nil {
			return
		}
	}
}

func (c *connections) receive(until time.Time) ([]byte, netip.AddrPort, error) {
	timer := time.NewTimer(time.Until(until))
	defer timer.Stop()
	select {
	case a := <-c.in:
		return a.block, a.from, a.err
	case <-c.done:
		return nil, netip.AddrPort{}, net.ErrClosed
	case <-timer.C:
		return nil, netip.AddrPort{}, os.ErrDeadlineExceeded
	}
}

func (c *connections) Close() error {
	c.once.Do(func() { close(c.done) })
	for _, conn := range c.conns {
		_ = conn.Close()
	}
	return nil
}
