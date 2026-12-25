package roles

import (
	"fmt"
	"strings"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// The lobby's answers to chat commands, and the test commands that make the
// server send what the client's other lobby features handle (chat from
// other users, group updates, server page data, rich player records,
// private chats). Test equipment: the original servers' commands are not
// known; ours exist so tools/check_lobby.py can drive the client's
// handlers in a fixed order (the client's action triggers the server's
// messages). re/lobby_protocol.md 3.4 "Features".

// Test command words (after "/s3re ", case-insensitive).
const (
	// CommandChat: chat lines to the command's group from the server's
	// member: Message11, ChatMessage2, ChatMessage2 whispered.
	CommandChat = "chat"
	// CommandGroups: a visible subgroup (ExtraGroupID) in the command's
	// group, then its updates (25, 33, 26), the group's id list (20) and
	// image list (28), the server numbers (27) and an unrequested text
	// message (21).
	CommandGroups = "groups"
	// CommandUngroup: the subgroup removed again (16).
	CommandUngroup = "ungroup"
	// CommandPlayers: two players added to the command's group with the
	// rich records 37 and 38 (at the server's address, so chat to them
	// reaches us and never a closed port).
	CommandPlayers = "players"
	// CommandUnplayers: both removed again (13).
	CommandUnplayers = "unplayers"
	// CommandInvite: the bot (the peer role) asks the client for a
	// private chat (needs the server option -features).
	CommandInvite = "invite"
	// CommandBad: the bot sends a message id the client never accepts.
	CommandBad = "bad"
	// CommandPrivate: the server's member answers to a private chat it was
	// asked for: a private chat line (ChatMessage2 with group 0).
	CommandPrivate = "private"
	// CommandVanish: after the answer the server closes the lobby role's
	// socket (Lobby.Vanish): the client's next datagram to it finds the
	// port closed (on Windows its next receive fails with WSAECONNRESET:
	// the client's lost-connection path, CLobbySession::
	// ReportConnectionError 0x5c4fe0).
	CommandVanish = "vanish"
	// CommandSpam: "/s3re spam N" (1..200): N chat lines (Message11) from
	// the server's member, so the client's chat backlog (kept while its
	// chat log is off) passes its 100 lines (AddChatMessage's removeAt).
	CommandSpam = "spam"
	// CommandSync: a chat line (Message11) to a group the client never
	// joined (UnjoinedGroupID) on the lobby connection: the client's
	// ASSERT(vJoinedGroups.contains ...) throws a CSyncError, and for the
	// known player the rest of the block is held back
	// (CPlayerProtocol::HoldBackMessagesFrom): later server messages are
	// held back too, so it ends a script.
	CommandSync = "sync"
	// CommandSyncBot: the same chat line from the bot (its own connection).
	CommandSyncBot = "syncbot"
	// CommandKickBot: the bot removed from the command's group (13; the
	// server's bookkeeping unchanged): a private chat with it in that
	// group is closed (OnRemovePlayerFromGroup, "PrivateChat partner left").
	CommandKickBot = "kickbot"
	// CommandAddBot: the bot added to the command's group again (12).
	CommandAddBot = "addbot"
	// CommandKickMe: "/s3re kickme [GROUP] [sync]": the client's own
	// player removed from GROUP (default: the command's group; 13, the
	// server's bookkeeping unchanged): the client drops the group, then
	// (OnRemovePlayerFromGroup 0x5d6af0) the private chats of the group
	// that now sits at the dropped one's index. With "sync" the
	// CommandSync line follows in the same burst.
	CommandKickMe = "kickme"
	// CommandJoinExtra: AddGroupToGroup(0, ExtraJoinedGroupID): the client
	// takes the group into its joined groups (the server's bookkeeping
	// unchanged; its id sorts before the chat channels).
	CommandJoinExtra = "joinextra"
)

// The test game (the record and data of a game a host's client created,
// build/x86/multiplayer/original-server.log 2026-12-10: 2 players, map
// "\\Random").
var (
	testGameGUID  = [16]byte{0xc9, 0xea, 0xfa, 0x38, 0xdc, 0xe1, 0x79, 0x43, 0xa6, 0xc7, 0x8f, 0xc0, 0xa8, 0x3b, 0x69, 0x8d}
	testGameData  = []byte{0, 0, 0x18, 0, 2, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0x5c, 'R', 'a', 'n', 'd', 'o', 'm', 0}
	testGameFlags = uint32(0x840401)
)

// Ids and names the test commands use (outside the default tree's ids).
const (
	TestClanID                = 42
	TestClanText              = "BB"
	ExtraGroupID       uint32 = 1999
	RichPlayer37       uint32 = 777
	RichPlayer38       uint32 = 778
	TestTextID         uint32 = 4711
	UnjoinedGroupID    uint32 = 77777
	ExtraJoinedGroupID uint32 = 500
	CommandPrefix             = "/s3re "
)

// chatCommand answers a ChatCommand (34): "/s3re <word>" runs a test
// command; any other command is answered with a ChatCommandResponse (35)
// echoing it (the client shows each text as a "[Server]" line).
func (lb *Lobby) chatCommand(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "ChatCommand")
	if pl == nil {
		return
	}
	c, err := messages.UnpackChatCommand(m.Payload)
	if err != nil {
		lb.note(p, "ChatCommand not understood (%v)", err)
		return
	}
	g := lb.groups[c.Group]
	if g == nil || !g.has(pl) {
		lb.note(p, "player %d: command in group %d, not a member; not answered", pl.ID, c.Group)
		return
	}
	word := strings.ToLower(strings.TrimSpace(c.Text))
	if !strings.HasPrefix(word, CommandPrefix) {
		p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"Unknown command " + c.Text, "Try /s3re chat"}}.Pack())
		lb.note(p, "player %d: command %s answered", pl.ID, messages.Text(c.Text))
		return
	}
	word = strings.TrimSpace(strings.TrimPrefix(word, CommandPrefix))
	from := ServerMemberID
	// "groups" takes the message ids to send (default: all).
	args := strings.Fields(word)
	word = args[0]
	parts := map[string]bool{}
	for _, a := range args[1:] {
		parts[a] = true
	}
	want := func(id string) bool { return len(parts) == 0 || parts[id] }
	switch word {
	case CommandChat:
		p.Send(messages.ChatMessage11{Group: g.ID, Player: from, Text: "Line through message 11"}.Pack())
		p.Send(messages.ChatMessage2{Group: g.ID, Player: from, Text: "Line through message 30"}.Pack())
		p.Send(messages.ChatMessage2{Group: g.ID, Player: from, Flags: 1, Text: "Whispered through message 30"}.Pack())
	case CommandGroups:
		addr := messages.SockAddr{Family: 2, Addr: lb.ServerAddr}
		if want("15") {
			// The channel's subgroups are its games (the dialog's game list
			// reads their record and data: a plain AddGroupToGroup subgroup
			// without them ends the menu thread with an exception, seen
			// 2026-12-11): a game as a host's client describes one.
			p.Send(messages.AddGroupToGroup2{Parent: g.ID, Group: ExtraGroupID, Flags: testGameFlags, D: 2,
				Text1: "Extra", Entry: messages.GroupEntry{Addr: addr, GUID: testGameGUID, Version: 160,
					Build1: 0x3c44fe57, Build2: 0x3d439f21, Value40: 1, Value44: 1}, Data: testGameData}.Pack())
		}
		if want("25") {
			p.Send(messages.UpdateGroup{Group: ExtraGroupID, B: 1, C: 2, D: 3, Text1: "Extra (25)", Text2: "updated", Text3: "t3",
				Info: messages.GroupInfo{Addr: addr, GUID: testGameGUID, A: 160, B: 0x11, C: 0x22}, Data: testGameData}.Pack())
		}
		if want("33") {
			p.Send(messages.GroupUpdate2{Group: ExtraGroupID, B: 4, C: 5, D: 6, Text1: "Extra (33)", Text2: "updated again", Text3: "",
				Entry: messages.GroupEntry{Addr: addr, GUID: testGameGUID, Version: 160, Build1: 0x33, Build2: 0x44, Value40: 1, Value44: 2},
				Data:  testGameData}.Pack())
		}
		if want("26") {
			p.Send(messages.GroupSettings{Group: ExtraGroupID, A: 7, B: 8, C: 1}.Pack())
		}
		if want("20") {
			p.Send(messages.IDList{Group: g.ID, IDs: []uint32{30, 10, 20}}.Pack())
		}
		if want("28") {
			p.Send(messages.ImageList{Group: g.ID, Images: []messages.Image{{ID: 1, Value: 2, Name: "first.png"},
				{ID: 3, Value: 4, Name: "second.png"}}}.Pack())
		}
		if want("27") {
			p.Send(messages.ServerNumbers{Values: [6]uint32{11, 12, 13, 14, 15, 16}}.Pack())
		}
		if want("21") {
			p.Send(messages.TextMessage{ID: TestTextID, Text: "Not asked for", Args: []string{"a", "b"}}.Pack())
		}
	case CommandUngroup:
		p.Send(messages.RemoveGroupFromGroup{Parent: g.ID, Group: ExtraGroupID}.Pack())
	case CommandPlayers:
		addr := messages.SockAddr{Family: 2, Addr: lb.ServerAddr}
		p.Send(messages.AddPlayerToGroupRich{Group: g.ID, Player: RichPlayer37, Addr: addr, Name: "Rich37", TextB: "b37",
			Count: 3, TextC: "BB"}.Pack())
		p.Send(messages.AddPlayerToGroupRich{Group: g.ID, Player: RichPlayer38, Addr: addr, Name: "Rich38", TextB: "b38",
			Count: 4, TextC: "c38", Count2: 1, With38: true}.Pack())
	case CommandUnplayers:
		p.Send(messages.RemovePlayerFromGroup{Group: g.ID, Player: RichPlayer37}.Pack())
		p.Send(messages.RemovePlayerFromGroup{Group: g.ID, Player: RichPlayer38}.Pack())
	case CommandInvite:
		if lb.Bot == nil {
			p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"no bot (server option -features)"}}.Pack())
			lb.note(p, "player %d: test command invite without a bot", pl.ID)
			return
		}
		lb.Bot.Invite(p.Addr, g.ID)
	case CommandBad:
		// "/s3re bad N": the bot sends message id N (one the client never
		// accepts: a data error, the bot's connection closed).
		if lb.Bot == nil || len(args) != 2 {
			p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"bad needs a bot and an id"}}.Pack())
			lb.note(p, "player %d: test command bad not run", pl.ID)
			return
		}
		var id int
		if _, err := fmt.Sscanf(args[1], "%d", &id); err != nil || id <= 0 || id > 255 {
			p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"bad: no id"}}.Pack())
			lb.note(p, "player %d: test command bad without an id", pl.ID)
			return
		}
		lb.Bot.Bad(p.Addr, uint8(id))
	case CommandSpam:
		var n int
		if len(args) != 2 {
			n = 0
		} else if _, err := fmt.Sscanf(args[1], "%d", &n); err != nil {
			n = 0
		}
		if n <= 0 || n > 200 {
			p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"spam: no count"}}.Pack())
			lb.note(p, "player %d: test command spam without a count", pl.ID)
			return
		}
		for i := 1; i <= n; i++ {
			p.Send(messages.ChatMessage11{Group: g.ID, Player: from, Text: fmt.Sprintf("Spam line %d", i)}.Pack())
		}
	case CommandSync:
		p.Send(messages.ChatMessage11{Group: UnjoinedGroupID, Player: from, Text: "Line to a group never joined"}.Pack())
	case CommandSyncBot:
		if lb.Bot == nil {
			p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"no bot (server option -features)"}}.Pack())
			lb.note(p, "player %d: test command syncbot without a bot", pl.ID)
			return
		}
		lb.Bot.Sync(p.Addr, UnjoinedGroupID)
	case CommandKickBot, CommandAddBot:
		if lb.bot == nil {
			p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"no bot (server option -features)"}}.Pack())
			lb.note(p, "player %d: test command %s without a bot", pl.ID, word)
			return
		}
		if word == CommandKickBot {
			p.Send(messages.RemovePlayerFromGroup{Group: g.ID, Player: lb.bot.ID}.Pack())
		} else {
			p.Send(addPlayer(g.ID, lb.bot))
		}
	case CommandJoinExtra:
		p.Send(messages.AddGroupToGroup{Parent: 0, Group: ExtraJoinedGroupID, Text1: "Extra joined", Text2: "s3re"}.Pack())
	case CommandKickMe:
		kick := g.ID
		for _, a := range args[1:] {
			var id uint32
			if _, err := fmt.Sscanf(a, "%d", &id); err == nil {
				kick = id
			}
		}
		p.Send(messages.RemovePlayerFromGroup{Group: kick, Player: pl.ID}.Pack())
		if parts["sync"] {
			p.Send(messages.ChatMessage11{Group: UnjoinedGroupID, Player: from, Text: "Line to a group never joined"}.Pack())
		}
	case CommandPrivate:
		// The partner's line in the private chat the client opened with our
		// member (privateChat); the client requires the sender to be the
		// chat's address and the player its partner.
		p.Send(messages.ChatMessage2{Group: 0, Player: from, Text: "Private line from the server"}.Pack())
	case CommandVanish:
		if lb.Vanish == nil {
			p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"vanish: not available"}}.Pack())
			lb.note(p, "player %d: test command vanish not available", pl.ID)
			return
		}
		lb.Vanish()
	default:
		p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"Unknown test command " + word}}.Pack())
		lb.note(p, "player %d: unknown test command %s", pl.ID, messages.Text(word))
		return
	}
	p.Send(messages.ChatCommandResponse{Group: g.ID, Texts: []string{"done: " + strings.Join(args, " ")}}.Pack())
	lb.note(p, "player %d: test command %s in group %d", pl.ID, messages.Text(word), g.ID)
}

// privateChat answers a client's AddGroupToGroup (15) to the server's
// address: CLobbySession::OpenPrivateChat 0x5cb0b0 sends it to the chosen
// partner's address (here our chat member's), parent = the group, group 0.
// Our member accepts: Result(100, member id) (OnResult 0x5cd820: the
// private chat with that partner, whose address must be the sender, is
// accepted).
func (lb *Lobby) privateChat(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "AddGroupToGroup")
	if pl == nil {
		return
	}
	r, err := messages.UnpackAddGroupToGroupAny(m.Payload)
	if err != nil {
		lb.note(p, "AddGroupToGroup not understood (%v)", err)
		return
	}
	if r.Group != 0 || lb.server == nil {
		lb.note(p, "player %d: AddGroupToGroup %d in %d (not a private chat request); not answered", pl.ID, r.Group, r.Parent)
		return
	}
	p.Send(messages.Result{Code: ResultPrivateChatAccepted, Value: ServerMemberID}.Pack())
	lb.note(p, "player %d asks member %d for a private chat in group %d: accepted", pl.ID, ServerMemberID, r.Parent)
}

// ResultPrivateChatAccepted / Refused answer a private chat request
// (CLobbySession::AnswerPrivateChat 0x5ca210 sends them peer to peer).
const (
	ResultPrivateChatAccepted uint32 = 100
	ResultPrivateChatRefused  uint32 = 101
)

// The message board's test themes (MessageBoard). The board page
// (CLobbyManager state 6) lists the visible subgroups of the theme group
// it switches to: CLobbyManager::Update 0x4532f0 looks among the board's
// (group 4) subgroups for the one named "MessageThemes<language>" (seven
// names, fallback "MessageThemesEnglish") and joins it; the dialog's group
// page then lists that group's subgroups (the topics, +0x5de0), and a
// topic chosen there (CLobbyDialog::OnGroupListCell 0x445d30) is joined
// too: its id list (IdList 20) gives the texts the page shows, each asked
// for with GetTextMessage (22) (2026-12-11; re/lobby_protocol.md 3.4).
const (
	GroupThemesEnglish uint32 = 4001 // "MessageThemesEnglish"
	GroupThemesGerman  uint32 = 4002 // "MessageThemesGerman"
	GroupFirstTopic    uint32 = 4101 // the English themes' topics: 4101, 4102; the German one 4201
	FirstThemeText     uint32 = 7001
	FirstServerText    uint32 = 0x91
)

// MessageBoardGroups adds the test themes below the message board of
// groups (the default tree) and returns the new groups.
func MessageBoardGroups(groups []*Group) []*Group {
	for _, g := range groups {
		if g.ID == GroupServerPage {
			// The server page's own texts (CLobbyManager::Update 0x4532f0, state 1:
			// text 0x91 or 0x92 is shown first, by language).
			g.IDs = []uint32{FirstServerText, FirstServerText + 1}
		}
		if g.ID == GroupMessageBoard {
			g.Children = append(g.Children, GroupThemesEnglish, GroupThemesGerman)
		}
	}
	texts := []uint32{FirstThemeText, FirstThemeText + 1, FirstThemeText + 2}
	return []*Group{
		{ID: GroupThemesEnglish, Name: "MessageThemesEnglish", Text: "English themes",
			Children: []uint32{GroupFirstTopic, GroupFirstTopic + 1}},
		{ID: GroupThemesGerman, Name: "MessageThemesGerman", Text: "German themes", Children: []uint32{GroupFirstTopic + 100}},
		{ID: GroupFirstTopic, Name: "Topic one", Text: "First topic", IDs: texts},
		{ID: GroupFirstTopic + 1, Name: "Topic two", Text: "Second topic", IDs: []uint32{FirstThemeText + 10}},
		{ID: GroupFirstTopic + 100, Name: "Thema", Text: "Deutsches Thema", IDs: texts},
	}
}

// textMessage answers GetTextMessage (22: a text id) with TextMessage
// (21: the id, a text, its arguments); the client stores it when the id is
// the one it asked for (OnTextMessage 0x5d8270).
func (lb *Lobby) textMessage(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "GetTextMessage")
	if pl == nil {
		return
	}
	r := messages.NewReader(m.Payload)
	id := r.Dword()
	if r.Err() != nil {
		lb.note(p, "GetTextMessage not understood (%v); not answered", r.Err())
		return
	}
	p.Send(messages.TextMessage{ID: id, Text: fmt.Sprintf("Message %d", id), Args: []string{"first line", "second line"}}.Pack())
	lb.note(p, "player %d: text %d sent", pl.ID, id)
}
