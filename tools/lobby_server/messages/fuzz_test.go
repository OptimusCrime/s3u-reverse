package messages

import (
	"testing"

	"s3re/lobbyserver/protocol"
)

// FuzzMessage: every message reader takes any bytes without a panic.
func FuzzMessage(f *testing.F) {
	for id := range 40 {
		f.Add(uint8(id), make([]byte, 3*id))
	}
	f.Fuzz(func(t *testing.T, id uint8, p []byte) {
		_ = Describe(protocol.Message{ID: id, Payload: p}, DescribeOptions{})
		_, _ = UnpackLogon(p)
		if m, err := UnpackAddGroupToGroup2(p); err == nil {
			m.Pack()
		}
		_, _ = UnpackUpdateGroup(p)
		_, _ = UnpackChatMessage2(p)
		_, _ = UnpackChatCommand(p)
		_, _ = UnpackJoinGroup(p)
		_, _ = UnpackGameStatus(p)
		_, _ = UnpackAddGroupToGroupAny(p)
	})
}
