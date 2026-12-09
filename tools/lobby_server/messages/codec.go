// Package messages packs and unpacks the lobby messages (Lobby::CLM*,
// Dirk\Lobby.cpp) with the layouts of re/lobby_protocol.md section 3, and
// describes any message as one line of text for the log.
package messages

import (
	"encoding/binary"
	"errors"
	"fmt"
)

// ErrShort: a read past the end of the payload (the client's bounds checks
// throw CDataError there).
var ErrShort = errors.New("payload too short")

// Reader reads payload fields in order. The first error sticks.
type Reader struct {
	b   []byte
	pos int
	err error
}

// NewReader reads payload p.
func NewReader(p []byte) *Reader { return &Reader{b: p} }

// Err is the first error.
func (r *Reader) Err() error { return r.err }

// Remaining is the number of unread bytes.
func (r *Reader) Remaining() int { return len(r.b) - r.pos }

// Dword reads a little-endian dword.
func (r *Reader) Dword() uint32 {
	if r.err != nil {
		return 0
	}
	if r.Remaining() < 4 {
		r.err = fmt.Errorf("dword at %d: %w", r.pos, ErrShort)
		return 0
	}
	v := binary.LittleEndian.Uint32(r.b[r.pos:])
	r.pos += 4
	return v
}

// String reads a zero-terminated string (ReadString 0x602af0); the bytes
// are the game's code page, kept as they are.
func (r *Reader) String() string {
	if r.err != nil {
		return ""
	}
	for i := r.pos; i < len(r.b); i++ {
		if r.b[i] == 0 {
			s := string(r.b[r.pos:i])
			r.pos = i + 1
			return s
		}
	}
	r.err = fmt.Errorf("string at %d: no terminating zero: %w", r.pos, ErrShort)
	return ""
}

// Bytes reads n bytes.
func (r *Reader) Bytes(n int) []byte {
	if r.err != nil {
		return nil
	}
	if n < 0 || r.Remaining() < n {
		r.err = fmt.Errorf("%d bytes at %d: %w", n, r.pos, ErrShort)
		return nil
	}
	out := append([]byte(nil), r.b[r.pos:r.pos+n]...)
	r.pos += n
	return out
}

// End fails when bytes are left over (the client checks exact sizes on
// many messages).
func (r *Reader) End() error {
	if r.err != nil {
		return r.err
	}
	if r.Remaining() != 0 {
		return fmt.Errorf("%d bytes left over at %d", r.Remaining(), r.pos)
	}
	return nil
}

// Writer appends payload fields (CLMGeneric::Write 0x6027f0 and its helpers).
type Writer struct{ b []byte }

// Dword appends a little-endian dword (WriteDword 0x6038e0).
func (w *Writer) Dword(v uint32) *Writer {
	w.b = binary.LittleEndian.AppendUint32(w.b, v)
	return w
}

// String appends the bytes and a terminating zero (WriteString 0x602830).
func (w *Writer) String(s string) *Writer {
	w.b = append(w.b, s...)
	w.b = append(w.b, 0)
	return w
}

// Raw appends bytes as they are.
func (w *Writer) Raw(p []byte) *Writer {
	w.b = append(w.b, p...)
	return w
}

// Bytes is the payload.
func (w *Writer) Bytes() []byte {
	if w.b == nil {
		return []byte{}
	}
	return w.b
}
