package protocol

import (
	"fmt"
	"net/netip"
	"testing"
	"time"
)

// limited is an endpoint with limits and what it sent, by address.
type limited struct {
	ep   *Endpoint
	h    *echoHandler
	now  time.Time
	sent map[netip.AddrPort]int
}

func newLimited(change func(*Limits)) *limited {
	x := &limited{h: &echoHandler{}, now: testStart, sent: map[netip.AddrPort]int{}}
	x.ep = NewEndpoint(x.h, func(to netip.AddrPort, data []byte) { x.sent[to] += len(data) }, nil)
	l := DefaultLimits()
	if change != nil {
		change(&l)
	}
	x.ep.Limits = &l
	return x
}

func (x *limited) block(from string, seq uint32, msgs ...Message) {
	x.ep.Receive(mustAddr(from), EncodeBlock(append([]Message{DwordMessage(IDMessageID, seq)}, msgs...)), x.now)
	x.ep.FlushPending(x.now)
}

func (x *limited) advance(d time.Duration) {
	for end := x.now.Add(d); x.now.Before(end); {
		x.now = x.now.Add(50 * time.Millisecond)
		x.ep.Tick(x.now)
	}
}

func openMsg() Message { return DwordMessage(IDOpen, 5) }

func TestLimitConnections(t *testing.T) {
	x := newLimited(func(l *Limits) { l.MaxPeers, l.MaxPeersPerIP = 5, 2 })
	for ip := 1; ip <= 4; ip++ {
		for port := 1; port <= 3; port++ {
			x.block(fmt.Sprintf("192.0.2.%d:%d", ip, port), 1, openMsg())
		}
	}
	if x.ep.Peers() != 5 || x.ep.Stats.NoRoom != 7 {
		t.Errorf("%d connections, %d refused", x.ep.Peers(), x.ep.Stats.NoRoom)
	}
	// None of them acknowledged our block 1: a forged address gets little
	// from us and is soon forgotten.
	x.advance(11 * time.Second)
	if x.ep.Peers() != 0 || len(x.h.closed) != 5 {
		t.Errorf("%d connections left, %d closed", x.ep.Peers(), len(x.h.closed))
	}
	if n := x.sent[mustAddr("192.0.2.1:1")]; n > 400 {
		t.Errorf("%d bytes sent to an address that never answered", n)
	}
	x.block("192.0.2.1:1", 1, openMsg())
	if x.ep.Peers() != 1 {
		t.Error("the places are not free again")
	}
	x.advance(time.Minute)
	x.ep.Maintain(x.now)
	if len(x.ep.sources.byIP) != 0 || len(x.ep.contacts) != 0 {
		t.Errorf("remembered: %d addresses, %d contacts", len(x.ep.sources.byIP), len(x.ep.contacts))
	}
}

func TestLimitRate(t *testing.T) {
	x := newLimited(func(l *Limits) { l.PacketsPerSecond, l.PacketBurst = 10, 20 })
	x.block("192.0.2.1:1", 1, openMsg())
	for seq := uint32(2); seq < 102; seq++ {
		x.block("192.0.2.1:1", seq, Message{ID: 22})
	}
	if len(x.h.delivered) != 19 || x.ep.Stats.RateDrops != 81 {
		t.Errorf("%d delivered, %d dropped", len(x.h.delivered), x.ep.Stats.RateDrops)
	}
	x.block("192.0.2.2:1", 1, openMsg(), Message{ID: 22}) // another address is not affected
	x.now = x.now.Add(time.Second)
	x.block("192.0.2.1:1", 21, Message{ID: 22})
	if len(x.h.delivered) != 21 {
		t.Errorf("%d delivered", len(x.h.delivered))
	}
	x.ep.Receive(mustAddr("192.0.2.3:1"), make([]byte, x.ep.Limits.MaxDatagram+1), x.now)
	if x.ep.Stats.SizeDrops != 1 {
		t.Error("a large datagram was taken")
	}
}

func TestLimitHeldBlocks(t *testing.T) {
	x := newLimited(func(l *Limits) { l.PacketBurst = 1e6; l.MaxHeldAhead, l.MaxHeldBytes = 10, 1000 })
	const from = "192.0.2.1:1"
	x.block(from, 1, openMsg())
	for seq := uint32(3); seq < 100; seq++ {
		x.block(from, seq, Message{ID: 22, Payload: make([]byte, 200)})
	}
	p := x.ep.Peer(mustAddr(from))
	if len(p.held) != 4 || p.heldBytes > 1000 {
		t.Errorf("%d held, %d bytes", len(p.held), p.heldBytes)
	}
	x.block(from, 2, Message{ID: 22})
	if len(p.held) != 0 || p.heldBytes != 0 || len(x.h.delivered) != 5 {
		t.Errorf("%d held, %d bytes, %d delivered", len(p.held), p.heldBytes, len(x.h.delivered))
	}
}

func TestLimitUnacknowledged(t *testing.T) {
	x := newLimited(func(l *Limits) { l.PacketBurst = 1e6; l.MaxUnacked = 50 })
	const from = "192.0.2.1:1"
	x.block(from, 1, openMsg())
	x.block(from, 1, Message{ID: IDAcknowledge, Payload: []byte{1, 0, 0, 0}})
	for seq := uint32(2); seq < 60; seq++ {
		x.block(from, seq, Message{ID: 22}) // each is answered
	}
	x.advance(50 * time.Millisecond)
	if x.ep.Peers() != 0 || len(x.h.closed) != 1 || x.h.closed[0] != CloseError {
		t.Errorf("%d connections, closed %v", x.ep.Peers(), x.h.closed)
	}
}

func TestLimitTimeoutAndClosing(t *testing.T) {
	x := newLimited(nil)
	const from = "192.0.2.1:1"
	x.block(from, 1, openMsg(), DwordMessage(IDAdjustTimeout, 0xffffffff))
	p := x.ep.Peer(mustAddr(from))
	if p.Timeout() != x.ep.Limits.MaxTimeout {
		t.Errorf("timeout %v", p.Timeout())
	}
	x.block(from, 2, DwordMessage(IDAdjustTimeout, 0))
	if p.Timeout() != x.ep.Limits.MinTimeout {
		t.Errorf("timeout %v", p.Timeout())
	}
	// We close; the client never answers.
	x.ep.Drop(p)
	x.advance(11 * time.Second)
	if x.ep.Peers() != 0 {
		t.Errorf("still there: %v", p.State)
	}
}

// FuzzParseBlock: a parsed block is what it was made from, and nothing panics.
func FuzzParseBlock(f *testing.F) {
	f.Add(EncodeBlock([]Message{DwordMessage(IDMessageID, 1), openMsg(), {ID: 17, Payload: make([]byte, 12)}}))
	f.Add([]byte{0, 0, 3, 0})
	f.Fuzz(func(t *testing.T, data []byte) {
		msgs, err := ParseBlock(data)
		if err != nil {
			return
		}
		back, err := ParseBlock(EncodeBlock(msgs))
		if err != nil || len(back) != len(msgs) {
			t.Fatalf("%v %v", back, err)
		}
		FirstMessageID(msgs)
		OnlyAcks(msgs)
	})
}

// FuzzEndpoint: a run of datagrams from two addresses. The input is cut into
// datagrams by length bytes; whatever they hold, the endpoint stays within
// its limits. (Receive catches panics for the server's sake: here any
// "internal error" fails.)
func FuzzEndpoint(f *testing.F) {
	open := EncodeBlock([]Message{DwordMessage(IDMessageID, 1), openMsg(), {ID: 7, Payload: make([]byte, 20)}})
	ack := EncodeBlock([]Message{DwordMessage(IDMessageID, 1), {ID: IDAcknowledge, Payload: []byte{1, 0, 0, 0}}, DwordMessage(IDMinMissingAck, 2)})
	next := EncodeBlock([]Message{DwordMessage(IDMessageID, 3), {ID: 22}, {ID: IDClose}})
	var seed []byte
	for _, d := range [][]byte{open, ack, next, open} {
		seed = append(append(seed, byte(len(d)), 0), d...)
	}
	f.Add(seed)
	f.Fuzz(func(t *testing.T, data []byte) {
		x := newLimited(func(l *Limits) { l.MaxHeldAhead, l.MaxHeldBytes, l.MaxUnacked = 8, 512, 16 })
		x.ep.Observe = func(ev Event) {
			if ev.Kind == EvError && len(ev.Text) > 8 && ev.Text[:8] == "internal" {
				t.Fatal(ev.Text)
			}
		}
		for len(data) >= 2 {
			n, from := min(int(data[0]), len(data)-2), "192.0.2.1:1"
			if data[1]&1 != 0 {
				from = "192.0.2.2:2"
			}
			x.ep.Receive(mustAddr(from), data[2:2+n], x.now)
			x.ep.FlushPending(x.now)
			x.advance(time.Duration(data[1]>>1) * 50 * time.Millisecond)
			data = data[2+n:]
			for _, p := range x.ep.peers {
				if p.heldBytes > 512 || len(p.held) > 8 || len(p.unacked) > 32 {
					t.Fatalf("held %d bytes in %d blocks, %d unacknowledged", p.heldBytes, len(p.held), len(p.unacked))
				}
			}
		}
	})
}
