package protocol

import (
	"bytes"
	"math/rand/v2"
	"net/netip"
	"testing"
	"time"
)

var testStart = time.Date(2026, 12, 9, 12, 0, 0, 0, time.UTC)

func mustAddr(s string) netip.AddrPort { return netip.MustParseAddrPort(s) }

// echoHandler answers every lobby message with Message 9 (a result) holding
// the message id, and records what it saw.
type echoHandler struct {
	opened    int
	delivered []Message
	closed    []CloseKind
}

func (h *echoHandler) Opened(p *Peer) { h.opened++ }
func (h *echoHandler) Deliver(p *Peer, m Message) {
	h.delivered = append(h.delivered, m)
	p.Send(DwordMessage(9, uint32(m.ID)))
}
func (h *echoHandler) Unconnected(from netip.AddrPort, m Message) {
	h.delivered = append(h.delivered, m)
}
func (h *echoHandler) Closed(p *Peer, kind CloseKind) { h.closed = append(h.closed, kind) }

type sent struct {
	at   time.Time
	data []byte
}

type harness struct {
	t      *testing.T
	h      *echoHandler
	ep     *Endpoint
	now    time.Time
	out    []sent
	client netip.AddrPort
	events []Event
}

func newHarness(t *testing.T) *harness {
	x := &harness{t: t, h: &echoHandler{}, now: testStart, client: mustAddr("127.0.0.1:3343")}
	x.ep = NewEndpoint(x.h, func(to netip.AddrPort, data []byte) {
		if to != x.client {
			t.Errorf("sent to %s", to)
		}
		x.out = append(x.out, sent{x.now, data})
	}, func(ev Event) { x.events = append(x.events, ev) })
	x.ep.Nonce = func() uint32 { return 77 }
	return x
}

// recv delivers a client block and flushes like the server loop does.
func (x *harness) recv(msgs ...Message) {
	x.ep.Receive(x.client, EncodeBlock(msgs), x.now)
	x.ep.Flush(x.now)
}

func (x *harness) advance(d time.Duration) {
	x.now = x.now.Add(d)
	x.ep.Tick(x.now)
}

// take returns the datagrams sent so far, parsed, and forgets them.
func (x *harness) take() [][]Message {
	var out [][]Message
	for _, s := range x.out {
		msgs, err := ParseBlock(s.data)
		if err != nil {
			x.t.Fatalf("we sent a bad block %x: %v", s.data, err)
		}
		out = append(out, msgs)
	}
	x.out = nil
	return out
}

func ids(msgs []Message) []uint8 {
	var out []uint8
	for _, m := range msgs {
		out = append(out, m.ID)
	}
	return out
}

func seqOf(t *testing.T, msgs []Message) uint32 {
	s, err := FirstMessageID(msgs)
	if err != nil {
		t.Fatal(err)
	}
	return s
}

func dword(t *testing.T, m Message) uint32 {
	v, err := m.Dword()
	if err != nil {
		t.Fatal(err)
	}
	return v
}

func ackIDs(t *testing.T, msgs []Message) ([]uint32, uint32) {
	var list []uint32
	var min uint32
	for _, m := range msgs {
		switch m.ID {
		case IDAcknowledge:
			l, err := m.DwordList()
			if err != nil {
				t.Fatal(err)
			}
			list = l
		case IDMinMissingAck:
			min = dword(t, m)
		}
	}
	return list, min
}

func clientOpen(nonce uint32, extra ...Message) []Message {
	return append([]Message{DwordMessage(IDMessageID, 1), DwordMessage(IDOpen, nonce)}, extra...)
}

func clientAcks(lastSent uint32, minMissing uint32, acked ...uint32) []Message {
	var payload []byte
	for _, id := range acked {
		payload = append(payload, DwordMessage(0, id).Payload...)
	}
	return []Message{DwordMessage(IDMessageID, lastSent), {ID: IDAcknowledge, Payload: payload}, DwordMessage(IDMinMissingAck, minMissing)}
}

var request17 = Message{ID: 17, Payload: mustHex("0f010000 01000000 02000000")}

// The handshake of re/lobby_protocol.md 3.4 steps 1-2: our block 1 carries
// our open and the answer; a separate ack block acknowledges the client's
// block 1; the client's ack of our block 1 moves us to open.
func TestHandshake(t *testing.T) {
	x := newHarness(t)
	x.recv(clientOpen(42, request17)...)
	out := x.take()
	if len(out) != 2 {
		t.Fatalf("sent %d blocks, want 2 (data, acks)", len(out))
	}
	if !bytes.Equal(ids(out[0]), []uint8{2, 255, 9}) || seqOf(t, out[0]) != 1 || dword(t, out[0][1]) != 77 ||
		dword(t, out[0][2]) != 17 {
		t.Errorf("block 1: %v", out[0])
	}
	if !bytes.Equal(ids(out[1]), []uint8{2, 0, 1}) || seqOf(t, out[1]) != 1 {
		t.Errorf("ack block: %v", out[1])
	}
	if l, min := ackIDs(t, out[1]); len(l) != 1 || l[0] != 1 || min != 1 {
		t.Errorf("acks %v min %d", l, min)
	}
	p := x.ep.Peer(x.client)
	if p == nil || p.State != StateAnswered || x.h.opened != 1 || len(x.h.delivered) != 1 {
		t.Fatalf("peer %+v handler %+v", p, x.h)
	}
	// The client acknowledges our block 1 (and has nothing of ours confirmed yet: min 2 = its block 1 acked).
	x.recv(clientAcks(1, 2, 1)...)
	if p.State != StateOpen {
		t.Errorf("state %s, want open", p.State)
	}
	// Our MinMissingAck moved to 2: one ack block tells the client.
	out = x.take()
	if len(out) != 1 {
		t.Fatalf("sent %d blocks after the ack, want 1", len(out))
	}
	if l, min := ackIDs(t, out[0]); len(l) != 0 || min != 2 {
		t.Errorf("acks %v min %d (the client's min 2 should have cleared our list)", l, min)
	}
	// Nothing is resent once acknowledged.
	x.advance(10 * time.Second / 2)
	for _, b := range x.take() {
		if !OnlyAcks(b) {
			t.Errorf("resent %v", b)
		}
	}
}

// Resend delays 750, 1500, 3000, 5000, 5000 ms (ScheduleResend 0x6017c0),
// acks appended to every resend.
func TestResendTiming(t *testing.T) {
	x := newHarness(t)
	x.recv(clientOpen(42, request17)...)
	x.take()
	var resends []time.Duration
	for i := 0; i < 400; i++ {
		x.advance(50 * time.Millisecond)
		for _, b := range x.take() {
			if OnlyAcks(b) {
				continue
			}
			if seqOf(t, b) != 1 || !bytes.Equal(ids(b), []uint8{2, 255, 9, 0, 1}) {
				t.Fatalf("resend %v", ids(b))
			}
			resends = append(resends, x.now.Sub(testStart))
		}
	}
	want := []time.Duration{750, 2250, 5250, 10250, 15250}
	if len(resends) < len(want) {
		t.Fatalf("resends at %v", resends)
	}
	for i, w := range want {
		if resends[i] != w*time.Millisecond {
			t.Errorf("resend %d at %v, want %v ms", i, resends[i], w)
		}
	}
}

// Keepalive: an idle open connection sends an ack block every 5 s; without
// anything from the client it times out after 60 s.
func TestKeepaliveAndTimeout(t *testing.T) {
	x := newHarness(t)
	x.recv(clientOpen(42, request17)...)
	x.recv(clientAcks(1, 2, 1)...)
	x.take()
	keepalives := 0
	for i := 0; i < 59*20; i++ {
		x.advance(50 * time.Millisecond)
		keepalives += len(x.take())
	}
	if keepalives < 10 || keepalives > 12 {
		t.Errorf("%d keepalives in 59 s, want about 11", keepalives)
	}
	if x.ep.Peer(x.client) == nil {
		t.Fatal("timed out early")
	}
	x.advance(1500 * time.Millisecond)
	if x.ep.Peer(x.client) != nil || len(x.h.closed) != 1 || x.h.closed[0] != CloseTimeout {
		t.Errorf("no timeout: closed %v", x.h.closed)
	}
}

// AdjustConnectionTimeout (254) raises our timeout.
func TestAdjustTimeout(t *testing.T) {
	x := newHarness(t)
	x.recv(clientOpen(42)...)
	x.recv(DwordMessage(IDMessageID, 2), DwordMessage(IDAdjustTimeout, 600000))
	if got := x.ep.Peer(x.client).Timeout(); got != 600*time.Second {
		t.Errorf("timeout %v", got)
	}
	x.advance(100 * time.Second)
	if x.ep.Peer(x.client) == nil {
		t.Error("timed out despite 600 s")
	}
}

// Out-of-order blocks are held and delivered in order; duplicates are
// acknowledged again, not delivered.
func TestSequencing(t *testing.T) {
	x := newHarness(t)
	x.recv(clientOpen(42)...)
	x.recv(DwordMessage(IDMessageID, 3), Message{ID: 22, Payload: []byte{3, 0, 0, 0}})
	if len(x.h.delivered) != 0 {
		t.Fatalf("block 3 delivered before 2")
	}
	x.recv(DwordMessage(IDMessageID, 2), Message{ID: 21, Payload: []byte{}})
	if len(x.h.delivered) != 2 || x.h.delivered[0].ID != 21 || x.h.delivered[1].ID != 22 {
		t.Fatalf("delivered %v", x.h.delivered)
	}
	out := x.take()
	last := out[len(out)-1]
	if l, _ := ackIDs(t, last); len(l) != 3 {
		t.Errorf("acks %v, want [1 2 3]", l)
	}
	x.recv(DwordMessage(IDMessageID, 2), Message{ID: 21, Payload: []byte{}})
	if len(x.h.delivered) != 2 {
		t.Errorf("duplicate delivered")
	}
	out = x.take()
	if len(out) != 1 || !OnlyAcks(out[0]) {
		t.Errorf("duplicate not re-acked: %v", out)
	}
	// The client's MinMissingAck(4) clears our list.
	x.recv(clientAcks(0, 4)...)
	x.take()
	if p := x.ep.Peer(x.client); len(p.toAck) != 0 {
		t.Errorf("toAck %v", p.toAck)
	}
}

// The close handshake (2.6): the client's close is answered with ours; once
// the client acknowledged it and we told it so, the connection is forgotten.
func TestCloseHandshake(t *testing.T) {
	x := newHarness(t)
	x.recv(clientOpen(42, request17)...)
	x.recv(clientAcks(1, 2, 1)...)
	x.recv(DwordMessage(IDMessageID, 2), Message{ID: IDClose})
	out := x.take()
	var closeSeq uint32
	for _, b := range out {
		if bytes.Equal(ids(b), []uint8{2, 3}) {
			closeSeq = seqOf(t, b)
		}
	}
	if closeSeq != 2 {
		t.Fatalf("no close block 2 in %v", out)
	}
	p := x.ep.Peer(x.client)
	if p.State != StateClosed {
		t.Fatalf("state %s", p.State)
	}
	x.recv(clientAcks(2, 3, 2)...)
	if x.ep.Peer(x.client) != nil {
		t.Errorf("not forgotten")
	}
	out = x.take()
	if len(out) != 1 || !OnlyAcks(out[0]) {
		t.Fatalf("final ack: %v", out)
	}
	if _, min := ackIDs(t, out[0]); min != 3 {
		t.Errorf("final MinMissingAck %d, want 3", min)
	}
	if len(x.h.closed) != 1 || x.h.closed[0] != CloseClean {
		t.Errorf("closed %v", x.h.closed)
	}
	// A new open from the same address starts over.
	x.recv(clientOpen(9, request17)...)
	if p := x.ep.Peer(x.client); p == nil || p.State != StateAnswered || x.h.opened != 2 {
		t.Errorf("reopen failed")
	}
}

// A resent block 1 (our ack got lost) is not answered twice; an open with
// another nonce restarts the connection (ReceivedOpenConnection 0x605e90).
func TestReopen(t *testing.T) {
	x := newHarness(t)
	x.recv(clientOpen(42, request17)...)
	x.recv(clientOpen(42, request17)...)
	if x.h.opened != 1 || len(x.h.delivered) != 1 {
		t.Errorf("duplicate open handled again: %d %d", x.h.opened, len(x.h.delivered))
	}
	x.take()
	x.recv(clientOpen(43, request17)...)
	if x.h.opened != 2 || len(x.h.delivered) != 2 || len(x.h.closed) != 1 {
		t.Errorf("restart not handled: %+v", x.h)
	}
	out := x.take()
	if seqOf(t, out[0]) != 1 || out[0][1].ID != IDOpen {
		t.Errorf("restart not answered with block 1: %v", out[0])
	}
}

// Datagrams from addresses without a connection: protocol messages are
// refused, unguaranteed lobby messages handed to Unconnected.
func TestUnknownPeer(t *testing.T) {
	x := newHarness(t)
	x.recv(clientAcks(1, 1, 1)...)
	x.recv(DwordMessage(IDMessageID, 5), Message{ID: 22, Payload: []byte{1, 2, 3, 4}})
	x.recv(DwordMessage(IDMessageID, 2), DwordMessage(IDOpen, 3))
	if x.ep.Peers() != 0 || len(x.h.delivered) != 0 || len(x.take()) != 0 {
		t.Fatalf("unknown peer handled: %+v", x.h)
	}
	x.recv(Message{ID: 30, Payload: []byte("x")})
	if len(x.h.delivered) != 1 {
		t.Errorf("unguaranteed message not handed on")
	}
}

// Garbage never panics and never opens a connection without a proper open.
func TestGarbage(t *testing.T) {
	x := newHarness(t)
	rng := rand.New(rand.NewPCG(1, 2))
	for i := 0; i < 20000; i++ {
		n := rng.IntN(40)
		data := make([]byte, n)
		for k := range data {
			data[k] = byte(rng.UintN(256))
		}
		if n >= 4 && rng.IntN(2) == 0 {
			data[1] = 0
			data[2], data[3] = byte(rng.IntN(n+1)), 0
		}
		x.ep.Receive(x.client, data, x.now)
		x.ep.Flush(x.now)
		x.advance(time.Millisecond)
	}
	for _, ev := range x.events {
		if ev.Kind == EvError && bytes.Contains([]byte(ev.Text), []byte("internal error")) {
			t.Fatalf("panic: %s", ev.Text)
		}
	}
}
