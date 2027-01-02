package relay

import (
	"bytes"
	"crypto/tls"
	"encoding/binary"
	"fmt"
	"io"
	"log/slog"
	"math/rand/v2"
	"net"
	"sync"
	"testing"
	"time"

	"s3re/lobbyserver/secure"
	"s3re/lobbyserver/testclient"
)

// identity is the relay's key in all tests.
var identity = sync.OnceValue(func() *secure.Identity {
	id, err := secure.NewIdentity()
	if err != nil {
		panic(err)
	}
	return id
})

func start(t *testing.T, change func(*Config)) *Relay {
	t.Helper()
	cfg := Config{MaxConnections: 1000, MaxPerIP: 1000, MaxSessions: 100, BytesPerSecond: 100 << 20, hello: time.Second}
	if change != nil {
		change(&cfg)
	}
	r, err := Start("127.0.0.1:0", identity(), cfg, slog.New(slog.DiscardHandler))
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(r.Close)
	return r
}

func must(t *testing.T, err error) {
	t.Helper()
	if err != nil {
		t.Fatal(err)
	}
}

func hello(key string, purpose byte, rest ...[]byte) []byte {
	b := binary.LittleEndian.AppendUint32(nil, magic)
	b = append(appendBlock(b, []byte(key)), purpose)
	return frame(frameHello, append(b, bytes.Join(rest, nil)...))
}

func dial(t *testing.T, r *Relay, first []byte) net.Conn {
	t.Helper()
	return dialAt(t, r.Addr().String(), first)
}

func dialAt(t *testing.T, address string, first []byte) net.Conn {
	t.Helper()
	c, err := secure.Dial(address, identity().Fingerprint, 10*time.Second)
	must(t, err)
	t.Cleanup(func() { c.Close() })
	_ = c.SetDeadline(time.Now().Add(10 * time.Second))
	_, err = c.Write(first)
	must(t, err)
	return c
}

func expect(t *testing.T, c net.Conn, kind byte) reader {
	t.Helper()
	for {
		k, body, err := readFrame(c, maxControlFrame)
		if err != nil {
			t.Fatalf("waiting for frame %d: %v", kind, err)
		}
		if k == framePing && kind != framePing {
			continue
		}
		if k != kind {
			t.Fatalf("frame %d, want %d", k, kind)
		}
		return reader{b: body}
	}
}

type computer struct {
	net.Conn
	address uint32
	secret  [16]byte
}

func join(t *testing.T, r *Relay) *computer {
	t.Helper()
	c := &computer{Conn: dial(t, r, hello("", purposeControl))}
	in := expect(t, c, frameWelcome)
	c.address, c.secret = in.u32(), in.id()
	return c
}

func u32(v uint32) []byte { return binary.LittleEndian.AppendUint32(nil, v) }

func publish(flags uint32, instance, application byte, password, description string) []byte {
	b := u32(flags)
	b = append(b, bytes.Repeat([]byte{instance}, 16)...)
	b = append(b, bytes.Repeat([]byte{application}, 16)...)
	return frame(framePublish, appendBlock(appendBlock(b, []byte(password)), []byte(description)))
}

func (c *computer) search(t *testing.T, application byte, password string, want int) map[string]bool {
	t.Helper()
	b := append(u32(7), bytes.Repeat([]byte{application}, 16)...)
	_, err := c.Write(frame(frameSearch, appendBlock(b, []byte(password))))
	must(t, err)
	found := map[string]bool{}
	for range want {
		in := expect(t, c, frameFound)
		in.u32()
		matches := in.u8() == 1
		in.u32()
		found[string(in.block())] = matches
	}
	return found
}

// pipe connects a to b.
func pipe(t *testing.T, r *Relay, a, b *computer) (net.Conn, net.Conn) {
	t.Helper()
	ca := dial(t, r, hello("", purposeConnect, a.secret[:], u32(b.address)))
	in := expect(t, b, frameIncoming)
	if from := in.u32(); from != a.address {
		t.Errorf("from %d, want %d", from, a.address)
	}
	ticket := in.id()
	cb := dial(t, r, hello("", purposeAccept, ticket[:]))
	expect(t, ca, frameConnected)
	expect(t, cb, frameConnected)
	return ca, cb
}

func settled(t *testing.T, what string, ok func() bool) {
	t.Helper()
	for range 200 {
		if ok() {
			return
		}
		time.Sleep(10 * time.Millisecond)
	}
	t.Fatalf("not reached: %s", what)
}

func TestSessions(t *testing.T) {
	r := start(t, nil)
	host, other, seeker := join(t, r), join(t, r), join(t, r)
	for _, b := range [][]byte{publish(0, 1, 9, "", "open"), publish(0, 1, 9, "", "changed")} {
		_, err := host.Write(b)
		must(t, err)
	}
	_, err := other.Write(publish(sessionPrivate, 2, 9, "word", "private"))
	must(t, err)
	settled(t, "two sessions", func() bool { return r.Counts().Sessions == 2 })
	time.Sleep(50 * time.Millisecond)
	if f := seeker.search(t, 9, "", 1); !f["changed"] {
		t.Errorf("found %v", f)
	}
	if f := seeker.search(t, 9, "word", 2); f["changed"] || !f["private"] {
		t.Errorf("found %v", f)
	}
	seeker.search(t, 8, "", 0)
	// Another computer can't take the entry over until the host is gone.
	_, err = seeker.Write(publish(0, 1, 9, "", "stolen"))
	must(t, err)
	if f := other.search(t, 9, "", 1); !f["changed"] {
		t.Errorf("found %v", f)
	}
	host.Close()
	settled(t, "the host's entry gone", func() bool { return r.Counts().Sessions == 1 })
	_, err = seeker.Write(publish(0, 1, 9, "", "taken over"))
	must(t, err)
	settled(t, "the new host's entry", func() bool { return r.Counts().Sessions == 2 })
	_, err = other.Write(frame(frameUnpublish, nil))
	must(t, err)
	settled(t, "one session", func() bool { return r.Counts().Sessions == 1 })
}

// Six computers, all connected to each other, everybody sending to everybody:
// each byte arrives, in order, from who sent it.
func TestPipes(t *testing.T) {
	r := start(t, nil)
	const computers, size = 6, 300_000
	var all []*computer
	for range computers {
		all = append(all, join(t, r))
	}
	content := func(from, to int) []byte {
		b := make([]byte, size)
		rng := rand.New(rand.NewPCG(uint64(from), uint64(to)))
		for i := range b {
			b[i] = byte(rng.Uint32())
		}
		return b
	}
	var wg sync.WaitGroup
	errs := make(chan error, 100)
	side := func(c net.Conn, me, other int) {
		wg.Go(func() {
			if _, err := c.Write(content(me, other)); err != nil {
				errs <- err
			}
			_ = c.(*tls.Conn).CloseWrite()
		})
		wg.Go(func() {
			got, err := io.ReadAll(c) // until the other side has ended
			if err != nil || !bytes.Equal(got, content(other, me)) {
				errs <- fmt.Errorf("%d to %d: %d bytes, %v", other, me, len(got), err)
			}
		})
	}
	for i := range all {
		for j := range i {
			a, b := pipe(t, r, all[i], all[j])
			side(a, i, j)
			side(b, j, i)
		}
	}
	wg.Wait()
	close(errs)
	for err := range errs {
		t.Error(err)
	}
	settled(t, "no pipe left", func() bool { return r.Counts().Pipes == 0 && r.Counts().Connections == computers })
	if n := r.Counts().Bytes; n != computers*(computers-1)*size {
		t.Errorf("%d bytes counted", n)
	}
}

func TestRefusals(t *testing.T) {
	r := start(t, func(c *Config) { c.hello = 300 * time.Millisecond })
	a, b := join(t, r), join(t, r)
	wrong := [16]byte{1}
	for name, first := range map[string][]byte{
		"a wrong secret": hello("", purposeConnect, wrong[:], u32(b.address)),
		"nobody there":   hello("", purposeConnect, a.secret[:], u32(b.address+1)),
		"itself":         hello("", purposeConnect, a.secret[:], u32(a.address)),
		"a wrong ticket": hello("", purposeAccept, wrong[:]),
		"nobody accepts": hello("", purposeConnect, a.secret[:], u32(b.address)),
	} {
		t.Log(name)
		expect(t, dial(t, r, first), frameRefused)
	}
	// Silence and garbage: the connection ends.
	for name, first := range map[string][]byte{"silence": nil, "garbage": []byte("GET / HTTP/1.1\r\n\r\n"), "a huge frame": {255, 255, 255, 255, 1}} {
		c := dial(t, r, first)
		if n, _ := io.Copy(io.Discard, c); n != 0 {
			t.Errorf("%s: %d bytes", name, n)
		}
	}
	settled(t, "only the two left", func() bool { return r.Counts().Connections == 2 })
}

func TestKeyAndLimits(t *testing.T) {
	r := start(t, func(c *Config) { c.Key = "key"; c.MaxPerIP = 2 })
	expect(t, dial(t, r, hello("other", purposeControl)), frameRefused)
	settled(t, "none", func() bool { return r.Counts().Connections == 0 })
	expect(t, dial(t, r, hello("key", purposeControl)), frameWelcome)
	expect(t, dial(t, r, hello("key", purposeControl)), frameWelcome)
	c, err := net.Dial("tcp4", r.Addr().String())
	must(t, err)
	defer c.Close()
	_ = c.SetDeadline(time.Now().Add(5 * time.Second))
	if _, err := c.Read(make([]byte, 1)); err == nil {
		t.Error("a third connection was taken")
	}
}

func TestIdleAndRate(t *testing.T) {
	r := start(t, func(c *Config) {
		c.idle = 700 * time.Millisecond
		c.pingEvery = 100 * time.Millisecond
		c.BytesPerSecond = 100_000
	})
	a, b := join(t, r), join(t, r)
	ca, cb := pipe(t, r, a, b)
	expect(t, a, framePing)
	// 200 kB at 100 kB/s, the first second's worth at once.
	begin := time.Now()
	go func() {
		_, _ = ca.Write(make([]byte, 200_000))
	}()
	_, err := io.ReadFull(cb, make([]byte, 200_000))
	must(t, err)
	if d := time.Since(begin); d < 700*time.Millisecond || d > 5*time.Second {
		t.Errorf("200 kB took %v", d)
	}
	// Then silence: pipe and control connections end.
	_, _ = io.Copy(io.Discard, cb)
	settled(t, "nothing left", func() bool { return r.Counts().Connections == 0 })
}

// A program from before the encryption gets no answer it could misunderstand: the connection ends.
func TestWithoutEncryption(t *testing.T) {
	r := start(t, nil)
	c, err := net.Dial("tcp4", r.Addr().String())
	must(t, err)
	defer c.Close()
	_ = c.SetDeadline(time.Now().Add(5 * time.Second))
	_, err = c.Write(hello("", purposeControl))
	must(t, err)
	if _, _, err := readFrame(c, maxControlFrame); err == nil {
		t.Error("the relay answered")
	}
	settled(t, "none", func() bool { return r.Counts().Connections == 0 })
}

// An end the sender didn't say is not passed on as one it did.
func TestCutOff(t *testing.T) {
	r := start(t, nil)
	a, b := join(t, r), join(t, r)
	for _, polite := range []bool{true, false} {
		ca, cb := pipe(t, r, a, b)
		_, err := ca.Write([]byte("last words"))
		must(t, err)
		_, err = io.ReadFull(cb, make([]byte, len("last words")))
		must(t, err)
		if polite {
			must(t, ca.(*tls.Conn).CloseWrite())
		} else {
			must(t, ca.(*tls.Conn).NetConn().Close())
		}
		if _, err := cb.Read(make([]byte, 1)); (err == io.EOF) != polite {
			t.Errorf("polite %v: %v", polite, err)
		}
	}
}

// What somebody on the way hears: nothing of the key, the session's password or the players' messages.
func TestWiretap(t *testing.T) {
	r := start(t, func(c *Config) { c.Key = "the-relays-key" })
	tap, err := testclient.NewWiretap(r.Addr())
	must(t, err)
	defer tap.Close()
	computer := func() (net.Conn, uint32, [16]byte) {
		c := dialAt(t, tap.Addr().String(), hello("the-relays-key", purposeControl))
		in := expect(t, c, frameWelcome)
		return c, in.u32(), in.id()
	}
	host, address, _ := computer()
	_, _, guestSecret := computer()
	_, err = host.Write(publish(0, 1, 9, "the-sessions-password", "the-sessions-name"))
	must(t, err)
	settled(t, "the session", func() bool { return r.Counts().Sessions == 1 })
	ca := dialAt(t, tap.Addr().String(), hello("the-relays-key", purposeConnect, guestSecret[:], u32(address)))
	in := expect(t, host, frameIncoming)
	in.u32()
	ticket := in.id()
	cb := dialAt(t, tap.Addr().String(), hello("the-relays-key", purposeAccept, ticket[:]))
	expect(t, ca, frameConnected)
	expect(t, cb, frameConnected)
	_, err = ca.Write([]byte("a-players-message"))
	must(t, err)
	got := make([]byte, len("a-players-message"))
	_, err = io.ReadFull(cb, got)
	must(t, err)
	if string(got) != "a-players-message" {
		t.Errorf("%q", got)
	}
	for _, secret := range []string{"the-relays-key", "the-sessions-password", "the-sessions-name", "a-players-message"} {
		if heard, n := tap.Heard(secret); heard || n < 1000 {
			t.Errorf("%q: heard %v, in %d bytes", secret, heard, n)
		}
	}
}

// FuzzControl: whatever a computer sends on its control connection, the
// relay goes on.
func FuzzControl(f *testing.F) {
	f.Add(framePublish, publish(0, 1, 9, "", "open")[5:])
	f.Add(frameSearch, append(u32(1), make([]byte, 20)...))
	f.Fuzz(func(t *testing.T, kind byte, body []byte) {
		r := &Relay{cfg: Config{MaxSessions: 2}, log: slog.New(slog.DiscardHandler), sessions: map[guid]*session{}}
		k := &control{out: make(chan []byte, controlQueue)}
		r.handle(k, kind, body)
		r.handle(k, frameSearch, append(u32(1), make([]byte, 20)...))
		r.unpublish(k)
		if len(r.sessions) != 0 {
			t.Fatal("a session is left")
		}
	})
}
