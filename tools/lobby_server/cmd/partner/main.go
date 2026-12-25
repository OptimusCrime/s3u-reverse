// Command partner is a simulated player for checks with a real client on
// this computer (tools/check_s3lobby.py): it waits in the first channel and
// answers the first line it reads there.
package main

import (
	"flag"
	"fmt"
	"net/netip"
	"os"
	"time"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
	"s3re/lobbyserver/testclient"
)

func main() {
	index := flag.String("index", "127.0.0.1:3344", "the server's index address")
	password := flag.String("password", "", "the account's password")
	seconds := flag.Int("seconds", 60, "how long to wait")
	flag.Parse()
	if err := run(*index, *password, time.Duration(*seconds)*time.Second); err != nil {
		fmt.Fprintln(os.Stderr, "partner:", err)
		os.Exit(1)
	}
}

func run(index, password string, wait time.Duration) error {
	addr, err := netip.ParseAddrPort(index)
	if err != nil {
		return err
	}
	if !addr.Addr().IsLoopback() {
		return fmt.Errorf("only on this computer")
	}
	c, err := testclient.New()
	if err != nil {
		return err
	}
	c.Resend = true
	p, err := c.NewPlayer(addr, "Partner", password, "", false)
	if err != nil {
		return err
	}
	defer p.Close()
	const channel = 1000
	if err := p.Join(channel, ""); err != nil {
		return err
	}
	fmt.Println("partner: in the channel")
	// (The server gives up a player it doesn't hear from for a minute.)
	p.Timeout = 5 * time.Second
	var m protocol.Message
	for end := time.Now().Add(wait); ; {
		m, err = p.Wait("a line", func(m protocol.Message) bool { return m.ID == messages.IDChatMessage2 })
		if err == nil {
			break
		}
		if time.Now().After(end) {
			return err
		}
		if err := p.Lobby.SendAcks(); err != nil {
			return err
		}
	}
	line, err := messages.UnpackChatMessage2(m.Payload)
	if err != nil {
		return err
	}
	fmt.Printf("partner: read %q from player %d\n", line.Text, line.Player)
	if err := p.Say(channel, "Partner answers", 1); err != nil {
		return err
	}
	p.Timeout = 3 * time.Second
	return p.Read()
}
