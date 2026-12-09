package protocol

import (
	"bytes"
	"encoding/hex"
	"strings"
	"testing"
)

// Reference datagrams built by the client's own writers: the same constants
// are checked against the real CLM* constructors in the in-process test
// LobbyServer_ReferenceBytes (src/s3re/game/net/lobby_reference_bytes.cpp).
var (
	// MessageId(1), OpenConnection(42), CheckFileVersion(271, 1, 2).
	refIndexOpen = mustHex("02000800 01000000 ff000800 2a000000 11001000 0f010000 01000000 02000000")
	// MessageId(2), GetLobbyServerList.
	refGetServers = mustHex("02000800 02000000 05000400")
	// MessageId(3), CloseConnection.
	refClose = mustHex("02000800 03000000 03000400")
	// MessageId(3), Acknowledge([1 2]), MinMissingAck(4).
	refAcks = mustHex("02000800 03000000 00000c00 01000000 02000000 01000800 04000000")
	// MessageId(1), OpenConnection(43), Logon(14, "Tester", "pw", 5, "0000").
	refLogon = mustHex("02000800 01000000 ff000800 2b000000 07001b00 0e000000" +
		hex.EncodeToString([]byte("Tester\x00pw\x00")) + "05000000" + hex.EncodeToString([]byte("0000\x00")))
	// Result(9, 0).
	refResult9 = mustHex("09000c00 09000000 00000000")
)

func mustHex(s string) []byte {
	b, err := hex.DecodeString(strings.ReplaceAll(s, " ", ""))
	if err != nil {
		panic(err)
	}
	return b
}

func TestReferenceBlocksParse(t *testing.T) {
	cases := []struct {
		name     string
		data     []byte
		seq      uint32
		onlyAcks bool
		ids      []uint8
	}{
		{"index open", refIndexOpen, 1, false, []uint8{2, 255, 17}},
		{"get servers", refGetServers, 2, false, []uint8{2, 5}},
		{"close", refClose, 3, false, []uint8{2, 3}},
		{"acks", refAcks, 3, true, []uint8{2, 0, 1}},
		{"logon", refLogon, 1, false, []uint8{2, 255, 7}},
		{"result", refResult9, 0, false, []uint8{9}},
	}
	for _, c := range cases {
		msgs, err := ParseBlock(c.data)
		if err != nil {
			t.Fatalf("%s: %v", c.name, err)
		}
		var ids []uint8
		for _, m := range msgs {
			ids = append(ids, m.ID)
		}
		if !bytes.Equal(ids, c.ids) {
			t.Errorf("%s: ids %v, want %v", c.name, ids, c.ids)
		}
		seq, err := FirstMessageID(msgs)
		if err != nil || seq != c.seq {
			t.Errorf("%s: seq %d (%v), want %d", c.name, seq, err, c.seq)
		}
		if OnlyAcks(msgs) != c.onlyAcks {
			t.Errorf("%s: onlyAcks %v", c.name, !c.onlyAcks)
		}
		if got := EncodeBlock(msgs); !bytes.Equal(got, c.data) {
			t.Errorf("%s: round trip\n got %x\nwant %x", c.name, got, c.data)
		}
	}
}

// Our ack block has the client's exact layout.
func TestAckBlockMatchesClient(t *testing.T) {
	p := newPeer(mustAddr("127.0.0.1:3343"), testStart, 1)
	p.lastSent = 3
	p.ackedUpTo = 3
	p.toAck = []uint32{1, 2}
	got := EncodeBlock(append([]Message{DwordMessage(IDMessageID, p.lastSent)}, p.ackMessages()...))
	if !bytes.Equal(got, refAcks) {
		t.Errorf("ack block\n got %x\nwant %x", got, refAcks)
	}
}

// Our guaranteed blocks have the client's layout (MessageId first, then the
// messages as queued).
func TestDataBlockMatchesClient(t *testing.T) {
	got := EncodeBlock([]Message{DwordMessage(IDMessageID, 3), {ID: IDClose}})
	if !bytes.Equal(got, refClose) {
		t.Errorf("close block\n got %x\nwant %x", got, refClose)
	}
	got = EncodeBlock([]Message{DwordMessage(IDMessageID, 1), DwordMessage(IDOpen, 42),
		{ID: 17, Payload: mustHex("0f010000 01000000 02000000")}})
	if !bytes.Equal(got, refIndexOpen) {
		t.Errorf("open block\n got %x\nwant %x", got, refIndexOpen)
	}
}
