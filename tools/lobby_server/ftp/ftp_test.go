package ftp

import (
	"bufio"
	"fmt"
	"io"
	"net"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"testing"
)

type client struct {
	t *testing.T
	c net.Conn
	r *bufio.Reader
}

func (c *client) expect(code string) string {
	c.t.Helper()
	line, err := c.r.ReadString('\n')
	if err != nil {
		c.t.Fatalf("read: %v", err)
	}
	if !strings.HasPrefix(line, code+" ") {
		c.t.Fatalf("want %s, got %q", code, line)
	}
	return strings.TrimSpace(line)
}

func (c *client) cmd(line, code string) string {
	c.t.Helper()
	fmt.Fprintf(c.c, "%s\r\n", line)
	return c.expect(code)
}

func start(t *testing.T) (*Server, *[]string, string) {
	t.Helper()
	root := t.TempDir()
	if err := os.MkdirAll(filepath.Join(root, "banners"), 0o755); err != nil {
		t.Fatal(err)
	}
	data := strings.Repeat("banner bytes ", 1000)
	if err := os.WriteFile(filepath.Join(root, "banners", "b.png"), []byte(data), 0o644); err != nil {
		t.Fatal(err)
	}
	var mu sync.Mutex
	var notes []string
	s, err := Start("127.0.0.1:0", root, func(format string, args ...any) {
		mu.Lock()
		notes = append(notes, fmt.Sprintf(format, args...))
		mu.Unlock()
	})
	if err != nil {
		t.Fatal(err)
	}
	return s, &notes, data
}

func dial(t *testing.T, s *Server) *client {
	t.Helper()
	c, err := net.Dial("tcp4", s.Addr.String())
	if err != nil {
		t.Fatal(err)
	}
	cl := &client{t: t, c: c, r: bufio.NewReader(c)}
	cl.expect("220")
	cl.cmd("USER anonymous", "331")
	cl.cmd("PASS secret@example", "230")
	return cl
}

func TestPassiveRetrieve(t *testing.T) {
	s, notes, data := start(t)
	cl := dial(t, s)
	cl.cmd("TYPE I", "200")
	cl.cmd("SIZE /banners/b.png", "213")
	line := cl.cmd("PASV", "227")
	var h1, h2, h3, h4, p1, p2 int
	if _, err := fmt.Sscanf(line[strings.Index(line, "(")+1:], "%d,%d,%d,%d,%d,%d", &h1, &h2, &h3, &h4, &p1, &p2); err != nil {
		t.Fatal(err)
	}
	d, err := net.Dial("tcp4", fmt.Sprintf("%d.%d.%d.%d:%d", h1, h2, h3, h4, p1<<8|p2))
	if err != nil {
		t.Fatal(err)
	}
	fmt.Fprintf(cl.c, "RETR /banners/b.png\r\n")
	cl.expect("150")
	got, _ := io.ReadAll(d)
	cl.expect("226")
	if string(got) != data {
		t.Fatalf("got %d bytes, want %d", len(got), len(data))
	}
	cl.cmd("RETR /banners/none.png", "550")
	cl.cmd("RETR ../../etc", "550")
	cl.cmd("STOR x", "550")
	cl.cmd("QUIT", "221")
	cl.c.Close()
	s.Close()
	for _, n := range *notes {
		if strings.Contains(n, "secret") {
			t.Fatalf("password in the log: %q", n)
		}
	}
}

func TestActiveRetrieve(t *testing.T) {
	s, _, data := start(t)
	defer s.Close()
	cl := dial(t, s)
	defer cl.c.Close()
	ln, err := net.Listen("tcp4", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	defer ln.Close()
	port := ln.Addr().(*net.TCPAddr).Port
	cl.cmd(fmt.Sprintf("PORT 127,0,0,1,%d,%d", port>>8, port&255), "200")
	fmt.Fprintf(cl.c, "RETR banners/b.png\r\n")
	cl.expect("150")
	d, err := ln.Accept()
	if err != nil {
		t.Fatal(err)
	}
	got, _ := io.ReadAll(d)
	cl.expect("226")
	if string(got) != data {
		t.Fatalf("got %d bytes, want %d", len(got), len(data))
	}
}

func TestParsePort(t *testing.T) {
	if a, ok := parsePort("127,0,0,1,4,1"); !ok || a != "127.0.0.1:1025" {
		t.Fatalf("%q %v", a, ok)
	}
	if _, ok := parsePort("1,2,3"); ok {
		t.Fatal("short PORT accepted")
	}
	if a, ok := parseEprt("|1|127.0.0.1|2000|"); !ok || a != "127.0.0.1:2000" {
		t.Fatalf("%q %v", a, ok)
	}
}
