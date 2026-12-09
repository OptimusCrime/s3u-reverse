// Package serverlog writes the server's text log: one line per message in
// and out, so that two runs can be compared with diff.
//
// Line format:
//
//	<time> <role> <peer> <dir> <tag> blk=<n> <Name>(<id>) <fields>
//
// dir is "<-" (from the client) or "->" (to the client); tag says what the
// protocol did with it (on receipt: new, dup, held, acks, unseq, unknown;
// deliver-late / deliver-unconnected when a held block or a message without
// connection is handled later; send, ack, resend). Notes and errors use
// "--" and "!!". Diff mode writes "deliver" for every message handled in
// sequence instead of the receipt lines.
//
// Diff mode leaves out the time, writes peers as c1, c2 ... (order of
// first contact) instead of ip:port, masks open nonces, and leaves out
// every timing-dependent line (receipt lines, acks, resends): what is left
// are the messages delivered in sequence, the blocks sent and the notes.
package serverlog

import (
	"fmt"
	"io"
	"strings"
	"sync"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// Logger is safe for concurrent use (one goroutine per role writes to it).
type Logger struct {
	mu   sync.Mutex
	out  []io.Writer
	Diff bool
	// Now is the clock for the time column (default time.Now).
	Now func() time.Time
}

// New writes to every given writer.
func New(diff bool, out ...io.Writer) *Logger {
	return &Logger{out: out, Diff: diff, Now: time.Now}
}

func (l *Logger) write(line string) {
	l.mu.Lock()
	defer l.mu.Unlock()
	for _, w := range l.out {
		_, _ = io.WriteString(w, line+"\n")
	}
}

func (l *Logger) prefix(role string, ev protocol.Event) string {
	peer := "-"
	if l.Diff {
		if ev.Contact > 0 {
			peer = fmt.Sprintf("c%d", ev.Contact)
		}
	} else if ev.Peer.IsValid() {
		peer = ev.Peer.String()
	}
	if l.Diff {
		return fmt.Sprintf("%s %s", role, peer)
	}
	return fmt.Sprintf("%s %s %s", l.Now().Format("15:04:05.000"), role, peer)
}

// Event writes one protocol event of a role.
func (l *Logger) Event(role string, ev protocol.Event) {
	if l.Diff && ev.Timing {
		return
	}
	if l.Diff && ev.Kind == protocol.EvRecv {
		return
	}
	// Without diff mode every received message is already written on
	// receipt; a delivery only gets its own line when it came later.
	if !l.Diff && ev.Kind == protocol.EvDeliver && ev.Tag == "" {
		return
	}
	opt := messages.DescribeOptions{MaskNonce: l.Diff}
	var dir, tag, body string
	switch ev.Kind {
	case protocol.EvRecv:
		dir, tag = "<-", ev.Tag
	case protocol.EvDeliver:
		dir, tag = "<-", "deliver"
		if ev.Tag != "" && !l.Diff {
			tag = "deliver-" + ev.Tag
		}
	case protocol.EvSend:
		dir, tag = "->", "send"
	case protocol.EvAck:
		dir, tag = "->", "ack"
	case protocol.EvResend:
		dir, tag = "->", "resend"
	case protocol.EvNote:
		dir, tag = "--", "note"
	case protocol.EvError:
		dir, tag = "!!", "error"
	}
	if ev.Msg != nil {
		body = messages.Describe(*ev.Msg, opt)
	}
	if ev.Text != "" {
		if body != "" {
			body += " "
		}
		body += ev.Text
	}
	line := fmt.Sprintf("%s %s %s", l.prefix(role, ev), dir, tag)
	if ev.Kind != protocol.EvNote && ev.Kind != protocol.EvError {
		line += fmt.Sprintf(" blk=%d", ev.Seq)
	}
	if body != "" {
		line += " " + body
	}
	l.write(strings.TrimRight(line, " "))
}

// Notef writes a free line for a role (startup, socket errors).
func (l *Logger) Notef(role, format string, args ...any) {
	l.Event(role, protocol.Event{Kind: protocol.EvNote, Text: fmt.Sprintf(format, args...)})
}

// Errorf writes an error line for a role.
func (l *Logger) Errorf(role, format string, args ...any) {
	l.Event(role, protocol.Event{Kind: protocol.EvError, Text: fmt.Sprintf(format, args...)})
}
