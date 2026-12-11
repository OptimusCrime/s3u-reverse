// Package server runs the roles on their UDP sockets: one goroutine per
// role reads datagrams (with a short deadline so the timers run) and drives
// that role's protocol endpoint. Nothing here exits on bad input or socket
// errors; everything is logged.
package server

import (
	"errors"
	"fmt"
	"math/rand/v2"
	"net"
	"net/netip"
	"os"
	"path"
	"strings"
	"sync"
	"time"

	"s3re/lobbyserver/ftp"
	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
	"s3re/lobbyserver/roles"
	"s3re/lobbyserver/serverlog"
)

// TickInterval is how often the timers run when no datagram arrives.
const TickInterval = 50 * time.Millisecond

// VanishDelay is how long "/s3re vanish" waits before it closes the lobby
// socket (its answer and the acknowledgements go out first).
const VanishDelay = 2 * time.Second

// Config is the server's configuration.
type Config struct {
	IndexAddr string // e.g. "127.0.0.1:3344"
	LobbyAddr string // e.g. "127.0.0.1:3345"
	// Advertise is the lobby address put into the server list (message 6);
	// empty: the lobby socket's address (an unspecified IP becomes 127.0.0.1).
	Advertise  string
	ServerName string // the lobby server's name in the list
	// Seed, when non-zero, makes our open nonces reproducible.
	Seed uint64
	// Features turns on what drives the client's other lobby features
	// (README.md "Features"): the index's PatchInfo answer, the clan logon,
	// and the peer role (a bot member of every chat channel on PeerAddr).
	Features bool
	PeerAddr string // default 127.0.0.1:0 (any free port)
	// FTPAddr, when set, starts the FTP role (package ftp) on that TCP
	// address, serving FTPRoot. The client always connects to port 21.
	FTPAddr string
	FTPRoot string
	// Banners are files below FTPRoot (slash paths) offered as the lobby
	// banner, one per GetImageList, in turn (roles/banner.go).
	Banners []string
	// Patches are files below FTPRoot (slash paths, one folder) offered by
	// the index server's PatchInfo (roles/roles.go).
	Patches []string
	// LogonPlan makes the first logon attempts fail in planned ways
	// (roles/logon_plan.go; comma-separated steps).
	LogonPlan string
	Log       *serverlog.Logger
}

// Server is a running server.
type Server struct {
	IndexAddr netip.AddrPort
	LobbyAddr netip.AddrPort
	Lobby     *roles.Lobby
	Index     *roles.Index

	FTP   *ftp.Server
	conns []*net.UDPConn
	stop  chan struct{}
	wg    sync.WaitGroup
}

func listen(addr string) (*net.UDPConn, netip.AddrPort, error) {
	ua, err := net.ResolveUDPAddr("udp4", addr)
	if err != nil {
		return nil, netip.AddrPort{}, err
	}
	c, err := net.ListenUDP("udp4", ua)
	if err != nil {
		return nil, netip.AddrPort{}, err
	}
	local := c.LocalAddr().(*net.UDPAddr).AddrPort()
	return c, netip.AddrPortFrom(local.Addr().Unmap(), local.Port()), nil
}

// Start opens both sockets and starts serving.
func Start(cfg Config) (*Server, error) {
	if cfg.Log == nil {
		cfg.Log = serverlog.New(false, os.Stdout)
	}
	if cfg.ServerName == "" {
		cfg.ServerName = "s3re"
	}
	plan, err := roles.ParseLogonPlan(cfg.LogonPlan)
	if err != nil {
		return nil, err
	}
	s := &Server{stop: make(chan struct{})}
	indexConn, indexAddr, err := listen(cfg.IndexAddr)
	if err != nil {
		return nil, fmt.Errorf("index socket %s: %w", cfg.IndexAddr, err)
	}
	lobbyConn, lobbyAddr, err := listen(cfg.LobbyAddr)
	if err != nil {
		indexConn.Close()
		return nil, fmt.Errorf("lobby socket %s: %w", cfg.LobbyAddr, err)
	}
	s.IndexAddr, s.LobbyAddr = indexAddr, lobbyAddr
	s.conns = []*net.UDPConn{indexConn, lobbyConn}

	advertise := cfg.Advertise
	if advertise == "" {
		ip := lobbyAddr.Addr()
		if ip.IsUnspecified() {
			ip = netip.AddrFrom4([4]byte{127, 0, 0, 1})
		}
		advertise = netip.AddrPortFrom(ip, lobbyAddr.Port()).String()
	}

	var nonce func() uint32
	if cfg.Seed != 0 {
		var mu sync.Mutex
		rng := rand.New(rand.NewPCG(cfg.Seed, cfg.Seed^0x5333))
		nonce = func() uint32 {
			mu.Lock()
			defer mu.Unlock()
			return rng.Uint32N(255) + 1
		}
	}

	s.Index = &roles.Index{Servers: []messages.ServerEntry{{Address: advertise, Name: cfg.ServerName}}}
	serverAddr, err := netip.ParseAddrPort(advertise)
	if err != nil {
		// A host name: no chat member (the clients' chat then never reaches us).
		serverAddr = netip.AddrPort{}
		cfg.Log.Notef("lobby", "advertised address %s is not ip:port; no server member in the chat channels", advertise)
	}
	s.Index.Plan = plan
	s.Lobby = &roles.Lobby{ServerName: cfg.ServerName, ServerAddr: serverAddr, Plan: plan}
	// "/s3re vanish": the lobby socket closed a moment after the answer
	// went out (its role's goroutine ends with it).
	var vanish sync.Once
	s.Lobby.Vanish = func() {
		vanish.Do(func() {
			go func() {
				time.Sleep(VanishDelay)
				cfg.Log.Notef("lobby", "vanish: the lobby socket is closed")
				lobbyConn.Close()
			}()
		})
	}
	s.Index.Note = noter(cfg.Log, "index")
	s.Lobby.Note = noter(cfg.Log, "lobby")
	var bot *roles.Bot
	var botConn *net.UDPConn
	if cfg.Features {
		peerAddr := cfg.PeerAddr
		if peerAddr == "" {
			peerAddr = "127.0.0.1:0"
		}
		c, addr, err := listen(peerAddr)
		if err != nil {
			indexConn.Close()
			lobbyConn.Close()
			return nil, fmt.Errorf("peer socket %s: %w", peerAddr, err)
		}
		botConn = c
		s.conns = append(s.conns, c)
		bot = roles.NewBot("Bot")
		bot.Note = noter(cfg.Log, "peer")
		s.Index.PatchInfo = true
		s.Lobby.ClanLogon = true
		s.Lobby.MessageBoard = true
		s.Lobby.Bot = bot
		s.Lobby.BotAddr = addr
		cfg.Log.Notef("peer", "listening on udp %s (the bot member)", addr)
	}

	if err := s.startFTP(cfg); err != nil {
		for _, c := range s.conns {
			c.Close()
		}
		return nil, err
	}

	cfg.Log.Notef("index", "listening on udp %s; lobby server list: %s %s", indexAddr, advertise, messages.Text(cfg.ServerName))
	cfg.Log.Notef("lobby", "listening on udp %s", lobbyAddr)
	s.serve("index", indexConn, s.Index, cfg.Log, nonce, nil)
	s.serve("lobby", lobbyConn, s.Lobby, cfg.Log, nonce, nil)
	if bot != nil {
		s.serve("peer", botConn, bot, cfg.Log, nonce, bot.Poll)
	}
	return s, nil
}

func noter(log *serverlog.Logger, role string) roles.Notef {
	return func(p *protocol.Peer, format string, args ...any) {
		ev := protocol.Event{Kind: protocol.EvNote, Text: fmt.Sprintf(format, args...)}
		if p != nil {
			ev.Peer, ev.Contact = p.Addr, p.Contact()
		}
		log.Event(role, ev)
	}
}

// serve runs one role; poll (may be nil) runs in the role's goroutine
// before each round of timers (the peer role's requests from the lobby).
func (s *Server) serve(role string, conn *net.UDPConn, h protocol.Handler, log *serverlog.Logger, nonce func() uint32,
	poll func(*protocol.Endpoint, time.Time)) {
	ep := protocol.NewEndpoint(h,
		func(to netip.AddrPort, data []byte) {
			if _, err := conn.WriteToUDPAddrPort(data, to); err != nil {
				log.Errorf(role, "send to %s: %v", to, err)
			}
		},
		func(ev protocol.Event) { log.Event(role, ev) })
	if nonce != nil {
		ep.Nonce = nonce
	}
	s.wg.Add(1)
	go func() {
		defer s.wg.Done()
		buf := make([]byte, 65536)
		for {
			select {
			case <-s.stop:
				return
			default:
			}
			_ = conn.SetReadDeadline(time.Now().Add(TickInterval))
			n, from, err := conn.ReadFromUDPAddrPort(buf)
			now := time.Now()
			if err == nil {
				from = netip.AddrPortFrom(from.Addr().Unmap(), from.Port())
				data := append([]byte(nil), buf[:n]...)
				ep.Receive(from, data, now)
				ep.Flush(now)
			} else {
				var ne net.Error
				if errors.As(err, &ne) && ne.Timeout() {
					// The normal case: no datagram within the tick.
				} else if errors.Is(err, net.ErrClosed) {
					return
				} else {
					// E.g. WSAECONNRESET after an ICMP port unreachable: log, go on.
					log.Errorf(role, "receive: %v", err)
					time.Sleep(TickInterval)
				}
			}
			if poll != nil {
				poll(ep, time.Now())
			}
			ep.Tick(time.Now())
		}
	}()
}

// startFTP starts the FTP role and hands the banner and patch URLs to the
// lobby and index roles.
func (s *Server) startFTP(cfg Config) error {
	if cfg.FTPAddr == "" {
		if len(cfg.Banners) > 0 || len(cfg.Patches) > 0 {
			return fmt.Errorf("-banner and -patch need -ftp")
		}
		return nil
	}
	f, err := ftp.Start(cfg.FTPAddr, cfg.FTPRoot, func(format string, args ...any) { cfg.Log.Notef("ftp", format, args...) })
	if err != nil {
		return fmt.Errorf("ftp %s: %w", cfg.FTPAddr, err)
	}
	s.FTP = f
	host, port, _ := net.SplitHostPort(cfg.FTPAddr)
	if port != "21" {
		cfg.Log.Notef("ftp", "listening on tcp port %s, but the game always connects to port 21", port)
	}
	if host == "" || host == "0.0.0.0" {
		host = "127.0.0.1"
	}
	base := "ftp://" + host
	for _, b := range cfg.Banners {
		s.Lobby.Banners = append(s.Lobby.Banners, base+"/"+strings.TrimPrefix(b, "/"))
	}
	if len(cfg.Patches) > 0 {
		dir := path.Dir("/" + strings.TrimPrefix(cfg.Patches[0], "/"))
		s.Index.PatchURL = base + strings.TrimSuffix(dir, "/") + "/"
		for i, p := range cfg.Patches {
			p = "/" + strings.TrimPrefix(p, "/")
			if path.Dir(p) != dir {
				f.Close()
				return fmt.Errorf("-patch files must be in one folder (%s, %s)", cfg.Patches[0], p)
			}
			s.Index.Patches = append(s.Index.Patches, messages.PatchFile{File: path.Base(p), Version: uint32(i + 1)})
		}
	}
	cfg.Log.Notef("ftp", "listening; %d banner(s), %d patch file(s)", len(cfg.Banners), len(cfg.Patches))
	return nil
}

// Close stops the server.
func (s *Server) Close() {
	if s.FTP != nil {
		s.FTP.Close()
	}
	close(s.stop)
	for _, c := range s.conns {
		c.Close()
	}
	s.wg.Wait()
}
