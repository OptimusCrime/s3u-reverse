package roles

import (
	"fmt"
	"strconv"
	"strings"
	"sync"
)

// LogonPlan makes the first logon attempts fail in planned ways (server
// option -logon-plan; tools/check_lobby.py --logon-plan), so the client's
// error paths can be driven and compared: each CheckFileVersion (17) the
// index role gets starts the next attempt and takes the plan's next step;
// once the plan is used up every attempt is answered normally. The index
// and lobby roles run in their own goroutines and share it.
//
// Steps (re/lobby_protocol.md 3.3 for the client's handling):
//
//	hold        the index never answers the CheckFileVersion (the logon
//	            status dialog waits; its Cancel or its time-out ends it)
//	version     Result(8): the version is refused (CLobbySession::
//	            GetPatchInfos throws CLobbyClientError 10, text 0x90065)
//	no-servers  an empty LobbyServerList (GetLobbyServer throws
//	            CLobbyClientError 30, text 0x90062)
//	close-index the index server answers GetLobbyServerList by closing
//	            the connection (CloseConnection): the client's session
//	            marks its server connection lost (OnConnectionClosed), and
//	            GetLobbyServer builds its result from the empty list
//	refuse:N    the lobby answers the Logon with Result(N) instead of 102
//	            (N 1..6, 103..105, 109; never 7, which makes the client
//	            clear its serial and write its settings)
//	ok          a normal attempt
type LogonPlan struct {
	mu      sync.Mutex
	steps   []string
	next    int
	current string
}

// LogonStep names.
const (
	LogonHold       = "hold"
	LogonVersion    = "version"
	LogonNoServers  = "no-servers"
	LogonCloseIndex = "close-index"
	LogonRefuse     = "refuse"
	LogonOK         = "ok"
)

// ParseLogonPlan reads a comma-separated plan ("" = none).
func ParseLogonPlan(text string) (*LogonPlan, error) {
	plan := &LogonPlan{}
	if strings.TrimSpace(text) == "" {
		return plan, nil
	}
	for _, step := range strings.Split(text, ",") {
		step = strings.TrimSpace(step)
		switch {
		case step == LogonHold, step == LogonVersion, step == LogonNoServers, step == LogonCloseIndex, step == LogonOK:
		case strings.HasPrefix(step, LogonRefuse+":"):
			code, err := strconv.Atoi(strings.TrimPrefix(step, LogonRefuse+":"))
			if err != nil || code <= 0 || code == 7 || code == 102 || code == 8 || code == 9 {
				return nil, fmt.Errorf("logon plan: %q: refuse needs a refusal code (not 7: the client clears its serial)", step)
			}
		default:
			return nil, fmt.Errorf("logon plan: unknown step %q", step)
		}
		plan.steps = append(plan.steps, step)
	}
	return plan, nil
}

// Start begins the next attempt (a CheckFileVersion) and returns its step
// (LogonOK once the plan is used up).
func (lp *LogonPlan) Start() string {
	if lp == nil {
		return LogonOK
	}
	lp.mu.Lock()
	defer lp.mu.Unlock()
	lp.current = LogonOK
	if lp.next < len(lp.steps) {
		lp.current = lp.steps[lp.next]
		lp.next++
	}
	return lp.current
}

// Current is the step of the attempt under way.
func (lp *LogonPlan) Current() string {
	if lp == nil {
		return LogonOK
	}
	lp.mu.Lock()
	defer lp.mu.Unlock()
	if lp.current == "" {
		return LogonOK
	}
	return lp.current
}

// RefuseCode is the refusal code of a "refuse:N" step (0 for any other).
func RefuseCode(step string) uint32 {
	if !strings.HasPrefix(step, LogonRefuse+":") {
		return 0
	}
	code, _ := strconv.Atoi(strings.TrimPrefix(step, LogonRefuse+":"))
	return uint32(code)
}
