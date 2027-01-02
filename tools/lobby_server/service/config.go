// Package service runs the server for real players: its configuration, its
// sockets, the statistics and the orderly stop.
package service

import (
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"log/slog"
	"net"
	"net/netip"
	"os"
	"path/filepath"
	"strings"
	"time"

	"s3re/lobbyserver/lobby"
)

// Config is the configuration file (JSON); what it leaves out has the
// default of DefaultConfig. An address left empty ("") turns its role off.
type Config struct {
	// Listen addresses. The defaults are this computer only: a server for
	// others says "0.0.0.0:3344" and so on.
	Index  string `json:"index"` // TCP, as all of them
	Lobby  string `json:"lobby"`
	Relay  string `json:"relay"`
	Status string `json:"status"` // HTTP; this computer only

	// PublicAddress is the IP address or host name under which the players
	// reach this server. Needed when the lobby listens on every address.
	PublicAddress string `json:"public_address"`

	Name         string       `json:"name"`
	Zones        []lobby.Zone `json:"zones"`
	Motd         []string     `json:"message_of_the_day"`
	MotdDE       []string     `json:"message_of_the_day_german"`
	Admins       []string     `json:"admins"`
	Registration string       `json:"registration"` // "game", "first-logon" or "closed"

	// Files, relative to the configuration file's folder (without one: the
	// current folder).
	Accounts string `json:"accounts_file"`
	Bans     string `json:"bans_file"`
	// Key is the server's private key, made at the first start (package secure).
	Key string `json:"key_file"`

	MinPassword int `json:"min_password_length"`

	Limits Limits `json:"limits"`

	RelayKey string `json:"relay_key"` // empty: everybody may use the relay

	LogLevel    string `json:"log_level"`    // error, warn, info, debug
	StopSeconds int    `json:"stop_seconds"` // between the announcement and the stop

	dir        string
	iterations int           // of the password hash; 0: the usual (tests only)
	unused     time.Duration // of a connection to the lobby; 0: the usual (tests only)
}

// Limits bound what one player, one address and all together can use.
type Limits struct {
	Players           int `json:"players"`
	PlayersPerChannel int `json:"players_per_channel"`
	Accounts          int `json:"accounts"`
	ChatGroups        int `json:"chat_groups"`
	Games             int `json:"games"`
	ConnectionsPerIP  int `json:"connections_per_ip"`
	PacketsPerSecond  int `json:"packets_per_second_per_ip"`
	FailedLogons      int `json:"failed_logons_per_ip_and_hour"`
	NewAccounts       int `json:"new_accounts_per_ip_and_hour"`
	PasswordChecks    int `json:"password_checks_at_once"`

	RelaySessions       int `json:"relay_sessions"`
	RelayConnections    int `json:"relay_connections"`
	RelayPerIP          int `json:"relay_connections_per_ip"`
	RelayBytesPerSecond int `json:"relay_bytes_per_second"` // of one connection
}

// DefaultConfig is a server for this computer only.
func DefaultConfig() Config {
	return Config{
		Index: "127.0.0.1:3344", Lobby: "127.0.0.1:3345", Relay: "127.0.0.1:3346", Status: "127.0.0.1:3350",
		Name: "Settlers 3", Registration: string(lobby.RegisterInGame),
		Zones: []lobby.Zone{{Name: "Settlers", Text: "Chat and games", Channels: []lobby.Channel{
			{Name: "Lobby", Text: "Everybody"}, {Name: "Games", Text: "Looking for players"}, {Name: "Deutsch", Text: "Deutschsprachig"}}}},
		Motd:     []string{"Welcome", "Write /help in a channel for the server's commands."},
		MotdDE:   []string{"Willkommen", "/help in einem Kanal zeigt die Befehle des Servers."},
		Accounts: "accounts.json", Bans: "bans.txt", Key: "server_key.pem", MinPassword: 6, LogLevel: "info", StopSeconds: 5,
		Limits: Limits{Players: 500, PlayersPerChannel: 60, Accounts: 50000, ChatGroups: 100, Games: 200,
			ConnectionsPerIP: 16, PacketsPerSecond: 200, FailedLogons: 20, NewAccounts: 5, PasswordChecks: 2,
			RelaySessions: 200, RelayConnections: 4000, RelayPerIP: 64, RelayBytesPerSecond: 512 << 10},
	}
}

// LoadConfig reads path over the defaults; "" is the defaults alone. An
// unknown field is an error: most likely a misspelt one.
func LoadConfig(path string) (Config, error) {
	c := DefaultConfig()
	if path == "" {
		return c, c.check()
	}
	data, err := os.ReadFile(path)
	if err != nil {
		return c, err
	}
	d := json.NewDecoder(bytes.NewReader(bytes.TrimPrefix(data, []byte("\xef\xbb\xbf"))))
	d.DisallowUnknownFields()
	// (A list in the file replaces the default one, it isn't laid over it.)
	zones := c.Zones
	c.Zones = nil
	if err := d.Decode(&c); err != nil {
		return c, fmt.Errorf("%s: %w", path, err)
	}
	if c.Zones == nil {
		c.Zones = zones
	}
	c.dir = filepath.Dir(path)
	if err := c.check(); err != nil {
		return c, fmt.Errorf("%s: %w", path, err)
	}
	return c, nil
}

// file is where one of the configuration's files is.
func (c Config) file(name string) string {
	if name == "" || filepath.IsAbs(name) {
		return name
	}
	return filepath.Join(c.dir, name)
}

func (c Config) level() (slog.Level, error) {
	var l slog.Level
	err := l.UnmarshalText([]byte(c.LogLevel))
	return l, err
}

func (c Config) check() error {
	if _, err := c.level(); err != nil {
		return fmt.Errorf("log_level: %w", err)
	}
	if c.Index == "" && c.Lobby == "" && c.Relay == "" {
		return errors.New("nothing to do: index, lobby and relay are all empty")
	}
	for name, a := range map[string]string{"index": c.Index, "lobby": c.Lobby, "relay": c.Relay, "status": c.Status} {
		if a == "" {
			continue
		}
		if _, err := netip.ParseAddrPort(a); err != nil {
			return fmt.Errorf("%s: want ADDRESS:PORT, e.g. 0.0.0.0:3344: %w", name, err)
		}
	}
	if c.Key == "" {
		return errors.New("key_file is needed")
	}
	if c.Status != "" && !netip.MustParseAddrPort(c.Status).Addr().IsLoopback() {
		return errors.New("status: only an address of this computer (127.0.0.1:PORT)")
	}
	if c.Index != "" && c.Lobby == "" {
		return errors.New("the index needs the lobby")
	}
	if c.Lobby != "" {
		if netip.MustParseAddrPort(c.Lobby).Addr().IsUnspecified() && c.PublicAddress == "" {
			return errors.New("public_address: needed when the lobby listens on every address")
		}
		if strings.ContainsAny(c.PublicAddress, ":/ ") {
			return errors.New("public_address: an IPv4 address or a host name, without a port")
		}
		if len(c.Zones) == 0 || len(c.Zones) > 50 {
			return errors.New("zones: 1 to 50")
		}
		for _, z := range c.Zones {
			if z.Name == "" || len(z.Channels) == 0 || len(z.Channels) > 100 {
				return errors.New("zones: each needs a name and 1 to 100 channels")
			}
			for _, ch := range z.Channels {
				if ch.Name == "" {
					return errors.New("zones: a channel without a name")
				}
			}
		}
		switch lobby.Registration(c.Registration) {
		case lobby.RegisterInGame, lobby.RegisterFirstLogon, lobby.RegisterClosed:
		default:
			return errors.New(`registration: "game", "first-logon" or "closed"`)
		}
		if c.Accounts == "" || c.Bans == "" {
			return errors.New("accounts_file and bans_file are needed")
		}
		if c.MinPassword < 1 || c.MinPassword > 30 {
			return errors.New("min_password_length: 1 to 30")
		}
	}
	l := c.Limits
	for _, n := range []int{l.Players, l.PlayersPerChannel, l.Accounts, l.ChatGroups, l.Games, l.ConnectionsPerIP,
		l.PacketsPerSecond, l.FailedLogons, l.NewAccounts, l.PasswordChecks, l.RelaySessions, l.RelayConnections,
		l.RelayPerIP, l.RelayBytesPerSecond} {
		if n < 1 {
			return errors.New("limits: each must be at least 1")
		}
	}
	if c.StopSeconds < 0 || c.StopSeconds > 60 {
		return errors.New("stop_seconds: 0 to 60")
	}
	return nil
}

// publicIP is the address the players see for the lobby.
func (c Config) publicIP(listen netip.AddrPort) (netip.Addr, error) {
	if c.PublicAddress == "" {
		return listen.Addr(), nil
	}
	if a, err := netip.ParseAddr(c.PublicAddress); err == nil {
		return a.Unmap(), nil
	}
	ips, err := net.LookupIP(c.PublicAddress)
	if err != nil {
		return netip.Addr{}, fmt.Errorf("public_address: %w", err)
	}
	for _, ip := range ips {
		if a, ok := netip.AddrFromSlice(ip); ok && a.Unmap().Is4() {
			return a.Unmap(), nil
		}
	}
	return netip.Addr{}, errors.New("public_address: no IPv4 address (the game knows no other)")
}

// Example is the default configuration as a file.
func Example() []byte {
	data, _ := json.MarshalIndent(DefaultConfig(), "", "  ")
	return append(data, '\n')
}
