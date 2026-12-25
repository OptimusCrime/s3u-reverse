package accounts

import (
	"bytes"
	"errors"
	"net/netip"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"testing"
	"time"
)

func open(t *testing.T, path string, opt Options) *Store {
	t.Helper()
	if opt.Iterations == 0 {
		opt.Iterations = 10
	}
	s, err := Open(path, opt)
	if err != nil {
		t.Fatal(err)
	}
	return s
}

func TestRegisterLogOnAndReopen(t *testing.T) {
	path := filepath.Join(t.TempDir(), "accounts.json")
	s := open(t, path, Options{MinPasswordLength: 4})
	a, err := s.Register("Jörg", "secret-word")
	if err != nil || a.ID != 1 {
		t.Fatalf("%+v %v", a, err)
	}
	for _, c := range []struct {
		name, password string
		want           error
	}{{"JÖRG", "other-word", ErrNameTaken}, {"Ann", "abc", ErrBadPassword}, {"a", "secret-word", ErrBadName},
		{"Bob", strings.Repeat("x", MaxPassword+1), ErrBadPassword}} {
		if _, err := s.Register(c.name, c.password); !errors.Is(err, c.want) {
			t.Errorf("%s: %v, want %v", c.name, err, c.want)
		}
	}
	if err := s.Save(); err != nil {
		t.Fatal(err)
	}
	data, _ := os.ReadFile(path)
	if bytes.Contains(data, []byte("secret-word")) {
		t.Error("the file has the password")
	}
	s = open(t, path, Options{Iterations: 20})
	if b, err := s.LogOn("jörg", "secret-word"); err != nil || b.ID != 1 || b.Name != "Jörg" || b.Iterations != 20 {
		t.Errorf("%+v %v", b, err)
	}
	for _, name := range []string{"jörg", "nobody"} {
		if _, err := s.LogOn(name, "wrong-word"); !errors.Is(err, ErrWrongPassword) {
			t.Errorf("%s: %v", name, err)
		}
	}
	if err := s.SetPassword("Jörg", "new-word"); err != nil {
		t.Fatal(err)
	}
	if _, err := s.LogOn("jörg", "secret-word"); err == nil {
		t.Error("the old password still works")
	}
	// A removed account's id is not used again.
	if err := s.Remove("Jörg"); err != nil {
		t.Fatal(err)
	}
	s.Save()
	s = open(t, path, Options{})
	if a, _ := s.Register("Ann", "x"); a.ID != 2 {
		t.Errorf("id %d", a.ID)
	}
	if left, _ := filepath.Glob(path + ".new-*"); len(left) != 0 {
		t.Errorf("left over: %v", left)
	}
}

func TestDamagedFileIsRefused(t *testing.T) {
	path := filepath.Join(t.TempDir(), "accounts.json")
	for _, text := range []string{"", "{", `{"version":2}`, `{"version":1,"accounts":[{"id":1,"name":"A"}]}`, `{"version":1,"accounts":[null]}`} {
		os.WriteFile(path, []byte(text), 0o600)
		if _, err := Open(path, Options{Iterations: 1}); err == nil {
			t.Errorf("%q accepted", text)
		}
	}
}

func TestSameNameAtOnce(t *testing.T) {
	path := filepath.Join(t.TempDir(), "accounts.json")
	s := open(t, path, Options{})
	stop := make(chan struct{})
	var runner, wg sync.WaitGroup
	runner.Add(1)
	go func() {
		defer runner.Done()
		s.Run(stop, time.Millisecond, func(err error) { t.Error(err) })
	}()
	made := make(chan uint32, 50)
	for i := 0; i < 50; i++ {
		wg.Add(1)
		go func() {
			defer wg.Done()
			if a, err := s.Register("Same", "pw"); err == nil {
				made <- a.ID
			}
			s.LogOn("Same", "pw")
		}()
	}
	wg.Wait()
	close(stop)
	runner.Wait()
	if len(made) != 1 || open(t, path, Options{}).Count() != 1 {
		t.Errorf("%d accounts made", len(made))
	}
}

func TestNames(t *testing.T) {
	for name, want := range map[string]bool{"s3retest": true, "Zwei Worte": true, "é1": true, "": false, "x": false, " ab": false,
		"ab ": false, "a  b": false, "a:b": false, "a\nb": false, "Server": false, "a\u00a0b": false, "a€": false,
		strings.Repeat("a", 21): false} {
		if ValidName(name) != want {
			t.Errorf("%q: %v", name, !want)
		}
	}
	if s := "a\xe9\xff\x80"; ToGame(FromGame(s)) != s {
		t.Error("round trip")
	}
}

func TestBans(t *testing.T) {
	path := filepath.Join(t.TempDir(), "bans.txt")
	b, err := NewBans(path)
	if err != nil {
		t.Fatal(err)
	}
	now := time.Date(2026, 12, 25, 12, 0, 0, 0, time.UTC)
	os.WriteFile(path, []byte("# list\nname Bad Guy # rude\nip 192.0.2.0/24\nuntil 2026-12-25 ip 198.51.100.7\nuntil 2026-12-24 name Old\n"), 0o600)
	if changed, err := b.Reload(); !changed || err != nil {
		t.Fatal(changed, err)
	}
	if !b.Name("bad guy", now) || b.Name("old", now) || b.Name("Good", now) || !b.IP(netip.MustParseAddr("192.0.2.77"), now) ||
		!b.IP(netip.MustParseAddr("198.51.100.7"), now) || b.IP(netip.MustParseAddr("198.51.100.7"), now.Add(24*time.Hour)) ||
		b.IP(netip.MustParseAddr("192.0.3.1"), now) {
		t.Errorf("%+v", b.list)
	}
	os.WriteFile(path, []byte("name Bad Guy\nip nonsense and longer than before, more than the old text had in all, really a lot longer\n"), 0o600)
	if _, err := b.Reload(); err == nil || !b.IP(netip.MustParseAddr("192.0.2.77"), now) {
		t.Error("a list with a mistake was taken")
	}
	os.Remove(path)
	if changed, _ := b.Reload(); !changed || b.Name("bad guy", now) {
		t.Error("the removed list still counts")
	}
}
