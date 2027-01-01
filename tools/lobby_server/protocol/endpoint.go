package protocol

import (
	"fmt"
	"math/rand/v2"
	"net/netip"
	"runtime/debug"
	"slices"
	"time"
)

// Handler is a role (index server, lobby server): it gets the lobby
// messages of its connections in order and answers through Peer.Send.
type Handler interface {
	// Opened: a client opened a connection (our answering open is queued).
	Opened(p *Peer)
	// Deliver: a lobby message (not a protocol message) from a connected
	// peer, in sequence.
	Deliver(p *Peer, m Message)
	// Unconnected: a lobby message in an unguaranteed block from an address
	// without a connection (the client accepts those, e.g. peer-to-peer chat).
	Unconnected(from netip.AddrPort, m Message)
	// Closed: the connection is gone (removed from the endpoint).
	Closed(p *Peer, kind CloseKind)
}

// EventKind classifies log events.
type EventKind int

const (
	EvRecv    EventKind = iota // a message of a received datagram (before sequencing)
	EvDeliver                  // a message taken in sequence (or unguaranteed) and handled
	EvSend                     // a message of a new guaranteed block we sent
	EvAck                      // a message of an ack block we sent
	EvResend                   // a block we resent (Msg nil)
	EvNote                     // a state change or role note
	EvError                    // a malformed or unexpected datagram (never fatal)
)

// Event is one line of the protocol log. Timing marks events whose number
// or order depends on timing (acks, resends, duplicates): a log meant for
// diffing two runs leaves them out.
type Event struct {
	Kind    EventKind
	Peer    netip.AddrPort
	Contact int    // the peer's order of first contact (0: unknown address)
	Seq     uint32 // the block's sequence number (0: unguaranteed)
	// Tag: EvRecv: new, dup, held, acks, unseq, unknown; EvDeliver: "" (as
	// received), late (a held block), unconnected (no connection).
	Tag    string
	Msg    *Message
	Text   string
	Timing bool
}

// Endpoint is one UDP role: the connections to every client address.
// Not safe for concurrent use; the server drives each endpoint from one goroutine.
type Endpoint struct {
	Handler Handler
	// Transmit sends one datagram.
	Transmit func(to netip.AddrPort, data []byte)
	// Observe receives every log event (may be nil).
	Observe func(Event)
	// Nonce draws our open nonce (default: like the client, rand() % 255 + 1).
	Nonce func() uint32

	// Limits, when set, bounds what clients can make us do (limits.go). The
	// test equipment runs without (nil): its behaviour is compared run by run.
	Limits *Limits
	// Stats counts what the limits dropped.
	Stats Stats

	peers    map[netip.AddrPort]*Peer
	contacts map[netip.AddrPort]int
	sources  sources // per IP, with Limits only
	// lastContact numbers the contacts with Limits (which forget addresses).
	lastContact int
	// deliverTag marks deliveries of held blocks ("late") in the events.
	deliverTag string
}

// NewEndpoint creates an endpoint.
func NewEndpoint(h Handler, transmit func(netip.AddrPort, []byte), observe func(Event)) *Endpoint {
	return &Endpoint{Handler: h, Transmit: transmit, Observe: observe,
		Nonce: func() uint32 { return rand.Uint32N(255) + 1 },
		peers: map[netip.AddrPort]*Peer{}, contacts: map[netip.AddrPort]int{}}
}

// Open starts a connection to addr as the client's CPlayerProtocol::Open
// 0x604420 does: the connection reset, our OpenConnection queued (it goes
// out first in our block 1, with what the caller sends next), state
// opening; the peer's block 1 with its own open makes it open. (The lobby
// roles only answer; the peer role opens private chats.)
func (e *Endpoint) Open(addr netip.AddrPort, now time.Time) *Peer {
	p := e.peers[addr]
	if p == nil {
		p = newPeer(addr, now, e.contact(addr))
		e.peers[addr] = p
	}
	p.reset(now)
	p.ourNonce = e.Nonce()
	p.queue = []Message{DwordMessage(IDOpen, p.ourNonce)}
	p.State = StateOpening
	e.notef(p, "connection opening")
	return p
}

// Peer returns the connection to addr, or nil.
func (e *Endpoint) Peer(addr netip.AddrPort) *Peer { return e.peers[addr] }

// Peers returns the number of connections.
func (e *Endpoint) Peers() int { return len(e.peers) }

func (e *Endpoint) emit(ev Event) {
	if e.Observe != nil {
		e.Observe(ev)
	}
}

func (e *Endpoint) contact(addr netip.AddrPort) int {
	if n, ok := e.contacts[addr]; ok {
		return n
	}
	n := len(e.contacts) + 1
	if e.Limits != nil {
		e.lastContact++
		n = e.lastContact
	}
	e.contacts[addr] = n
	return n
}

func (e *Endpoint) errorf(addr netip.AddrPort, format string, args ...any) {
	e.emit(Event{Kind: EvError, Peer: addr, Contact: e.contacts[addr], Text: fmt.Sprintf(format, args...)})
}

func (e *Endpoint) notef(p *Peer, format string, args ...any) {
	e.emit(Event{Kind: EvNote, Peer: p.Addr, Contact: p.contact, Text: fmt.Sprintf(format, args...)})
}

// Receive handles one datagram from addr. It never panics: a failure is
// logged and the datagram dropped.
func (e *Endpoint) Receive(addr netip.AddrPort, data []byte, now time.Time) {
	defer func() {
		if r := recover(); r != nil {
			e.errorf(addr, "internal error handling a datagram: %v\n%s", r, debug.Stack())
		}
	}()
	if e.Limits != nil && !e.admit(addr, len(data), now) {
		return
	}
	msgs, err := ParseBlock(data)
	if err != nil {
		e.Stats.Malformed++
		// The client would close a known connection (data error, state 8);
		// we only log and drop the datagram (our choice: a test server that
		// keeps going shows more).
		// No hex dump: a datagram may carry a logon's password and serial.
		e.errorf(addr, "data error: %v; datagram of %d bytes dropped", err, len(data))
		return
	}
	seq, err := FirstMessageID(msgs)
	if err != nil {
		e.errorf(addr, "data error: bad MessageId: %v; datagram of %d bytes dropped", err, len(data))
		return
	}
	onlyAcks := OnlyAcks(msgs)
	p := e.peers[addr]

	var open *Message
	for i := range msgs {
		if msgs[i].ID == IDOpen {
			open = &msgs[i]
			break
		}
	}
	if open != nil {
		nonce, err := open.Dword()
		switch {
		case err != nil:
			e.errorf(addr, "data error: OpenConnection: %v", err)
			return
		case seq != 1:
			// "PROT: OpenConnection can only be delivered in message with id 1".
			e.logRecv(addr, msgs, seq, "unknown")
			e.errorf(addr, "OpenConnection in block %d (must be 1); dropped", seq)
			return
		case p == nil && !e.roomFor(addr):
			return
		case p == nil:
			p = newPeer(addr, now, e.contact(addr))
			e.peers[addr] = p
			e.answer(p, nonce, now)
		case p.State == StateOpening:
			// Our Open's answer (CPlayerProtocol::ReceiveBlock 0x605970 in
			// state 1: the peer's block 1 with its open makes it open).
			p.peerNonce = nonce
			p.State = StateOpen
			e.notef(p, "connection opened (answered)")
		case p.State == StateClosed || p.closedOrIdle():
			e.notef(p, "new open after %s: connection restarted", p.State)
			if e.Limits != nil {
				// (The test equipment's logs were made without this.)
				e.Handler.Closed(p, CloseClean)
			}
			e.answer(p, nonce, now)
		case nonce != p.peerNonce:
			// ReceivedOpenConnection 0x605e90: another nonce means the peer restarted.
			e.notef(p, "open with another nonce: peer restarted")
			e.Handler.Closed(p, CloseClean)
			e.answer(p, nonce, now)
		}
	}

	if p == nil {
		e.logRecv(addr, msgs, seq, "unknown")
		if onlyAcks || seq != 0 || hasID(msgs, IDClose) {
			// "Message type requires existing protocol" (FilterReceivedBlock 0x6081b0).
			e.errorf(addr, "block %d from an address without a connection; dropped", seq)
			return
		}
		for _, m := range msgs {
			if m.ID == IDMessageID {
				continue
			}
			mm := m
			e.emit(Event{Kind: EvDeliver, Peer: addr, Contact: e.contacts[addr], Msg: &mm, Tag: "unconnected"})
			e.Handler.Unconnected(addr, m)
		}
		return
	}

	p.lastRecv = now
	switch {
	case onlyAcks:
		e.logRecv(addr, msgs, seq, "acks")
		e.handleMessages(p, seq, msgs, false)
	case seq == 0:
		e.logRecv(addr, msgs, seq, "unseq")
		e.handleMessages(p, seq, msgs, true)
	case e.Limits != nil && !e.canTake(p, seq, msgs):
		return
	default:
		taken, inSequence := p.takeInSequence(seq)
		switch {
		case !taken:
			e.logRecv(addr, msgs, seq, "dup")
			p.ackDirty = true // the peer lacks our ack: send it again
			e.handleMessages(p, seq, msgs, false)
		case !inSequence:
			e.logRecv(addr, msgs, seq, "held")
			p.held[seq] = msgs
			p.heldBytes += blockSize(msgs)
			e.handleMessages(p, seq, msgs, false)
		default:
			e.logRecv(addr, msgs, seq, "new")
			e.handleMessages(p, seq, msgs, true)
			for {
				next := p.lastTaken + 1
				held, ok := p.held[next]
				if !ok {
					break
				}
				delete(p.held, next)
				p.heldBytes -= blockSize(held)
				p.lastTaken = next
				e.deliverTag = "late"
				e.handleMessages(p, next, held, true)
				e.deliverTag = ""
			}
		}
	}
}

func hasID(msgs []Message, id uint8) bool {
	for _, m := range msgs {
		if m.ID == id {
			return true
		}
	}
	return false
}

func (e *Endpoint) logRecv(addr netip.AddrPort, msgs []Message, seq uint32, tag string) {
	for i := range msgs {
		if msgs[i].ID == IDMessageID && i == 0 {
			continue
		}
		e.emit(Event{Kind: EvRecv, Peer: addr, Contact: e.contacts[addr], Seq: seq, Tag: tag, Msg: &msgs[i], Timing: true})
	}
}

// answer mirrors CPlayerProtocol::Answer 0x6045c0 (accepting): reset, our
// own OpenConnection queued, state answered.
func (e *Endpoint) answer(p *Peer, peerNonce uint32, now time.Time) {
	p.reset(now)
	p.peerNonce = peerNonce
	p.ourNonce = e.Nonce()
	p.queue = []Message{DwordMessage(IDOpen, p.ourNonce)}
	p.State = StateAnswered
	e.notef(p, "connection opened")
	e.Handler.Opened(p)
}

// handleMessages mirrors HandleBlockMessages 0x6079d0: acks always; the
// other messages only when the block is delivered.
func (e *Endpoint) handleMessages(p *Peer, seq uint32, msgs []Message, deliver bool) {
	var minMissing uint32
	haveMinMissing := false
	for i := range msgs {
		m := msgs[i]
		if m.ID == IDMessageID && i == 0 {
			continue
		}
		if deliver {
			e.emit(Event{Kind: EvDeliver, Peer: p.Addr, Contact: p.contact, Seq: seq, Msg: &msgs[i], Tag: e.deliverTag,
				Timing: m.ID == IDAcknowledge || m.ID == IDMinMissingAck})
		}
		switch m.ID {
		case IDAcknowledge:
			ids, err := m.DwordList()
			if err != nil {
				e.errorf(p.Addr, "data error: %v", err)
				continue
			}
			for _, id := range ids {
				if !p.receivedAck(id) {
					// The client checks vNonAckMessages.contains (msgid).
					e.errorf(p.Addr, "ack for block %d, which we never sent", id)
					if e.Limits != nil {
						break // one line per message is enough
					}
				}
			}
		case IDMinMissingAck:
			v, err := m.Dword()
			if err != nil {
				e.errorf(p.Addr, "data error: %v", err)
				continue
			}
			minMissing, haveMinMissing = v, true
		case IDMessageID:
			e.errorf(p.Addr, "MessageId inside a block")
		case IDOpen:
			// Handled before sequencing (Receive).
		case IDClose:
			if deliver {
				e.receivedClose(p)
			}
		case IDAdjustTimeout:
			if deliver {
				if v, err := m.Dword(); err == nil {
					p.timeout = time.Duration(v) * time.Millisecond
					if e.Limits != nil {
						p.timeout = min(max(p.timeout, e.Limits.MinTimeout), e.Limits.MaxTimeout)
					}
					e.notef(p, "connection timeout set to %d ms", v)
				} else {
					e.errorf(p.Addr, "data error: %v", err)
				}
			}
		default:
			if deliver {
				e.Handler.Deliver(p, m)
			}
		}
	}
	if haveMinMissing {
		p.acknowledgeUpTo(minMissing)
	}
}

// receivedClose mirrors ReceivedCloseConnection 0x606050 and answers it
// with our own close, as the client does.
func (e *Endpoint) receivedClose(p *Peer) {
	switch p.State {
	case StateOpen, StateAnswered:
		// (StateAnswered: the peer took our block 1 and closes before its
		// ack reached us; the client requires state 3 here, we are lenient.)
		p.State = StateClosedByPeer
		e.notef(p, "peer closes the connection")
		p.Close()
	case StateCloseMe:
		p.State = StateClosed
		e.notef(p, "close handshake done")
	default:
		e.errorf(p.Addr, "CloseConnection in state %s; ignored", p.State)
	}
}

// Flush sends queued messages as new blocks and owed acks; call it after
// Receive so answers go out at once.
func (e *Endpoint) Flush(now time.Time) {
	for _, addr := range e.sortedPeers() {
		e.flushPeer(e.peers[addr], now)
	}
}

// FlushPending is Flush for many connections: it visits only those that
// have something to send (the others wait for their timers in Tick).
func (e *Endpoint) FlushPending(now time.Time) {
	for _, p := range e.peers {
		if len(p.queue) > 0 || p.ackDirty {
			e.flushPeer(p, now)
		}
	}
}

func (e *Endpoint) sortedPeers() []netip.AddrPort {
	addrs := make([]netip.AddrPort, 0, len(e.peers))
	for a := range e.peers {
		addrs = append(addrs, a)
	}
	slices.SortFunc(addrs, func(a, b netip.AddrPort) int { return a.Compare(b) })
	return addrs
}

func (e *Endpoint) flushPeer(p *Peer, now time.Time) {
	for len(p.queue) > 0 && !p.closedOrIdle() {
		// One block per flush in the client (SendQueuedMessages 0x604ff0);
		// we split only when the block would pass 64 KB.
		size := 8
		n := 0
		for n < len(p.queue) && (n == 0 || size+p.queue[n].Size() <= e.maxBlock()) {
			size += p.queue[n].Size()
			n++
		}
		p.lastSent++
		block := append([]Message{DwordMessage(IDMessageID, p.lastSent)}, p.queue[:n]...)
		p.queue = p.queue[n:]
		p.unacked[p.lastSent] = &sentBlock{msgs: block, resendAt: now.Add(ResendDelay(0))}
		for i := 1; i < len(block); i++ {
			e.emit(Event{Kind: EvSend, Peer: p.Addr, Contact: p.contact, Seq: p.lastSent, Msg: &block[i]})
		}
		e.Transmit(p.Addr, EncodeBlock(block))
	}
	if p.queue != nil && len(p.queue) == 0 {
		p.queue = nil
	}
	if p.ackDirty {
		e.sendAcks(p, now)
	}
	e.maybeForget(p)
}

// SendUnguaranteed sends m to p's address at once in a block without a
// MessageId (an unguaranteed block: never acknowledged or resent; the
// client delivers it outside its sequence). Test equipment
// (roles/bot.go "syncbot").
func (e *Endpoint) SendUnguaranteed(p *Peer, m Message) {
	e.emit(Event{Kind: EvSend, Peer: p.Addr, Contact: p.contact, Seq: 0, Msg: &m})
	e.Transmit(p.Addr, EncodeBlock([]Message{m}))
}

// SkipSequenceID makes p's next guaranteed block skip one id (never sent):
// the client takes that block out of order and keeps its id among the ids
// received ahead of sequence (CPlayerProtocol +0x15c). Test equipment
// (roles/bot.go "syncbot").
func (e *Endpoint) SkipSequenceID(p *Peer) { p.lastSent++ }

// sendAcks sends [MessageId(last sent)][Ack(ids)][MinMissingAck] like
// SendAcknowledgements 0x604e70; it doubles as the keepalive.
func (e *Endpoint) sendAcks(p *Peer, now time.Time) {
	block := append([]Message{DwordMessage(IDMessageID, p.lastSent)}, p.ackMessages()...)
	for i := 1; i < len(block); i++ {
		e.emit(Event{Kind: EvAck, Peer: p.Addr, Contact: p.contact, Seq: p.lastSent, Msg: &block[i], Timing: true})
	}
	e.Transmit(p.Addr, EncodeBlock(block))
	p.ackDirty = false
	p.lastAckSent = now
	p.sentMinMissing = p.ackedUpTo + 1
}

// maybeForget drops a cleanly closed connection once everything is
// acknowledged both ways and our last ack (which lets the client drop its
// side) went out.
func (e *Endpoint) maybeForget(p *Peer) {
	if p.State == StateClosed && p.idle() && !p.ackDirty && p.sentMinMissing == p.ackedUpTo+1 {
		e.remove(p, CloseClean)
	}
}

func (e *Endpoint) remove(p *Peer, kind CloseKind) {
	delete(e.peers, p.Addr)
	if e.Limits != nil {
		e.sources.left(p.Addr.Addr())
		delete(e.contacts, p.Addr)
	}
	e.notef(p, "connection removed (%s)", kind)
	e.Handler.Closed(p, kind)
}

// Tick runs the timers: new blocks and acks (Flush), resends, keepalive
// acks and timeouts. The server calls it every few tens of milliseconds.
func (e *Endpoint) Tick(now time.Time) {
	defer func() {
		if r := recover(); r != nil {
			e.errorf(netip.AddrPort{}, "internal error in the timers: %v\n%s", r, debug.Stack())
		}
	}()
	for _, addr := range e.sortedPeers() {
		p := e.peers[addr]
		e.flushPeer(p, now)
		if e.peers[addr] != p {
			continue
		}
		// Resends, acks appended as the client does.
		ids := make([]uint32, 0, len(p.unacked))
		for id := range p.unacked {
			ids = append(ids, id)
		}
		slices.Sort(ids)
		for _, id := range ids {
			b := p.unacked[id]
			if now.Before(b.resendAt) {
				continue
			}
			block := append(append([]Message{}, b.msgs...), p.ackMessages()...)
			e.emit(Event{Kind: EvResend, Peer: p.Addr, Contact: p.contact, Seq: id, Timing: true,
				Text: fmt.Sprintf("resend %d", b.resends+1)})
			e.Transmit(p.Addr, EncodeBlock(block))
			if b.resends < MaxResendStep {
				b.resends++
			}
			b.resendAt = now.Add(ResendDelay(b.resends))
			p.ackDirty = false
			p.lastAckSent = now
			p.sentMinMissing = p.ackedUpTo + 1
		}
		if p.State >= StateAnswered && p.State <= StateClosed && now.Sub(p.lastAckSent) >= KeepaliveInterval {
			e.sendAcks(p, now)
		}
		if e.Limits != nil && e.expired(p, now) {
			continue
		}
		if now.Sub(p.lastRecv) >= p.timeout {
			p.State = StateTimedOut
			e.remove(p, CloseTimeout)
		}
	}
}

// Lost removes the connection to an address that can't be reached any more: a server whose blocks go over connections
// (package service) knows that at once.
func (e *Endpoint) Lost(addr netip.AddrPort) {
	if p := e.peers[addr]; p != nil {
		kind := CloseError
		if p.State == StateClosed {
			kind = CloseClean
		}
		e.remove(p, kind)
	}
}
