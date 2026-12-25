package protocol

import (
	"net/netip"
	"time"
)

// Limits bounds what one address, one connection and all of them together
// can make an endpoint do. A public server needs them: anybody can send it
// datagrams, with any source address.
type Limits struct {
	MaxPeers      int // connections in all
	MaxPeersPerIP int // connections from one IP address
	MaxDatagram   int // larger datagrams are dropped
	// Datagrams per second and IP address, and how many may come at once.
	PacketsPerSecond, PacketBurst float64
	// Blocks received out of order and kept until the gap closes: how many
	// ids ahead, and their bytes.
	MaxHeldAhead uint32
	MaxHeldBytes int
	// Blocks and messages of ours a client has not acknowledged or taken
	// yet; one that stops acknowledging is dropped.
	MaxUnacked int
	MaxQueued  int
	// Ids we still acknowledge because the client never said it has our
	// acknowledgements.
	MaxToAck int
	// SendBlock is the largest datagram we build from several messages:
	// larger ones are cut up on the way and get lost more often.
	SendBlock int
	// HandshakeTimeout ends a connection whose opening was never
	// acknowledged (a forged source address gets few datagrams from us) and
	// one whose close is not answered.
	HandshakeTimeout time.Duration
	// What AdjustConnectionTimeout (254) can set.
	MinTimeout, MaxTimeout time.Duration
}

// DefaultLimits are meant for a public server with some thousand players.
func DefaultLimits() Limits {
	return Limits{
		MaxPeers: 4000, MaxPeersPerIP: 16, MaxDatagram: 8 << 10,
		PacketsPerSecond: 200, PacketBurst: 1000,
		MaxHeldAhead: 256, MaxHeldBytes: 64 << 10,
		MaxUnacked: 512, MaxQueued: 4000, MaxToAck: 1024,
		SendBlock:        1200,
		HandshakeTimeout: 10 * time.Second,
		MinTimeout:       10 * time.Second, MaxTimeout: 11 * time.Minute,
	}
}

// Stats counts datagrams an endpoint did not take.
type Stats struct {
	Received   uint64 // all datagrams
	Malformed  uint64
	RateDrops  uint64 // too many from one IP address
	SizeDrops  uint64
	NoRoom     uint64 // connections refused (MaxPeers, MaxPeersPerIP)
	Overloaded uint64 // connections ended because of a limit
}

// maxSources bounds the per-IP bookkeeping: a flood with forged addresses
// must not fill the memory.
const maxSources = 1 << 16

// source is one IP address.
type source struct {
	tokens float64 // datagrams it may still send at once
	last   time.Time
	peers  int
}

type sources struct {
	byIP      map[netip.Addr]*source
	lastSweep time.Time
}

func (s *sources) left(ip netip.Addr) {
	if src := s.byIP[ip]; src != nil && src.peers > 0 {
		src.peers--
	}
}

// admit counts one datagram and says whether it is to be handled.
func (e *Endpoint) admit(addr netip.AddrPort, size int, now time.Time) bool {
	e.Stats.Received++
	if size > e.Limits.MaxDatagram {
		e.Stats.SizeDrops++
		return false
	}
	if e.sources.byIP == nil {
		e.sources.byIP = map[netip.Addr]*source{}
	}
	src := e.sources.byIP[addr.Addr()]
	if src == nil {
		if len(e.sources.byIP) >= maxSources {
			e.sweepSources(now)
		}
		if len(e.sources.byIP) >= maxSources {
			e.Stats.RateDrops++
			return false
		}
		src = &source{tokens: e.Limits.PacketBurst, last: now}
		e.sources.byIP[addr.Addr()] = src
	}
	src.tokens = min(e.Limits.PacketBurst, src.tokens+now.Sub(src.last).Seconds()*e.Limits.PacketsPerSecond)
	src.last = now
	if src.tokens < 1 {
		e.Stats.RateDrops++
		return false
	}
	src.tokens--
	return true
}

// sweepSources forgets the addresses without a connection whose allowance
// is full again.
func (e *Endpoint) sweepSources(now time.Time) {
	if now.Sub(e.sources.lastSweep) < time.Second {
		return
	}
	e.sources.lastSweep = now
	refill := time.Duration(e.Limits.PacketBurst / e.Limits.PacketsPerSecond * float64(time.Second))
	for ip, src := range e.sources.byIP {
		if src.peers == 0 && now.Sub(src.last) >= refill {
			delete(e.sources.byIP, ip)
		}
	}
}

// roomFor says whether addr may open a connection, and counts it.
func (e *Endpoint) roomFor(addr netip.AddrPort) bool {
	if e.Limits == nil {
		return true
	}
	src := e.sources.byIP[addr.Addr()]
	if len(e.peers) >= e.Limits.MaxPeers || src == nil || src.peers >= e.Limits.MaxPeersPerIP {
		e.Stats.NoRoom++
		return false
	}
	src.peers++
	return true
}

// canTake says whether a guaranteed block fits into what we keep for p.
func (e *Endpoint) canTake(p *Peer, seq uint32, msgs []Message) bool {
	if seq <= p.lastTaken+1 {
		return true
	}
	// (The client sends it again; by then the gap is closed or it still waits.)
	return seq-p.lastTaken <= e.Limits.MaxHeldAhead && p.heldBytes+blockSize(msgs) <= e.Limits.MaxHeldBytes
}

func blockSize(msgs []Message) int {
	n := 0
	for _, m := range msgs {
		n += m.Size()
	}
	return n
}

func (e *Endpoint) maxBlock() int {
	if e.Limits != nil {
		return e.Limits.SendBlock
	}
	return MaxBlockSize
}

// expired ends a connection that broke a limit or never finished its
// opening or closing.
func (e *Endpoint) expired(p *Peer, now time.Time) bool {
	switch {
	case len(p.unacked) > e.Limits.MaxUnacked || len(p.queue) > e.Limits.MaxQueued || len(p.toAck) > e.Limits.MaxToAck:
		e.Stats.Overloaded++
		p.State = StateError
		e.remove(p, CloseError)
		return true
	case p.State == StateAnswered && now.Sub(p.opened) >= e.Limits.HandshakeTimeout:
		p.State = StateTimedOut
		e.remove(p, CloseTimeout)
		return true
	case p.State >= StateClosedByPeer && p.State <= StateClosed:
		if p.stateSince.IsZero() {
			p.stateSince = now
		} else if now.Sub(p.stateSince) >= e.Limits.HandshakeTimeout {
			e.remove(p, CloseClean)
			return true
		}
	}
	return false
}

// Drop closes the connection from our side, also one whose opening the
// client has not acknowledged yet.
func (e *Endpoint) Drop(p *Peer) {
	if p.State == StateAnswered {
		p.State = StateOpen
	}
	p.Close()
}

// Maintain forgets idle addresses; call it now and then.
func (e *Endpoint) Maintain(now time.Time) {
	if e.Limits != nil {
		e.sweepSources(now)
	}
}
