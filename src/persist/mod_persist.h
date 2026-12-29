#ifndef RELIC_MOD_PERSIST_H
#define RELIC_MOD_PERSIST_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "engine_types.h"

/* Save header magic ('Z','A','I','D' in Little-Endian) and version */
#define PERSIST_MAGIC_ZAID      0x4449415AU
#define PERSIST_FORMAT_VERSION  1U
#define PERSIST_HEADER_BYTES    12U
#define PERSIST_CHUNK_HDR_BYTES 8U
#define PERSIST_CRC_BYTES       4U

/* Modular TLV chunk tags (4-char codes in Little-Endian) */
#define TAG_PROF  0x464F5250U /* 'PROF' */
#define TAG_GEAR  0x52414547U /* 'GEAR' */
#define TAG_CUST  0x54535543U /* 'CUST' */
#define TAG_HOUS  0x53554F48U /* 'HOUS' */
#define TAG_NPCS  0x5343504EU /* 'NPCS' */
#define TAG_GYMS  0x534D5947U /* 'GYMS' */
#define TAG_WRLD  0x444C5257U /* 'WRLD' */
#define TAG_DUNG  0x474E5544U /* 'DUNG' */

/* Explicit Little-Endian byte packers/readers (zero unaligned/endian UB) */
void     write_u16_le(uint8_t *dst, uint16_t v);
void     write_u32_le(uint8_t *dst, uint32_t v);
uint16_t read_u16_le(const uint8_t *src);
uint32_t read_u32_le(const uint8_t *src);

/* Standard IEEE 802.3 CRC32 (iterative bitwise, zero mutable globals) */
uint32_t persist_crc32(const uint8_t *data, size_t len);

/* PlayerProfile TLV serialization / deserialization */
size_t persist_serialize_profile(const PlayerProfile *prof, uint8_t *out_buf, size_t max_len);
bool   persist_deserialize_profile(const uint8_t *buf, size_t len, PlayerProfile *out_prof);

/* Double-buffered A/B crash-safe profile persistence */
bool persist_save_profile_ab(
    const PlayerProfile *prof,
    const char *slot_a,
    const char *slot_b,
    uint8_t *scratch,
    size_t scratch_cap
);

bool persist_load_profile_ab(
    PlayerProfile *out_prof,
    const char *slot_a,
    const char *slot_b,
    uint8_t *scratch,
    size_t scratch_cap
);

/* Same-day dungeon RoomInstance delta serialization (dug_open, chest_opened, damaged) */
size_t persist_serialize_room_deltas(const RoomInstance *room, uint8_t *out_buf, size_t max_len);
bool   persist_deserialize_room_deltas(const uint8_t *buf, size_t len, RoomInstance *out_room);

#endif /* RELIC_MOD_PERSIST_H */
