package roles

import (
	"net/netip"
	"testing"

	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

func getImageList(group uint32) protocol.Message {
	var w messages.Writer
	w.Dword(group)
	return protocol.Message{ID: messages.IDGetImageList, Payload: w.Bytes()}
}

func TestLobbyBanners(t *testing.T) {
	x := newLobbyHarness(t)
	x.lb.Banners = []string{"ftp://127.0.0.1/banners/a.png", "ftp://127.0.0.1/banners/b.png"}
	a := netip.MustParseAddrPort("127.0.0.1:3343")
	x.logon(a, "Alice")
	x.take(a)
	// The server page asks for its image list (flag 0x4000000).
	x.send(a, join(GroupServerPage, 1, 3343))
	expect(t, "join server page", x.take(a),
		`AddGroupToGroup(15) parent=0 group=1 flags=0x4000000 d=0 texts=["s3re" "s3re test lobby server" ""]`)
	x.send(a, getImageList(GroupServerPage))
	expect(t, "first banner", x.take(a),
		`ImageList(28) group=1 images=[{1 0 "ftp://127.0.0.1/banners/never-fetched.png"} {7000 1 "ftp://127.0.0.1/banners/a.png"}]`)
	x.send(a, getImageList(GroupServerPage))
	expect(t, "second banner", x.take(a),
		`ImageList(28) group=1 images=[{1 0 "ftp://127.0.0.1/banners/never-fetched.png"} {7001 2 "ftp://127.0.0.1/banners/b.png"}]`)
	// Other groups have no images.
	x.send(a, getImageList(GroupZones))
	expect(t, "zones", x.take(a), `ImageList(28) group=2 images=[]`)
}
