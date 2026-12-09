// Package protocol implements the framing and connection layer of the Blue
// Byte lobby protocol as the S3.EXE client speaks it (Lobby::CLobbyProtocol,
// Lobby::priv::CPlayerProtocol, Dirk\protocol.cpp; facts and addresses in
// re/lobby_protocol.md section 2).
//
// A datagram is a block: messages one after the other, nothing else. A
// message is a 4-byte header (id, 0, little-endian total size including the
// header) and its payload. A guaranteed block starts with a MessageId (id 2)
// message carrying the block's sequence number.
package protocol

import (
	"encoding/binary"
	"fmt"
)

// Ids of the protocol messages (handled by CLobbyProtocol::HandleBlockMessages
// 0x6079d0 before any lobby dispatch).
const (
	IDAcknowledge   uint8 = 0   // CLMAcknowledgeMessages: dword list of block ids received
	IDMinMissingAck uint8 = 1   // CLMMinMissingAcknowledge: dword v, "forget acks below v"
	IDMessageID     uint8 = 2   // CLMMessageId: dword block sequence number
	IDClose         uint8 = 3   // CLMCloseConnection: no payload
	IDAdjustTimeout uint8 = 254 // CLMAdjustConnectionTimeout: dword ms
	IDOpen          uint8 = 255 // CLMOpenConnection: dword nonce, only in block 1
)

// HeaderSize is the size of a message header.
const HeaderSize = 4

// MaxBlockSize is the largest datagram the client builds or accepts
// (CLMMessageBlock::GetSize 0x601550: data.Length () <= USHRT_MAX).
const MaxBlockSize = 0xffff

// Message is one protocol or lobby message: its id and payload (the header
// is rebuilt when it is encoded).
type Message struct {
	ID      uint8
	Payload []byte
}

// Size is the message's size on the wire, header included.
func (m Message) Size() int { return HeaderSize + len(m.Payload) }

// AppendTo appends the message's wire bytes to b.
func (m Message) AppendTo(b []byte) []byte {
	size := m.Size()
	b = append(b, m.ID, 0, byte(size), byte(size>>8))
	return append(b, m.Payload...)
}

// Bytes returns the message's wire bytes.
func (m Message) Bytes() []byte { return m.AppendTo(nil) }

// DwordMessage builds a message whose payload is one dword.
func DwordMessage(id uint8, v uint32) Message {
	return Message{ID: id, Payload: binary.LittleEndian.AppendUint32(nil, v)}
}

// Dword reads a payload of exactly one dword
// (CLMGeneric::GetDwordPayload 0x6038f0: GetSize () == 4 + 4).
func (m Message) Dword() (uint32, error) {
	if len(m.Payload) != 4 {
		return 0, fmt.Errorf("message %d: payload %d bytes, want 4", m.ID, len(m.Payload))
	}
	return binary.LittleEndian.Uint32(m.Payload), nil
}

// DwordList reads the whole payload as dwords (ReadDwordList 0x603580: the
// length must be a multiple of 4).
func (m Message) DwordList() ([]uint32, error) {
	if len(m.Payload)%4 != 0 {
		return nil, fmt.Errorf("message %d: payload %d bytes, not a multiple of 4", m.ID, len(m.Payload))
	}
	out := make([]uint32, 0, len(m.Payload)/4)
	for i := 0; i < len(m.Payload); i += 4 {
		out = append(out, binary.LittleEndian.Uint32(m.Payload[i:]))
	}
	return out, nil
}

// ParseBlock splits a datagram into its messages, MessageId messages
// included (CLMMessageBlock::GetMessages 0x601810 drops them; callers here
// need them). Errors mirror the client's data errors: a header that does not
// fit, a size below 4, or a size that runs past the datagram.
func ParseBlock(data []byte) ([]Message, error) {
	var msgs []Message
	for pos := 0; pos < len(data); {
		if len(data)-pos < HeaderSize {
			return msgs, fmt.Errorf("no room for a header at %d of %d", pos, len(data))
		}
		size := int(binary.LittleEndian.Uint16(data[pos+2:]))
		if size < HeaderSize {
			return msgs, fmt.Errorf("message at %d: size %d below the header", pos, size)
		}
		if pos+size > len(data) {
			return msgs, fmt.Errorf("message at %d: size %d runs past the block (%d bytes)", pos, size, len(data))
		}
		payload := make([]byte, size-HeaderSize)
		copy(payload, data[pos+HeaderSize:pos+size])
		msgs = append(msgs, Message{ID: data[pos], Payload: payload})
		pos += size
	}
	return msgs, nil
}

// EncodeBlock concatenates messages into one datagram.
func EncodeBlock(msgs []Message) []byte {
	var b []byte
	for _, m := range msgs {
		b = m.AppendTo(b)
	}
	return b
}

// FirstMessageID returns the block's sequence number: the dword of a
// leading MessageId message, else 0 (unguaranteed block)
// (CLMMessageBlock::FirstMessageId 0x601d70).
func FirstMessageID(msgs []Message) (uint32, error) {
	if len(msgs) == 0 || msgs[0].ID != IDMessageID {
		return 0, nil
	}
	return msgs[0].Dword()
}

// OnlyAcks reports whether every message except MessageIds is an
// acknowledgement (id 0) or a min-missing-ack (id 1)
// (Lobby_MessagesHaveOnlyIds0And1 0x608080; true for an empty list). Such a
// block is not sequenced on receipt.
func OnlyAcks(msgs []Message) bool {
	for _, m := range msgs {
		if m.ID != IDMessageID && m.ID != IDAcknowledge && m.ID != IDMinMissingAck {
			return false
		}
	}
	return true
}
