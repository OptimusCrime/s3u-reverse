package server

import (
	"bytes"
	"strings"
	"sync"
	"testing"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/serverlog"
	"s3re/lobbyserver/testclient"
)

type syncBuffer struct {
	mu sync.Mutex
	b  bytes.Buffer
}

func (s *syncBuffer) Write(p []byte) (int, error) {
	s.mu.Lock()
	defer s.mu.Unlock()
	return s.b.Write(p)
}

func (s *syncBuffer) String() string {
	s.mu.Lock()
	defer s.mu.Unlock()
	return s.b.String()
}

// run starts a server on ephemeral loopback ports, logs on n clients one
// after the other and returns the log.
func run(t *testing.T, diff bool, n int) string {
	t.Helper()
	var buf syncBuffer
	s, err := Start(Config{IndexAddr: "127.0.0.1:0", LobbyAddr: "127.0.0.1:0", Seed: 1,
		Log: serverlog.New(diff, &buf)})
	if err != nil {
		t.Fatal(err)
	}
	defer s.Close()
	for i := 1; i <= n; i++ {
		c, err := testclient.New()
		if err != nil {
			t.Fatal(err)
		}
		res, err := c.Logon(s.IndexAddr, messages.CheckFileVersion{Version: 271, Edition: 1, Language: 2},
			messages.Logon{ProtocolVersion: 14, Name: "Tester", Password: "secretpw", Flags: 5, Serial: "SERIALTEXT"})
		c.Close()
		if err != nil {
			t.Fatalf("client %d: %v\nlog:\n%s", i, err, buf.String())
		}
		if res.PlayerID != uint32(i) {
			t.Errorf("client %d got player id %d", i, res.PlayerID)
		}
		if len(res.Servers) != 1 || res.Servers[0].Address != s.LobbyAddr.String() || res.Servers[0].Name != "s3re" {
			t.Errorf("server list %+v", res.Servers)
		}
	}
	// Let the index side see the final acks and forget the connections.
	time.Sleep(200 * time.Millisecond)
	// The lobby port is ephemeral here (fixed in real runs).
	return strings.ReplaceAll(buf.String(), s.LobbyAddr.String(), "LOBBY")
}

func TestLoopbackLogon(t *testing.T) {
	log := run(t, false, 2)
	for _, want := range []string{
		"-> send blk=1 Result(9) code=9 value=0",
		"-> send blk=2 LobbyServerList(6) servers=",
		"-> send blk=3 CloseConnection(3)",
		"connection removed (clean)",
		`<- new blk=1 Logon(7) protocol=14 name="Tester" password=<masked> flags=0x5 serial=<masked>`,
		"-> send blk=1 Result(9) code=102 value=0",
		"-> send blk=1 OwnPlayer(14) player=1",
		"-> send blk=1 OwnPlayer(14) player=2",
	} {
		if !strings.Contains(log, want) {
			t.Errorf("log lacks %q", want)
		}
	}
	if strings.Contains(log, "secretpw") || strings.Contains(log, "SERIALTEXT") || strings.Contains(log, "!! error") {
		t.Errorf("log has a secret or an error:\n%s", log)
	}
	if testing.Verbose() {
		t.Logf("log:\n%s", log)
	}
}

// Two runs give the same diff-mode log (per role: the two roles run in
// their own goroutines, so their lines interleave by timing).
func TestDiffLogStable(t *testing.T) {
	a, b := run(t, true, 2), run(t, true, 2)
	for _, role := range []string{"index ", "lobby "} {
		if ra, rb := linesOf(a, role), linesOf(b, role); ra != rb {
			t.Errorf("%s lines differ:\n%s\n---\n%s", role, ra, rb)
		}
	}
	if strings.Contains(a, "nonce=") && !strings.Contains(a, "nonce=*") {
		t.Errorf("nonce not masked")
	}
}

func linesOf(log, prefix string) string {
	var out []string
	for _, l := range strings.Split(log, "\n") {
		if strings.HasPrefix(l, prefix) && !strings.Contains(l, "listening on") {
			out = append(out, l)
		}
	}
	return strings.Join(out, "\n")
}
