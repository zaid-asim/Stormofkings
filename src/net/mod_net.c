#include "mod_net.h"
#include <string.h>

/* =========================================================================
 * Pure ISO C99 Crossplay Netcode Implementation
 * Zero OS headers, zero floats, zero dynamic heap, zero mutable globals.
 * ========================================================================= */

void net_write_u16_le(uint8_t *dst, uint16_t val) {
    dst[0] = (uint8_t)(val & 0xFFU);
    dst[1] = (uint8_t)((val >> 8) & 0xFFU);
}

uint16_t net_read_u16_le(const uint8_t *src) {
    return (uint16_t)((uint16_t)src[0] | ((uint16_t)src[1] << 8));
}

uint16_t net_crc16(const uint8_t *data, size_t len) {
    uint16_t crc = 0xFFFFU;
    size_t i;
    uint8_t bit;
    for (i = 0U; i < len; i++) {
        crc = (uint16_t)(crc ^ ((uint16_t)data[i] << 8));
        for (bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x8000U) != 0U) {
                crc = (uint16_t)(((uint16_t)(crc << 1)) ^ 0x1021U);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

static void net_finalize_header(uint8_t *buf, uint16_t total_len, uint8_t msg_type, uint16_t seq) {
    uint16_t crc;
    net_write_u16_le(&buf[0], NET_MAGIC);
    buf[2] = (uint8_t)NET_PROTOCOL_VER;
    buf[3] = msg_type;
    net_write_u16_le(&buf[4], seq);
    buf[6] = 0U;
    buf[7] = 0U;
    crc = net_crc16(buf, (size_t)total_len);
    net_write_u16_le(&buf[6], crc);
}

void net_session_init(
    NetSession               *ns,
    bool                      is_host,
    const char               *room_code,
    const NetTransportVTable *transport,
    void                     *transport_ctx
) {
    size_t i;
    memset(ns, 0, sizeof(*ns));
    ns->is_host = is_host ? 1U : 0U;
    ns->connected = is_host ? 1U : 0U;
    ns->my_peer_id = is_host ? 0U : 0xFFU;
    ns->dungeon_floor = 1U;
    ns->day_number = 1U;
    ns->world_minute = DAY_START_MINUTE;
    ns->transport = transport;
    ns->transport_ctx = transport_ctx;
    if (room_code != NULL) {
        for (i = 0U; i < NET_ROOM_CODE_LEN && room_code[i] != '\0'; i++) {
            ns->room_code[i] = room_code[i];
        }
    } else {
        memcpy(ns->room_code, "LOCAL1", 6U);
    }
    ns->room_code[NET_ROOM_CODE_LEN] = '\0';
}

uint16_t net_encode_hello(uint8_t *out, uint16_t cap, uint16_t seq, const char *room_code, uint8_t local_players) {
    uint16_t total = (uint16_t)(NET_HEADER_BYTES + NET_ROOM_CODE_LEN + 2U);
    size_t i;
    if (out == NULL || cap < total || local_players == 0U || local_players > MAX_LOCAL_PLAYERS) {
        return 0U;
    }
    memset(&out[NET_HEADER_BYTES], 0, (size_t)(NET_ROOM_CODE_LEN + 2U));
    if (room_code != NULL) {
        for (i = 0U; i < NET_ROOM_CODE_LEN && room_code[i] != '\0'; i++) {
            out[NET_HEADER_BYTES + i] = (uint8_t)room_code[i];
        }
    }
    out[NET_HEADER_BYTES + NET_ROOM_CODE_LEN] = local_players;
    out[NET_HEADER_BYTES + NET_ROOM_CODE_LEN + 1U] = 1U; /* Tier/cap byte */
    net_finalize_header(out, total, (uint8_t)NET_MSG_HELLO, seq);
    return total;
}

uint16_t net_encode_welcome(uint8_t *out, uint16_t cap, uint16_t seq, uint8_t peer_id, uint16_t day_num, uint16_t world_min, uint8_t floor_num) {
    uint16_t total = (uint16_t)(NET_HEADER_BYTES + 6U);
    if (out == NULL || cap < total) {
        return 0U;
    }
    out[NET_HEADER_BYTES] = peer_id;
    net_write_u16_le(&out[NET_HEADER_BYTES + 1U], day_num);
    net_write_u16_le(&out[NET_HEADER_BYTES + 3U], world_min);
    out[NET_HEADER_BYTES + 5U] = floor_num;
    net_finalize_header(out, total, (uint8_t)NET_MSG_WELCOME, seq);
    return total;
}

uint16_t net_encode_input_mux(uint8_t *out, uint16_t cap, uint16_t seq, uint8_t peer_id, const NetPlayerInput *inputs, uint8_t count) {
    uint16_t total = (uint16_t)(NET_HEADER_BYTES + 2U + (uint16_t)count * NET_PLAYER_INPUT_BYTES);
    uint8_t i;
    if (out == NULL || inputs == NULL || count == 0U || count > MAX_LOCAL_PLAYERS || cap < total) {
        return 0U;
    }
    out[NET_HEADER_BYTES] = peer_id;
    out[NET_HEADER_BYTES + 1U] = count;
    for (i = 0U; i < count; i++) {
        uint8_t *p = &out[NET_HEADER_BYTES + 2U + (size_t)i * NET_PLAYER_INPUT_BYTES];
        p[0] = inputs[i].local_slot;
        p[1] = inputs[i].room_id;
        net_write_u16_le(&p[2], inputs[i].pad_bits);
        p[4] = inputs[i].facing_dir;
        p[5] = inputs[i].flags;
        net_write_u16_le(&p[6], inputs[i].client_tick16);
    }
    net_finalize_header(out, total, (uint8_t)NET_MSG_INPUT_MUX, seq);
    return total;
}

uint16_t net_encode_snapshot(uint8_t *out, uint16_t cap, uint16_t seq, uint16_t day_num, uint16_t world_min, uint8_t floor_num, uint8_t pvp_active, const NetPlayerState *states, uint8_t count) {
    uint16_t total = (uint16_t)(NET_HEADER_BYTES + 7U + (uint16_t)count * NET_PLAYER_STATE_BYTES);
    uint8_t i;
    if (out == NULL || (count > 0U && states == NULL) || count > 8U || cap < total) {
        return 0U;
    }
    net_write_u16_le(&out[NET_HEADER_BYTES], day_num);
    net_write_u16_le(&out[NET_HEADER_BYTES + 2U], world_min);
    out[NET_HEADER_BYTES + 4U] = floor_num;
    out[NET_HEADER_BYTES + 5U] = pvp_active;
    out[NET_HEADER_BYTES + 6U] = count;
    for (i = 0U; i < count; i++) {
        uint8_t *p = &out[NET_HEADER_BYTES + 7U + (size_t)i * NET_PLAYER_STATE_BYTES];
        p[0] = states[i].peer_id;
        p[1] = states[i].local_slot;
        p[2] = states[i].room_id;
        p[3] = states[i].elev_and_dir;
        net_write_u16_le(&p[4], (uint16_t)states[i].tile_x);
        net_write_u16_le(&p[6], (uint16_t)states[i].tile_y);
        p[8]  = states[i].hp;
        p[9]  = states[i].max_hp;
        p[10] = states[i].step_progress;
        p[11] = states[i].anim_phase;
    }
    net_finalize_header(out, total, (uint8_t)NET_MSG_SNAPSHOT, seq);
    return total;
}

uint16_t net_encode_ping(uint8_t *out, uint16_t cap, uint16_t seq, uint16_t stamp16, bool is_pong) {
    uint16_t total = (uint16_t)(NET_HEADER_BYTES + 2U);
    if (out == NULL || cap < total) {
        return 0U;
    }
    net_write_u16_le(&out[NET_HEADER_BYTES], stamp16);
    net_finalize_header(out, total, is_pong ? (uint8_t)NET_MSG_PONG : (uint8_t)NET_MSG_PING, seq);
    return total;
}

int net_validate_and_decode_header(const uint8_t *buf, uint16_t len, NetHeader *out_hdr) {
    uint8_t tmp[NET_MAX_PACKET_BYTES];
    uint16_t got_crc;
    uint16_t calc_crc;
    if (buf == NULL || out_hdr == NULL || len < NET_HEADER_BYTES) {
        return NET_ERR_SHORT;
    }
    if (len > NET_MAX_PACKET_BYTES) {
        return NET_ERR_LEN;
    }
    out_hdr->magic    = net_read_u16_le(&buf[0]);
    out_hdr->version  = buf[2];
    out_hdr->msg_type = buf[3];
    out_hdr->seq      = net_read_u16_le(&buf[4]);
    out_hdr->crc16    = net_read_u16_le(&buf[6]);
    if (out_hdr->magic != NET_MAGIC) {
        return NET_ERR_MAGIC;
    }
    if (out_hdr->version != NET_PROTOCOL_VER) {
        return NET_ERR_VER;
    }
    memcpy(tmp, buf, (size_t)len);
    got_crc = out_hdr->crc16;
    tmp[6] = 0U;
    tmp[7] = 0U;
    calc_crc = net_crc16(tmp, (size_t)len);
    if (got_crc != calc_crc) {
        return NET_ERR_CRC;
    }
    return NET_OK;
}

bool net_validate_player_input(const NetPlayerInput *in) {
    if (in == NULL) {
        return false;
    }
    if (in->local_slot >= MAX_LOCAL_PLAYERS) {
        return false;
    }
    if (in->room_id >= MAX_ACTIVE_ROOMS) {
        return false;
    }
    if (in->facing_dir > 3U) {
        return false;
    }
    /* Reject reserved/invalid button bits outside BTN_UP..BTN_DASH */
    if ((in->pad_bits & (uint16_t)(~0x01FFU)) != 0U) {
        return false;
    }
    return true;
}

bool net_validate_move_step(int16_t prev_x, int16_t prev_y, int16_t next_x, int16_t next_y) {
    int32_t dx = (int32_t)next_x - (int32_t)prev_x;
    int32_t dy = (int32_t)next_y - (int32_t)prev_y;
    if (dx < 0) { dx = -dx; }
    if (dy < 0) { dy = -dy; }
    /* Anti-teleport: single step tick may never jump > 2 tiles (covers dash/knockback) */
    if (next_x < 0 || next_y < 0 || next_x >= (int16_t)MAX_MAP_WIDTH || next_y >= (int16_t)MAX_MAP_HEIGHT) {
        return false;
    }
    return ((dx + dy) <= 2);
}

static bool net_seq_newer(uint16_t incoming, uint16_t prev) {
    int16_t diff = (int16_t)(incoming - prev);
    return (diff > 0);
}

void net_poll(NetSession *ns, EngineContext *ctx) {
    uint8_t buf[NET_MAX_PACKET_BYTES];
    uint8_t tx_buf[NET_MAX_PACKET_BYTES];
    uint8_t peer_id = 0U;
    uint8_t iter;

    if (ns == NULL || ns->transport == NULL || ns->transport->recv_packet == NULL) {
        return;
    }

    for (iter = 0U; iter < 16U; iter++) {
        int n = ns->transport->recv_packet(ns->transport_ctx, &peer_id, buf, (uint16_t)sizeof(buf));
        NetHeader hdr;
        if (n <= 0) {
            break;
        }
        if (net_validate_and_decode_header(buf, (uint16_t)n, &hdr) != NET_OK) {
            ns->rx_drop_count++;
            continue;
        }
        if (peer_id >= NET_MAX_PEERS) {
            ns->rx_drop_count++;
            continue;
        }
        /* Anti-replay & basic rate limiting on host */
        if (ns->is_host != 0U) {
            NetPeerSlot *ps = &ns->peers[peer_id];
            if (ps->active != 0U && hdr.msg_type == NET_MSG_INPUT_MUX &&
                !net_seq_newer(hdr.seq, ps->last_seq)) {
                ns->rx_drop_count++;
                continue;
            }
            if (ps->rate_tokens == 0U && hdr.msg_type != NET_MSG_HELLO) {
                ns->rx_drop_count++;
                continue;
            }
            if (ps->rate_tokens > 0U) {
                ps->rate_tokens--;
            }
        }
        ns->rx_good_count++;

        if (hdr.msg_type == NET_MSG_HELLO && ns->is_host != 0U &&
            n >= (int)(NET_HEADER_BYTES + NET_ROOM_CODE_LEN + 2U)) {
            uint8_t lcount = buf[NET_HEADER_BYTES + NET_ROOM_CODE_LEN];
            if (lcount >= 1U && lcount <= MAX_LOCAL_PLAYERS) {
                NetPeerSlot *ps = &ns->peers[peer_id];
                uint16_t wlen;
                if (ps->active == 0U) {
                    ns->peer_count++;
                }
                ps->active = 1U;
                ps->peer_id = peer_id;
                ps->local_count = lcount;
                ps->rate_tokens = 16U;
                ps->last_seq = hdr.seq;
                ps->last_seen_tick = ns->server_tick16;
                wlen = net_encode_welcome(tx_buf, (uint16_t)sizeof(tx_buf),
                                          ++ns->tx_seq, peer_id,
                                          ns->day_number, ns->world_minute, ns->dungeon_floor);
                if (wlen > 0U && ns->transport->send_packet != NULL) {
                    (void)ns->transport->send_packet(ns->transport_ctx, peer_id, tx_buf, wlen);
                }
            } else {
                ns->rx_drop_count++;
            }
        } else if (hdr.msg_type == NET_MSG_WELCOME && ns->is_host == 0U &&
                   n >= (int)(NET_HEADER_BYTES + 6U)) {
            ns->connected = 1U;
            ns->my_peer_id = buf[NET_HEADER_BYTES];
            ns->day_number = net_read_u16_le(&buf[NET_HEADER_BYTES + 1U]);
            ns->world_minute = net_read_u16_le(&buf[NET_HEADER_BYTES + 3U]);
            ns->dungeon_floor = buf[NET_HEADER_BYTES + 5U];
        } else if (hdr.msg_type == NET_MSG_INPUT_MUX && ns->is_host != 0U &&
                   n >= (int)(NET_HEADER_BYTES + 2U)) {
            uint8_t count = buf[NET_HEADER_BYTES + 1U];
            uint8_t i;
            if (count == 0U || count > MAX_LOCAL_PLAYERS ||
                n < (int)(NET_HEADER_BYTES + 2U + (uint16_t)count * NET_PLAYER_INPUT_BYTES)) {
                ns->rx_drop_count++;
                continue;
            }
            ns->peers[peer_id].last_seq = hdr.seq;
            ns->peers[peer_id].last_seen_tick = ns->server_tick16;
            for (i = 0U; i < count; i++) {
                const uint8_t *p = &buf[NET_HEADER_BYTES + 2U + (size_t)i * NET_PLAYER_INPUT_BYTES];
                NetPlayerInput inp;
                inp.local_slot = p[0];
                inp.room_id    = p[1];
                inp.pad_bits   = net_read_u16_le(&p[2]);
                inp.facing_dir = p[4];
                inp.flags      = p[5];
                inp.client_tick16 = net_read_u16_le(&p[6]);
                if (!net_validate_player_input(&inp)) {
                    ns->rx_drop_count++;
                    continue;
                }
                if (ns->peers[peer_id].active != 0U && ctx != NULL && peer_id == 0U) {
                    /* Reserved hook for applying peer 0 remote override in host mode */
                    (void)inp;
                }
            }
        } else if (hdr.msg_type == NET_MSG_SNAPSHOT && ns->is_host == 0U &&
                   n >= (int)(NET_HEADER_BYTES + 7U)) {
            uint8_t count = buf[NET_HEADER_BYTES + 6U];
            uint8_t i;
            if (count > 8U ||
                n < (int)(NET_HEADER_BYTES + 7U + (uint16_t)count * NET_PLAYER_STATE_BYTES)) {
                ns->rx_drop_count++;
                continue;
            }
            ns->day_number = net_read_u16_le(&buf[NET_HEADER_BYTES]);
            ns->world_minute = net_read_u16_le(&buf[NET_HEADER_BYTES + 2U]);
            ns->dungeon_floor = buf[NET_HEADER_BYTES + 4U];
            ns->pvp_active = buf[NET_HEADER_BYTES + 5U];
            for (i = 0U; i < count; i++) {
                const uint8_t *p = &buf[NET_HEADER_BYTES + 7U + (size_t)i * NET_PLAYER_STATE_BYTES];
                uint8_t sp = p[0];
                uint8_t sl = p[1];
                if (sp < NET_MAX_PEERS && sl < MAX_LOCAL_PLAYERS) {
                    NetPlayerState *dst = &ns->peers[sp].states[sl];
                    ns->peers[sp].active = 1U;
                    dst->peer_id       = sp;
                    dst->local_slot    = sl;
                    dst->room_id       = p[2];
                    dst->elev_and_dir  = p[3];
                    dst->tile_x        = (int16_t)net_read_u16_le(&p[4]);
                    dst->tile_y        = (int16_t)net_read_u16_le(&p[6]);
                    dst->hp            = p[8];
                    dst->max_hp        = p[9];
                    dst->step_progress = p[10];
                    dst->anim_phase    = p[11];
                }
            }
        } else if (hdr.msg_type == NET_MSG_PING && n >= (int)(NET_HEADER_BYTES + 2U)) {
            uint16_t stamp = net_read_u16_le(&buf[NET_HEADER_BYTES]);
            uint16_t plen = net_encode_ping(tx_buf, (uint16_t)sizeof(tx_buf), ++ns->tx_seq, stamp, true);
            if (plen > 0U && ns->transport->send_packet != NULL) {
                (void)ns->transport->send_packet(ns->transport_ctx, peer_id, tx_buf, plen);
            }
        } else if (hdr.msg_type == NET_MSG_DISCONNECT && ns->is_host != 0U) {
            if (ns->peers[peer_id].active != 0U) {
                ns->peers[peer_id].active = 0U;
                if (ns->peer_count > 0U) {
                    ns->peer_count--;
                }
            }
        }
    }
}

void net_tick_20hz(NetSession *ns, const EngineContext *ctx) {
    uint8_t tx_buf[NET_MAX_PACKET_BYTES];
    uint8_t i;
    if (ns == NULL || ctx == NULL) {
        return;
    }
    ns->server_tick16++;
    ns->day_number = ctx->day_number;
    ns->world_minute = ctx->world_minute;

    /* Refill token-bucket anti-spam limiter every 20 Hz tick */
    for (i = 0U; i < NET_MAX_PEERS; i++) {
        if (ns->peers[i].active != 0U && ns->peers[i].rate_tokens < 16U) {
            ns->peers[i].rate_tokens = (uint8_t)(ns->peers[i].rate_tokens + 4U);
        }
    }

    if (ns->transport == NULL || ns->transport->send_packet == NULL) {
        return;
    }

    if (ns->is_host != 0U) {
        NetPlayerState states[MAX_LOCAL_PLAYERS];
        uint8_t sc = 0U;
        uint16_t slen;
        for (i = 0U; i < ctx->local_players && i < MAX_LOCAL_PLAYERS; i++) {
            const Actor *pl = &ctx->players[i];
            states[sc].peer_id = 0U;
            states[sc].local_slot = i;
            states[sc].room_id = pl->room_id;
            states[sc].elev_and_dir = (uint8_t)((pl->elevation_z & 3U) |
                                                ((pl->facing_dir & 3U) << 2) |
                                                ((pl->state & 0x0FU) << 4));
            states[sc].tile_x = pl->tile_x;
            states[sc].tile_y = pl->tile_y;
            states[sc].hp = pl->hp;
            states[sc].max_hp = pl->max_hp;
            states[sc].step_progress = pl->step_progress;
            states[sc].anim_phase = pl->anim_phase;
            sc++;
        }
        slen = net_encode_snapshot(tx_buf, (uint16_t)sizeof(tx_buf), ++ns->tx_seq,
                                   ns->day_number, ns->world_minute, ns->dungeon_floor,
                                   ns->pvp_active, states, sc);
        if (slen > 0U) {
            for (i = 1U; i < NET_MAX_PEERS; i++) {
                if (ns->peers[i].active != 0U) {
                    (void)ns->transport->send_packet(ns->transport_ctx, i, tx_buf, slen);
                }
            }
        }
    } else if (ns->connected != 0U) {
        NetPlayerInput mux[MAX_LOCAL_PLAYERS];
        uint8_t count = (ctx->local_players > 0U && ctx->local_players <= MAX_LOCAL_PLAYERS)
                        ? ctx->local_players : 1U;
        uint16_t mlen;
        for (i = 0U; i < count; i++) {
            mux[i].local_slot = i;
            mux[i].room_id = ctx->players[i].room_id;
            mux[i].pad_bits = ctx->inputs[i].curr_pad;
            mux[i].facing_dir = ctx->players[i].facing_dir;
            mux[i].flags = 0U;
            mux[i].client_tick16 = ns->server_tick16;
        }
        mlen = net_encode_input_mux(tx_buf, (uint16_t)sizeof(tx_buf), ++ns->tx_seq,
                                    ns->my_peer_id, mux, count);
        if (mlen > 0U) {
            (void)ns->transport->send_packet(ns->transport_ctx, 0U, tx_buf, mlen);
        }
    }
}
