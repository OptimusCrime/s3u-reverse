// Command loadtest logs some hundred simulated players on at an s3lobby on
// this computer (OPERATING.md, "Load test").
package main

import (
	"flag"
	"fmt"
	"net/netip"
	"os"
	"time"

	"s3re/lobbyserver/loadtest"
	"s3re/lobbyserver/secure"
)

func main() {
	index := flag.String("index", "127.0.0.1:3344", "the server's index address")
	key := flag.String("key", "", "the fingerprint of the server's key (s3lobby fingerprint)")
	players := flag.Int("players", 300, "simulated players")
	channels := flag.Int("channels", 3, "channels they are in")
	lines := flag.Int("lines", 10, "chat lines of each")
	loss := flag.Float64("loss", 0, "part of the blocks that gets lost, e.g. 0.05")
	flag.Parse()
	addr, err := netip.ParseAddrPort(*index)
	var server secure.Fingerprint
	if err == nil {
		server, err = secure.ParseFingerprint(*key)
	}
	if err == nil {
		var rep loadtest.Report
		rep, err = loadtest.Run(loadtest.Options{Index: addr, Server: server, Players: *players, Channels: *channels, Lines: *lines, Loss: *loss,
			Prefix: fmt.Sprintf("L%d-", time.Now().Unix()%100000),
			Logf:   func(f string, a ...any) { fmt.Printf(f+"\n", a...) }})
		fmt.Printf("%+v\n", rep)
	}
	if err != nil {
		fmt.Fprintln(os.Stderr, "loadtest:", err)
		os.Exit(1)
	}
}
