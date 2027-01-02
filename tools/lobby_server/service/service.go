package service

import (
	"context"
	"encoding/json"
	"fmt"
	"log/slog"
	"net"
	"net/http"
	"net/netip"
	"sync"
	"sync/atomic"
	"time"

	"s3re/lobbyserver/accounts"
	"s3re/lobbyserver/lobby"
	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
	"s3re/lobbyserver/relay"
	"s3re/lobbyserver/secure"
)

const tickInterval = 50 * time.Millisecond

// Service is a running server.
type Service struct {
	IndexAddr, LobbyAddr, RelayAddr, StatusAddr netip.AddrPort
	// Fingerprint is that of our key, for the players.
	Fingerprint secure.Fingerprint

	cfg      Config
	log      *slog.Logger
	identity *secure.Identity
	store    *accounts.Store
	started  time.Time
	roles    []*role
	closers  []func()
	wg       sync.WaitGroup // the roles
	saver    sync.WaitGroup
	stopRun  chan struct{}
	relay    *relay.Relay
	http     *http.Server
}

// role is one listening socket with its connections and its endpoint, driven by one goroutine.
type role struct {
	name  string
	net   *streams
	ep    *protocol.Endpoint
	poll  func(time.Time)
	setup func(time.Time) // the time of the callbacks
	do    chan func()     // run in the role's goroutine
	stop  chan struct{}   // closed: ends once no connection is left
	// count adds the handler's numbers; shutdown announces the stop (true)
	// or closes the connections.
	count    func(map[string]any)
	shutdown func(announce bool)
	numbers
}

// numbers are what the status page shows of a role, written by its
// goroutine about once a second.
type numbers struct {
	last  time.Time
	alive atomic.Int64 // unix time
	stats atomic.Pointer[map[string]any]
}

// OpenKey reads the server's key, or makes it at the first start.
func OpenKey(c Config) (id *secure.Identity, made bool, err error) {
	id, made, err = secure.LoadOrMake(c.file(c.Key))
	if err != nil {
		err = fmt.Errorf("the server's key: %w", err)
	}
	return id, made, err
}

// OpenStore opens the accounts file of a configuration.
func OpenStore(c Config) (*accounts.Store, error) {
	return accounts.Open(c.file(c.Accounts), accounts.Options{Iterations: c.iterations, MinPasswordLength: c.MinPassword, MaxAccounts: c.Limits.Accounts})
}

// Start opens the files and sockets and begins to serve.
func Start(cfg Config, log *slog.Logger) (s *Service, err error) {
	s = &Service{cfg: cfg, log: log, started: time.Now(), stopRun: make(chan struct{})}
	defer func() {
		if err != nil {
			for _, f := range s.closers {
				f()
			}
		}
	}()
	id, made, err := OpenKey(cfg)
	if err != nil {
		return nil, err
	}
	s.identity, s.Fingerprint = id, id.Fingerprint
	if made {
		log.Info("made a new key for the server", "file", cfg.Key)
	}
	if cfg.Lobby != "" {
		if err := s.startLobby(); err != nil {
			return nil, err
		}
	}
	if cfg.Relay != "" {
		l := cfg.Limits
		s.relay, err = relay.Start(cfg.Relay, id, relay.Config{Key: cfg.RelayKey, MaxConnections: l.RelayConnections,
			MaxPerIP: l.RelayPerIP, MaxSessions: l.RelaySessions, BytesPerSecond: l.RelayBytesPerSecond}, log)
		if err != nil {
			return nil, fmt.Errorf("relay: %w", err)
		}
		s.closers = append(s.closers, s.relay.Close)
		s.RelayAddr = s.relay.Addr()
	}
	if cfg.Status != "" {
		if err := s.startStatus(); err != nil {
			return nil, err
		}
	}
	if s.store != nil {
		s.saver.Go(func() {
			s.store.Run(s.stopRun, 2*time.Second, func(err error) { log.Error("accounts not saved", "error", err) })
		})
	}
	for _, r := range s.roles {
		s.wg.Go(func() { s.serve(r) })
	}
	log.Info("started", "index", s.IndexAddr, "lobby", s.LobbyAddr, "relay", s.RelayAddr, "status", s.StatusAddr)
	log.Info("players enter this behind the address, as in HOST:PORT#FINGERPRINT", "fingerprint", s.Fingerprint.String())
	return s, nil
}

func (s *Service) startLobby() error {
	cfg := s.cfg
	store, err := OpenStore(cfg)
	if err != nil {
		return fmt.Errorf("accounts: %w", err)
	}
	s.store = store
	bans, err := accounts.NewBans(cfg.file(cfg.Bans))
	if err != nil {
		return fmt.Errorf("ban list: %w", err)
	}
	peers := cfg.Limits.Players + 100
	conn, addr, err := listen(cfg.Lobby, s.identity, peers, cfg.Limits.ConnectionsPerIP)
	if err != nil {
		return fmt.Errorf("lobby: %w", err)
	}
	if cfg.unused != 0 {
		conn.unused = cfg.unused
	}
	s.closers = append(s.closers, conn.stop)
	s.LobbyAddr = addr
	ip, err := cfg.publicIP(addr)
	if err != nil {
		return err
	}
	public := netip.AddrPortFrom(ip, addr.Port())
	lb := lobby.New(lobby.Config{Name: cfg.Name, Zones: cfg.Zones, Motd: cfg.Motd, MotdDE: cfg.MotdDE, Admins: cfg.Admins,
		Address: public, Registration: lobby.Registration(cfg.Registration),
		MaxPlayers: cfg.Limits.Players, ChannelPlayers: cfg.Limits.PlayersPerChannel, MaxChatGroups: cfg.Limits.ChatGroups,
		MaxGames: cfg.Limits.Games, FailedLogons: cfg.Limits.FailedLogons, NewAccounts: cfg.Limits.NewAccounts,
		HashWorkers: cfg.Limits.PasswordChecks}, store, bans, s.log)
	s.closers = append(s.closers, lb.Close)
	r := s.addRole("lobby", conn, lb, peers)
	lb.Attach(r.ep)
	r.setup, r.poll = lb.SetTime, lb.Poll
	r.count = func(m map[string]any) {
		c := lb.Counts()
		m["players"], m["chat_groups"], m["games"] = c.Players, c.ChatGroups, c.Games
		m["logons"], m["logons_refused"], m["accounts_made"] = c.Logons, c.Refused, c.Registered
		m["chat_lines"], m["games_made"], m["game_reports"] = c.ChatLines, c.GamesMade, c.GamesReport
		m["accounts"] = store.Count()
	}
	r.shutdown = func(announce bool) {
		if announce {
			lb.Announce("The server stops in a moment.")
		} else {
			lb.Shutdown()
		}
	}
	if cfg.Index == "" {
		return nil
	}
	indexConn, indexAddr, err := listen(cfg.Index, s.identity, peers, cfg.Limits.ConnectionsPerIP)
	if err != nil {
		return fmt.Errorf("index: %w", err)
	}
	s.IndexAddr = indexAddr
	s.closers = append(s.closers, indexConn.stop)
	host := cfg.PublicAddress // (a host name stays one: the game looks it up)
	if host == "" {
		host = ip.String()
	}
	ix := &lobby.Index{Servers: []messages.ServerEntry{{Address: fmt.Sprintf("%s:%d", host, addr.Port()), Name: accounts.ToGame(cfg.Name)}}}
	r = s.addRole("index", indexConn, ix, peers)
	r.count = func(m map[string]any) { m["server_lists"] = ix.Asked }
	return nil
}

func (s *Service) addRole(name string, conn *streams, h protocol.Handler, peers int) *role {
	r := &role{name: name, net: conn, do: make(chan func(), 4), stop: make(chan struct{}),
		setup: func(time.Time) {}, poll: func(time.Time) {}, shutdown: func(bool) {}}
	r.ep = protocol.NewEndpoint(h, conn.transmit, func(ev protocol.Event) {
		// (Only the kind: the texts can hold what a player sent.)
		if ev.Kind == protocol.EvError {
			s.log.Debug("block not understood", "role", name)
		}
	})
	l := protocol.DefaultLimits()
	l.MaxPeers, l.MaxPeersPerIP = peers, s.cfg.Limits.ConnectionsPerIP
	l.PacketsPerSecond = float64(s.cfg.Limits.PacketsPerSecond)
	l.PacketBurst = 4 * l.PacketsPerSecond
	r.ep.Limits = &l
	s.roles = append(s.roles, r)
	return r
}

// serve drives one role until it is stopped and its connections are closed.
func (s *Service) serve(r *role) {
	tick := time.NewTicker(tickInterval)
	defer tick.Stop()
	var ticked time.Time
	stop := r.stop
	var end time.Time
	for {
		if !end.IsZero() && (r.ep.Peers() == 0 || time.Now().After(end)) {
			return
		}
		var now time.Time
		select {
		case f := <-r.do:
			f()
			continue
		case <-stop:
			stop = nil
			end = time.Now().Add(3 * time.Second)
			continue
		case p := <-r.net.in:
			now = time.Now()
			r.setup(now)
			r.net.arrived(p, r.ep, now)
			r.ep.FlushPending(now)
		case <-tick.C:
			now = time.Now()
			r.setup(now)
		}
		if now.Sub(ticked) < tickInterval {
			continue
		}
		ticked = now
		r.poll(now)
		r.ep.Tick(now)
		if now.Sub(r.last) >= time.Second {
			r.last = now
			r.ep.Maintain(now)
			r.net.tidy(r.ep, now)
			s.publish(r, now)
		}
	}
}

func (s *Service) publish(r *role, now time.Time) {
	st := r.ep.Stats
	m := map[string]any{"connections": r.ep.Peers(), "blocks": st.Received, "malformed": st.Malformed,
		"dropped_rate": st.RateDrops, "dropped_size": st.SizeDrops, "refused_no_room": st.NoRoom + r.net.refused.Load(), "overloaded": st.Overloaded}
	if r.count != nil {
		r.count(m)
	}
	r.stats.Store(&m)
	r.alive.Store(now.Unix())
}

// --- Status ------------------------------------------------------------------

func (s *Service) startStatus() error {
	l, err := net.Listen("tcp4", s.cfg.Status)
	if err != nil {
		return fmt.Errorf("status: %w", err)
	}
	s.StatusAddr = l.Addr().(*net.TCPAddr).AddrPort()
	mux := http.NewServeMux()
	mux.HandleFunc("GET /health", func(w http.ResponseWriter, _ *http.Request) {
		for _, r := range s.roles {
			if t := r.alive.Load(); t != 0 && time.Now().Unix()-t > 10 {
				http.Error(w, r.name+" hangs", http.StatusServiceUnavailable)
				return
			}
		}
		fmt.Fprintln(w, "ok")
	})
	mux.HandleFunc("GET /stats", func(w http.ResponseWriter, _ *http.Request) {
		out := map[string]any{"uptime_seconds": int(time.Since(s.started).Seconds())}
		for _, r := range s.roles {
			if m := r.stats.Load(); m != nil {
				out[r.name] = *m
			}
		}
		if s.relay != nil {
			c := s.relay.Counts()
			out["relay"] = map[string]any{"connections": c.Connections, "computers": c.Computers, "sessions": c.Sessions,
				"pipes": c.Pipes, "refused": c.Refused, "bytes": c.Bytes, "opened": c.Opened}
		}
		w.Header().Set("Content-Type", "application/json")
		e := json.NewEncoder(w)
		e.SetIndent("", "  ")
		_ = e.Encode(out)
	})
	s.http = &http.Server{Handler: mux, ReadTimeout: 5 * time.Second, WriteTimeout: 5 * time.Second, MaxHeaderBytes: 8 << 10}
	s.closers = append(s.closers, func() { l.Close() })
	go func() { _ = s.http.Serve(l) }()
	return nil
}

// --- Stop --------------------------------------------------------------------

// Stop tells the players, waits a moment (until ctx ends), closes every
// connection and writes the accounts.
func (s *Service) Stop(ctx context.Context) {
	s.log.Info("stopping")
	all := func(announce bool) {
		for _, r := range s.roles {
			done := make(chan struct{})
			r.do <- func() { r.shutdown(announce); close(done) }
			<-done
		}
	}
	all(true)
	if s.cfg.StopSeconds > 0 {
		select {
		case <-ctx.Done():
		case <-time.After(time.Duration(s.cfg.StopSeconds) * time.Second):
		}
	}
	all(false)
	for _, r := range s.roles {
		close(r.stop)
	}
	s.wg.Wait()
	for _, f := range s.closers {
		f()
	}
	if s.http != nil {
		_ = s.http.Close()
	}
	close(s.stopRun)
	s.saver.Wait()
	s.log.Info("stopped")
}
