#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../core/engine_types.h"
#include "../core/mod_sim.h"
#include "../net/mod_net.h"

/* =========================================================================
 * Zaid Asim — Standalone Headless Dedicated Server (Zero MediaArena!)
 * Strict RAM ceiling: <= 128 KB total persistent arena allocation.
 * ========================================================================= */

#define HEADLESS_ARENA_BYTES (ARENA_PERMANENT_BYTES + ARENA_SESSION_BYTES + ARENA_SCRATCH_BYTES) /* 102 KB <= 128 KB */

/* Minimal loopback transport stub for self-test / benchmark */
typedef struct {
    uint32_t tx_packets;
    uint32_t rx_packets;
} LoopbackStats;

static bool srv_open(void *t_ctx, const char *endpoint, bool is_host) {
    (void)t_ctx; (void)endpoint; (void)is_host;
    return true;
}
static void srv_close(void *t_ctx) { (void)t_ctx; }
static int srv_send(void *t_ctx, uint8_t peer_id, const uint8_t *data, uint16_t len) {
    LoopbackStats *st = (LoopbackStats *)t_ctx;
    (void)peer_id; (void)data;
    st->tx_packets++;
    return (int)len;
}
static int srv_recv(void *t_ctx, uint8_t *out_peer_id, uint8_t *buf, uint16_t max_len) {
    (void)t_ctx; (void)out_peer_id; (void)buf; (void)max_len;
    return 0;
}

/* Required HAL callbacks for headless mode (zero SDL/audio/gfx!) */
uint32_t hal_time_us(void) { return 0U; }
void hal_sleep_us(uint32_t us) { (void)us; }
void *hal_alloc_block(size_t bytes) { return calloc(1U, bytes); }
void hal_free_block(void *ptr) { free(ptr); }
uint8_t hal_poll_inputs(uint16_t out_pads[4]) {
    out_pads[0] = 0U; out_pads[1] = 0U; out_pads[2] = 0U; out_pads[3] = 0U;
    return 1U;
}
bool hal_storage_read(const char *slot_name, uint8_t *buf, size_t max_len, size_t *out_len) {
    (void)slot_name; (void)buf; (void)max_len;
    if (out_len != NULL) { *out_len = 0U; }
    return false;
}
bool hal_storage_write_atomic(const char *slot_name, const uint8_t *buf, size_t len) {
    (void)slot_name; (void)buf; (void)len;
    return true;
}
bool audio_push_cmd(EngineContext *ctx, const AudioCmd *cmd) {
    (void)ctx; (void)cmd;
    return true;
}

int main(int argc, char **argv) {
    uint32_t ticks = 3600U; /* Default benchmark: 60 simulated seconds @ 60 Hz */
    uint8_t *block;
    EngineContext *ctx;
    NetSession ns;
    LoopbackStats stats;
    NetTransportVTable vt;
    uint32_t t;
    uint16_t pads[4] = { 0U, 0U, 0U, 0U };

    if (argc > 1) {
        long parsed = strtol(argv[1], NULL, 10);
        if (parsed > 0 && parsed <= 1000000L) {
            ticks = (uint32_t)parsed;
        }
    }

    if (HEADLESS_ARENA_BYTES > (128U * 1024U)) {
        fprintf(stderr, "FAIL: headless arena exceeds 128 KB ceiling\n");
        return 1;
    }

    block = (uint8_t *)hal_alloc_block(HEADLESS_ARENA_BYTES);
    if (block == NULL) {
        fprintf(stderr, "FAIL: alloc\n");
        return 1;
    }
    ctx = (EngineContext *)(block + ARENA_PERMANENT_BYTES);
    memset(&stats, 0, sizeof(stats));
    vt.name = "HEADLESS_LOOPBACK";
    vt.open = srv_open;
    vt.close = srv_close;
    vt.send_packet = srv_send;
    vt.recv_packet = srv_recv;

    if (!engine_init(ctx, block, HEADLESS_ARENA_BYTES, NULL, NULL, NULL, NULL)) {
        fprintf(stderr, "FAIL: engine_init\n");
        hal_free_block(block);
        return 1;
    }
    /* Re-partition strictly with ZERO MediaArena for headless budget */
    arena_init(&ctx->permanent_arena, block, ARENA_PERMANENT_BYTES);
    arena_init(&ctx->session_arena, block + ARENA_PERMANENT_BYTES, ARENA_SESSION_BYTES);
    ctx->session_arena.offset = (sizeof(EngineContext) + 7U) & ~((size_t)7U);
    arena_init(&ctx->media_arena, NULL, 0U);
    arena_init(&ctx->scratch_arena, block + ARENA_PERMANENT_BYTES + ARENA_SESSION_BYTES, ARENA_SCRATCH_BYTES);

    sim_start_new_game(ctx, 4U);
    net_session_init(&ns, true, "ZASIM1", &vt, &stats);

    for (t = 0U; t < ticks; t++) {
        net_poll(&ns, ctx);
        engine_step_frame(ctx, SIM_TICK_US, pads, 4U);
        if ((t % 3U) == 0U) {
            net_tick_20hz(&ns, ctx);
        }
    }

    printf("Zaid Asim Headless Server PASS\n");
    printf("  Headless Arena = %u B (ceiling <= 131072 B, ZERO MediaArena)\n", (unsigned)HEADLESS_ARENA_BYTES);
    printf("  EngineContext  = %zu B / %u B\n", sizeof(EngineContext), (unsigned)ARENA_SESSION_BYTES);
    printf("  NetSession     = %zu B\n", sizeof(NetSession));
    printf("  Simulated      = %u ticks (4 split-screen players, day=%u min=%u)\n",
           (unsigned)ticks, (unsigned)ctx->day_number, (unsigned)ctx->world_minute);

    hal_free_block(block);
    return 0;
}
