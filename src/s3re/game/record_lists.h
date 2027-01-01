#pragma once

// The lists of the world's settlers and piles (idle settlers per type, an area's piles per goods, ...): each record holds the
// numbers of the next and the previous one, 0 for none, and the list's owner that of the first one.

#include <cstdint>

namespace s3re::game {

// Takes a record out of the list that starts at `head`. (Its own links stay.)
template <typename Record>
void Unlink(Record* records, std::uint16_t& head, const Record& record) {
    if (record.prev != 0) {
        records[record.prev].next = record.next;
    } else {
        head = record.next;
    }
    if (record.next != 0) {
        records[record.next].prev = record.prev;
    }
}

// Puts a record at the front of the list that starts at `head`.
template <typename Record>
void PushFront(Record* records, std::uint16_t& head, std::uint32_t number) {
    records[number].next = head;
    if (head != 0) {
        records[head].prev = static_cast<std::uint16_t>(number);
    }
    records[number].prev = 0;
    head = static_cast<std::uint16_t>(number);
}

}  // namespace s3re::game
