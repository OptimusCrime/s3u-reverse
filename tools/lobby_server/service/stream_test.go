package service

import (
	"crypto/tls"
	"encoding/binary"
	"io"
	"net"
	"strings"
	"testing"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
	"s3re/lobbyserver/secure"
	"s3re/lobbyserver/testclient"
)

func (r *running) players() int { return (*r.roles[0].stats.Load())["players"].(int) }

func settled(t *testing.T, what string, ok func() bool) {
	t.Helper()
	for range 500 {
		if ok() {
			return
		}
		time.Sleep(10 * time.Millisecond)
	}
	t.Fatalf("not reached: %s", what)
}

// What somebody on the way hears of a logon, a line and a change of password.
func TestWiretap(t *testing.T) {
	r := start(t, nil)
	tap, err := testclient.NewWiretap(r.LobbyAddr)
	must(t, err)
	defer tap.Close()
	c := testclient.NewSecure(r.Fingerprint)
	defer c.Close()
	lobby, err := c.Open(tap.Addr(), 18, messages.Logon{ProtocolVersion: messages.SecureLogonProtocolVersion, Name: "Anna",
		Password: testPassword, Flags: 1}.Pack())
	must(t, err)
	m, err := lobby.Expect(messages.IDResult)
	must(t, err)
	if code := testclient.Dword(m, 0); code != messages.ResultLogonOK {
		t.Fatalf("result %d", code)
	}
	_, err = lobby.Expect(messages.IDOwnPlayer)
	must(t, err)
	p := &testclient.Player{Client: c, Lobby: lobby, ID: 1, Name: "Anna"}
	must(t, p.Join(channel, ""))
	must(t, p.Say(channel, "a line of chat", 1))
	must(t, p.Lobby.Send(command(p, "/password "+testPassword+" another-one")))
	wait(t, p, "the answer", holds(messages.IDChatCommandResponse, "is changed"))
	for _, secret := range []string{testPassword, "another-one", "Anna", "a line of chat", "is changed"} {
		if heard, n := tap.Heard(secret); heard || n < 1000 {
			t.Errorf("%q: heard %v, in %d bytes", secret, heard, n)
		}
	}
	// The tap does hear what isn't encrypted.
	plain, err := net.Dial("tcp4", tap.Addr().String())
	must(t, err)
	defer plain.Close()
	_, err = plain.Write([]byte(testPassword))
	must(t, err)
	settled(t, "the control", func() bool { heard, _ := tap.Heard(testPassword); return heard })
}

func TestWhoIsRefused(t *testing.T) {
	r := start(t, func(c *Config) { c.Limits.ConnectionsPerIP = 3 })
	other, err := secure.NewIdentity()
	must(t, err)
	if _, err := testclient.NewSecure(other.Fingerprint).NewPlayer(r.IndexAddr, "Anna", testPassword, "", true); err == nil ||
		!strings.Contains(err.Error(), "another key") {
		t.Errorf("another fingerprint: %v", err)
	}
	// A logon of before the encryption.
	c := testclient.NewSecure(r.Fingerprint)
	defer c.Close()
	old, err := c.Open(r.LobbyAddr, 18, messages.Logon{ProtocolVersion: messages.LogonProtocolVersion, Name: "Anna",
		Password: testPassword, Flags: 1}.Pack())
	must(t, err)
	m, err := old.Expect(messages.IDResult)
	must(t, err)
	if testclient.Dword(m, 0) == messages.ResultLogonOK {
		t.Error("an old program was let in")
	}
	// Without encryption: no answer but the end.
	plain, err := net.Dial("tcp4", r.LobbyAddr.String())
	must(t, err)
	defer plain.Close()
	_ = plain.SetDeadline(time.Now().Add(5 * time.Second))
	_, err = plain.Write(protocol.EncodeBlock([]protocol.Message{protocol.DwordMessage(protocol.IDMessageID, 1),
		protocol.DwordMessage(protocol.IDOpen, 7)}))
	must(t, err)
	if b, _ := io.ReadAll(plain); len(b) > 10 { // (TLS's own word that it doesn't understand)
		t.Errorf("answered with %d bytes", len(b))
	}
	// More connections than one address may have.
	var all []net.Conn
	settled(t, "the plain one is gone", func() bool {
		c, err := secure.Dial(r.LobbyAddr.String(), r.Fingerprint, time.Second)
		if err == nil {
			all = append(all, c)
		}
		return len(all) == 2 // and c's
	})
	if c, err := secure.Dial(r.LobbyAddr.String(), r.Fingerprint, time.Second); err == nil {
		c.Close()
		t.Error("too many connections were taken")
	}
	for _, c := range all {
		c.Close()
	}
}

func dialRaw(t *testing.T, r *running) *tls.Conn {
	t.Helper()
	c, err := secure.Dial(r.LobbyAddr.String(), r.Fingerprint, 5*time.Second)
	must(t, err)
	t.Cleanup(func() { c.NetConn().Close() })
	_ = c.SetDeadline(time.Now().Add(10 * time.Second))
	return c
}

func TestConnectionsEnd(t *testing.T) {
	r := start(t, func(c *Config) { c.unused = 300 * time.Millisecond })
	// A player whose connection is cut off is gone at once, not after a minute.
	a := r.player("Anna", true)
	settled(t, "one player", func() bool { return r.players() == 1 })
	a.Close()
	settled(t, "none", func() bool { return r.players() == 0 })
	// One that is used for nothing is closed, and the server says so.
	if b, err := io.ReadAll(dialRaw(t, r)); err != nil || len(b) != 0 {
		t.Errorf("%d bytes, %v", len(b), err)
	}
	// An empty block ends it.
	c := dialRaw(t, r)
	_, err := c.Write([]byte{0, 0})
	must(t, err)
	_, _ = io.Copy(io.Discard, c)
	// Half a block, and then nothing more.
	c = dialRaw(t, r)
	_, err = c.Write([]byte{100, 0, 1, 2, 3})
	must(t, err)
	must(t, c.NetConn().Close())
	// The server stops although somebody is there who never said a word, and somebody in the middle of a block.
	silent, err := net.Dial("tcp4", r.LobbyAddr.String())
	must(t, err)
	defer silent.Close()
	c = dialRaw(t, r)
	_, err = c.Write([]byte{100, 0, 1})
	must(t, err)
	begin := time.Now()
	r.stopper()
	if d := time.Since(begin); d > 8*time.Second {
		t.Errorf("the stop took %v", d)
	}
}

// Blocks up to the largest the lobby takes, written byte by byte and many at once.
func TestBlocks(t *testing.T) {
	r := start(t, nil)
	c := dialRaw(t, r)
	framed := func(seq uint32, msgs ...protocol.Message) []byte {
		b := protocol.EncodeBlock(append([]protocol.Message{protocol.DwordMessage(protocol.IDMessageID, seq)}, msgs...))
		return append(binary.LittleEndian.AppendUint16(nil, uint16(len(b))), b...)
	}
	open := framed(1, protocol.DwordMessage(protocol.IDOpen, 7))
	for _, b := range open {
		_, err := c.Write([]byte{b})
		must(t, err)
	}
	filler := protocol.Message{ID: messages.IDChatCommand, Payload: make([]byte, 8000)}
	tooLarge := protocol.Message{ID: messages.IDChatCommand, Payload: make([]byte, 60000)}
	var all []byte
	for seq := uint32(2); seq <= 20; seq++ {
		all = append(all, framed(seq, filler)...)
	}
	all = append(all, framed(21, tooLarge)...) // (dropped; the connection goes on)
	_, err := c.Write(append(all, framed(21, filler)...))
	must(t, err)
	acknowledged := map[uint32]bool{}
	for len(acknowledged) < 21 {
		var length [2]byte
		_, err := io.ReadFull(c, length[:])
		must(t, err)
		block := make([]byte, binary.LittleEndian.Uint16(length[:]))
		_, err = io.ReadFull(c, block)
		must(t, err)
		msgs, err := protocol.ParseBlock(block)
		must(t, err)
		for _, m := range msgs {
			if m.ID == protocol.IDAcknowledge {
				ids, err := m.DwordList()
				must(t, err)
				for _, id := range ids {
					acknowledged[id] = true
				}
			}
		}
	}
}
