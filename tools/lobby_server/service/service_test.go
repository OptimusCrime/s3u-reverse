package service

import (
	"bytes"
	"context"
	"encoding/binary"
	"encoding/json"
	"io"
	"log/slog"
	"net/http"
	"net/netip"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"testing"
	"time"

	"s3re/lobbyserver/loadtest"
	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
	"s3re/lobbyserver/testclient"
)

// These stand for what must never be stored or logged.
const (
	testSerial   = "SECRET-SERIAL-FIELD"
	testPassword = "secret-pass-word"
)

type logBuffer struct {
	mu sync.Mutex
	b  bytes.Buffer
}

func (l *logBuffer) Write(p []byte) (int, error) {
	l.mu.Lock()
	defer l.mu.Unlock()
	return l.b.Write(p)
}

func (l *logBuffer) String() string {
	l.mu.Lock()
	defer l.mu.Unlock()
	return l.b.String()
}

type running struct {
	*Service
	t       *testing.T
	dir     string
	log     *logBuffer
	stopper func()
	cfg     Config
}

func start(t *testing.T, change func(*Config)) *running {
	t.Helper()
	r := &running{t: t, dir: t.TempDir(), log: &logBuffer{}}
	r.cfg = DefaultConfig()
	r.cfg.dir = r.dir
	r.cfg.Index, r.cfg.Lobby, r.cfg.Relay, r.cfg.Status = "127.0.0.1:0", "127.0.0.1:0", "127.0.0.1:0", "127.0.0.1:0"
	r.cfg.StopSeconds = 0
	r.cfg.iterations = 1000
	r.cfg.Limits.NewAccounts = 1000
	r.cfg.Limits.ConnectionsPerIP = 1000
	r.cfg.Limits.PacketsPerSecond = 100000
	if change != nil {
		change(&r.cfg)
	}
	r.begin()
	return r
}

func (r *running) begin() {
	r.t.Helper()
	if err := r.cfg.check(); err != nil {
		r.t.Fatal(err)
	}
	s, err := Start(r.cfg, slog.New(slog.NewTextHandler(r.log, &slog.HandlerOptions{Level: slog.LevelDebug})))
	if err != nil {
		r.t.Fatal(err)
	}
	r.Service = s
	var once sync.Once
	stop := func() { once.Do(func() { s.Stop(context.Background()) }) }
	r.t.Cleanup(stop)
	r.Service = s
	r.stopper = stop
}

// logon is a player with this name and password.
func (r *running) logon(name, password, serial string, register bool) (*testclient.Player, error) {
	return testclient.NewSecure(r.Fingerprint).NewPlayer(r.IndexAddr, name, password, serial, register)
}

func (r *running) player(name string, register bool) *testclient.Player {
	r.t.Helper()
	p, err := r.logon(name, testPassword, testSerial, register)
	if err != nil {
		r.t.Fatalf("%s: %v", name, err)
	}
	r.t.Cleanup(func() { p.Close() })
	return p
}

func must(t *testing.T, err error) {
	t.Helper()
	if err != nil {
		t.Fatal(err)
	}
}

func wait(t *testing.T, p *testclient.Player, what string, fits func(protocol.Message) bool) protocol.Message {
	t.Helper()
	m, err := p.Wait(what, fits)
	must(t, err)
	return m
}

func is(id uint8, dwords ...uint32) func(protocol.Message) bool {
	return func(m protocol.Message) bool {
		if m.ID != id {
			return false
		}
		for i, d := range dwords {
			if testclient.Dword(m, i) != d {
				return false
			}
		}
		return true
	}
}

func holds(id uint8, text string) func(protocol.Message) bool {
	return func(m protocol.Message) bool { return m.ID == id && bytes.Contains(m.Payload, []byte(text)) }
}

const channel = 1000

func TestLogonAndAccounts(t *testing.T) {
	r := start(t, nil)
	a := r.player("Anna", true)
	b := r.player("Bert", true)
	if a.ID == b.ID || a.ID == 0 {
		t.Fatalf("ids %d %d", a.ID, b.ID)
	}
	for _, c := range []struct {
		name, password string
		register       bool
	}{{"Anna", "wrong-password", false}, {"Nobody", testPassword, false}, {"anna", "wrong-password", true}, {"X\x01", testPassword, true}, {"Short", "abc", true}} {
		if _, err := r.logon(c.name, c.password, testSerial, c.register); err == nil {
			t.Errorf("%q was let in", c.name)
		}
	}
	// Again: the older connection is closed, the id stays.
	again := r.player("anna", false)
	if again.ID != a.ID {
		t.Errorf("id %d, was %d", again.ID, a.ID)
	}
	must(t, a.Lobby.WaitClosed())

	// The accounts survive a restart.
	r.stopper()
	r.begin()
	if p := r.player("Bert", false); p.ID != b.ID {
		t.Errorf("id %d after the restart, was %d", p.ID, b.ID)
	}
	// Banned while logged on: removed within the list's interval.
	r.stopper()
	must(t, os.WriteFile(filepath.Join(r.dir, r.cfg.Bans), []byte("name Bert\n"), 0o600))
	r.begin()
	if _, err := r.logon("Bert", testPassword, testSerial, false); err == nil {
		t.Error("a banned player was let in")
	}
	r.stopper()
	r.checkSecrets("Anna", "Bert", "Nobody")
}

// checkSecrets: no file and no log line holds a serial number or password,
// and the log holds no names either.
func (r *running) checkSecrets(names ...string) {
	r.t.Helper()
	log := r.log.String()
	for _, w := range append(names, testSerial, testPassword, "wrong-password") {
		if strings.Contains(strings.ToLower(log), strings.ToLower(w)) {
			r.t.Errorf("the log holds %q", w)
		}
	}
	files, _ := filepath.Glob(filepath.Join(r.dir, "*"))
	if len(files) == 0 {
		r.t.Error("no files")
	}
	for _, f := range files {
		data, err := os.ReadFile(f)
		must(r.t, err)
		for _, w := range []string{testSerial, testPassword, "wrong-password"} {
			if bytes.Contains(data, []byte(w)) {
				r.t.Errorf("%s holds %q", filepath.Base(f), w)
			}
		}
	}
}

func TestRegistrationModes(t *testing.T) {
	r := start(t, func(c *Config) { c.Registration = "closed" })
	if _, err := r.logon("Anna", testPassword, "", true); err == nil {
		t.Error("registered although closed")
	}
	r = start(t, func(c *Config) { c.Registration = "first-logon"; c.Limits.NewAccounts = 1 })
	r.player("Anna", false)
	if _, err := r.logon("Bert", testPassword, "", false); err == nil {
		t.Error("more accounts than the limit")
	}
	r = start(t, func(c *Config) { c.Limits.FailedLogons = 3 })
	r.player("Anna", true)
	for range 3 {
		_, _ = r.logon("Anna", "wrong-password", "", false)
	}
	if _, err := r.logon("Anna", testPassword, "", false); err == nil {
		t.Error("let in after too many failures")
	}
}

func TestChat(t *testing.T) {
	r := start(t, func(c *Config) { c.Admins = []string{"Anna"} })
	a, b, c := r.player("Anna", true), r.player("Bert", true), r.player("Carl", true)
	for i, p := range []*testclient.Player{a, b, c} {
		must(t, p.Join(2, ""))
		wait(t, p, "the zone", is(messages.IDAddGroupToGroup, 2, 100))
		must(t, p.Join(100, ""))
		wait(t, p, "the channel", is(messages.IDAddGroupToGroup, 100, channel))
		wait(t, p, "the channel's places", is(messages.IDGroupSettings, channel, uint32(i)))
		must(t, p.Join(channel, ""))
	}
	for _, p := range []*testclient.Player{a, b, c} {
		seen := map[uint32]bool{}
		for range 3 {
			m := wait(t, p, "the members", is(messages.IDAddPlayerToGroup, channel))
			seen[testclient.Dword(m, 1)] = true
			// Everybody is at the server's address, nobody at their own.
			addr := messages.ReadSockAddr(messages.NewReader(m.Payload[8:]))
			if addr.Addr != r.LobbyAddr {
				t.Errorf("a member at %v", addr.Addr)
			}
		}
		if len(seen) != 3 {
			t.Errorf("%s sees %v", p.Name, seen)
		}
	}
	must(t, a.Say(channel, "hello all", 2))
	for _, p := range []*testclient.Player{b, c} {
		wait(t, p, "the line", holds(messages.IDChatMessage2, "hello all"))
	}
	must(t, b.Lobby.Send(command(b, "/tell carl: only you")))
	wait(t, c, "the private line", holds(messages.IDChatCommandResponse, "only you"))
	// Somebody else's id, a group not joined: nothing arrives.
	must(t, b.Lobby.Send(messages.ChatMessage2{Group: channel, Player: a.ID, Text: "forged"}.Pack()))
	must(t, b.Lobby.Send(messages.ChatMessage2{Group: channel + 1, Player: b.ID, Text: "elsewhere"}.Pack()))
	must(t, a.Say(channel, "last\x01 line", 1))
	wait(t, c, "the last line", holds(messages.IDChatMessage2, "last line"))
	hello := 0
	for _, m := range append(a.Seen, c.Seen...) {
		if holds(messages.IDChatMessage2, "forged")(m) || holds(messages.IDChatMessage2, "elsewhere")(m) {
			t.Error("a forged line arrived")
		}
		if holds(messages.IDChatMessage2, "hello all")(m) {
			hello++
		}
		if holds(messages.IDChatCommandResponse, "only you")(m) && testclient.Dword(m, 0) != channel {
			t.Error("told in another group")
		}
	}
	if hello != 1 {
		t.Errorf("the line arrived %d times", hello)
	}
	// Another password, used at the next logon.
	must(t, c.Lobby.Send(command(c, "/password "+testPassword+" another-one")))
	wait(t, c, "the answer", holds(messages.IDChatCommandResponse, "is changed"))
	// Only an admin's /kick does something.
	must(t, b.Lobby.Send(command(b, "/kick anna")))
	wait(t, b, "help", holds(messages.IDChatCommandResponse, "/who"))
	must(t, a.Lobby.Send(command(a, "/kick carl")))
	wait(t, a, "carl gone", is(messages.IDRemovePlayerFromGroup, channel, c.ID))
	if _, err := r.logon("Carl", "another-one", "", false); err != nil {
		t.Error(err)
	}
	// The message of the day.
	must(t, a.Join(1, ""))
	wait(t, a, "the text ids", is(messages.IDIDList, 1))
	var w messages.Writer
	must(t, a.Lobby.Send(protocol.Message{ID: messages.IDGetTextMessage, Payload: w.Dword(0x92).Bytes()}))
	wait(t, a, "the text", holds(messages.IDTextMessage, "Welcome"))
	// Leaving is answered to the leaver and told to the others.
	must(t, b.Lobby.Send(messages.RemovePlayerFromGroup{Group: channel, Player: b.ID}.Pack()))
	wait(t, b, "its leaving", is(messages.IDRemovePlayerFromGroup, channel, b.ID))
	wait(t, a, "bert's leaving", is(messages.IDRemovePlayerFromGroup, channel, b.ID))
	r.stopper()
	for _, w := range []string{"hello", "only you", "another-one", "forged"} {
		if strings.Contains(r.log.String(), w) {
			t.Errorf("the log holds %q", w)
		}
	}
}

func command(p *testclient.Player, text string) protocol.Message {
	var w messages.Writer
	return protocol.Message{ID: messages.IDChatCommand, Payload: w.Dword(channel).Dword(p.ID).String(text).Bytes()}
}

// description makes a game description like the client's.
func description(name string) []byte {
	d := make([]byte, 16, 64)
	d = append(append(d, name...), 0)
	binary.LittleEndian.PutUint16(d[2:], uint16(len(d)))
	return d
}

func TestGames(t *testing.T) {
	r := start(t, nil)
	a, b, c := r.player("Anna", true), r.player("Bert", true), r.player("Carl", true)
	must(t, a.Join(channel, ""))
	must(t, b.Join(channel, ""))
	must(t, c.Join(31, ""))
	game := messages.AddGroupToGroup2{Parent: channel, Group: 0xffffffff, Flags: 0x840401 | 0x4000080, D: 4, Text1: "My game",
		Entry: messages.GroupEntry{Addr: messages.SockAddr{Family: 2, Addr: netip.MustParseAddrPort("9.9.9.9:77")}, GUID: [16]byte{1, 2, 3}},
		Data:  description("A map")}
	bad := game
	bad.Data = []byte{1, 2, 3}
	must(t, a.Lobby.Send(bad.Pack()))
	wait(t, a, "the refusal", is(messages.IDResult, 10))
	must(t, a.Lobby.Send(game.Pack()))
	id := testclient.Dword(wait(t, a, "the game's id", is(messages.IDResult, 12)), 1)
	seen, err := messages.UnpackAddGroupToGroup2(wait(t, b, "the game", is(messages.IDAddGroupToGroup2, channel, id)).Payload)
	must(t, err)
	if seen.Entry.Addr.Addr != netip.MustParseAddrPort("127.0.0.1:77") || seen.Entry.GUID != game.Entry.GUID ||
		seen.Flags != 0x840401 || !bytes.Equal(seen.Data, game.Data) {
		t.Errorf("the game as seen: %+v", seen)
	}
	// Listed under an option too; only its host may.
	link := messages.AddGroupToGroup{Parent: 31, Group: id}
	must(t, b.Lobby.Send(link.Pack()))
	must(t, a.Lobby.Send(link.Pack()))
	wait(t, c, "the game in the option group", is(messages.IDAddGroupToGroup2, 31, id))
	must(t, a.Lobby.Send(messages.UpdateGroup{Group: id, B: 0x50, D: 6, Info: messages.GroupInfo{Addr: game.Entry.Addr}, Data: description("Another map")}.Pack()))
	wait(t, c, "the update", holds(messages.IDUpdateGroup, "Another map"))
	wait(t, b, "the update", holds(messages.IDUpdateGroup, "Another map"))
	wait(t, b, "the places", is(messages.IDGroupSettings, id, 1, 6, 0))
	must(t, b.Join(id, ""))
	wait(t, a, "the places", is(messages.IDGroupSettings, id, 2, 6, 0))
	// The start: out of the lists; the game goes on until all have left.
	must(t, a.Lobby.Send(messages.RemoveGroupFromGroup{Parent: channel, Group: id}.Pack()))
	wait(t, b, "the start", is(messages.IDRemoveGroupFromGroup, channel, id))
	must(t, a.Lobby.Send(messages.RemovePlayerFromGroup{Group: id, Player: a.ID}.Pack()))
	wait(t, c, "out of the option group", is(messages.IDRemoveGroupFromGroup, 31, id))
	must(t, b.Lobby.Send(messages.RemovePlayerFromGroup{Group: id, Player: b.ID}.Pack()))
	wait(t, b, "its leaving", is(messages.IDRemovePlayerFromGroup, id, b.ID))
	if err := c.Join(id, ""); err != testclient.ErrRefused {
		t.Errorf("joined a game that is over: %v", err)
	}
	// A host whose connection ends takes its game along.
	must(t, a.Lobby.Send(game.Pack()))
	id = testclient.Dword(wait(t, a, "the game's id", is(messages.IDResult, 12)), 1)
	wait(t, b, "the game", is(messages.IDAddGroupToGroup2, channel, id))
	must(t, a.Lobby.Send(protocol.Message{ID: protocol.IDClose}))
	must(t, a.Lobby.WaitClosed())
	wait(t, b, "the game gone", is(messages.IDRemoveGroupFromGroup, channel, id))
}

func TestChatGroupsAndPasswords(t *testing.T) {
	r := start(t, nil)
	a, b := r.player("Anna", true), r.player("Bert", true)
	must(t, b.Join(100, ""))
	must(t, a.Lobby.Send(messages.AddGroupToGroup2{Group: 0xffffffff, Flags: 0x301073, Text1: "Ours", Text3: "open sesame"}.Pack()))
	id := testclient.Dword(wait(t, a, "the group's id", is(messages.IDResult, 12)), 1)
	m := wait(t, b, "the group", is(messages.IDAddGroupToGroup, 100, id))
	if bytes.Contains(m.Payload, []byte("sesame")) {
		t.Error("the group's password is given away")
	}
	if err := b.Join(id, "wrong"); err != testclient.ErrRefused {
		t.Errorf("joined with a wrong password: %v", err)
	}
	must(t, b.Join(id, "open sesame"))
	for _, p := range []*testclient.Player{a, b} {
		must(t, p.Lobby.Send(messages.RemovePlayerFromGroup{Group: id, Player: p.ID}.Pack()))
	}
	wait(t, b, "the group gone", is(messages.IDRemoveGroupFromGroup, 100, id))
}

func TestStatus(t *testing.T) {
	r := start(t, nil)
	r.player("Anna", true)
	time.Sleep(1200 * time.Millisecond)
	get := func(path string) string {
		resp, err := http.Get("http://" + r.StatusAddr.String() + path)
		must(t, err)
		defer resp.Body.Close()
		b, err := io.ReadAll(resp.Body)
		must(t, err)
		return string(b)
	}
	if h := get("/health"); h != "ok\n" {
		t.Errorf("health %q", h)
	}
	var stats struct {
		Lobby struct{ Players, Accounts int }
	}
	must(t, json.Unmarshal([]byte(get("/stats")), &stats))
	if stats.Lobby.Players != 1 || stats.Lobby.Accounts != 1 {
		t.Errorf("stats %+v", stats)
	}
}

func TestConfig(t *testing.T) {
	path := filepath.Join(t.TempDir(), "s3lobby.json")
	for text, ok := range map[string]bool{
		`{}`:                        true,
		string(Example()):           true,
		`{"lobbby": ""}`:            false,
		`{"lobby": "0.0.0.0:3345"}`: false,
		`{"lobby": "0.0.0.0:3345", "public_address": "192.0.2.1"}`: true,
		`{"status": "0.0.0.0:3350"}`:                               false,
		`{"zones": [{"name": "Z"}]}`:                               false,
		`{"limits": {"players": 0}}`:                               false,
		`{"index":"","lobby":""}`:                                  true,
		`{"registration": "anybody"}`:                              false,
	} {
		must(t, os.WriteFile(path, []byte(text), 0o600))
		if _, err := LoadConfig(path); (err == nil) != ok {
			t.Errorf("%s: %v", text, err)
		}
	}
}

// Many players at once (some hundred: cmd/loadtest, on a computer that is not
// busy otherwise), and fewer
// over a bad connection.
func TestLoad(t *testing.T) {
	for _, o := range []loadtest.Options{{Players: 60, Channels: 2, Lines: 3}, {Players: 30, Channels: 2, Lines: 3, Loss: 0.1}} {
		r := start(t, func(c *Config) { c.Limits.PlayersPerChannel = o.Players })
		o.Index, o.Server, o.Logf = r.IndexAddr, r.Fingerprint, t.Logf
		rep, err := loadtest.Run(o)
		if err != nil {
			t.Fatal(err)
		}
		t.Logf("%+v", rep)
		for _, ro := range r.roles {
			t.Logf("%s: %v", ro.name, *ro.stats.Load())
		}
		if rep.LinesMissing > 0 {
			t.Errorf("%d chat lines did not arrive", rep.LinesMissing)
		}
	}
}
