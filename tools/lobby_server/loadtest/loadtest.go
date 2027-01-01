// Package loadtest plays many players against a running s3lobby on this
// computer: they register, join channels, write, open and close games.
package loadtest

import (
	"errors"
	"fmt"
	"math/rand/v2"
	"net/netip"
	"slices"
	"strings"
	"sync"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
	"s3re/lobbyserver/secure"
	"s3re/lobbyserver/testclient"
)

type Options struct {
	Index    netip.AddrPort
	Server   secure.Fingerprint
	Players  int
	Channels int // the first ones, ids from 1000
	Lines    int // each player's chat lines
	Prefix   string
	Loss     float64 // the part of all blocks that gets lost on the way
	Logf     func(format string, args ...any)
}

type Report struct {
	Players                    int
	Logon, Chat                time.Duration // all of it
	SlowestLogon, SlowestLine  time.Duration
	MiddleLine                 time.Duration
	LinesArrived, LinesMissing int
}

type line struct {
	from uint32
	n    int
}

// Run is one round. The server's limits must allow so many players from one
// address and its registration must be open.
func Run(o Options) (Report, error) {
	if !o.Index.Addr().IsLoopback() {
		return Report{}, errors.New("only against a server on this computer")
	}
	if o.Prefix == "" {
		o.Prefix = "Load"
	}
	rep := Report{Players: o.Players}
	players := make([]*testclient.Player, o.Players)
	var mu sync.Mutex
	var firstErr error
	fail := func(err error) {
		mu.Lock()
		if firstErr == nil {
			firstErr = err
		}
		mu.Unlock()
	}
	each := func(f func(i int) error) error {
		var wg sync.WaitGroup
		for i := range players {
			wg.Go(func() {
				if err := f(i); err != nil {
					fail(fmt.Errorf("player %d: %w", i, err))
				}
			})
		}
		wg.Wait()
		return firstErr
	}
	defer func() {
		for _, p := range players {
			if p != nil {
				_ = p.Lobby.Send(protocol.Message{ID: protocol.IDClose})
				p.Close()
			}
		}
	}()

	begin := time.Now()
	// (No more at once than the server lets wait for the password check.)
	turns := make(chan struct{}, 32)
	if err := each(func(i int) error {
		turns <- struct{}{}
		defer func() { <-turns }()
		t := time.Now()
		c := testclient.NewSecure(o.Server)
		c.Resend, c.Timeout = true, 20*time.Second
		if o.Loss > 0 {
			c.Lose = func() bool { return rand.Float64() < o.Loss }
		}
		p, err := c.NewPlayer(o.Index, fmt.Sprintf("%s%d", o.Prefix, i), "a load password", "", true)
		if err != nil {
			return err
		}
		players[i] = p
		mu.Lock()
		rep.SlowestLogon = max(rep.SlowestLogon, time.Since(t))
		mu.Unlock()
		return nil
	}); err != nil {
		return rep, err
	}
	rep.Logon = time.Since(begin)
	o.Logf("%d players logged on in %v", o.Players, rep.Logon.Round(time.Millisecond))

	channel := func(i int) uint32 { return 1000 + uint32(i%o.Channels) }
	if err := each(func(i int) error { return players[i].Join(channel(i), "") }); err != nil {
		return rep, err
	}
	o.Logf("in their channels")

	// Everybody writes, everybody reads; a line holds the time it was sent.
	begin = time.Now()
	var delays []time.Duration
	if err := each(func(i int) error {
		p := players[i]
		members := 0
		for j := range players {
			if channel(j) == channel(i) {
				members++
			}
		}
		want := (members - 1) * o.Lines
		got := map[line]bool{}
		sent := 0
		next := time.Now().Add(time.Duration(i) * 1500 * time.Millisecond / time.Duration(o.Players))
		// (A block lost four times in a row takes 10 s to arrive: the
		// protocol waits 750, 1500, 3000, 5000 ms, as the original does.)
		end := time.Now().Add(time.Duration(o.Lines)*1500*time.Millisecond + 30*time.Second)
		var mine []time.Duration
		p.Timeout = 50 * time.Millisecond
		at := 0
		for (sent < o.Lines || len(got) < want || p.Lobby.Pending()) && time.Now().Before(end) {
			if sent < o.Lines && time.Now().After(next) {
				if err := p.Say(channel(i), fmt.Sprintf("line %d %d", sent, time.Now().UnixNano()), 1); err != nil {
					return err
				}
				sent++
				next = next.Add(1500 * time.Millisecond)
			}
			m, err := p.Lobby.Next()
			if err != nil {
				if strings.Contains(err.Error(), "timeout") {
					continue
				}
				return err
			}
			p.Seen = append(p.Seen, m)
			for ; at < len(p.Seen); at++ {
				if p.Seen[at].ID != messages.IDChatMessage2 {
					continue
				}
				c, err := messages.UnpackChatMessage2(p.Seen[at].Payload)
				if err != nil {
					return err
				}
				var l line
				var nano int64
				if _, err := fmt.Sscanf(c.Text, "line %d %d", &l.n, &nano); err != nil {
					return err
				}
				l.from = c.Player
				if got[l] {
					return fmt.Errorf("line %+v twice", l)
				}
				got[l] = true
				mine = append(mine, time.Since(time.Unix(0, nano)))
			}
		}
		if len(got) < want {
			o.Logf("player %d: %d of %d lines, %d sent, %s", i, len(got), want, sent, p.Lobby)
		}
		mu.Lock()
		rep.LinesArrived += len(got)
		rep.LinesMissing += want - len(got)
		delays = append(delays, mine...)
		mu.Unlock()
		return nil
	}); err != nil {
		return rep, err
	}
	rep.Chat = time.Since(begin)
	if len(delays) > 0 {
		slices.Sort(delays)
		rep.MiddleLine, rep.SlowestLine = delays[len(delays)/2], delays[len(delays)-1]
	}
	return rep, nil
}
