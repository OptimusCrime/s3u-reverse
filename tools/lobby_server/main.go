// Command lobbyserver is our replacement for the Blue Byte Settlers 3 lobby
// servers, as test equipment: an index server (version check, lobby server
// list) and a lobby server (logon) over the client's UDP protocol.
// See README.md and re/lobby_protocol.md.
package main

import (
	"flag"
	"fmt"
	"io"
	"os"
	"os/signal"

	"s3re/lobbyserver/server"
	"s3re/lobbyserver/serverlog"
)

func main() {
	index := flag.String("index", "127.0.0.1:3344", "UDP address of the index server role")
	lobby := flag.String("lobby", "127.0.0.1:3345", "UDP address of the lobby server role")
	advertise := flag.String("advertise", "", "lobby address put into the server list (default: the -lobby address, 0.0.0.0 as 127.0.0.1)")
	name := flag.String("name", "s3re", "lobby server name in the server list")
	logPath := flag.String("log", "", "also write the log to this file (appended)")
	diff := flag.Bool("diff", false, "diffable log: no times, peers as c1, c2..., nonces masked, no timing-dependent lines")
	quiet := flag.Bool("quiet", false, "no log on stdout (only -log)")
	seed := flag.Uint64("seed", 0, "seed for our open nonces (0: random)")
	features := flag.Bool("features", false, "drive the client's other lobby features: patch info, clan logon, a bot member (README.md)")
	peer := flag.String("peer", "127.0.0.1:0", "UDP address of the bot member (with -features)")
	ftpAddr := flag.String("ftp", "", "TCP address of the FTP role, e.g. 127.0.0.1:21 (README.md \"FTP\")")
	ftpRoot := flag.String("ftp-root", "testdata/ftp", "folder the FTP role serves")
	logonPlan := flag.String("logon-plan", "", "comma-separated planned failures of the first logon attempts: hold, version, no-servers, refuse:N, ok (README.md)")
	var banners, patches listFlag
	flag.Var(&banners, "banner", "a file below -ftp-root offered as the lobby banner (repeatable: one per server page visit, in turn)")
	flag.Var(&patches, "patch", "a file below -ftp-root offered as a patch download (repeatable; one folder)")
	flag.Parse()

	var outs []io.Writer
	if !*quiet {
		outs = append(outs, os.Stdout)
	}
	if *logPath != "" {
		f, err := os.OpenFile(*logPath, os.O_CREATE|os.O_APPEND|os.O_WRONLY, 0o644)
		if err != nil {
			fmt.Fprintf(os.Stderr, "lobbyserver: log file: %v\n", err)
			os.Exit(2)
		}
		defer f.Close()
		outs = append(outs, f)
	}
	log := serverlog.New(*diff, outs...)

	s, err := server.Start(server.Config{IndexAddr: *index, LobbyAddr: *lobby, Advertise: *advertise,
		ServerName: *name, Seed: *seed, Log: log, Features: *features, PeerAddr: *peer,
		FTPAddr: *ftpAddr, FTPRoot: *ftpRoot, Banners: banners, Patches: patches, LogonPlan: *logonPlan})
	if err != nil {
		fmt.Fprintf(os.Stderr, "lobbyserver: %v\n", err)
		os.Exit(1)
	}
	stop := make(chan os.Signal, 1)
	signal.Notify(stop, os.Interrupt)
	<-stop
	log.Notef("server", "stopping")
	s.Close()
}

// listFlag is a repeatable string flag.
type listFlag []string

func (l *listFlag) String() string     { return fmt.Sprint([]string(*l)) }
func (l *listFlag) Set(v string) error { *l = append(*l, v); return nil }
