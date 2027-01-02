// Package relay joins the connections of players who can't reach each other
// (docs/network_layer.md, "The relay"): our own network layer
// (src/s3re/host/own_transport.cpp) with S3RE_NETWORK_RELAY set. It copies
// bytes and knows nothing of the game's messages. Every connection is
// encrypted (package secure).
package relay

import (
	"crypto/rand"
	"crypto/subtle"
	"crypto/tls"
	"encoding/binary"
	"errors"
	"io"
	"net"
	"net/netip"
	"sync"
	"sync/atomic"
	"time"

	"s3re/lobbyserver/secure"
)

// magic is the first word of every connection, "S3R2" ("S3R1" was the same
// without encryption, until 2027-01-02).
const magic uint32 = 0x32523353

// Frame types.
const (
	frameHello byte = iota + 1
	frameWelcome
	frameConnected
	frameRefused
	framePublish
	frameUnpublish
	frameSearch
	frameFound
	frameIncoming
	framePing
)

// Purposes of a connection.
const (
	purposeControl byte = iota + 1
	purposeConnect
	purposeAccept
)

const (
	helloTime    = 10 * time.Second // for the Hello, and for a ticket to be used
	idleTime     = 60 * time.Second
	writeTime    = 20 * time.Second
	pingInterval = 10 * time.Second

	maxControlFrame = 64 << 10
	maxHello        = 512
	maxDescription  = 4 << 10
	maxText         = 256
	maxFound        = 100 // sessions in one search's answer
	pipeBuffer      = 16 << 10
	controlQueue    = 2 * maxFound

	searchesPerSecond, searchBurst   = 5, 10
	publishesPerSecond, publishBurst = 10, 20

	sessionPrivate = 0x200 // DPSESSION_PRIVATE: not shown without its password
)

// Config bounds the relay.
type Config struct {
	Key            string // empty: none needed
	MaxConnections int
	MaxPerIP       int
	MaxSessions    int
	BytesPerSecond int // of one connection, each way
	idle, hello    time.Duration
	pingEvery      time.Duration
}

// Logger gets the log lines: no names, texts or addresses.
type Logger interface {
	Info(msg string, args ...any)
	Debug(msg string, args ...any)
}

type secret [16]byte
type guid [16]byte

// control is one computer's control connection.
type control struct {
	conn    *tls.Conn
	address uint32
	secret  secret
	out     chan []byte
	session *session
	search  bucket
	publish bucket
}

// session is a published session.
type session struct {
	host        *control
	flags       uint32
	application guid
	instance    guid
	password    string
	description []byte
}

// waiting is a connection made for a ticket.
type waiting struct {
	accepted chan *joined
}

// Counts are the numbers for the statistics.
type Counts struct {
	Connections, Computers, Sessions, Pipes int
	Refused, Bytes, Opened                  uint64
}

// Relay is a running relay.
type Relay struct {
	cfg      Config
	log      Logger
	identity *secure.Identity
	listener net.Listener
	wg       sync.WaitGroup

	mu        sync.Mutex
	closed    bool
	conns     map[net.Conn]netip.Addr
	perIP     map[netip.Addr]int
	byAddress map[uint32]*control
	bySecret  map[secret]*control
	sessions  map[guid]*session
	tickets   map[secret]*waiting
	pipes     int
	refused   uint64
	opened    uint64
	bytes     atomic.Uint64
}

// Start listens on a TCP address, with the server's key.
func Start(address string, id *secure.Identity, cfg Config, log Logger) (*Relay, error) {
	l, err := net.Listen("tcp4", address)
	if err != nil {
		return nil, err
	}
	if cfg.idle == 0 {
		cfg.idle = idleTime
	}
	if cfg.hello == 0 {
		cfg.hello = helloTime
	}
	if cfg.pingEvery == 0 {
		cfg.pingEvery = pingInterval
	}
	r := &Relay{cfg: cfg, log: log, identity: id, listener: l, conns: map[net.Conn]netip.Addr{}, perIP: map[netip.Addr]int{},
		byAddress: map[uint32]*control{}, bySecret: map[secret]*control{}, sessions: map[guid]*session{}, tickets: map[secret]*waiting{}}
	r.wg.Go(r.accept)
	return r, nil
}

// Addr is where it listens.
func (r *Relay) Addr() netip.AddrPort { return r.listener.Addr().(*net.TCPAddr).AddrPort() }

// Close ends every connection.
func (r *Relay) Close() {
	r.mu.Lock()
	r.closed = true
	r.listener.Close()
	for c := range r.conns {
		c.Close()
	}
	r.mu.Unlock()
	r.wg.Wait()
}

// Counts returns the numbers of the moment.
func (r *Relay) Counts() Counts {
	r.mu.Lock()
	defer r.mu.Unlock()
	return Counts{Connections: len(r.conns), Computers: len(r.byAddress), Sessions: len(r.sessions), Pipes: r.pipes,
		Refused: r.refused, Bytes: r.bytes.Load(), Opened: r.opened}
}

func (r *Relay) accept() {
	for {
		c, err := r.listener.Accept()
		if errors.Is(err, net.ErrClosed) {
			return
		}
		if err != nil { // e.g. no more file handles
			time.Sleep(50 * time.Millisecond)
			continue
		}
		if !r.add(c) {
			c.Close()
			continue
		}
		r.wg.Go(func() {
			defer r.drop(c)
			r.serve(r.identity.Server(c))
		})
	}
}

func (r *Relay) add(c net.Conn) bool {
	ip := c.RemoteAddr().(*net.TCPAddr).AddrPort().Addr().Unmap()
	r.mu.Lock()
	defer r.mu.Unlock()
	if r.closed || len(r.conns) >= r.cfg.MaxConnections || r.perIP[ip] >= r.cfg.MaxPerIP {
		r.refused++
		return false
	}
	r.conns[c] = ip
	r.perIP[ip]++
	r.opened++
	return true
}

func (r *Relay) drop(c net.Conn) {
	c.Close()
	r.mu.Lock()
	defer r.mu.Unlock()
	ip := r.conns[c]
	delete(r.conns, c)
	if r.perIP[ip]--; r.perIP[ip] <= 0 {
		delete(r.perIP, ip)
	}
}

// serve handles one connection to its end.
func (r *Relay) serve(c *tls.Conn) {
	_ = c.SetDeadline(time.Now().Add(r.cfg.hello)) // (the handshake too, which the first reading does)
	kind, body, err := readFrame(c, maxHello)
	if err != nil || kind != frameHello {
		return
	}
	in := reader{b: body}
	word, key, purpose := in.u32(), in.text(), in.u8()
	if in.bad || word != magic {
		return
	}
	if r.cfg.Key != "" && subtle.ConstantTimeCompare([]byte(key), []byte(r.cfg.Key)) != 1 {
		r.refuse(c)
		return
	}
	switch purpose {
	case purposeControl:
		r.control(c)
	case purposeConnect:
		s, to := secret(in.id()), in.u32()
		if !in.bad {
			r.connect(c, s, to)
		}
	case purposeAccept:
		ticket := secret(in.id())
		if in.bad {
			return
		}
		r.mu.Lock()
		w := r.tickets[ticket]
		delete(r.tickets, ticket)
		r.mu.Unlock()
		if w == nil {
			r.refuse(c)
			return
		}
		// From here on the caller's goroutine reads and writes c; this one
		// stays until it closes c, so that c is counted that long.
		done := make(chan struct{})
		w.accepted <- &joined{Conn: c, done: done}
		<-done
		_ = c.Close()
	}
}

// joined is the accepting side's connection in the caller's hands.
type joined struct {
	*tls.Conn
	done chan struct{}
	once sync.Once
}

func (j *joined) release() { j.once.Do(func() { close(j.done) }) }

func (r *Relay) refuse(c *tls.Conn) {
	r.mu.Lock()
	r.refused++
	r.mu.Unlock()
	_ = c.SetWriteDeadline(time.Now().Add(5 * time.Second))
	_, _ = c.Write(frame(frameRefused, nil))
	_ = c.CloseWrite()
}

// --- Control connections -----------------------------------------------------

func (r *Relay) control(c *tls.Conn) {
	k := &control{conn: c, out: make(chan []byte, controlQueue)}
	_, _ = rand.Read(k.secret[:])
	r.mu.Lock()
	for k.address == 0 || r.byAddress[k.address] != nil {
		var b [4]byte
		_, _ = rand.Read(b[:])
		k.address = binary.LittleEndian.Uint32(b[:])
	}
	r.byAddress[k.address], r.bySecret[k.secret] = k, k
	r.mu.Unlock()
	stop := make(chan struct{})
	var writer sync.WaitGroup
	writer.Go(func() {
		ping := time.NewTicker(r.cfg.pingEvery)
		defer ping.Stop()
		for {
			var b []byte
			select {
			case <-stop:
				return
			case b = <-k.out:
			case <-ping.C:
				b = frame(framePing, nil)
			}
			_ = c.SetWriteDeadline(time.Now().Add(writeTime))
			if _, err := c.Write(b); err != nil {
				c.Close()
				return
			}
		}
	})
	k.send(frameWelcome, append(binary.LittleEndian.AppendUint32(nil, k.address), k.secret[:]...))
	for {
		_ = c.SetReadDeadline(time.Now().Add(r.cfg.idle))
		kind, body, err := readFrame(c, maxControlFrame)
		if err != nil || !r.handle(k, kind, body) {
			break
		}
	}
	r.mu.Lock()
	delete(r.byAddress, k.address)
	delete(r.bySecret, k.secret)
	r.unpublish(k)
	r.mu.Unlock()
	close(stop)
	c.Close()
	writer.Wait()
}

// send queues a frame; a computer that doesn't read is dropped.
func (k *control) send(kind byte, body []byte) {
	select {
	case k.out <- frame(kind, body):
	default:
		k.conn.NetConn().Close() // (at once: the relay is locked)
	}
}

// unpublish (with r.mu held) takes k's session out.
func (r *Relay) unpublish(k *control) {
	if s := k.session; s != nil {
		delete(r.sessions, s.instance)
		k.session = nil
	}
}

// handle takes one control frame; false ends the connection.
func (r *Relay) handle(k *control, kind byte, body []byte) bool {
	in := reader{b: body}
	switch kind {
	case framePing:
		return true
	case frameUnpublish:
		r.mu.Lock()
		r.unpublish(k)
		r.mu.Unlock()
		return true
	case framePublish:
		s := &session{host: k, flags: in.u32(), instance: guid(in.id()), application: guid(in.id()), password: in.text(),
			description: in.block()}
		if in.bad || len(s.description) > maxDescription {
			return false
		}
		if !k.publish.take(time.Now(), publishesPerSecond, publishBurst) {
			return true // (the network layer sends it again when it changes)
		}
		r.mu.Lock()
		defer r.mu.Unlock()
		old := r.sessions[s.instance]
		if old != nil && old.host != k || old == nil && k.session == nil && len(r.sessions) >= r.cfg.MaxSessions {
			return true
		}
		if old == nil {
			r.unpublish(k)
			r.log.Info("relay: session", "sessions", len(r.sessions)+1)
		}
		r.sessions[s.instance], k.session = s, s
		return true
	case frameSearch:
		number, application, password := in.u32(), guid(in.id()), in.text()
		if in.bad {
			return false
		}
		if !k.search.take(time.Now(), searchesPerSecond, searchBurst) {
			return true
		}
		r.mu.Lock()
		defer r.mu.Unlock()
		found := 0
		for _, s := range r.sessions {
			matches := subtle.ConstantTimeCompare([]byte(password), []byte(s.password)) == 1
			if application != (guid{}) && application != s.application || s.flags&sessionPrivate != 0 && !matches {
				continue
			}
			if found++; found > maxFound || len(k.out) > cap(k.out)-8 {
				break
			}
			b := binary.LittleEndian.AppendUint32(nil, number)
			if matches {
				b = append(b, 1)
			} else {
				b = append(b, 0)
			}
			b = binary.LittleEndian.AppendUint32(b, s.host.address)
			k.send(frameFound, appendBlock(b, s.description))
		}
		return true
	}
	return false
}

// --- Pipes ---------------------------------------------------------------------

// connect asks the computer `to` to open a connection and joins the two.
func (r *Relay) connect(c *tls.Conn, s secret, to uint32) {
	var ticket secret
	_, _ = rand.Read(ticket[:])
	w := &waiting{accepted: make(chan *joined, 1)}
	r.mu.Lock()
	from, target := r.bySecret[s], r.byAddress[to]
	if from == nil || target == nil || from == target {
		r.mu.Unlock()
		r.refuse(c)
		return
	}
	r.tickets[ticket] = w
	r.mu.Unlock()
	target.send(frameIncoming, append(binary.LittleEndian.AppendUint32(nil, from.address), ticket[:]...))
	var other *joined
	select {
	case other = <-w.accepted:
	case <-time.After(r.cfg.hello):
		r.mu.Lock()
		_, unused := r.tickets[ticket]
		delete(r.tickets, ticket)
		r.mu.Unlock()
		if unused {
			r.refuse(c)
			return
		}
		other = <-w.accepted // (just taken: it comes at once)
	}
	defer other.release()
	r.mu.Lock()
	r.pipes++
	r.mu.Unlock()
	defer func() {
		r.mu.Lock()
		r.pipes--
		r.mu.Unlock()
	}()
	// (Set before the first byte of the other side may follow it.)
	now := time.Now()
	_ = c.SetDeadline(now.Add(r.cfg.idle))
	_ = other.SetDeadline(now.Add(r.cfg.idle))
	for _, side := range []*tls.Conn{c, other.Conn} {
		if _, err := side.Write(frame(frameConnected, nil)); err != nil {
			return
		}
	}
	var both sync.WaitGroup
	var active atomic.Int64 // when a byte passed, either way
	active.Store(now.UnixNano())
	both.Go(func() { r.copy(other.Conn, c, &active) })
	r.copy(c, other.Conn, &active)
	both.Wait()
}

// copy passes bytes on until the sender ends (the receiver is then told so:
// the network layer ends each direction by itself) or something fails (both
// are closed).
func (r *Relay) copy(to, from *tls.Conn, active *atomic.Int64) {
	buf := make([]byte, pipeBuffer)
	var b bucket
	rate := float64(r.cfg.BytesPerSecond)
	for {
		_ = from.SetReadDeadline(time.Now().Add(r.cfg.idle))
		n, err := from.Read(buf)
		var ne net.Error
		if n == 0 && errors.As(err, &ne) && ne.Timeout() && time.Since(time.Unix(0, active.Load())) < r.cfg.idle {
			continue
		}
		if n > 0 {
			active.Store(time.Now().UnixNano())
			r.bytes.Add(uint64(n))
			_ = to.SetWriteDeadline(time.Now().Add(writeTime))
			if _, werr := to.Write(buf[:n]); werr != nil {
				err = werr
			} else if d := b.wait(time.Now(), n, rate); d > 0 {
				time.Sleep(d)
			}
		}
		if err == nil {
			continue
		}
		// (io.EOF: the sender said that it ends. One that was cut off gives secure.ErrCutOff.)
		if errors.Is(err, io.EOF) && to.CloseWrite() == nil {
			return
		}
		// Without a word of goodbye, so that neither side takes it for an end the other one wanted.
		from.NetConn().Close()
		to.NetConn().Close()
		return
	}
}

// --- Frames --------------------------------------------------------------------

func frame(kind byte, body []byte) []byte {
	b := binary.LittleEndian.AppendUint32(make([]byte, 0, 5+len(body)), uint32(len(body)+1))
	return append(append(b, kind), body...)
}

func readFrame(c io.Reader, most int) (byte, []byte, error) {
	var head [5]byte
	if _, err := io.ReadFull(c, head[:]); err != nil {
		return 0, nil, err
	}
	n := binary.LittleEndian.Uint32(head[:])
	if n == 0 || n > uint32(most) {
		return 0, nil, errors.New("bad frame length")
	}
	body := make([]byte, n-1)
	_, err := io.ReadFull(c, body)
	return head[4], body, err
}

func appendBlock(b, block []byte) []byte {
	return append(binary.LittleEndian.AppendUint32(b, uint32(len(block))), block...)
}

// reader reads a frame's body; bad after reading past its end.
type reader struct {
	b   []byte
	bad bool
}

func (r *reader) take(n uint32) []byte {
	if uint64(n) > uint64(len(r.b)) {
		r.bad, r.b = true, nil
		return nil
	}
	b := r.b[:n]
	r.b = r.b[n:]
	return b
}

func (r *reader) u8() byte {
	if b := r.take(1); b != nil {
		return b[0]
	}
	return 0
}

func (r *reader) u32() uint32 {
	if b := r.take(4); b != nil {
		return binary.LittleEndian.Uint32(b)
	}
	return 0
}

func (r *reader) id() (id [16]byte) {
	copy(id[:], r.take(16))
	return id
}

func (r *reader) block() []byte { return r.take(r.u32()) }

func (r *reader) text() string {
	b := r.block()
	if len(b) > maxText {
		r.bad = true
		return ""
	}
	return string(b)
}

// bucket limits how often something happens, or how many bytes pass.
type bucket struct {
	tokens float64
	last   time.Time
}

func (b *bucket) refill(now time.Time, perSecond, burst float64) {
	if b.last.IsZero() {
		b.tokens = burst
	} else {
		b.tokens = min(burst, b.tokens+now.Sub(b.last).Seconds()*perSecond)
	}
	b.last = now
}

func (b *bucket) take(now time.Time, perSecond, burst float64) bool {
	b.refill(now, perSecond, burst)
	if b.tokens < 1 {
		return false
	}
	b.tokens--
	return true
}

// wait says how long to rest after n bytes.
func (b *bucket) wait(now time.Time, n int, perSecond float64) time.Duration {
	b.refill(now, perSecond, perSecond) // a second's worth at once
	b.tokens -= float64(n)
	if b.tokens >= 0 {
		return 0
	}
	return time.Duration(-b.tokens / perSecond * float64(time.Second))
}
