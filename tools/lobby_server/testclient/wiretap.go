package testclient

import (
	"bytes"
	"io"
	"net"
	"net/netip"
	"sync"
)

// Wiretap is somebody on the way between a client and a TCP server, who keeps every byte that passes.
type Wiretap struct {
	listener net.Listener
	mu       sync.Mutex
	heard    bytes.Buffer
}

// NewWiretap passes the connections to its own address on to another one.
func NewWiretap(to netip.AddrPort) (*Wiretap, error) {
	l, err := net.Listen("tcp4", "127.0.0.1:0")
	if err != nil {
		return nil, err
	}
	w := &Wiretap{listener: l}
	go func() {
		for {
			c, err := l.Accept()
			if err != nil {
				return
			}
			s, err := net.Dial("tcp4", to.String())
			if err != nil {
				c.Close()
				continue
			}
			pass := func(to, from net.Conn) {
				_, _ = io.Copy(io.MultiWriter(w, to), from)
				to.Close()
				from.Close()
			}
			go pass(c, s)
			go pass(s, c)
		}
	}()
	return w, nil
}

// Write keeps what was heard.
func (w *Wiretap) Write(b []byte) (int, error) {
	w.mu.Lock()
	defer w.mu.Unlock()
	return w.heard.Write(b)
}

// Addr is where the clients connect to.
func (w *Wiretap) Addr() netip.AddrPort { return w.listener.Addr().(*net.TCPAddr).AddrPort() }

// Close ends the listening; connections go on.
func (w *Wiretap) Close() error { return w.listener.Close() }

// Heard says whether a text passed, and how many bytes did in all.
func (w *Wiretap) Heard(text string) (bool, int) {
	w.mu.Lock()
	defer w.mu.Unlock()
	return bytes.Contains(w.heard.Bytes(), []byte(text)), w.heard.Len()
}
