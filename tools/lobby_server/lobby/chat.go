package lobby

import (
	"fmt"
	"strings"
	"time"

	"s3re/lobbyserver/accounts"
	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

const flagWhisper uint32 = 1

// copyTime is how long the same line again is a copy of the one before.
const copyTime = 1500 * time.Millisecond

// chat passes a player's line on (relayed chat, Config.DirectChat false).
//
// The client sends a line to the address of every member of the channel
// (CLobbySession::SendChatMessage 0x5c62b0). All members are listed at our
// address, so the line arrives once per member: the first counts. The
// members get it as the same message (30) with the sender's id; the client
// takes it from any address as long as the sender is in the group. The
// sender shows its own line itself.
//
// A whisper arrives once, and nothing in it says for whom: only with one
// other member it is clear. The server's own /tell does it otherwise.
func (lb *Lobby) chat(pl *player, m protocol.Message) error {
	c, err := messages.UnpackChatMessage2(m.Payload)
	if err != nil {
		return err
	}
	g := lb.groups[c.Group]
	if lb.cfg.DirectChat || c.Player != pl.id || !pl.in(g) || !g.chat {
		return nil
	}
	line := chatLine{c.Group, c.Flags, c.Text, lb.now}
	last := pl.last
	last.at = lb.now
	if last == line && lb.now.Sub(pl.last.at) < copyTime {
		return nil
	}
	pl.last = line
	text := clean(c.Text, maxChatText)
	if text == "" || !lb.mayWrite(pl) {
		return nil
	}
	if c.Flags&flagWhisper != 0 && len(g.members) != 2 {
		if len(g.members) > 2 {
			lb.say(pl, "Whispers don't work here. Write: /tell NAME: text")
		}
		return nil
	}
	lb.counts.ChatLines++
	out := messages.ChatMessage2{Group: g.id, Player: pl.id, Flags: c.Flags & flagWhisper, Text: text}.Pack()
	for _, o := range g.members {
		if o != pl {
			o.send(out)
		}
	}
	return nil
}

func (lb *Lobby) mayWrite(pl *player) bool {
	if pl.lines.take(lb.now, linesPerSecond, lineBurst) {
		pl.muted = false
		return true
	}
	if !pl.muted {
		pl.muted = true
		lb.say(pl, "You write too fast: this line was not sent.")
	}
	return false
}

// say shows server lines ("[Server]: ...") to one player, in the chat group
// it is in (none: not shown; the client shows chat only there).
func (lb *Lobby) say(pl *player, lines ...string) {
	for _, g := range pl.groups {
		if !g.chat {
			continue
		}
		texts := make([]string, len(lines))
		for i, l := range lines {
			texts[i] = accounts.ToGame(l)
		}
		pl.send(messages.ChatCommandResponse{Group: g.id, Texts: texts}.Pack())
		return
	}
}

// command answers a ChatCommand (34): a line starting with "/" that the
// client doesn't handle itself (it knows /ignore, /unignore, /chatlog,
// /whisper, /w and /msg).
func (lb *Lobby) command(pl *player, m protocol.Message) error {
	c, err := messages.UnpackChatCommand(m.Payload)
	if err != nil {
		return err
	}
	if !lb.mayWrite(pl) {
		return nil
	}
	word, rest, _ := strings.Cut(strings.TrimSpace(clean(c.Text, maxChatText)), " ")
	rest = strings.TrimSpace(rest)
	word = strings.ToLower(word)
	if pl.admin {
		switch word {
		case "/kick":
			if o, _ := lb.playerIn(rest); o != nil {
				lb.kick(o, "removed by an administrator")
				lb.say(pl, "Done.")
			} else {
				lb.say(pl, "Nobody of that name is here.")
			}
			return nil
		case "/announce":
			if rest != "" {
				lb.Announce(accounts.FromGame(rest))
			}
			return nil
		}
	}
	switch word {
	case "/who":
		lb.say(pl, fmt.Sprintf("%d players, %d games being set up.", len(lb.players), lb.openGames()))
	case "/tell":
		o, text := lb.playerIn(rest)
		switch {
		case o == nil:
			lb.say(pl, "Nobody of that name is here. Write: /tell NAME: text")
		case text != "":
			lb.say(o, fmt.Sprintf("%s tells you: %s", accounts.FromGame(pl.name), accounts.FromGame(text)))
			lb.say(pl, fmt.Sprintf("To %s: %s", accounts.FromGame(o.name), accounts.FromGame(text)))
		}
	case "/password":
		words := strings.Fields(rest)
		if len(words) != 2 {
			lb.say(pl, "Write: /password OLD NEW (without spaces in them)")
			return nil
		}
		name := accounts.FromGame(pl.name)
		if !lb.hasher.add(&job{player: pl, run: func(s *accounts.Store) (accounts.Account, bool, error) {
			if _, err := s.LogOn(name, words[0]); err != nil {
				return accounts.Account{}, false, err
			}
			return accounts.Account{}, false, s.SetPassword(name, words[1])
		}}) {
			lb.say(pl, "Try again later.")
		}
	default:
		help := []string{"/who: how many are here", "/tell NAME: text: only for one player", "/password OLD NEW: another password",
			"/ignore NAME, /unignore NAME, /chatlog"}
		if pl.admin {
			help = append(help, "/kick NAME, /announce TEXT")
		}
		lb.say(pl, help...)
	}
	return nil
}

// playerIn finds the player whose name text starts with (names can have
// spaces: the longest one that fits), and what follows after an optional colon.
func (lb *Lobby) playerIn(text string) (*player, string) {
	var found *player
	lower := accounts.Key(accounts.FromGame(text))
	for _, pl := range lb.players {
		name := accounts.Key(accounts.FromGame(pl.name))
		after, ok := strings.CutPrefix(lower, name)
		if ok && (after == "" || after[0] == ' ' || after[0] == ':') && (found == nil || len(pl.name) > len(found.name)) {
			found = pl
		}
	}
	if found == nil {
		return nil, ""
	}
	return found, strings.TrimSpace(strings.TrimPrefix(text[len(found.name):], ":"))
}
