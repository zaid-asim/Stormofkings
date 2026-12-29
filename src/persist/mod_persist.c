#include "mod_persist.h"

#include <string.h>
#include "hal.h"

#define PERSIST_PROF_PAYLOAD_BYTES   28U
#define PERSIST_GEAR_PAYLOAD_BYTES    8U
#define PERSIST_CUST_PAYLOAD_BYTES    8U
#define PERSIST_HOUS_PAYLOAD_BYTES  (16U * 12U) /* 192 */
#define PERSIST_NPCS_PAYLOAD_BYTES  MAX_NAMED_NPCS /* 20 */
#define PERSIST_GYMS_PAYLOAD_BYTES    4U
#define PERSIST_DUNG_PAYLOAD_BYTES  (8U + 288U + 32U + 2U + (MAX_DAMAGED_TILES * 4U)) /* 458 */

/* =========================================================================
 * Explicit Little-Endian Packers / Readers
 * ========================================================================= */

void write_u16_le(uint8_t *dst, uint16_t v) {
    dst[0] = (uint8_t)(v & 0xFFU);
    dst[1] = (uint8_t)((v >> 8U) & 0xFFU);
}

void write_u32_le(uint8_t *dst, uint32_t v) {
    dst[0] = (uint8_t)(v & 0xFFU);
    dst[1] = (uint8_t)((v >> 8U) & 0xFFU);
    dst[2] = (uint8_t)((v >> 16U) & 0xFFU);
    dst[3] = (uint8_t)((v >> 24U) & 0xFFU);
}

uint16_t read_u16_le(const uint8_t *src) {
    return (uint16_t)((uint16_t)src[0] | (uint16_t)((uint16_t)src[1] << 8U));
}

uint32_t read_u32_le(const uint8_t *src) {
    return ((uint32_t)src[0]) |
           ((uint32_t)src[1] << 8U) |
           ((uint32_t)src[2] << 16U) |
           ((uint32_t)src[3] << 24U);
}

/* =========================================================================
 * Standard IEEE 802.3 CRC32 (bitwise, zero mutable globals)
 * ========================================================================= */

uint32_t persist_crc32(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFU;
    size_t i;

    if (data == NULL && len > 0U) {
        return 0U;
    }

    for (i = 0U; i < len; i++) {
        uint8_t bit;
        crc ^= (uint32_t)data[i];
        for (bit = 0U; bit < 8U; bit++) {
            uint32_t mask = (uint32_t)(-(int32_t)(crc & 1U));
            crc = (crc >> 1U) ^ (0xEDB88320U & mask);
        }
    }

    return crc ^ 0xFFFFFFFFU;
}

/* =========================================================================
 * Internal Framing Helpers
 * ========================================================================= */

static void write_file_header(uint8_t *dst, uint32_t generation_id) {
    write_u32_le(dst + 0U, PERSIST_MAGIC_ZAID);
    write_u16_le(dst + 4U, PERSIST_FORMAT_VERSION);
    write_u16_le(dst + 6U, 0U);
    write_u32_le(dst + 8U, generation_id);
}

static bool validate_container(const uint8_t *buf, size_t len, uint32_t *out_gen_id) {
    uint32_t stored_crc;
    uint32_t calc_crc;

    if (buf == NULL || len < (PERSIST_HEADER_BYTES + PERSIST_CRC_BYTES)) {
        return false;
    }
    if (read_u32_le(buf + 0U) != PERSIST_MAGIC_ZAID) {
        return false;
    }

    stored_crc = read_u32_le(buf + (len - PERSIST_CRC_BYTES));
    calc_crc = persist_crc32(buf, len - PERSIST_CRC_BYTES);
    if (stored_crc != calc_crc) {
        return false;
    }

    if (out_gen_id != NULL) {
        *out_gen_id = read_u32_le(buf + 8U);
    }
    return true;
}

static size_t write_chunk_header(uint8_t *dst, uint32_t tag, uint16_t version, uint16_t payload_len) {
    write_u32_le(dst + 0U, tag);
    write_u16_le(dst + 4U, version);
    write_u16_le(dst + 6U, payload_len);
    return PERSIST_CHUNK_HDR_BYTES;
}

/* =========================================================================
 * PlayerProfile TLV Serialization / Deserialization
 * ========================================================================= */

size_t persist_serialize_profile(const PlayerProfile *prof, uint8_t *out_buf, size_t max_len) {
    const size_t total_needed =
        PERSIST_HEADER_BYTES +
        (PERSIST_CHUNK_HDR_BYTES + PERSIST_PROF_PAYLOAD_BYTES) +
        (PERSIST_CHUNK_HDR_BYTES + PERSIST_GEAR_PAYLOAD_BYTES) +
        (PERSIST_CHUNK_HDR_BYTES + PERSIST_CUST_PAYLOAD_BYTES) +
        (PERSIST_CHUNK_HDR_BYTES + PERSIST_HOUS_PAYLOAD_BYTES) +
        (PERSIST_CHUNK_HDR_BYTES + PERSIST_NPCS_PAYLOAD_BYTES) +
        (PERSIST_CHUNK_HDR_BYTES + PERSIST_GYMS_PAYLOAD_BYTES) +
        PERSIST_CRC_BYTES;
    size_t off = 0U;
    uint32_t crc;

    if (prof == NULL || out_buf == NULL || max_len < total_needed) {
        return 0U;
    }

    write_file_header(out_buf + off, prof->generation_id);
    off += PERSIST_HEADER_BYTES;

    /* TAG_PROF (28 bytes) */
    off += write_chunk_header(out_buf + off, TAG_PROF, 1U, PERSIST_PROF_PAYLOAD_BYTES);
    memcpy(out_buf + off, prof->name, PLAYER_NAME_MAX + 1U);
    out_buf[off + PLAYER_NAME_MAX] = 0U;
    off += PLAYER_NAME_MAX + 1U;
    out_buf[off++] = prof->dialogue_tick_enabled;
    write_u16_le(out_buf + off, prof->gems_banked);
    off += 2U;
    write_u16_le(out_buf + off, prof->gems_unbanked);
    off += 2U;
    write_u32_le(out_buf + off, prof->profile_uuid);
    off += 4U;
    write_u32_le(out_buf + off, prof->event_flags);
    off += 4U;
    out_buf[off++] = prof->max_hp;
    out_buf[off++] = prof->heart_shards;

    /* TAG_GEAR (8 bytes) */
    off += write_chunk_header(out_buf + off, TAG_GEAR, 1U, PERSIST_GEAR_PAYLOAD_BYTES);
    out_buf[off++] = prof->sword_tier;
    out_buf[off++] = prof->pickaxe_tier;
    out_buf[off++] = prof->armor_tier;
    out_buf[off++] = prof->active_soup;
    out_buf[off++] = prof->soup_charges;
    out_buf[off++] = 0U;
    out_buf[off++] = 0U;
    out_buf[off++] = 0U;

    /* TAG_CUST (8 bytes) */
    off += write_chunk_header(out_buf + off, TAG_CUST, 1U, PERSIST_CUST_PAYLOAD_BYTES);
    out_buf[off++] = prof->custom.body_archetype;
    out_buf[off++] = prof->custom.skin_tone;
    out_buf[off++] = prof->custom.hair_style;
    out_buf[off++] = prof->custom.hair_color;
    out_buf[off++] = prof->custom.tunic_palette;
    out_buf[off++] = prof->custom.boots_accent;
    out_buf[off++] = prof->custom.cloak_style;
    out_buf[off++] = prof->custom.reserved_flags;

    /* TAG_HOUS (192 bytes) */
    off += write_chunk_header(out_buf + off, TAG_HOUS, 1U, PERSIST_HOUS_PAYLOAD_BYTES);
    memcpy(out_buf + off, prof->house_tiles, PERSIST_HOUS_PAYLOAD_BYTES);
    off += PERSIST_HOUS_PAYLOAD_BYTES;

    /* TAG_NPCS (20 bytes) */
    off += write_chunk_header(out_buf + off, TAG_NPCS, 1U, PERSIST_NPCS_PAYLOAD_BYTES);
    memcpy(out_buf + off, prof->npc_friendship, PERSIST_NPCS_PAYLOAD_BYTES);
    off += PERSIST_NPCS_PAYLOAD_BYTES;

    /* TAG_GYMS (4 bytes) */
    off += write_chunk_header(out_buf + off, TAG_GYMS, 1U, PERSIST_GYMS_PAYLOAD_BYTES);
    out_buf[off++] = prof->gym_rank;
    out_buf[off++] = 0U;
    out_buf[off++] = 0U;
    out_buf[off++] = 0U;

    crc = persist_crc32(out_buf, off);
    write_u32_le(out_buf + off, crc);
    off += PERSIST_CRC_BYTES;

    return off;
}

bool persist_deserialize_profile(const uint8_t *buf, size_t len, PlayerProfile *out_prof) {
    uint32_t gen_id = 0U;
    size_t off;
    size_t end;

    if (out_prof == NULL || !validate_container(buf, len, &gen_id)) {
        return false;
    }

    memset(out_prof, 0, sizeof(*out_prof));
    out_prof->generation_id = gen_id;

    off = PERSIST_HEADER_BYTES;
    end = len - PERSIST_CRC_BYTES;

    while (off < end) {
        uint32_t tag;
        uint16_t version;
        uint16_t payload_bytes;
        const uint8_t *p;

        if ((end - off) < PERSIST_CHUNK_HDR_BYTES) {
            return false;
        }

        tag = read_u32_le(buf + off);
        version = read_u16_le(buf + off + 4U);
        payload_bytes = read_u16_le(buf + off + 6U);
        (void)version;
        off += PERSIST_CHUNK_HDR_BYTES;

        if ((end - off) < (size_t)payload_bytes) {
            return false;
        }

        p = buf + off;

        switch (tag) {
            case TAG_PROF:
                if (payload_bytes >= PERSIST_PROF_PAYLOAD_BYTES) {
                    memcpy(out_prof->name, p, PLAYER_NAME_MAX + 1U);
                    out_prof->name[PLAYER_NAME_MAX] = '\0';
                    out_prof->dialogue_tick_enabled = p[13];
                    out_prof->gems_banked = read_u16_le(p + 14U);
                    out_prof->gems_unbanked = read_u16_le(p + 16U);
                    out_prof->profile_uuid = read_u32_le(p + 18U);
                    out_prof->event_flags = read_u32_le(p + 22U);
                    out_prof->max_hp = p[26];
                    out_prof->heart_shards = p[27];
                }
                break;

            case TAG_GEAR:
                if (payload_bytes >= 5U) {
                    out_prof->sword_tier = p[0];
                    out_prof->pickaxe_tier = p[1];
                    out_prof->armor_tier = p[2];
                    out_prof->active_soup = p[3];
                    out_prof->soup_charges = p[4];
                }
                break;

            case TAG_CUST:
                if (payload_bytes >= PERSIST_CUST_PAYLOAD_BYTES) {
                    out_prof->custom.body_archetype = p[0];
                    out_prof->custom.skin_tone = p[1];
                    out_prof->custom.hair_style = p[2];
                    out_prof->custom.hair_color = p[3];
                    out_prof->custom.tunic_palette = p[4];
                    out_prof->custom.boots_accent = p[5];
                    out_prof->custom.cloak_style = p[6];
                    out_prof->custom.reserved_flags = p[7];
                }
                break;

            case TAG_HOUS:
                if (payload_bytes >= PERSIST_HOUS_PAYLOAD_BYTES) {
                    memcpy(out_prof->house_tiles, p, PERSIST_HOUS_PAYLOAD_BYTES);
                }
                break;

            case TAG_NPCS:
                if (payload_bytes >= PERSIST_NPCS_PAYLOAD_BYTES) {
                    memcpy(out_prof->npc_friendship, p, PERSIST_NPCS_PAYLOAD_BYTES);
                }
                break;

            case TAG_GYMS:
                if (payload_bytes >= 1U) {
                    out_prof->gym_rank = p[0];
                }
                break;

            default:
                /* Forward-compatible skip of unknown TLV chunk */
                break;
        }

        off += (size_t)payload_bytes;
    }

    return true;
}

/* =========================================================================
 * Double-Buffered A/B Crash-Safe Save / Load
 * ========================================================================= */

static bool probe_slot_generation(
    const char *slot_name,
    uint8_t *scratch,
    size_t scratch_cap,
    uint32_t *out_gen_id
) {
    size_t read_len = 0U;
    if (slot_name == NULL) {
        return false;
    }
    if (!hal_storage_read(slot_name, scratch, scratch_cap, &read_len)) {
        return false;
    }
    return validate_container(scratch, read_len, out_gen_id);
}

bool persist_save_profile_ab(
    const PlayerProfile *prof,
    const char *slot_a,
    const char *slot_b,
    uint8_t *scratch,
    size_t scratch_cap
) {
    uint32_t gen_a = 0U;
    uint32_t gen_b = 0U;
    bool ok_a;
    bool ok_b;
    const char *target_slot;
    uint32_t max_existing = 0U;
    PlayerProfile to_save;
    size_t written;
    size_t verify_len = 0U;
    uint32_t verify_gen = 0U;

    if (prof == NULL || slot_a == NULL || slot_b == NULL ||
        scratch == NULL || scratch_cap < (PERSIST_HEADER_BYTES + PERSIST_CRC_BYTES)) {
        return false;
    }

    ok_a = probe_slot_generation(slot_a, scratch, scratch_cap, &gen_a);
    ok_b = probe_slot_generation(slot_b, scratch, scratch_cap, &gen_b);

    if (!ok_a) {
        target_slot = slot_a;
    } else if (!ok_b) {
        target_slot = slot_b;
    } else if (gen_a <= gen_b) {
        target_slot = slot_a;
    } else {
        target_slot = slot_b;
    }

    if (ok_a && gen_a > max_existing) {
        max_existing = gen_a;
    }
    if (ok_b && gen_b > max_existing) {
        max_existing = gen_b;
    }

    to_save = *prof;
    if ((ok_a || ok_b) && to_save.generation_id <= max_existing) {
        to_save.generation_id = max_existing + 1U;
    } else if (to_save.generation_id == 0U) {
        to_save.generation_id = 1U;
    }

    written = persist_serialize_profile(&to_save, scratch, scratch_cap);
    if (written == 0U) {
        return false;
    }
    if (!validate_container(scratch, written, &verify_gen)) {
        return false;
    }
    if (!hal_storage_write_atomic(target_slot, scratch, written)) {
        return false;
    }
    if (!hal_storage_read(target_slot, scratch, scratch_cap, &verify_len)) {
        return false;
    }
    if (verify_len != written || !validate_container(scratch, verify_len, &verify_gen)) {
        return false;
    }
    return verify_gen == to_save.generation_id;
}

bool persist_load_profile_ab(
    PlayerProfile *out_prof,
    const char *slot_a,
    const char *slot_b,
    uint8_t *scratch,
    size_t scratch_cap
) {
    PlayerProfile prof_a;
    PlayerProfile prof_b;
    bool ok_a = false;
    bool ok_b = false;
    size_t read_len = 0U;

    if (out_prof == NULL || scratch == NULL || scratch_cap == 0U) {
        return false;
    }

    if (slot_a != NULL && hal_storage_read(slot_a, scratch, scratch_cap, &read_len)) {
        ok_a = persist_deserialize_profile(scratch, read_len, &prof_a);
    }

    read_len = 0U;
    if (slot_b != NULL && hal_storage_read(slot_b, scratch, scratch_cap, &read_len)) {
        ok_b = persist_deserialize_profile(scratch, read_len, &prof_b);
    }

    if (!ok_a && !ok_b) {
        return false;
    }
    if (ok_a && (!ok_b || prof_a.generation_id >= prof_b.generation_id)) {
        *out_prof = prof_a;
    } else {
        *out_prof = prof_b;
    }
    return true;
}

/* =========================================================================
 * Same-Day Dungeon RoomInstance Delta Serialization
 * ========================================================================= */

size_t persist_serialize_room_deltas(const RoomInstance *room, uint8_t *out_buf, size_t max_len) {
    const size_t total_needed =
        PERSIST_HEADER_BYTES +
        PERSIST_CHUNK_HDR_BYTES +
        PERSIST_DUNG_PAYLOAD_BYTES +
        PERSIST_CRC_BYTES;
    size_t off = 0U;
    uint16_t i;
    uint32_t crc;

    if (room == NULL || out_buf == NULL || max_len < total_needed) {
        return 0U;
    }

    write_file_header(out_buf + off, (uint32_t)room->day_stamp);
    off += PERSIST_HEADER_BYTES;

    off += write_chunk_header(out_buf + off, TAG_DUNG, 1U, (uint16_t)PERSIST_DUNG_PAYLOAD_BYTES);
    out_buf[off++] = room->room_id;
    out_buf[off++] = room->template_id;
    write_u16_le(out_buf + off, room->day_stamp);
    off += 2U;
    out_buf[off++] = room->instance_flags;
    out_buf[off++] = room->width;
    out_buf[off++] = room->height;
    out_buf[off++] = room->default_space;

    memcpy(out_buf + off, room->dug_open, sizeof(room->dug_open));
    off += sizeof(room->dug_open);

    memcpy(out_buf + off, room->chest_opened, sizeof(room->chest_opened));
    off += sizeof(room->chest_opened);

    write_u16_le(out_buf + off, (uint16_t)MAX_DAMAGED_TILES);
    off += 2U;

    for (i = 0U; i < MAX_DAMAGED_TILES; i++) {
        write_u16_le(out_buf + off, room->damaged[i].tile_idx);
        out_buf[off + 2U] = room->damaged[i].hits_taken;
        out_buf[off + 3U] = room->damaged[i].reserved;
        off += 4U;
    }

    crc = persist_crc32(out_buf, off);
    write_u32_le(out_buf + off, crc);
    off += PERSIST_CRC_BYTES;

    return off;
}

bool persist_deserialize_room_deltas(const uint8_t *buf, size_t len, RoomInstance *out_room) {
    uint32_t hdr_stamp = 0U;
    size_t off;
    size_t end;
    bool found_dung = false;

    if (out_room == NULL || !validate_container(buf, len, &hdr_stamp)) {
        return false;
    }
    (void)hdr_stamp;

    off = PERSIST_HEADER_BYTES;
    end = len - PERSIST_CRC_BYTES;

    while (off < end) {
        uint32_t tag;
        uint16_t version;
        uint16_t payload_bytes;
        const uint8_t *p;

        if ((end - off) < PERSIST_CHUNK_HDR_BYTES) {
            return false;
        }

        tag = read_u32_le(buf + off);
        version = read_u16_le(buf + off + 4U);
        payload_bytes = read_u16_le(buf + off + 6U);
        (void)version;
        off += PERSIST_CHUNK_HDR_BYTES;

        if ((end - off) < (size_t)payload_bytes) {
            return false;
        }

        p = buf + off;

        if (tag == TAG_DUNG) {
            size_t min_base = 8U + sizeof(out_room->dug_open) + sizeof(out_room->chest_opened) + 2U;
            size_t cur = 0U;
            uint16_t count;
            uint16_t i;

            if ((size_t)payload_bytes < min_base) {
                return false;
            }

            out_room->room_id = p[cur++];
            out_room->template_id = p[cur++];
            out_room->day_stamp = read_u16_le(p + cur);
            cur += 2U;
            out_room->instance_flags = p[cur++];
            out_room->width = p[cur++];
            out_room->height = p[cur++];
            out_room->default_space = p[cur++];

            memcpy(out_room->dug_open, p + cur, sizeof(out_room->dug_open));
            cur += sizeof(out_room->dug_open);

            memcpy(out_room->chest_opened, p + cur, sizeof(out_room->chest_opened));
            cur += sizeof(out_room->chest_opened);

            count = read_u16_le(p + cur);
            cur += 2U;

            if (count > MAX_DAMAGED_TILES) {
                return false;
            }
            if ((size_t)payload_bytes < (cur + ((size_t)count * 4U))) {
                return false;
            }

            memset(out_room->damaged, 0, sizeof(out_room->damaged));
            for (i = 0U; i < count; i++) {
                out_room->damaged[i].tile_idx = read_u16_le(p + cur);
                out_room->damaged[i].hits_taken = p[cur + 2U];
                out_room->damaged[i].reserved = p[cur + 3U];
                cur += 4U;
            }

            found_dung = true;
        }

        off += (size_t)payload_bytes;
    }

    return found_dung;
}
