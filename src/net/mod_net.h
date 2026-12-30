#ifndef RELIC_MOD_NET_H
#define RELIC_MOD_NET_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "../core/engine_types.h"
#include "../hal/hal.h"

/* =========================================================================
 * Zaid Asim — Transport-Agnostic Crossplay Netcode (Pure ISO C99)
 * Zero OS headers, zero floats, zero dynamic heap, zero mutable globals.
 * Supports 1-4 local split-screen multiplexing over ONE socket/relay.
 * Strict Little-Endian packing + CRC16 integrity + anti-exploit bounds.
 * ========================================================================= */

#define NET_MAGIC              0x5A41U  /* "ZA" LE */
#define NET_PROTOCOL_VER       1U
#define NET_HEADER_BYTES       8U
#define NET_PLAYER_INPUT_BYTES 8U
#define NET_PLAYER_STATE_BYTES 12U
#define NET_MAX_PACKET_BYTES   128U
#define NET_MAX_PEERS          16U
#define NET_ROOM_CODE_LEN      6U

/* Packet message types */
enum {
    NET_MSG_HELLO      = 1, /* Join request + room code + local player count */
    NET_MSG_WELCOME    = 2, /* Server assigns peer_id + day/minute/floor */
    NET_MSG_INPUT_MUX  = 3, /* 1-4 local split-screen player inputs in 1 packet */
    NET_MSG_SNAPSHOT   = 4, /* Authoritative room/player/clock delta snapshot */
    NET_MSG_WORLD_EVT  = 5, /* Tile dug, chest opened, quest/pvp event */
    NET_MSG_PING       = 6,
    NET_MSG_PONG       = 7,
    NET_MSG_DISCONNECT = 8
};

/* Anti-exploit validation error codes */
enum {
    NET_OK = 0,
    NET_ERR_SHORT = -1,
    NET_ERR_MAGIC = -2,
    NET_ERR_VER   = -3,
    NET_ERR_CRC   = -4,
    NET_ERR_LEN   = -5,
    NET_ERR_RANGE = -6,
    NET_ERR_RATE  = -7
};

/* Decoded packet header (explicit byte-by-byte LE codec; never raw cast!) */
typedef struct {
    uint16_t magic;
    uint8_t  version;
    uint8_t  msg_type;
    uint16_t seq;
    uint16_t crc16;
} NetHeader;

/* Compact multiplexed per-player input (8 B serialized) */
typedef struct {
    uint8_t  local_slot; /* 0..3 */
    uint8_t  room_id;    /* 0..6 */
    uint16_t pad_bits;   /* BTN_* bitmask */
    uint8_t  facing_dir; /* 0..3 */
    uint8_t  flags;      /* bit0=dash_req, bit1=pvp_ready */
    uint16_t client_tick16;
} NetPlayerInput;

/* Compact authoritative player state (12 B serialized — matches spec!) */
typedef struct {
    uint8_t  peer_id;
    uint8_t  local_slot;
    uint8_t  room_id;
    uint8_t  elev_and_dir;  /* bits 0-1 elev_z, bits 2-3 facing_dir, bits 4-7 state */
    int16_t  tile_x;
    int16_t  tile_y;
    uint8_t  hp;
    uint8_t  max_hp;
    uint8_t  step_progress;
    uint8_t  anim_phase;
} NetPlayerState;

/* Per-peer authoritative slot inside NetSession (strictly fixed-size) */
typedef struct {
    uint8_t        active;
    uint8_t        peer_id;
    uint8_t        local_count;
    uint8_t        rate_tokens;
    uint16_t       last_seq;
    uint16_t       last_seen_tick;
    NetPlayerState states[MAX_LOCAL_PLAYERS];
} NetPeerSlot;

/* Pure C99 transport-agnostic session state (zero heap, zero globals) */
typedef struct {
    uint8_t                   is_host;
    uint8_t                   connected;
    uint8_t                   my_peer_id;
    uint8_t                   peer_count;
    uint16_t                  tx_seq;
    uint16_t                  rx_good_count;
    uint16_t                  rx_drop_count;
    uint16_t                  server_tick16;
    uint16_t                  world_minute;
    uint16_t                  day_number;
    uint8_t                   dungeon_floor;
    uint8_t                   pvp_active;
    uint8_t                   pvp_wins[MAX_LOCAL_PLAYERS];
    char                      room_code[NET_ROOM_CODE_LEN + 1U];
    NetPeerSlot               peers[NET_MAX_PEERS];
    const NetTransportVTable *transport;
    void                     *transport_ctx;
} NetSession;

/* Little-endian helpers & CRC16-CCITT (shared across codecs) */
void     net_write_u16_le(uint8_t *dst, uint16_t val);
uint16_t net_read_u16_le(const uint8_t *src);
uint16_t net_crc16(const uint8_t *data, size_t len);

/* Session lifecycle */
void net_session_init(
    NetSession               *ns,
    bool                      is_host,
    const char               *room_code,
    const NetTransportVTable *transport,
    void                     *transport_ctx
);

/* Explicit packet encoders (return encoded length, or 0 on overflow) */
uint16_t net_encode_hello(uint8_t *out, uint16_t cap, uint16_t seq, const char *room_code, uint8_t local_players);
uint16_t net_encode_welcome(uint8_t *out, uint16_t cap, uint16_t seq, uint8_t peer_id, uint16_t day_num, uint16_t world_min, uint8_t floor_num);
uint16_t net_encode_input_mux(uint8_t *out, uint16_t cap, uint16_t seq, uint8_t peer_id, const NetPlayerInput *inputs, uint8_t count);
uint16_t net_encode_snapshot(uint8_t *out, uint16_t cap, uint16_t seq, uint16_t day_num, uint16_t world_min, uint8_t floor_num, uint8_t pvp_active, const NetPlayerState *states, uint8_t count);
uint16_t net_encode_ping(uint8_t *out, uint16_t cap, uint16_t seq, uint16_t stamp16, bool is_pong);

/* Strict packet validation & header decode */
int net_validate_and_decode_header(const uint8_t *buf, uint16_t len, NetHeader *out_hdr);

/* Process incoming packets from non-blocking NetTransportVTable (never blocks!) */
void net_poll(NetSession *ns, EngineContext *ctx);

/* Host/client 20 Hz tick helper (call every 3rd 60 Hz sim tick) */
void net_tick_20hz(NetSession *ns, const EngineContext *ctx);

/* In-memory anti-exploit validation of a player input packet */
bool net_validate_player_input(const NetPlayerInput *in);

/* Safe anti-cheat check for player position delta */
bool net_validate_move_step(int16_t prev_x, int16_t prev_y, int16_t next_x, int16_t next_y);

#endif /* RELIC_MOD_NET_H */
