package roles

import (
	"s3re/lobbyserver/messages"
	"s3re/lobbyserver/protocol"
)

// BannerImageBase is the image id of the first banner; each later answer
// counts up, so the client sees a new banner every time (CLobbyDialog::
// ShowServerInfo 0x448d20 downloads one only when {id, value, name}
// differs from the one shown).
const BannerImageBase uint32 = 7000

// imageList answers a GetImageList (29). The client asks for it when it
// joins a group with flag 0x4000000 (OnAddGroupToGroup 0x5d2790); with
// -banner only the server page (group 1) has the flag. The answer lists a
// first image (never fetched by the client) and the banner last, which is
// the one the lobby dialog takes (CLobbyDialog::OnIdle 0x4465e0, state 1:
// the server page group's last image record).
func (lb *Lobby) imageList(p *protocol.Peer, m protocol.Message) {
	pl := lb.player(p, "GetImageList")
	if pl == nil {
		return
	}
	r := messages.NewReader(m.Payload)
	group := r.Dword()
	if r.Err() != nil {
		lb.note(p, "GetImageList not understood (%v); not answered", r.Err())
		return
	}
	g := lb.groups[group]
	if g == nil || len(lb.Banners) == 0 || group != GroupServerPage {
		lb.note(p, "player %d: GetImageList for group %d; no images", pl.ID, group)
		p.Send(messages.ImageList{Group: group}.Pack())
		return
	}
	n := lb.banners
	lb.banners++
	url := lb.Banners[n%len(lb.Banners)]
	images := []messages.Image{
		{ID: 1, Value: 0, Name: "ftp://127.0.0.1/banners/never-fetched.png"},
		{ID: BannerImageBase + uint32(n), Value: uint32(n + 1), Name: url},
	}
	p.Send(messages.ImageList{Group: group, Images: images}.Pack())
	lb.note(p, "player %d: banner %d for group %d: %s", pl.ID, n+1, group, url)
}
