package messages

import (
	"bytes"
	"encoding/hex"
	"net/netip"
	"strings"
	"testing"

	"s3re/lobbyserver/protocol"
)

func mustHex(s string) []byte {
	b, err := hex.DecodeString(strings.ReplaceAll(s, " ", ""))
	if err != nil {
		panic(err)
	}
	return b
}

// Whole messages as the client's CLM* constructors write them (the same
// bytes as in protocol/reference_test.go and the in-process test
// LobbyServer_ReferenceBytes).
var (
	refCheckFileVersion = mustHex("11001000 0f010000 01000000 02000000")
	refLogon            = mustHex("07001b00 0e000000" + hex.EncodeToString([]byte("Tester\x00pw\x00")) +
		"05000000" + hex.EncodeToString([]byte("0000\x00")))
	refGetServers = mustHex("05000400")
	refResult9    = mustHex("09000c00 09000000 00000000")
)

func TestClientLayouts(t *testing.T) {
	if got := (CheckFileVersion{271, 1, 2}).Pack().Bytes(); !bytes.Equal(got, refCheckFileVersion) {
		t.Errorf("CheckFileVersion %x", got)
	}
	if got := (Logon{14, "Tester", "pw", 5, "0000"}).Pack().Bytes(); !bytes.Equal(got, refLogon) {
		t.Errorf("Logon %x", got)
	}
	if got := PackGetLobbyServerList().Bytes(); !bytes.Equal(got, refGetServers) {
		t.Errorf("GetLobbyServerList %x", got)
	}
	if got := (Result{9, 0}).Pack().Bytes(); !bytes.Equal(got, refResult9) {
		t.Errorf("Result %x", got)
	}
	l, err := UnpackLogon(refLogon[4:])
	if err != nil || l != (Logon{14, "Tester", "pw", 5, "0000"}) {
		t.Errorf("UnpackLogon %+v %v", l, err)
	}
	v, err := UnpackCheckFileVersion(refCheckFileVersion[4:])
	if err != nil || v != (CheckFileVersion{271, 1, 2}) {
		t.Errorf("UnpackCheckFileVersion %+v %v", v, err)
	}
}

// Server messages, built from the layouts the client's readers expect
// (re/lobby_protocol.md 3.2): Result size 12, OwnPlayer size 8, server list
// pairs of strings from abs 4.
func TestServerLayouts(t *testing.T) {
	if got := (OwnPlayer{0x01020304}).Pack().Bytes(); !bytes.Equal(got, mustHex("0e000800 04030201")) {
		t.Errorf("OwnPlayer %x", got)
	}
	if got := (Result{102, 0}).Pack().Bytes(); !bytes.Equal(got, mustHex("09000c00 66000000 00000000")) {
		t.Errorf("Result 102 %x", got)
	}
	list := LobbyServerList{[]ServerEntry{{"127.0.0.1:3345", "Local"}}}
	want := append(mustHex("06001900"), []byte("127.0.0.1:3345\x00Local\x00")...)
	if got := list.Pack().Bytes(); !bytes.Equal(got, want) {
		t.Errorf("LobbyServerList %x", got)
	}
	back, err := UnpackLobbyServerList(want[4:])
	if err != nil || len(back.Servers) != 1 || back.Servers[0] != list.Servers[0] {
		t.Errorf("UnpackLobbyServerList %+v %v", back, err)
	}
}

func TestStrictSizes(t *testing.T) {
	if _, err := UnpackResult(mustHex("09000000")); err == nil {
		t.Error("short result accepted")
	}
	if _, err := UnpackOwnPlayer(mustHex("01000000 02000000")); err == nil {
		t.Error("long OwnPlayer accepted")
	}
	if _, err := UnpackLogon(refLogon[4 : len(refLogon)-1]); err == nil {
		t.Error("unterminated serial accepted")
	}
}

func TestDescribeMasksSecrets(t *testing.T) {
	logon := Logon{14, "Tester", "secretpw", 5, "SERIALTEXT"}.Pack()
	s := Describe(logon, DescribeOptions{})
	if strings.Contains(s, "secretpw") || strings.Contains(s, "SERIALTEXT") || !strings.Contains(s, `name="Tester"`) {
		t.Errorf("%s", s)
	}
	// Undecodable logons are not dumped either.
	broken := protocol.Message{ID: IDLogon, Payload: append(logon.Payload, 1)}
	s = Describe(broken, DescribeOptions{})
	if strings.Contains(s, "secretpw") || strings.Contains(s, hex.EncodeToString([]byte("secretpw"))) || !strings.Contains(s, "undecoded") {
		t.Errorf("%s", s)
	}
	join := protocol.Message{ID: IDAddPlayerToGroup, Payload: (&Writer{}).Dword(3).Dword(1).
		Raw(SockAddr{2, netip.MustParseAddrPort("0.0.0.0:3343")}.Bytes()).String("Tester").String("grouppw").Bytes()}
	s = Describe(join, DescribeOptions{})
	if strings.Contains(s, "grouppw") || !strings.Contains(s, "addr=0.0.0.0:3343") {
		t.Errorf("%s", s)
	}
}

func TestDescribe(t *testing.T) {
	cases := []struct {
		m    protocol.Message
		opt  DescribeOptions
		want string
	}{
		{protocol.DwordMessage(protocol.IDOpen, 42), DescribeOptions{}, "OpenConnection(255) nonce=42"},
		{protocol.DwordMessage(protocol.IDOpen, 42), DescribeOptions{MaskNonce: true}, "OpenConnection(255) nonce=*"},
		{CheckFileVersion{271, 1, 2}.Pack(), DescribeOptions{}, "CheckFileVersion(17) version=271 edition=1 language=2"},
		{protocol.Message{ID: 0, Payload: mustHex("01000000 02000000")}, DescribeOptions{}, "Acknowledge(0) ids=[1 2]"},
		{protocol.Message{ID: 99, Payload: []byte{0xde, 0xad}}, DescribeOptions{}, "Message99(99) size=6 hex=dead"},
		{protocol.Message{ID: IDResult, Payload: []byte{1}}, DescribeOptions{}, "Result(9) size=5 undecoded (dword at 0: payload too short) hex=01"},
		{LobbyServerList{[]ServerEntry{{"a:1", "n\xe4"}}}.Pack(), DescribeOptions{}, `LobbyServerList(6) servers=[{"a:1" "nä"}]`},
	}
	for _, c := range cases {
		if got := Describe(c.m, c.opt); got != c.want {
			t.Errorf("got  %s\nwant %s", got, c.want)
		}
	}
}

func TestObservedAddress(t *testing.T) {
	obs := netip.MustParseAddrPort("192.168.1.5:3343")
	a := SockAddr{2, netip.MustParseAddrPort("0.0.0.0:3343")}.WithObservedAddress(obs)
	if a.Addr.String() != "192.168.1.5:3343" {
		t.Errorf("%s", a.Addr)
	}
	b := SockAddr{2, netip.MustParseAddrPort("10.0.0.1:3343")}.WithObservedAddress(obs)
	if b.Addr.String() != "10.0.0.1:3343" {
		t.Errorf("%s", b.Addr)
	}
	r := NewReader(a.Bytes())
	if back := ReadSockAddr(r); back != a || !bytes.Equal(a.Bytes()[:4], []byte{2, 0, 0x0d, 0x0f}) {
		t.Errorf("sockaddr % x", a.Bytes())
	}
}
