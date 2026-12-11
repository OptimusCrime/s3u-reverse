// Package ftp is a small read-only FTP server (RFC 959 subset) for the
// lobby's downloads: the client fetches patches and the lobby banner with
// WinINet's FtpGetFileA (Menus::priv::CFTPThread::Main 0x465520,
// re/lobby_protocol.md 1.3), always from port 21, anonymously (our
// addresses are never the hard-coded patch server's).
//
// It serves the files below one root folder, never writes anything, and
// logs every command and answer as a note of the role "ftp" (passwords
// masked; data addresses and ports left out, so that two runs give the same
// lines). Active (PORT, EPRT) and passive (PASV, EPSV) data connections.
package ftp

import (
	"bufio"
	"fmt"
	"io"
	"net"
	"os"
	"path"
	"path/filepath"
	"strconv"
	"strings"
	"sync"
	"time"
)

// Notef writes a note (may be nil).
type Notef func(format string, args ...any)

// Server is a running FTP server.
type Server struct {
	Root string
	Addr net.Addr
	note Notef

	ln       net.Listener
	mu       sync.Mutex
	sessions int
	wg       sync.WaitGroup
}

// Start listens on addr (e.g. "127.0.0.1:21") and serves the files below
// root.
func Start(addr, root string, note Notef) (*Server, error) {
	abs, err := filepath.Abs(root)
	if err != nil {
		return nil, err
	}
	if st, err := os.Stat(abs); err != nil || !st.IsDir() {
		return nil, fmt.Errorf("ftp root %s is not a folder", root)
	}
	ln, err := net.Listen("tcp4", addr)
	if err != nil {
		return nil, err
	}
	s := &Server{Root: abs, Addr: ln.Addr(), note: note, ln: ln}
	s.wg.Add(1)
	go s.accept()
	return s, nil
}

func (s *Server) notef(format string, args ...any) {
	if s.note != nil {
		s.note(format, args...)
	}
}

// Close stops listening and waits for the sessions to end.
func (s *Server) Close() {
	s.ln.Close()
	s.wg.Wait()
}

func (s *Server) accept() {
	defer s.wg.Done()
	for {
		c, err := s.ln.Accept()
		if err != nil {
			return
		}
		s.mu.Lock()
		s.sessions++
		id := s.sessions
		s.mu.Unlock()
		s.wg.Add(1)
		go func() {
			defer s.wg.Done()
			(&session{srv: s, id: id, ctrl: c}).run()
		}()
	}
}

type session struct {
	srv  *Server
	id   int
	ctrl net.Conn
	w    *bufio.Writer

	cwd     string       // "/..." (slash path below the root)
	active  string       // PORT / EPRT address, "" for none
	passive net.Listener // PASV / EPSV listener, nil for none
	rest    int64
}

func (ss *session) notef(format string, args ...any) {
	ss.srv.notef("s%d "+format, append([]any{ss.id}, args...)...)
}

func (ss *session) reply(code int, text string) {
	fmt.Fprintf(ss.w, "%d %s\r\n", code, text)
	ss.w.Flush()
	ss.notef("-> %d %s", code, text)
}

func (ss *session) run() {
	defer ss.ctrl.Close()
	defer ss.closePassive()
	ss.cwd = "/"
	ss.w = bufio.NewWriter(ss.ctrl)
	ss.notef("connected")
	ss.reply(220, "s3re test FTP server ready")
	r := bufio.NewReader(ss.ctrl)
	for {
		_ = ss.ctrl.SetReadDeadline(time.Now().Add(5 * time.Minute))
		line, err := r.ReadString('\n')
		if err != nil {
			ss.notef("closed by the client")
			return
		}
		line = strings.TrimRight(line, "\r\n")
		verb, arg, _ := strings.Cut(line, " ")
		verb = strings.ToUpper(verb)
		switch verb {
		case "PASS":
			ss.notef("<- PASS <masked>")
		case "PORT", "EPRT":
			ss.notef("<- %s <data address>", verb)
		default:
			ss.notef("<- %s", line)
		}
		if !ss.handle(verb, arg) {
			return
		}
	}
}

// handle answers one command; false ends the session.
func (ss *session) handle(verb, arg string) bool {
	switch verb {
	case "USER":
		ss.reply(331, "Any password will do")
	case "PASS":
		ss.reply(230, "Logged in (read only)")
	case "SYST":
		ss.reply(215, "UNIX Type: L8")
	case "PWD", "XPWD":
		ss.reply(257, strconv.Quote(ss.cwd)+" is the current directory")
	case "CWD", "XCWD":
		p := ss.resolve(arg)
		if st, err := os.Stat(ss.local(p)); err == nil && st.IsDir() {
			ss.cwd = p
			ss.reply(250, "Directory changed")
		} else {
			ss.reply(550, "No such directory")
		}
	case "CDUP":
		ss.cwd = path.Dir(ss.cwd)
		ss.reply(250, "Directory changed")
	case "TYPE":
		ss.reply(200, "Type set to "+strings.ToUpper(arg))
	case "MODE", "STRU":
		ss.reply(200, "OK")
	case "NOOP":
		ss.reply(200, "OK")
	case "REST":
		n, err := strconv.ParseInt(strings.TrimSpace(arg), 10, 64)
		if err != nil || n < 0 {
			ss.reply(501, "Bad offset")
			break
		}
		ss.rest = n
		ss.reply(350, "Restarting at "+strconv.FormatInt(n, 10))
	case "PORT":
		addr, ok := parsePort(arg)
		if !ok {
			ss.reply(501, "Bad PORT argument")
			break
		}
		ss.closePassive()
		ss.active = addr
		ss.reply(200, "PORT command successful")
	case "EPRT":
		addr, ok := parseEprt(arg)
		if !ok {
			ss.reply(522, "Use (1)")
			break
		}
		ss.closePassive()
		ss.active = addr
		ss.reply(200, "EPRT command successful")
	case "PASV", "EPSV":
		ss.closePassive()
		ss.active = ""
		host := ss.ctrl.LocalAddr().(*net.TCPAddr).IP.To4()
		ln, err := net.Listen("tcp4", net.JoinHostPort(host.String(), "0"))
		if err != nil {
			ss.reply(425, "Cannot open a passive connection")
			break
		}
		ss.passive = ln
		port := ln.Addr().(*net.TCPAddr).Port
		// The port is not logged (it differs per run): reply directly.
		var text string
		if verb == "PASV" {
			text = fmt.Sprintf("227 Entering Passive Mode (%d,%d,%d,%d,%d,%d)", host[0], host[1], host[2], host[3], port>>8, port&255)
		} else {
			text = fmt.Sprintf("229 Entering Extended Passive Mode (|||%d|)", port)
		}
		fmt.Fprintf(ss.w, "%s\r\n", text)
		ss.w.Flush()
		ss.notef("-> %s passive mode (port not logged)", text[:3])
	case "SIZE":
		st, err := os.Stat(ss.local(ss.resolve(arg)))
		if err != nil || st.IsDir() {
			ss.reply(550, "No such file")
			break
		}
		ss.reply(213, strconv.FormatInt(st.Size(), 10))
	case "RETR":
		ss.retr(arg)
	case "QUIT":
		ss.reply(221, "Goodbye")
		return false
	case "STOR", "STOU", "APPE", "DELE", "RMD", "MKD", "XMKD", "XRMD", "RNFR", "RNTO", "SITE":
		ss.reply(550, "Read-only server")
	default:
		ss.reply(502, "Command not implemented")
	}
	return true
}

// resolve makes a slash path below the root from an argument (relative to
// the current directory; ".." cannot leave the root).
func (ss *session) resolve(arg string) string {
	arg = strings.TrimSpace(strings.ReplaceAll(arg, "\\", "/"))
	if !strings.HasPrefix(arg, "/") {
		arg = path.Join(ss.cwd, arg)
	}
	return path.Clean("/" + arg)
}

func (ss *session) local(p string) string {
	return filepath.Join(ss.srv.Root, filepath.FromSlash(strings.TrimPrefix(p, "/")))
}

func (ss *session) retr(arg string) {
	p := ss.resolve(arg)
	f, err := os.Open(ss.local(p))
	if err == nil {
		if st, e := f.Stat(); e != nil || st.IsDir() {
			f.Close()
			err = fmt.Errorf("not a file")
		}
	}
	if err != nil {
		ss.notef("-- RETR %s: no such file", p)
		ss.reply(550, "No such file")
		ss.rest = 0
		return
	}
	defer f.Close()
	if ss.rest > 0 {
		if _, err := f.Seek(ss.rest, io.SeekStart); err != nil {
			ss.reply(551, "Cannot restart")
			ss.rest = 0
			return
		}
	}
	ss.rest = 0
	if ss.active == "" && ss.passive == nil {
		ss.reply(425, "Use PORT or PASV first")
		return
	}
	ss.reply(150, "Opening BINARY mode data connection")
	data, err := ss.openData()
	if err != nil {
		ss.notef("-- data connection failed: %v", err)
		ss.reply(425, "Cannot open the data connection")
		return
	}
	n, err := io.Copy(data, f)
	data.Close()
	if err != nil {
		ss.notef("-- RETR %s: %d bytes, then %v", p, n, err)
		ss.reply(426, "Transfer aborted")
		return
	}
	ss.notef("-- RETR %s: %d bytes sent", p, n)
	ss.reply(226, "Transfer complete")
}

func (ss *session) openData() (net.Conn, error) {
	if ss.passive != nil {
		ln := ss.passive
		ss.passive = nil
		defer ln.Close()
		_ = ln.(*net.TCPListener).SetDeadline(time.Now().Add(20 * time.Second))
		return ln.Accept()
	}
	addr := ss.active
	ss.active = ""
	return net.DialTimeout("tcp4", addr, 20*time.Second)
}

func (ss *session) closePassive() {
	if ss.passive != nil {
		ss.passive.Close()
		ss.passive = nil
	}
}

// parsePort reads "h1,h2,h3,h4,p1,p2".
func parsePort(arg string) (string, bool) {
	parts := strings.Split(strings.TrimSpace(arg), ",")
	if len(parts) != 6 {
		return "", false
	}
	var n [6]int
	for i, s := range parts {
		v, err := strconv.Atoi(strings.TrimSpace(s))
		if err != nil || v < 0 || v > 255 {
			return "", false
		}
		n[i] = v
	}
	return fmt.Sprintf("%d.%d.%d.%d:%d", n[0], n[1], n[2], n[3], n[4]<<8|n[5]), true
}

// parseEprt reads "|1|ip|port|" (IPv4 only).
func parseEprt(arg string) (string, bool) {
	arg = strings.TrimSpace(arg)
	if len(arg) < 2 {
		return "", false
	}
	parts := strings.Split(arg[1:len(arg)-1], arg[:1])
	if len(parts) != 3 || parts[0] != "1" {
		return "", false
	}
	port, err := strconv.Atoi(parts[2])
	if err != nil || port <= 0 || port > 65535 || net.ParseIP(parts[1]).To4() == nil {
		return "", false
	}
	return net.JoinHostPort(parts[1], parts[2]), true
}
