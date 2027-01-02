// Command s3lobby is the server for playing Settlers 3 over the internet:
// index server, lobby and relay in one program. See
// tools/lobby_server/OPERATING.md.
package main

import (
	"bufio"
	"context"
	"errors"
	"flag"
	"fmt"
	"log/slog"
	"net"
	"os"
	"os/signal"
	"strings"
	"syscall"
	"time"

	"s3re/lobbyserver/service"
)

// version is set by build.py (-ldflags -X).
var version = "development build"

const usage = `s3lobby [-config FILE]                      run the server
s3lobby [-config FILE] check                read the configuration, then stop
s3lobby [-config FILE] fingerprint          what the players enter behind the address (makes the key if there is none)
s3lobby example-config                      write a configuration with the defaults
s3lobby [-config FILE] account list
s3lobby [-config FILE] account add NAME       (the password is read from the input)
s3lobby [-config FILE] account password NAME  (the same)
s3lobby [-config FILE] account remove NAME
s3lobby version
The account commands need the server to be stopped.
`

func main() {
	if err := run(); err != nil {
		fmt.Fprintln(os.Stderr, "s3lobby:", err)
		os.Exit(1)
	}
}

func run() error {
	flag.Usage = func() { fmt.Fprint(os.Stderr, usage) }
	path := flag.String("config", "", "")
	flag.Parse()
	args := flag.Args()
	switch {
	case len(args) == 1 && args[0] == "version":
		fmt.Println(version)
		return nil
	case len(args) == 1 && args[0] == "example-config":
		_, err := os.Stdout.Write(service.Example())
		return err
	}
	cfg, err := service.LoadConfig(*path)
	if err != nil {
		return err
	}
	switch {
	case len(args) == 0:
		return serve(cfg)
	case args[0] == "check" && len(args) == 1:
		fmt.Println("The configuration is fine.")
		return nil
	case args[0] == "fingerprint" && len(args) == 1:
		id, _, err := service.OpenKey(cfg)
		if err != nil {
			return err
		}
		fmt.Println(id.Fingerprint)
		return nil
	case args[0] == "account" && len(args) > 1:
		return account(cfg, args[1], strings.Join(args[2:], " "))
	}
	flag.Usage()
	return errors.New("unknown command")
}

func serve(cfg service.Config) error {
	var level slog.Level
	if err := level.UnmarshalText([]byte(cfg.LogLevel)); err != nil {
		return err
	}
	log := slog.New(slog.NewTextHandler(os.Stdout, &slog.HandlerOptions{Level: level}))
	// SIGTERM is systemd's and Docker's stop.
	stop, cancel := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM)
	defer cancel()
	s, err := service.Start(cfg, log)
	if err != nil {
		return err
	}
	<-stop.Done()
	cancel() // a second Ctrl+C ends at once
	s.Stop(context.Background())
	return nil
}

func account(cfg service.Config, what, name string) error {
	// The server keeps the accounts in memory and would write over ours.
	if cfg.Status != "" {
		if c, err := net.DialTimeout("tcp4", cfg.Status, time.Second); err == nil {
			c.Close()
			return errors.New("the server is running: stop it first")
		}
	}
	store, err := service.OpenStore(cfg)
	if err != nil {
		return err
	}
	password := func() (string, error) {
		fmt.Fprint(os.Stderr, "Password: ")
		line, err := bufio.NewReader(os.Stdin).ReadString('\n')
		if err != nil && line == "" {
			return "", err
		}
		return strings.TrimRight(line, "\r\n"), nil
	}
	switch what {
	case "list":
		for _, a := range store.List() {
			fmt.Printf("%6d  %-20s  made %s  last seen %s\n", a.ID, a.Name, a.Created.Format(time.DateOnly), a.LastSeen.Format(time.DateOnly))
		}
		return nil
	case "add":
		p, err := password()
		if err != nil {
			return err
		}
		if _, err := store.Register(name, p); err != nil {
			return err
		}
	case "password":
		p, err := password()
		if err != nil {
			return err
		}
		if err := store.SetPassword(name, p); err != nil {
			return err
		}
	case "remove":
		if err := store.Remove(name); err != nil {
			return err
		}
	default:
		return errors.New("account list, add, password or remove")
	}
	return store.Save()
}
