package service

import (
	"crypto/tls"
	"encoding/binary"
	"errors"
	"io"
	"net"
	"net/netip"
	"sync"
	"sync/atomic"
	"time"

	"s3re/lobbyserver/protocol"
	"s3re/lobbyserver/secure"
)

// The lobby's protocol was made for datagrams (package protocol). Here each of them, a block, goes through an encrypted
// TCP connection, behind its length (two bytes, the low one first). One connection of a client takes the place of one
// address. The blocks are still numbered, acknowledged and sent again if need be: that costs little, and the game's
// side is as it was.

const (
	lengthBytes   = 2
	handshakeTime = 10 * time.Second
	blockWrite    = 20 * time.Second // for a block the client doesn't take
	// A connection on which nobody has opened a lobby connection for so long, or any more, is closed. (Not at once: the
	// last acknowledgements are still on their way.)
	unusedTime = 10 * time.Second
	linkQueue  = 1024    // blocks waiting to be sent to one client
	linkBytes  = 1 << 20 // and how large they may be together
)

// packet is what a role's goroutine gets from the connections.
type packet struct {
	link  *link
	block []byte // nil: the connection has ended
}

// streams is a role's listening socket with its connections.
type streams struct {
	listener net.Listener
	identity *secure.Identity
	in       chan packet
	closed   chan struct{} // nobody reads `in` any more
	wg       sync.WaitGroup

	most, mostPerIP int
	unused          time.Duration // unusedTime; less in tests
	mu              sync.Mutex
	open            map[net.Conn]netip.Addr
	perIP           map[netip.Addr]int
	refused         atomic.Uint64

	links map[netip.AddrPort]*link // the role's goroutine alone
}

// link is one client's connection.
type link struct {
	conn    *tls.Conn
	from    netip.AddrPort
	out     chan []byte
	waiting atomic.Int64 // bytes in out
	unused  time.Time    // since when (zero: in use)
	over    bool         // out is closed
}

func listen(addr string, id *secure.Identity, most, mostPerIP int) (*streams, netip.AddrPort, error) {
	l, err := net.Listen("tcp4", addr)
	if err != nil {
		return nil, netip.AddrPort{}, err
	}
	s := &streams{listener: l, identity: id, in: make(chan packet, 256), closed: make(chan struct{}), most: most,
		mostPerIP: mostPerIP, unused: unusedTime, open: map[net.Conn]netip.Addr{}, perIP: map[netip.Addr]int{}, links: map[netip.AddrPort]*link{}}
	s.wg.Go(s.accept)
	return s, l.Addr().(*net.TCPAddr).AddrPort(), nil
}

func (s *streams) accept() {
	for {
		c, err := s.listener.Accept()
		if errors.Is(err, net.ErrClosed) {
			return
		}
		if err != nil { // e.g. no more file handles
			time.Sleep(50 * time.Millisecond)
			continue
		}
		from := c.RemoteAddr().(*net.TCPAddr).AddrPort()
		ip := from.Addr().Unmap()
		s.mu.Lock()
		room := len(s.open) < s.most && s.perIP[ip] < s.mostPerIP
		if room {
			s.open[c] = ip
			s.perIP[ip]++
		}
		s.mu.Unlock()
		if !room {
			s.refused.Add(1)
			c.Close()
			continue
		}
		s.wg.Go(func() {
			s.receive(&link{conn: s.identity.Server(c), from: netip.AddrPortFrom(ip, from.Port()), out: make(chan []byte, linkQueue)})
			c.Close()
			s.mu.Lock()
			delete(s.open, c)
			if s.perIP[ip]--; s.perIP[ip] <= 0 {
				delete(s.perIP, ip)
			}
			s.mu.Unlock()
		})
	}
}

// give hands a packet to the role's goroutine; false: that has ended.
func (s *streams) give(p packet) bool {
	select {
	case s.in <- p:
		return true
	case <-s.closed:
		return false
	}
}

// receive serves one connection to its end.
func (s *streams) receive(l *link) {
	_ = l.conn.SetDeadline(time.Now().Add(handshakeTime))
	if l.conn.Handshake() != nil {
		return
	}
	_ = l.conn.SetDeadline(time.Time{})
	if !s.give(packet{link: l, block: []byte{}}) { // (an empty one: here it is)
		return
	}
	var writer sync.WaitGroup
	writer.Go(func() { l.send(s.closed) })
	for {
		var length [lengthBytes]byte
		if _, err := io.ReadFull(l.conn, length[:]); err != nil {
			break
		}
		block := make([]byte, binary.LittleEndian.Uint16(length[:]))
		if _, err := io.ReadFull(l.conn, block); err != nil || len(block) == 0 || !s.give(packet{link: l, block: block}) {
			break
		}
	}
	// (Without this a writer could wait for somebody who has stopped reading too.)
	_ = l.conn.SetWriteDeadline(time.Now().Add(time.Second))
	s.give(packet{link: l})
	writer.Wait()
}

// send writes what the role queued, until the role closes the queue or has ended itself; then it says goodbye.
func (l *link) send(closed <-chan struct{}) {
	broken := false
	write := func(block []byte) {
		l.waiting.Add(-int64(len(block)))
		if broken {
			return
		}
		_ = l.conn.SetWriteDeadline(time.Now().Add(blockWrite))
		if _, err := l.conn.Write(block); err != nil {
			broken = true
			l.conn.NetConn().Close() // (the reader notices)
		}
	}
	for going := true; going; {
		select {
		case block, more := <-l.out:
			if going = more; more {
				write(block)
			}
		case <-closed:
			for going = false; len(l.out) > 0; {
				write(<-l.out)
			}
		}
	}
	if !broken {
		_ = l.conn.Close()
	}
}

// --- In the role's goroutine ---------------------------------------------------

// arrived takes a packet into the endpoint.
func (s *streams) arrived(p packet, ep *protocol.Endpoint, now time.Time) {
	switch {
	case p.block == nil:
		if s.links[p.link.from] == p.link {
			delete(s.links, p.link.from)
			ep.Lost(p.link.from)
		}
		p.link.finish()
	case len(p.block) == 0:
		p.link.unused = now
		s.links[p.link.from] = p.link
	case s.links[p.link.from] == p.link:
		ep.Receive(p.link.from, p.block, now)
	}
}

func (l *link) finish() {
	if !l.over {
		l.over = true
		close(l.out)
	}
}

// transmit sends a block. A client that doesn't take what it is sent loses its connection.
func (s *streams) transmit(to netip.AddrPort, block []byte) {
	l := s.links[to]
	if l == nil || l.over || len(block) > 0xffff {
		return
	}
	framed := append(binary.LittleEndian.AppendUint16(make([]byte, 0, lengthBytes+len(block)), uint16(len(block))), block...)
	if l.waiting.Add(int64(len(framed))) <= linkBytes {
		select {
		case l.out <- framed:
			return
		default:
		}
	}
	l.conn.NetConn().Close()
}

// tidy closes the connections nobody uses.
func (s *streams) tidy(ep *protocol.Endpoint, now time.Time) {
	for from, l := range s.links {
		switch {
		case ep.Peer(from) != nil:
			l.unused = time.Time{}
		case l.unused.IsZero():
			l.unused = now
		case now.Sub(l.unused) >= s.unused:
			delete(s.links, from)
			l.finish()
		}
	}
}

// stop sends what is queued, says goodbye to everybody and closes the socket. (After the role's goroutine has ended, or
// when it never ran.)
func (s *streams) stop() {
	s.listener.Close()
	close(s.closed)
	// (A goodbye takes a moment at most; somebody who takes nothing is not waited for.)
	done := make(chan struct{})
	go func() { s.wg.Wait(); close(done) }()
	select {
	case <-done:
		return
	case <-time.After(2 * time.Second):
	}
	s.mu.Lock()
	for c := range s.open {
		c.Close()
	}
	s.mu.Unlock()
	<-done
}
