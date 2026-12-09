package protocol

import (
	"bufio"
	"encoding/hex"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"testing"
	"time"
)

type capturedDatagram struct {
	at   time.Duration
	from string
	data []byte
}

// readCapture reads a fixture of tools/udp_log.py (testdata/README.md):
// "<seconds> <sender> <hex>" per line.
func readCapture(t *testing.T, name string) []capturedDatagram {
	f, err := os.Open(filepath.Join("..", "testdata", name))
	if err != nil {
		t.Fatal(err)
	}
	defer f.Close()
	var out []capturedDatagram
	sc := bufio.NewScanner(f)
	for sc.Scan() {
		fields := strings.Fields(sc.Text())
		if len(fields) != 3 {
			continue
		}
		secs, err := strconv.ParseFloat(fields[0], 64)
		if err != nil {
			t.Fatal(err)
		}
		data, err := hex.DecodeString(fields[2])
		if err != nil {
			t.Fatal(err)
		}
		out = append(out, capturedDatagram{time.Duration(secs * float64(time.Second)), fields[1], data})
	}
	if len(out) == 0 {
		t.Fatalf("%s: no datagrams", name)
	}
	return out
}

// The real client's first block (captured from the original and from our
// build, testdata/README.md): MessageId(1), OpenConnection, CheckFileVersion
// (160, 4, 1), MinMissingAck(1); the same block repeated, then keepalive
// blocks MessageId(1) + MinMissingAck(1) without an ack list.
func TestCapturedFirstBlock(t *testing.T) {
	for _, name := range []string{"index_first_contact_original.txt", "index_first_contact_ours.txt"} {
		cap := readCapture(t, name)
		msgs, err := ParseBlock(cap[0].data)
		if err != nil {
			t.Fatalf("%s: %v", name, err)
		}
		if got := ids(msgs); string(got) != string([]uint8{2, 255, 17, 1}) {
			t.Fatalf("%s: ids %v", name, got)
		}
		if seq, _ := FirstMessageID(msgs); seq != 1 || OnlyAcks(msgs) {
			t.Errorf("%s: seq %d", name, seq)
		}
		if got := msgs[2].Payload; hex.EncodeToString(got) != "a00000000400000001000000" {
			t.Errorf("%s: CheckFileVersion %x", name, got)
		}
		last, _ := ParseBlock(cap[len(cap)-1].data)
		if !OnlyAcks(last) || len(last) != 2 || last[1].ID != IDMinMissingAck {
			t.Errorf("%s: keepalive %v", name, ids(last))
		}
	}
}

// Replayed against an endpoint: one connection, the version check handled
// once, the repeats acknowledged again, the keepalives taken as acks, no
// errors, and the connection still open at the end.
func TestCapturedClientReplay(t *testing.T) {
	cap := readCapture(t, "index_first_contact_original.txt")
	x := newHarness(t)
	x.client = mustAddr(cap[0].from)
	for _, d := range cap {
		at := testStart.Add(d.at - cap[0].at)
		for x.now.Before(at) {
			x.advance(50 * time.Millisecond)
		}
		x.ep.Receive(x.client, d.data, x.now)
		x.ep.Flush(x.now)
	}
	if x.h.opened != 1 || len(x.h.delivered) != 1 || x.h.delivered[0].ID != 17 {
		t.Errorf("opened %d delivered %v", x.h.opened, x.h.delivered)
	}
	for _, ev := range x.events {
		if ev.Kind == EvError {
			t.Errorf("error: %s", ev.Text)
		}
	}
	p := x.ep.Peer(x.client)
	if p == nil || p.State != StateAnswered {
		t.Fatalf("peer %v", p)
	}
	// The client of the capture never got our answer, so it never acked our
	// block 1: we keep resending it (5000 ms apart by now).
	if len(p.unacked) != 1 {
		t.Errorf("unacked %d", len(p.unacked))
	}
}
