package protocol

import (
	"bytes"
	"testing"
)

func TestBlockRoundTrip(t *testing.T) {
	msgs := []Message{DwordMessage(IDMessageID, 7), {ID: 5, Payload: []byte{}}, {ID: 200, Payload: bytes.Repeat([]byte{0xab}, 300)}}
	data := EncodeBlock(msgs)
	if len(data) != 8+4+304 {
		t.Fatalf("size %d", len(data))
	}
	if data[12+2] != 0x30 || data[12+3] != 0x01 {
		t.Errorf("size word % x", data[12:16])
	}
	back, err := ParseBlock(data)
	if err != nil || len(back) != 3 || back[2].ID != 200 || !bytes.Equal(back[2].Payload, msgs[2].Payload) {
		t.Fatalf("%v %v", back, err)
	}
	if s, _ := FirstMessageID(back); s != 7 {
		t.Errorf("seq %d", s)
	}
}

func TestParseErrors(t *testing.T) {
	for _, bad := range [][]byte{
		{1, 0, 4},                // no room for a header
		{1, 0, 3, 0},             // size below 4
		{1, 0, 9, 0, 1, 2, 3, 4}, // runs past the block
		{5, 0, 4, 0, 9, 0},       // trailing bytes
	} {
		if _, err := ParseBlock(bad); err == nil {
			t.Errorf("% x accepted", bad)
		}
	}
	if _, err := FirstMessageID([]Message{{ID: IDMessageID, Payload: []byte{1}}}); err == nil {
		t.Error("short MessageId accepted")
	}
	if !OnlyAcks(nil) || OnlyAcks([]Message{{ID: 3}}) {
		t.Error("OnlyAcks")
	}
	if _, err := (Message{ID: 0, Payload: []byte{1, 2, 3}}).DwordList(); err == nil {
		t.Error("dword list of 3 bytes accepted")
	}
}
