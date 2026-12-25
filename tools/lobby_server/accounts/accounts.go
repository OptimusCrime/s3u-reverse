// Package accounts keeps the players' accounts in one JSON file: name, player
// id and a salted slow hash of the password. Nothing else a client sends is
// kept; the serial number of its logon never reaches this package.
package accounts

import (
	"crypto/pbkdf2"
	"crypto/rand"
	"crypto/sha256"
	"crypto/subtle"
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"sort"
	"sync"
	"time"
)

// Iterations is the cost of a password hash (PBKDF2-HMAC-SHA256; OWASP's
// recommendation of 2023 for it). An account keeps the cost it was made
// with; it is raised at the next logon.
const Iterations = 600_000

const (
	saltBytes = 16
	hashBytes = 32
	// MaxPassword bounds what is hashed.
	MaxPassword = 128
	fileVersion = 1
	// FirstID is the first player id. (Ids of the test equipment's own
	// members, 999998 and 999999, are never given out.)
	FirstID = 1
)

// Errors a caller tells apart.
var (
	ErrNameTaken     = errors.New("the name is taken")
	ErrBadName       = errors.New("the name is not allowed")
	ErrBadPassword   = errors.New("the password is too short or too long")
	ErrWrongPassword = errors.New("unknown name or wrong password")
	ErrFull          = errors.New("no more accounts")
	ErrUnknown       = errors.New("no such account")
)

// Account is one player's account.
type Account struct {
	ID         uint32    `json:"id"`
	Name       string    `json:"name"` // as registered, UTF-8 (the game's Latin-1 converted)
	Salt       []byte    `json:"salt"`
	Hash       []byte    `json:"hash"`
	Iterations int       `json:"iterations"`
	Created    time.Time `json:"created"`
	LastSeen   time.Time `json:"last_seen"` // the day only
}

type file struct {
	Version  int        `json:"version"`
	NextID   uint32     `json:"next_id"`
	Accounts []*Account `json:"accounts"`
}

// Options are a store's rules.
type Options struct {
	Iterations        int // 0: Iterations
	MinPasswordLength int
	MaxAccounts       int // 0: no limit
	Now               func() time.Time
}

// Store is safe for concurrent use. Changes are written by Save (Run calls
// it a moment after a change).
type Store struct {
	path string
	opt  Options

	mu      sync.Mutex
	byKey   map[string]*Account
	nextID  uint32
	changes uint64 // counts changes; saved: how many the file has
	saved   uint64
	changed chan struct{}

	saving sync.Mutex // one writer of the file at a time
	// nobody is hashed against for unknown names, so that they take as long
	// to refuse as wrong passwords.
	nobody *Account
}

// Open reads the store's file; a missing file is an empty store. An empty
// path keeps the accounts in memory only (tests).
func Open(path string, opt Options) (*Store, error) {
	if opt.Iterations == 0 {
		opt.Iterations = Iterations
	}
	if opt.Now == nil {
		opt.Now = time.Now
	}
	s := &Store{path: path, opt: opt, byKey: map[string]*Account{}, nextID: FirstID, changed: make(chan struct{}, 1)}
	nobody, err := s.make("", "")
	if err != nil {
		return nil, err
	}
	s.nobody = nobody
	if path == "" {
		return s, nil
	}
	data, err := os.ReadFile(path)
	if errors.Is(err, os.ErrNotExist) {
		return s, nil
	}
	if err != nil {
		return nil, err
	}
	var f file
	if err := json.Unmarshal(data, &f); err != nil {
		return nil, fmt.Errorf("%s: %w", path, err)
	}
	if f.Version != fileVersion {
		return nil, fmt.Errorf("%s: version %d, this program reads version %d", path, f.Version, fileVersion)
	}
	ids := map[uint32]bool{}
	for _, a := range f.Accounts {
		if a == nil || a.ID == 0 || a.Iterations <= 0 || len(a.Hash) != hashBytes || len(a.Salt) == 0 {
			return nil, fmt.Errorf("%s: an account is damaged", path)
		}
		k := key(a.Name)
		if s.byKey[k] != nil || ids[a.ID] {
			return nil, fmt.Errorf("%s: account %d is there twice", path, a.ID)
		}
		s.byKey[k], ids[a.ID] = a, true
		s.nextID = max(s.nextID, a.ID+1)
	}
	s.nextID = max(s.nextID, f.NextID)
	return s, nil
}

// make builds an account with a hashed password (slow).
func (s *Store) make(name, password string) (*Account, error) {
	a := &Account{Name: name, Created: s.opt.Now().UTC().Truncate(time.Second)}
	if err := a.setPassword(password, s.opt.Iterations); err != nil {
		return nil, err
	}
	return a, nil
}

func (a *Account) setPassword(password string, iterations int) error {
	salt := make([]byte, saltBytes)
	if _, err := rand.Read(salt); err != nil {
		return err
	}
	hash, err := pbkdf2.Key(sha256.New, password, salt, iterations, hashBytes)
	if err != nil {
		return err
	}
	a.Salt, a.Hash, a.Iterations = salt, hash, iterations
	return nil
}

func (a *Account) matches(password string) bool {
	hash, err := pbkdf2.Key(sha256.New, password, a.Salt, a.Iterations, hashBytes)
	return err == nil && subtle.ConstantTimeCompare(hash, a.Hash) == 1
}

func (s *Store) checkPassword(password string) error {
	if len(password) < s.opt.MinPasswordLength || len(password) > MaxPassword {
		return ErrBadPassword
	}
	return nil
}

// Register makes a new account (slow: call it outside of time-critical code).
func (s *Store) Register(name, password string) (Account, error) {
	if !ValidName(name) {
		return Account{}, ErrBadName
	}
	if err := s.checkPassword(password); err != nil {
		return Account{}, err
	}
	free := func() error {
		if s.byKey[key(name)] != nil {
			return ErrNameTaken
		}
		if s.opt.MaxAccounts > 0 && len(s.byKey) >= s.opt.MaxAccounts {
			return ErrFull
		}
		return nil
	}
	s.mu.Lock()
	err := free()
	s.mu.Unlock()
	if err != nil {
		return Account{}, err
	}
	a, err := s.make(name, password)
	if err != nil {
		return Account{}, err
	}
	a.LastSeen = day(s.opt.Now())
	s.mu.Lock()
	defer s.mu.Unlock()
	if err := free(); err != nil { // (somebody was faster)
		return Account{}, err
	}
	a.ID = s.nextID
	s.nextID++
	s.byKey[key(name)] = a
	s.touch()
	return *a, nil
}

// LogOn checks a name and password (slow).
func (s *Store) LogOn(name, password string) (Account, error) {
	if len(password) > MaxPassword {
		return Account{}, ErrWrongPassword
	}
	s.mu.Lock()
	known := s.byKey[key(name)]
	check := *s.nobody
	if known != nil {
		check = *known
	}
	s.mu.Unlock()
	if !check.matches(password) || known == nil {
		return Account{}, ErrWrongPassword
	}
	var renewed *Account
	if check.Iterations < s.opt.Iterations {
		renewed = &Account{}
		if err := renewed.setPassword(password, s.opt.Iterations); err != nil {
			renewed = nil
		}
	}
	s.mu.Lock()
	defer s.mu.Unlock()
	if s.byKey[key(name)] != known || subtle.ConstantTimeCompare(known.Hash, check.Hash) != 1 {
		return Account{}, ErrWrongPassword // removed or changed meanwhile
	}
	if renewed != nil {
		known.Salt, known.Hash, known.Iterations = renewed.Salt, renewed.Hash, renewed.Iterations
		s.touch()
	}
	if today := day(s.opt.Now()); !known.LastSeen.Equal(today) {
		known.LastSeen = today
		s.touch()
	}
	return *known, nil
}

// SetPassword gives an account a new password (slow).
func (s *Store) SetPassword(name, password string) error {
	if err := s.checkPassword(password); err != nil {
		return err
	}
	fresh := &Account{}
	if err := fresh.setPassword(password, s.opt.Iterations); err != nil {
		return err
	}
	s.mu.Lock()
	defer s.mu.Unlock()
	a := s.byKey[key(name)]
	if a == nil {
		return ErrUnknown
	}
	a.Salt, a.Hash, a.Iterations = fresh.Salt, fresh.Hash, fresh.Iterations
	s.touch()
	return nil
}

// Remove deletes an account; its player id is not given out again.
func (s *Store) Remove(name string) error {
	s.mu.Lock()
	defer s.mu.Unlock()
	if s.byKey[key(name)] == nil {
		return ErrUnknown
	}
	delete(s.byKey, key(name))
	s.touch()
	return nil
}

// List returns the accounts by id, without their hashes.
func (s *Store) List() []Account {
	s.mu.Lock()
	defer s.mu.Unlock()
	list := make([]Account, 0, len(s.byKey))
	for _, a := range s.byKey {
		c := *a
		c.Salt, c.Hash = nil, nil
		list = append(list, c)
	}
	sort.Slice(list, func(i, j int) bool { return list[i].ID < list[j].ID })
	return list
}

// Count is the number of accounts.
func (s *Store) Count() int {
	s.mu.Lock()
	defer s.mu.Unlock()
	return len(s.byKey)
}

func (s *Store) touch() {
	s.changes++
	select {
	case s.changed <- struct{}{}:
	default:
	}
}

// Save writes the file if something changed: first a new file beside it,
// then renamed over it, so a crash leaves the old or the new one.
func (s *Store) Save() error {
	if s.path == "" {
		return nil
	}
	s.saving.Lock()
	defer s.saving.Unlock()
	s.mu.Lock()
	if s.changes == s.saved {
		s.mu.Unlock()
		return nil
	}
	changes := s.changes
	f := file{Version: fileVersion, NextID: s.nextID}
	for _, a := range s.byKey {
		c := *a
		f.Accounts = append(f.Accounts, &c)
	}
	s.mu.Unlock()
	sort.Slice(f.Accounts, func(i, j int) bool { return f.Accounts[i].ID < f.Accounts[j].ID })
	data, err := json.MarshalIndent(f, "", " ")
	if err != nil {
		return err
	}
	if err := writeAtomically(s.path, append(data, '\n')); err != nil {
		return err
	}
	s.mu.Lock()
	s.saved = changes
	s.mu.Unlock()
	return nil
}

func writeAtomically(path string, data []byte) error {
	tmp, err := os.CreateTemp(filepath.Dir(path), filepath.Base(path)+".new-*") // (mode 0600)
	if err != nil {
		return err
	}
	_, err = tmp.Write(data)
	if err == nil {
		err = tmp.Sync()
	}
	if e := tmp.Close(); err == nil {
		err = e
	}
	if err == nil {
		err = os.Rename(tmp.Name(), path)
	}
	if err != nil {
		os.Remove(tmp.Name())
	}
	return err
}

// Run saves changes until stop is closed, then a last time. Several changes
// within `delay` are written together.
func (s *Store) Run(stop <-chan struct{}, delay time.Duration, failed func(error)) {
	save := func() bool {
		err := s.Save()
		if err != nil {
			failed(err)
		}
		return err == nil
	}
	for {
		select {
		case <-stop:
			save()
			return
		case <-s.changed:
		}
		select {
		case <-stop:
		case <-time.After(delay):
		}
		if !save() {
			// Tried again at the next change, or a while later.
			go func() {
				select {
				case <-stop:
				case <-time.After(10 * time.Second):
					s.mu.Lock()
					s.touch()
					s.mu.Unlock()
				}
			}()
		}
	}
}

func day(t time.Time) time.Time { return t.UTC().Truncate(24 * time.Hour) }
