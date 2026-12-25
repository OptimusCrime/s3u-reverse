package accounts

import (
	"bufio"
	"errors"
	"fmt"
	"net/netip"
	"os"
	"strings"
	"sync"
	"time"
)

// Bans is the ban list, a text file the operator edits while the server
// runs: "name NAME" or "ip ADDRESS" or "ip ADDRESS/BITS" per line, with an
// optional "until YYYY-MM-DD" (UTC) before it; '#' starts a comment.
type Bans struct {
	path string
	mu   sync.Mutex
	seen fileState
	list []ban
}

type fileState struct {
	size int64
	time time.Time
	ok   bool
}

type ban struct {
	name   string // key
	prefix netip.Prefix
	until  time.Time // zero: for good
}

// NewBans reads the list; an empty path or a missing file is an empty list.
func NewBans(path string) (*Bans, error) {
	b := &Bans{path: path}
	_, err := b.Reload()
	return b, err
}

// Reload reads the file again if it changed; true when it did. A list with
// a mistake is not taken (the old one stays).
func (b *Bans) Reload() (bool, error) {
	if b.path == "" {
		return false, nil
	}
	var now fileState
	info, err := os.Stat(b.path)
	if err == nil {
		now = fileState{info.Size(), info.ModTime(), true}
	} else if !errors.Is(err, os.ErrNotExist) {
		return false, err
	}
	b.mu.Lock()
	defer b.mu.Unlock()
	if now == b.seen {
		return false, nil
	}
	b.seen = now
	var list []ban
	if now.ok {
		f, err := os.Open(b.path)
		if err != nil {
			return false, err
		}
		defer f.Close()
		lines := bufio.NewScanner(f)
		for n := 1; lines.Scan(); n++ {
			entry, ok, err := parseBan(lines.Text())
			if err != nil {
				return false, fmt.Errorf("%s line %d: %w", b.path, n, err)
			}
			if ok {
				list = append(list, entry)
			}
		}
		if err := lines.Err(); err != nil {
			return false, err
		}
	}
	b.list = list
	return true, nil
}

func parseBan(line string) (ban, bool, error) {
	line, _, _ = strings.Cut(strings.TrimPrefix(line, "\ufeff"), "#")
	line = strings.TrimSpace(line)
	if line == "" {
		return ban{}, false, nil
	}
	var b ban
	if rest, ok := strings.CutPrefix(line, "until "); ok {
		date, after, _ := strings.Cut(strings.TrimSpace(rest), " ")
		until, err := time.Parse("2006-01-02", date)
		if err != nil {
			return b, false, fmt.Errorf("%q is no date (YYYY-MM-DD)", date)
		}
		b.until, line = until.Add(24*time.Hour), strings.TrimSpace(after)
	}
	kind, value, _ := strings.Cut(line, " ")
	value = strings.TrimSpace(value)
	switch {
	case value == "":
		return b, false, errors.New(`"name NAME" or "ip ADDRESS" expected`)
	case kind == "name":
		b.name = key(value)
	case kind == "ip":
		prefix, err := netip.ParsePrefix(value)
		if err != nil {
			ip, e := netip.ParseAddr(value)
			if e != nil {
				return b, false, fmt.Errorf("%q is no IP address", value)
			}
			prefix = netip.PrefixFrom(ip, ip.BitLen())
		}
		b.prefix = prefix.Masked()
	default:
		return b, false, fmt.Errorf("%q: \"name\" or \"ip\" expected", kind)
	}
	return b, true, nil
}

// Name says whether a player name is banned.
func (b *Bans) Name(name string, now time.Time) bool {
	return b.any(now, func(e ban) bool { return e.name != "" && e.name == key(name) })
}

// IP says whether an address is banned.
func (b *Bans) IP(ip netip.Addr, now time.Time) bool {
	return b.any(now, func(e ban) bool { return e.name == "" && e.prefix.Contains(ip.Unmap()) })
}

func (b *Bans) any(now time.Time, match func(ban) bool) bool {
	if b == nil {
		return false
	}
	b.mu.Lock()
	defer b.mu.Unlock()
	for _, e := range b.list {
		if (e.until.IsZero() || now.Before(e.until)) && match(e) {
			return true
		}
	}
	return false
}
