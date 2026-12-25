package accounts

import "strings"

// Names come from the game as Latin-1 (Windows-1252) bytes. In the file and
// everywhere in this program's own code they are UTF-8.

// FromGame converts a game text.
func FromGame(s string) string {
	var b strings.Builder
	for i := 0; i < len(s); i++ {
		b.WriteRune(rune(s[i]))
	}
	return b.String()
}

// ToGame converts back; what Latin-1 lacks becomes '?'.
func ToGame(s string) string {
	b := make([]byte, 0, len(s))
	for _, r := range s {
		if r > 0xff {
			r = '?'
		}
		b = append(b, byte(r))
	}
	return string(b)
}

const (
	minName = 2
	maxName = 20
)

// ValidName says whether a player may have this name (UTF-8): 2 to 20
// printable Latin-1 characters without spaces at the ends, and none that
// the game's own chat commands ("/whisper NAME: text") or its "[Server]"
// lines need.
func ValidName(name string) bool {
	n := 0
	last := rune(' ')
	for _, r := range name {
		n++
		if r < 0x20 || r >= 0x7f && r <= 0xa0 || r == 0xad || r > 0xff || strings.ContainsRune(`:[]/"\<>`, r) {
			return false
		}
		if r == ' ' && last == ' ' { // at the start or twice
			return false
		}
		last = r
	}
	if n < minName || n > maxName || last == ' ' {
		return false
	}
	switch key(name) {
	case "server", "admin", "administrator", "moderator", "system":
		return false
	}
	return true
}

// key is what makes two names the same: upper and lower case don't differ.
func key(name string) string { return strings.ToLower(name) }

// Key is key for other packages (bans, administrators).
func Key(name string) string { return key(name) }
