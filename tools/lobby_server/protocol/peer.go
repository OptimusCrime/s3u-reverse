package protocol

import (
	"net/netip"
	"sort"
	"time"
)

// State is a connection state, numbered as the client's CPlayerProtocol
// state at +0x278 (re/lobby_protocol.md 2.4).
type State int

const (
	StateIdle         State = 0 // new / reset
	StateOpening      State = 1 // we opened, waiting for the peer's open (the server never opens)
	StateAnswered     State = 2 // we answered an incoming open; waiting for the ack of our block 1
	StateOpen         State = 3
	StateClosedByPeer State = 4 // the peer's close arrived while open
	StateCloseMe      State = 5 // we asked to close
	StateClosed       State = 6 // close handshake done
	StateTimedOut     State = 7
	StateError        State = 8 // closed after a data error
)

var stateNames = [...]string{"idle", "opening", "answered", "open", "closed-by-peer", "close-me", "closed", "timed-out", "error"}

func (s State) String() string {
	if s >= 0 && int(s) < len(stateNames) {
		return stateNames[s]
	}
	return "state?"
}

// CloseKind tells a handler how a connection ended (the client's
// OnConnectionClosed kinds: 0 clean, 1 timeout, 2 error).
type CloseKind int

const (
	CloseClean   CloseKind = 0
	CloseTimeout CloseKind = 1
	CloseError   CloseKind = 2
)

func (k CloseKind) String() string {
	switch k {
	case CloseClean:
		return "clean"
	case CloseTimeout:
		return "timeout"
	case CloseError:
		return "error"
	}
	return "?"
}

// Timing constants of the client (CPlayerProtocol::Update 0x6049c0, tables
// 0x65d498 and 0x65d47c, Reset 0x6042e0).
var resendDelays = [...]time.Duration{750 * time.Millisecond, 1500 * time.Millisecond,
	3000 * time.Millisecond, 5000 * time.Millisecond, 5000 * time.Millisecond}

const (
	// MaxResendStep: ScheduleResend 0x6017c0 stops counting at 4.
	MaxResendStep = 4
	// KeepaliveInterval: an idle connection sends an ack block at least this often.
	KeepaliveInterval = 5000 * time.Millisecond
	// DefaultTimeout: no block from the peer for this long ends the connection.
	DefaultTimeout = 60000 * time.Millisecond
	// ClosedLinger: how long a cleanly closed connection is kept to answer
	// late resends (our choice; the client drops its side as soon as it is idle).
	ClosedLinger = 5000 * time.Millisecond
)

// ResendDelay is the delay before the next resend of a block resent n times.
func ResendDelay(n int) time.Duration {
	if n < 0 {
		n = 0
	}
	if n >= len(resendDelays) {
		n = len(resendDelays) - 1
	}
	return resendDelays[n]
}

type sentBlock struct {
	msgs     []Message // MessageId first
	resends  int
	resendAt time.Time
}

// Peer is the server's side of one connection (a mirror of the client's
// CPlayerProtocol): its own guaranteed blocks and their acks, the peer's
// blocks taken in sequence and the ids still to acknowledge.
type Peer struct {
	Addr  netip.AddrPort
	State State
	// Data is free for the role handler (e.g. the logged-on player).
	Data any

	ourNonce  uint32
	peerNonce uint32

	// Sending side.
	queue     []Message
	lastSent  uint32                // +0x274: the last block id we sent
	unacked   map[uint32]*sentBlock // +0x20: our blocks not acknowledged yet
	ackedUpTo uint32                // +0x198: our blocks acknowledged in sequence
	ackedOut  map[uint32]bool       // +0x140: our blocks acknowledged out of order

	// Receiving side.
	lastTaken     uint32               // +0x194: the peer's blocks taken in sequence
	held          map[uint32][]Message // +0x1a4: blocks received out of order
	heldBytes     int                  // their size
	toAck         []uint32             // +0x178: ids to acknowledge, sorted
	peerConfirmed uint32               // +0x19c: the peer's last MinMissingAck value

	lastRecv       time.Time
	lastAckSent    time.Time
	ackDirty       bool
	sentMinMissing uint32 // the MinMissingAck value of our last ack
	timeout        time.Duration
	opened         time.Time
	stateSince     time.Time // with Limits: when we saw the connection closing
	contact        int       // the order of first contact (for diffable logs)
}

func newPeer(addr netip.AddrPort, now time.Time, contact int) *Peer {
	p := &Peer{Addr: addr, contact: contact}
	p.reset(now)
	return p
}

// reset mirrors CPlayerProtocol::Reset 0x6042e0 (the nonce is drawn by the caller).
func (p *Peer) reset(now time.Time) {
	p.State = StateIdle
	p.Data = nil
	p.queue = nil
	p.lastSent = 0
	p.unacked = map[uint32]*sentBlock{}
	p.ackedUpTo = 0
	p.ackedOut = map[uint32]bool{}
	p.lastTaken = 0
	p.held = map[uint32][]Message{}
	p.heldBytes = 0
	p.toAck = nil
	p.peerConfirmed = 0
	p.lastRecv = now
	p.opened = now
	p.stateSince = time.Time{}
	p.lastAckSent = now
	p.ackDirty = false
	p.sentMinMissing = 0
	p.timeout = DefaultTimeout
}

// Contact is the peer's number in order of first contact on its endpoint (1, 2, ...).
func (p *Peer) Contact() int { return p.contact }

// Nonces returns our open nonce and the peer's.
func (p *Peer) Nonces() (ours, peer uint32) { return p.ourNonce, p.peerNonce }

// Timeout is the current connection timeout (60 s unless the peer adjusted it).
func (p *Peer) Timeout() time.Duration { return p.timeout }

// Send queues a guaranteed message; it goes out in the next block. Like
// CPlayerProtocol::Send 0x6051a0 only in the states 1..4; returns false otherwise.
func (p *Peer) Send(m Message) bool {
	if p.State < StateOpening || p.State > StateClosedByPeer {
		return false
	}
	p.queue = append(p.queue, m)
	return true
}

// Close queues a CloseConnection (CPlayerProtocol::Close 0x604790): open ->
// close-me, closed-by-peer -> closed. Other states: nothing.
func (p *Peer) Close() {
	switch p.State {
	case StateOpen:
		p.queue = append(p.queue, Message{ID: IDClose})
		p.State = StateCloseMe
	case StateClosedByPeer:
		p.queue = append(p.queue, Message{ID: IDClose})
		p.State = StateClosed
	}
}

// closedOrIdle mirrors IsClosedOrIdle 0x604980.
func (p *Peer) closedOrIdle() bool {
	return p.State == StateIdle || p.State == StateTimedOut || p.State == StateError
}

// takeInSequence mirrors CPlayerProtocol::TakeInSequence 0x605a40: the next
// id is taken (and any held ids after it); a later id is taken out of
// order; an earlier one is a duplicate. Taken ids are added to the ids to
// acknowledge. Returns whether id was taken and whether it was in sequence.
func (p *Peer) takeInSequence(id uint32) (taken, inSequence bool) {
	switch {
	case id == p.lastTaken+1:
		p.lastTaken = id
		taken, inSequence = true, true
	case id > p.lastTaken+1:
		if _, ok := p.held[id]; ok {
			return false, false
		}
		taken = true
	default:
		return false, false
	}
	p.addToAck(id)
	return taken, inSequence
}

func (p *Peer) addToAck(id uint32) {
	i := sort.Search(len(p.toAck), func(i int) bool { return p.toAck[i] >= id })
	if i < len(p.toAck) && p.toAck[i] == id {
		return
	}
	p.toAck = append(p.toAck, 0)
	copy(p.toAck[i+1:], p.toAck[i:])
	p.toAck[i] = id
	p.ackDirty = true
}

// receivedAck mirrors CPlayerProtocol::ReceivedAcknowledge 0x6051d0. Returns
// false for an id we never sent (the client would raise a data error; we
// only log it).
func (p *Peer) receivedAck(id uint32) bool {
	if id <= p.ackedUpTo || p.ackedOut[id] {
		return true
	}
	if _, ok := p.unacked[id]; !ok {
		return false
	}
	delete(p.unacked, id)
	if id == p.ackedUpTo+1 {
		p.ackedUpTo = id
		for p.ackedOut[p.ackedUpTo+1] {
			delete(p.ackedOut, p.ackedUpTo+1)
			p.ackedUpTo++
		}
		// Our MinMissingAck value moved: tell the peer so it can drop its acks.
		p.ackDirty = true
	} else {
		p.ackedOut[id] = true
	}
	if p.State == StateAnswered && id == 1 {
		p.State = StateOpen
	}
	return true
}

// acknowledgeUpTo mirrors CPlayerProtocol::AcknowledgeUpTo 0x605d90: the
// peer has our acks for its blocks below v.
func (p *Peer) acknowledgeUpTo(v uint32) {
	if v < p.peerConfirmed {
		return
	}
	i := 0
	for i < len(p.toAck) && p.toAck[i] < v {
		i++
	}
	p.toAck = p.toAck[i:]
	p.peerConfirmed = v
}

// ackMessages builds [Ack(ids)][MinMissingAck(ackedUpTo+1)] as
// SendAcknowledgements 0x604e70 and the resend path append them.
func (p *Peer) ackMessages() []Message {
	var payload []byte
	for _, id := range p.toAck {
		payload = append(payload, byte(id), byte(id>>8), byte(id>>16), byte(id>>24))
	}
	return []Message{{ID: IDAcknowledge, Payload: payload}, DwordMessage(IDMinMissingAck, p.ackedUpTo+1)}
}

// idle: nothing of ours unacknowledged, no acks owed, the peer confirmed
// all our acks (the idle test of CPlayerProtocol::Update).
func (p *Peer) idle() bool {
	return len(p.unacked) == 0 && len(p.toAck) == 0 && len(p.queue) == 0
}
