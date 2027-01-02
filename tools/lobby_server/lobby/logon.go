package lobby

import (
	"errors"
	"net/netip"
	"sync"
	"time"

	"s3re/lobbyserver/accounts"
	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// flagNewPlayer is set in a logon from the game's "create player" dialog
// (CLogonStatusDialog +0xf0).
const flagNewPlayer uint32 = 1

// throttle counts one address's failures and new accounts in an hour.
type throttle struct {
	since        time.Time
	failed, made int
}

// attempt is a logon whose password is being checked; it is the
// connection's Data meanwhile, so that a restarted connection doesn't get
// the answer of the one before.
type attempt struct{ ip netip.Addr }

// job is something slow: a password to hash.
type job struct {
	peer    *protocol.Peer
	attempt *attempt // a logon; nil: a change of password
	player  *player
	run     func(*accounts.Store) (accounts.Account, bool, error) // account, newly made
	account accounts.Account
	made    bool
	err     error
}

// hasher does the slow jobs in a few goroutines; the results come back
// through done, which has room for all of them.
type hasher struct {
	jobs chan *job
	done chan *job
	wg   sync.WaitGroup
}

const jobQueue = 64

func newHasher(workers int, store *accounts.Store) *hasher {
	h := &hasher{jobs: make(chan *job, jobQueue), done: make(chan *job, 2*jobQueue+workers)}
	for range workers {
		h.wg.Add(1)
		go func() {
			defer h.wg.Done()
			for j := range h.jobs {
				j.account, j.made, j.err = j.run(store)
				h.done <- j
			}
		}()
	}
	return h
}

// add says false when too much waits already.
func (h *hasher) add(j *job) bool {
	if len(h.done) > jobQueue { // (not taken for a while: done must not fill up)
		return false
	}
	select {
	case h.jobs <- j:
		return true
	default:
		return false
	}
}

func (h *hasher) close() {
	close(h.jobs)
	h.wg.Wait()
}

func (lb *Lobby) throttle(ip netip.Addr) *throttle {
	t := lb.throttles[ip]
	if t == nil {
		t = &throttle{since: lb.now}
		lb.throttles[ip] = t
	}
	return t
}

// logon takes a Logon (7). Our program sends no serial number in it (the
// field is empty); one that came all the same would not be looked at, kept or logged.
func (lb *Lobby) logon(p *protocol.Peer, m protocol.Message) {
	if p.Data != nil {
		return // logged on, or being checked (the client accepts one answer)
	}
	l, err := messages.UnpackLogon(m.Payload)
	l.Serial = ""
	ip := p.Addr.Addr()
	refuse := func(code uint32, why string) {
		lb.counts.Refused++
		lb.log.Info("logon refused", "why", why)
		p.Send(messages.Result{Code: code}.Pack())
	}
	name := accounts.FromGame(l.Name)
	t := lb.throttle(ip)
	newPlayer := l.Flags&flagNewPlayer != 0
	switch {
	case err != nil:
		return
	case l.ProtocolVersion != messages.SecureLogonProtocolVersion:
		refuse(resultLogonFailed, "another version of the protocol")
		return
	case lb.bans.Name(name, lb.now):
		refuse(resultLogonFailed, "banned")
		return
	case t.failed >= lb.cfg.FailedLogons:
		refuse(resultLogonFailed, "too many failed logons from this address")
		return
	case len(lb.players) >= lb.cfg.MaxPlayers:
		refuse(resultLogonFailed, "full")
		return
	case newPlayer && lb.cfg.Registration == RegisterClosed:
		refuse(resultNameRefused, "registration is closed")
		return
	case newPlayer && t.made >= lb.cfg.NewAccounts:
		refuse(resultNameRefused, "too many new accounts from this address")
		return
	}
	mayRegister := newPlayer || lb.cfg.Registration == RegisterFirstLogon && t.made < lb.cfg.NewAccounts
	password := l.Password
	a := &attempt{ip: ip}
	added := lb.hasher.add(&job{peer: p, attempt: a, run: func(s *accounts.Store) (accounts.Account, bool, error) {
		// A player who fills in the "create player" dialog again with an
		// account's own name and password is let in.
		account, err := s.LogOn(name, password)
		if !errors.Is(err, accounts.ErrWrongPassword) || !mayRegister {
			return account, false, err
		}
		account, err2 := s.Register(name, password)
		if err2 != nil && !newPlayer {
			err2 = err
		}
		return account, err2 == nil, err2
	}})
	if !added {
		refuse(resultLogonFailed, "too many logons at once")
		return
	}
	p.Data = a
}

// takeHashes handles the finished jobs.
func (lb *Lobby) takeHashes() {
	for {
		select {
		case j := <-lb.hasher.done:
			if j.attempt != nil {
				lb.finishLogon(j)
			} else if lb.players[j.player.id] == j.player {
				text := "Your password is changed."
				if j.err != nil {
					text = "The password was not changed: " + j.err.Error() + "."
				}
				lb.say(j.player, text)
			}
		default:
			return
		}
	}
}

func (lb *Lobby) finishLogon(j *job) {
	p := j.peer
	if j.made {
		lb.throttle(j.attempt.ip).made++
		lb.counts.Registered++
		lb.log.Info("account made", "player", j.account.ID)
	}
	if p.Data != any(j.attempt) || p.State != protocol.StateOpen && p.State != protocol.StateAnswered || lb.closing {
		return // the client is gone or started again
	}
	p.Data = nil
	if j.err != nil {
		lb.counts.Refused++
		lb.throttle(j.attempt.ip).failed++
		code := resultWrongLogon
		if !errors.Is(j.err, accounts.ErrWrongPassword) {
			code = resultNameRefused
		}
		// (The error's text is one of the package accounts, without data.)
		lb.log.Info("logon refused", "why", j.err.Error())
		p.Send(messages.Result{Code: code}.Pack())
		return
	}
	if old := lb.players[j.account.ID]; old != nil {
		lb.kick(old, "logged on again")
	}
	pl := &player{id: j.account.ID, name: accounts.ToGame(j.account.Name), peer: p, since: lb.now,
		admin: lb.admins[accounts.Key(j.account.Name)]}
	pl.address = messages.SockAddr{Family: 2, Addr: lb.cfg.Address}
	p.Data = pl
	delete(lb.waiting, p)
	lb.players[pl.id] = pl
	lb.counts.Logons++
	// The result first: it makes us the client's server, which OwnPlayer needs.
	p.Send(messages.Result{Code: messages.ResultLogonOK}.Pack())
	p.Send(messages.OwnPlayer{PlayerID: pl.id}.Pack())
	lb.log.Info("player logged on", "player", pl.id, "players", len(lb.players))
}
