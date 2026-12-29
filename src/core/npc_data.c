#include <stddef.h>
#include "npc_data.h"

/* Activity animation tags (referenced by ScheduleEntry.activity_anim) */
enum {
    ACT_IDLE     = 0,
    ACT_HAMMER   = 1,
    ACT_COOK     = 2,
    ACT_SWEEP    = 3,
    ACT_READ     = 4,
    ACT_SPAR     = 5,
    ACT_FISH     = 6,
    ACT_PATROL   = 7
};

/* ---------- 6 Village Services ---------- */
static const ScheduleEntry s_sched_bram[5] = {
    {  360U, ROOM_ID_VILLAGE, 16U, 20U, DIR_NORTH, ACT_HAMMER, 0U },
    {  540U, ROOM_ID_VILLAGE, 11U, 21U, DIR_SOUTH, ACT_IDLE,   0U },
    {  780U, ROOM_ID_VILLAGE, 16U, 20U, DIR_NORTH, ACT_HAMMER, 0U },
    { 1140U, ROOM_ID_VILLAGE, 14U, 42U, DIR_NORTH, ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 11U, 21U, DIR_NORTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_nani_tara[5] = {
    {  360U, ROOM_ID_VILLAGE, 13U, 42U, DIR_NORTH, ACT_COOK,   0U },
    {  600U, ROOM_ID_VILLAGE, 15U, 42U, DIR_NORTH, ACT_COOK,   0U },
    {  840U, ROOM_ID_VILLAGE, 13U, 42U, DIR_NORTH, ACT_COOK,   0U },
    { 1080U, ROOM_ID_VILLAGE, 14U, 43U, DIR_SOUTH, ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 15U, 42U, DIR_NORTH, ACT_SWEEP,  0U }
};

static const ScheduleEntry s_sched_oren[5] = {
    {  360U, ROOM_ID_VILLAGE, 48U, 41U, DIR_EAST,  ACT_HAMMER, 0U },
    {  570U, ROOM_ID_VILLAGE, 24U, 42U, DIR_NORTH, ACT_HAMMER, 0U },
    {  810U, ROOM_ID_VILLAGE, 50U, 41U, DIR_SOUTH, ACT_SWEEP,  0U },
    { 1050U, ROOM_ID_VILLAGE, 38U, 42U, DIR_NORTH, ACT_IDLE,   0U },
    { 1260U, ROOM_ID_VILLAGE, 49U, 47U, DIR_WEST,  ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_elder_vael[5] = {
    {  360U, ROOM_ID_TEMPLE,  10U,  4U, DIR_SOUTH, ACT_READ,   0U },
    {  600U, ROOM_ID_VILLAGE, 31U, 10U, DIR_SOUTH, ACT_IDLE,   0U },
    {  840U, ROOM_ID_TEMPLE,  13U,  4U, DIR_SOUTH, ACT_READ,   0U },
    { 1080U, ROOM_ID_VILLAGE, 47U,  7U, DIR_NORTH, ACT_READ,   0U },
    { 1320U, ROOM_ID_TEMPLE,  10U,  4U, DIR_SOUTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_master_kael[5] = {
    {  360U, ROOM_ID_GYM,     11U,  5U, DIR_SOUTH, ACT_SPAR,   0U },
    {  570U, ROOM_ID_VILLAGE, 50U, 22U, DIR_SOUTH, ACT_IDLE,   0U },
    {  780U, ROOM_ID_GYM,     12U,  5U, DIR_SOUTH, ACT_SPAR,   0U },
    { 1080U, ROOM_ID_VILLAGE, 52U, 24U, DIR_WEST,  ACT_SPAR,   0U },
    { 1320U, ROOM_ID_GYM,     11U,  5U, DIR_SOUTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_lina[5] = {
    {  360U, ROOM_ID_VILLAGE, 10U, 26U, DIR_NORTH, ACT_SWEEP,  0U },
    {  600U, ROOM_ID_VILLAGE, 18U, 29U, DIR_SOUTH, ACT_IDLE,   0U },
    {  840U, ROOM_ID_VILLAGE, 11U, 26U, DIR_NORTH, ACT_IDLE,   0U },
    { 1110U, ROOM_ID_VILLAGE, 29U, 22U, DIR_EAST,  ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 18U, 29U, DIR_NORTH, ACT_IDLE,   0U }
};

/* ---------- 6 Recruitable Dungeon Companions ---------- */
static const ScheduleEntry s_sched_rohan[5] = {
    {  360U, ROOM_ID_VILLAGE, 28U, 22U, DIR_EAST,  ACT_PATROL, 0U },
    {  570U, ROOM_ID_VILLAGE, 47U, 24U, DIR_EAST,  ACT_SPAR,   0U },
    {  840U, ROOM_ID_VILLAGE, 31U, 12U, DIR_NORTH, ACT_PATROL, 0U },
    { 1110U, ROOM_ID_VILLAGE, 12U, 42U, DIR_EAST,  ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 29U, 24U, DIR_SOUTH, ACT_PATROL, 0U }
};

static const ScheduleEntry s_sched_mira[5] = {
    {  360U, ROOM_ID_VILLAGE, 20U, 10U, DIR_NORTH, ACT_PATROL, 0U },
    {  600U, ROOM_ID_VILLAGE, 15U, 21U, DIR_NORTH, ACT_IDLE,   0U },
    {  840U, ROOM_ID_VILLAGE, 21U, 10U, DIR_NORTH, ACT_PATROL, 0U },
    { 1080U, ROOM_ID_VILLAGE, 16U, 43U, DIR_WEST,  ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 20U, 10U, DIR_SOUTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_dax[5] = {
    {  360U, ROOM_ID_VILLAGE, 33U, 22U, DIR_WEST,  ACT_SPAR,   0U },
    {  570U, ROOM_ID_VILLAGE, 32U, 11U, DIR_NORTH, ACT_IDLE,   0U },
    {  810U, ROOM_ID_VILLAGE, 53U, 24U, DIR_WEST,  ACT_SPAR,   0U },
    { 1080U, ROOM_ID_VILLAGE, 30U, 24U, DIR_EAST,  ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 32U, 26U, DIR_NORTH, ACT_PATROL, 0U }
};

static const ScheduleEntry s_sched_sera[5] = {
    {  360U, ROOM_ID_VILLAGE, 30U, 28U, DIR_SOUTH, ACT_IDLE,   0U },
    {  600U, ROOM_ID_VILLAGE, 46U, 10U, DIR_EAST,  ACT_READ,   0U },
    {  840U, ROOM_ID_VILLAGE, 27U, 23U, DIR_EAST,  ACT_IDLE,   0U },
    { 1080U, ROOM_ID_VILLAGE, 13U, 43U, DIR_NORTH, ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 30U, 26U, DIR_SOUTH, ACT_PATROL, 0U }
};

static const ScheduleEntry s_sched_tovin[5] = {
    {  360U, ROOM_ID_VILLAGE, 50U, 48U, DIR_SOUTH, ACT_IDLE,   0U },
    {  600U, ROOM_ID_VILLAGE, 34U, 31U, DIR_WEST,  ACT_PATROL, 0U },
    {  840U, ROOM_ID_VILLAGE, 17U, 21U, DIR_NORTH, ACT_IDLE,   0U },
    { 1080U, ROOM_ID_VILLAGE, 33U, 25U, DIR_NORTH, ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 51U, 48U, DIR_NORTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_yuki[5] = {
    {  360U, ROOM_ID_GYM,     12U, 12U, DIR_NORTH, ACT_SPAR,   0U },
    {  600U, ROOM_ID_VILLAGE, 32U, 10U, DIR_NORTH, ACT_IDLE,   0U },
    {  840U, ROOM_ID_VILLAGE, 48U, 26U, DIR_NORTH, ACT_SPAR,   0U },
    { 1080U, ROOM_ID_VILLAGE, 36U, 23U, DIR_WEST,  ACT_IDLE,   0U },
    { 1320U, ROOM_ID_GYM,     12U, 12U, DIR_SOUTH, ACT_IDLE,   0U }
};

/* ---------- 8 Townsfolk & Story Villagers ---------- */
static const ScheduleEntry s_sched_old_jorin[5] = {
    {  360U, ROOM_ID_VILLAGE, 18U, 10U, DIR_NORTH, ACT_IDLE,   0U },
    {  600U, ROOM_ID_VILLAGE, 14U, 22U, DIR_EAST,  ACT_IDLE,   0U },
    {  840U, ROOM_ID_VILLAGE, 11U, 43U, DIR_EAST,  ACT_IDLE,   0U },
    { 1080U, ROOM_ID_VILLAGE, 23U, 10U, DIR_WEST,  ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 11U, 43U, DIR_NORTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_kavi[5] = {
    {  360U, ROOM_ID_VILLAGE, 24U, 31U, DIR_EAST,  ACT_PATROL, 0U },
    {  540U, ROOM_ID_VILLAGE, 38U, 31U, DIR_WEST,  ACT_PATROL, 0U },
    {  780U, ROOM_ID_VILLAGE, 31U, 24U, DIR_SOUTH, ACT_PATROL, 0U },
    { 1020U, ROOM_ID_VILLAGE, 44U, 31U, DIR_WEST,  ACT_IDLE,   0U },
    { 1260U, ROOM_ID_VILLAGE, 24U, 42U, DIR_NORTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_meera[5] = {
    {  360U, ROOM_ID_VILLAGE, 25U, 31U, DIR_SOUTH, ACT_PATROL, 0U },
    {  570U, ROOM_ID_VILLAGE, 35U, 23U, DIR_WEST,  ACT_IDLE,   0U },
    {  810U, ROOM_ID_VILLAGE, 39U, 31U, DIR_SOUTH, ACT_PATROL, 0U },
    { 1050U, ROOM_ID_VILLAGE, 13U, 49U, DIR_WEST,  ACT_IDLE,   0U },
    { 1290U, ROOM_ID_VILLAGE, 38U, 42U, DIR_NORTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_scribe_arin[5] = {
    {  360U, ROOM_ID_TEMPLE,  10U, 11U, DIR_WEST,  ACT_READ,   0U },
    {  600U, ROOM_ID_VILLAGE, 49U,  6U, DIR_WEST,  ACT_READ,   0U },
    {  840U, ROOM_ID_TEMPLE,  13U, 11U, DIR_EAST,  ACT_READ,   0U },
    { 1080U, ROOM_ID_VILLAGE, 34U, 10U, DIR_EAST,  ACT_READ,   0U },
    { 1320U, ROOM_ID_TEMPLE,  10U, 11U, DIR_NORTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_fenn[5] = {
    {  360U, ROOM_ID_VILLAGE, 18U, 31U, DIR_SOUTH, ACT_FISH,   0U },
    {  630U, ROOM_ID_VILLAGE, 28U, 31U, DIR_SOUTH, ACT_FISH,   0U },
    {  900U, ROOM_ID_VILLAGE, 31U, 31U, DIR_EAST,  ACT_FISH,   0U },
    { 1140U, ROOM_ID_VILLAGE, 16U, 42U, DIR_WEST,  ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 18U, 31U, DIR_SOUTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_garrick[5] = {
    {  360U, ROOM_ID_VILLAGE, 31U, 16U, DIR_SOUTH, ACT_PATROL, 0U },
    {  600U, ROOM_ID_VILLAGE, 32U, 28U, DIR_SOUTH, ACT_PATROL, 0U },
    {  840U, ROOM_ID_VILLAGE, 46U, 23U, DIR_EAST,  ACT_PATROL, 0U },
    { 1080U, ROOM_ID_VILLAGE, 30U, 16U, DIR_SOUTH, ACT_PATROL, 0U },
    { 1320U, ROOM_ID_VILLAGE, 31U, 20U, DIR_NORTH, ACT_PATROL, 0U }
};

static const ScheduleEntry s_sched_hana[5] = {
    {  360U, ROOM_ID_VILLAGE,  8U, 49U, DIR_SOUTH, ACT_SWEEP,  0U },
    {  600U, ROOM_ID_VILLAGE, 12U, 42U, DIR_EAST,  ACT_IDLE,   0U },
    {  840U, ROOM_ID_VILLAGE, 49U,  7U, DIR_EAST,  ACT_SWEEP,  0U },
    { 1080U, ROOM_ID_VILLAGE, 10U, 50U, DIR_NORTH, ACT_IDLE,   0U },
    { 1320U, ROOM_ID_VILLAGE, 14U, 42U, DIR_NORTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_milo[5] = {
    {  360U, ROOM_ID_VILLAGE, 34U, 21U, DIR_EAST,  ACT_IDLE,   0U },
    {  570U, ROOM_ID_VILLAGE, 33U, 31U, DIR_NORTH, ACT_IDLE,   0U },
    {  810U, ROOM_ID_VILLAGE, 31U, 44U, DIR_SOUTH, ACT_IDLE,   0U },
    { 1050U, ROOM_ID_VILLAGE, 17U, 43U, DIR_WEST,  ACT_IDLE,   0U },
    { 1290U, ROOM_ID_VILLAGE, 34U, 22U, DIR_SOUTH, ACT_IDLE,   0U }
};

/* ---------- 12 Ambient Villagers ---------- */
static const ScheduleEntry s_sched_amb_0[4] = {
    {  360U, ROOM_ID_VILLAGE, 18U, 22U, DIR_WEST,  ACT_IDLE,   0U },
    {  660U, ROOM_ID_VILLAGE, 26U, 21U, DIR_EAST,  ACT_IDLE,   0U },
    {  960U, ROOM_ID_VILLAGE, 17U, 22U, DIR_NORTH, ACT_IDLE,   0U },
    { 1260U, ROOM_ID_VILLAGE, 26U, 22U, DIR_SOUTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_1[4] = {
    {  360U, ROOM_ID_VILLAGE, 28U, 10U, DIR_NORTH, ACT_SWEEP,  0U },
    {  660U, ROOM_ID_VILLAGE, 33U, 12U, DIR_SOUTH, ACT_IDLE,   0U },
    {  960U, ROOM_ID_VILLAGE, 27U, 11U, DIR_EAST,  ACT_IDLE,   0U },
    { 1260U, ROOM_ID_VILLAGE, 30U, 15U, DIR_NORTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_2[4] = {
    {  360U, ROOM_ID_VILLAGE, 11U, 41U, DIR_EAST,  ACT_IDLE,   0U },
    {  660U, ROOM_ID_VILLAGE, 26U, 24U, DIR_EAST,  ACT_IDLE,   0U },
    {  960U, ROOM_ID_VILLAGE, 16U, 44U, DIR_NORTH, ACT_IDLE,   0U },
    { 1260U, ROOM_ID_VILLAGE, 11U, 44U, DIR_EAST,  ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_3[4] = {
    {  360U, ROOM_ID_VILLAGE,  9U, 26U, DIR_NORTH, ACT_IDLE,   0U },
    {  660U, ROOM_ID_VILLAGE, 12U, 26U, DIR_WEST,  ACT_IDLE,   0U },
    {  960U, ROOM_ID_VILLAGE, 28U, 25U, DIR_NORTH, ACT_IDLE,   0U },
    { 1260U, ROOM_ID_VILLAGE, 11U, 27U, DIR_SOUTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_4[4] = {
    {  360U, ROOM_ID_TEMPLE,  10U, 14U, DIR_NORTH, ACT_READ,   0U },
    {  660U, ROOM_ID_VILLAGE, 46U,  7U, DIR_EAST,  ACT_READ,   0U },
    {  960U, ROOM_ID_TEMPLE,  13U, 14U, DIR_NORTH, ACT_READ,   0U },
    { 1260U, ROOM_ID_VILLAGE, 49U, 10U, DIR_WEST,  ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_5[4] = {
    {  360U, ROOM_ID_VILLAGE, 47U, 25U, DIR_NORTH, ACT_IDLE,   0U },
    {  660U, ROOM_ID_GYM,      4U, 10U, DIR_EAST,  ACT_IDLE,   0U },
    {  960U, ROOM_ID_VILLAGE, 53U, 25U, DIR_NORTH, ACT_IDLE,   0U },
    { 1260U, ROOM_ID_GYM,     19U, 10U, DIR_WEST,  ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_6[4] = {
    {  360U, ROOM_ID_VILLAGE, 32U, 25U, DIR_SOUTH, ACT_PATROL, 0U },
    {  660U, ROOM_ID_VILLAGE, 31U, 36U, DIR_NORTH, ACT_PATROL, 0U },
    {  960U, ROOM_ID_VILLAGE, 42U, 22U, DIR_WEST,  ACT_PATROL, 0U },
    { 1260U, ROOM_ID_VILLAGE, 20U, 22U, DIR_EAST,  ACT_PATROL, 0U }
};

static const ScheduleEntry s_sched_amb_7[4] = {
    {  360U, ROOM_ID_VILLAGE,  9U, 48U, DIR_WEST,  ACT_SWEEP,  0U },
    {  660U, ROOM_ID_VILLAGE, 13U, 50U, DIR_WEST,  ACT_SWEEP,  0U },
    {  960U, ROOM_ID_VILLAGE,  7U, 51U, DIR_NORTH, ACT_IDLE,   0U },
    { 1260U, ROOM_ID_VILLAGE, 13U, 47U, DIR_SOUTH, ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_8[4] = {
    {  360U, ROOM_ID_VILLAGE, 47U, 48U, DIR_EAST,  ACT_HAMMER, 0U },
    {  660U, ROOM_ID_VILLAGE, 51U, 41U, DIR_SOUTH, ACT_IDLE,   0U },
    {  960U, ROOM_ID_VILLAGE, 48U, 46U, DIR_SOUTH, ACT_SWEEP,  0U },
    { 1260U, ROOM_ID_VILLAGE, 52U, 47U, DIR_WEST,  ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_9[4] = {
    {  360U, ROOM_ID_VILLAGE, 44U, 31U, DIR_SOUTH, ACT_FISH,   0U },
    {  660U, ROOM_ID_VILLAGE, 48U, 31U, DIR_SOUTH, ACT_FISH,   0U },
    {  960U, ROOM_ID_VILLAGE, 38U, 31U, DIR_SOUTH, ACT_FISH,   0U },
    { 1260U, ROOM_ID_VILLAGE, 44U, 31U, DIR_WEST,  ACT_IDLE,   0U }
};

static const ScheduleEntry s_sched_amb_10[4] = {
    {  360U, ROOM_ID_VILLAGE, 32U, 44U, DIR_NORTH, ACT_PATROL, 0U },
    {  660U, ROOM_ID_VILLAGE, 25U, 53U, DIR_EAST,  ACT_PATROL, 0U },
    {  960U, ROOM_ID_VILLAGE, 37U, 53U, DIR_WEST,  ACT_PATROL, 0U },
    { 1260U, ROOM_ID_VILLAGE, 31U, 48U, DIR_SOUTH, ACT_PATROL, 0U }
};

static const ScheduleEntry s_sched_amb_11[4] = {
    {  360U, ROOM_ID_VILLAGE, 33U, 10U, DIR_NORTH, ACT_IDLE,   0U },
    {  660U, ROOM_ID_TEMPLE,  11U, 15U, DIR_NORTH, ACT_READ,   0U },
    {  960U, ROOM_ID_VILLAGE, 48U,  6U, DIR_SOUTH, ACT_IDLE,   0U },
    { 1260U, ROOM_ID_VILLAGE, 30U, 11U, DIR_NORTH, ACT_IDLE,   0U }
};

/* ---------- Master Read-Only ROM Roster (20 Named + 12 Ambient) ---------- */
const NpcDef g_npc_defs[MAX_TOTAL_NPCS] = {
    /* 0..5: Village Services */
    { NPC_BRAM, NPC_CAT_SERVICE, ROOM_ID_VILLAGE, 5U,
      "Bram", "Hard stone breaks steel. Keep your blade sharp.",
      s_sched_bram, { 0U, 3U, 1U, 1U, 1U, 2U, 0U, 0U } },
    { NPC_NANI_TARA, NPC_CAT_SERVICE, ROOM_ID_VILLAGE, 5U,
      "Nani Tara", "One hot bowl before you step down the stairs.",
      s_sched_nani_tara, { 1U, 2U, 4U, 3U, 4U, 1U, 1U, 0U } },
    { NPC_OREN, NPC_CAT_SERVICE, ROOM_ID_VILLAGE, 5U,
      "Oren", "Good timber lasts longer than the deepest storm.",
      s_sched_oren, { 0U, 1U, 2U, 4U, 5U, 0U, 0U, 0U } },
    { NPC_ELDER_VAEL, NPC_CAT_SERVICE, ROOM_ID_TEMPLE, 5U,
      "Elder Vael", "The northern seal opens to quiet steps.",
      s_sched_elder_vael, { 0U, 2U, 6U, 6U, 7U, 3U, 2U, 0U } },
    { NPC_MASTER_KAEL, NPC_CAT_SERVICE, ROOM_ID_GYM, 5U,
      "Master Kael", "No loot lost here. Only pride and footing.",
      s_sched_master_kael, { 0U, 3U, 3U, 0U, 2U, 4U, 3U, 0U } },
    { NPC_LINA, NPC_CAT_SERVICE, ROOM_ID_VILLAGE, 5U,
      "Lina", "Use the mirror beside any porch to change colors.",
      s_sched_lina, { 1U, 1U, 5U, 2U, 6U, 2U, 1U, 0U } },

    /* 6..11: Recruitable Dungeon Companions */
    { NPC_ROHAN, NPC_CAT_COMPANION, ROOM_ID_VILLAGE, 5U,
      "Rohan", "I hold the line. You watch the flanks.",
      s_sched_rohan, { 0U, 2U, 0U, 5U, 3U, 0U, 3U, 0U } },
    { NPC_MIRA, NPC_CAT_COMPANION, ROOM_ID_VILLAGE, 5U,
      "Mira", "Cracked sandstone always sounds hollow.",
      s_sched_mira, { 1U, 1U, 7U, 1U, 8U, 5U, 2U, 0U } },
    { NPC_DAX, NPC_CAT_COMPANION, ROOM_ID_VILLAGE, 5U,
      "Dax", "Third swing hits hardest. Do not waste it.",
      s_sched_dax, { 0U, 4U, 8U, 0U, 9U, 1U, 4U, 0U } },
    { NPC_SERA, NPC_CAT_COMPANION, ROOM_ID_VILLAGE, 5U,
      "Sera", "Stay near my lantern when the halls go cold.",
      s_sched_sera, { 1U, 0U, 9U, 7U, 10U, 6U, 1U, 0U } },
    { NPC_TOVIN, NPC_CAT_COMPANION, ROOM_ID_VILLAGE, 5U,
      "Tovin", "Iron caltrops buy three breaths against a Stalker.",
      s_sched_tovin, { 0U, 3U, 10U, 4U, 11U, 2U, 2U, 0U } },
    { NPC_YUKI, NPC_CAT_COMPANION, ROOM_ID_GYM, 5U,
      "Yuki", "Roll past the swing, then strike twice.",
      s_sched_yuki, { 1U, 0U, 11U, 0U, 12U, 7U, 5U, 0U } },

    /* 12..19: Townsfolk & Story Villagers */
    { NPC_OLD_JORIN, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Old Jorin", "Basalt rings loud. Dig soft earth to slip away.",
      s_sched_old_jorin, { 0U, 4U, 6U, 6U, 13U, 3U, 0U, 0U } },
    { NPC_KAVI, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Kavi", "The stone towpath goes straight under the bridge!",
      s_sched_kavi, { 0U, 2U, 2U, 1U, 14U, 4U, 0U, 0U } },
    { NPC_MEERA, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Meera", "Frogs hide in the tall grass by the bank.",
      s_sched_meera, { 1U, 3U, 3U, 2U, 15U, 5U, 0U, 0U } },
    { NPC_SCRIBE_ARIN, NPC_CAT_TOWNSFOLK, ROOM_ID_TEMPLE, 5U,
      "Scribe Arin", "Obsidian vaults outlast every king who sealed them.",
      s_sched_scribe_arin, { 0U, 1U, 4U, 5U, 7U, 6U, 2U, 0U } },
    { NPC_FENN, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Fenn", "Quiet water runs fastest below the arch.",
      s_sched_fenn, { 0U, 2U, 5U, 4U, 3U, 1U, 0U, 0U } },
    { NPC_GARRICK, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Garrick", "Midnight rings soon enough. Watch the dusk sky.",
      s_sched_garrick, { 0U, 3U, 1U, 0U, 1U, 0U, 3U, 0U } },
    { NPC_HANA, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Hana", "Whisper-herb keeps echoes down in the vaults.",
      s_sched_hana, { 1U, 1U, 8U, 3U, 8U, 2U, 1U, 0U } },
    { NPC_MILO, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Milo", "Two Stalkers patrol the first floor rings.",
      s_sched_milo, { 0U, 4U, 9U, 7U, 12U, 4U, 4U, 0U } },

    /* 20..31: 12 Ambient Villagers */
    { 20U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Artisan", "Bram's sparks carry clear across the square.",
      s_sched_amb_0, { 0U, 1U, 0U, 1U, 5U, 0U, 0U, 0U } },
    { 21U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Mason", "Those northern steps were cut from single slate.",
      s_sched_amb_1, { 0U, 2U, 3U, 4U, 13U, 2U, 0U, 0U } },
    { 22U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Baker", "Smell that? Spiced root broth is ready.",
      s_sched_amb_2, { 1U, 3U, 5U, 2U, 4U, 1U, 0U, 0U } },
    { 23U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Weaver", "Lina dyes the finest indigo cloaks.",
      s_sched_amb_3, { 1U, 0U, 7U, 5U, 9U, 3U, 0U, 0U } },
    { 24U, NPC_CAT_AMBIENT, ROOM_ID_TEMPLE, 4U,
      "Scholar", "Older stones hum when torches burn low.",
      s_sched_amb_4, { 0U, 2U, 4U, 6U, 6U, 4U, 1U, 0U } },
    { 25U, NPC_CAT_AMBIENT, ROOM_ID_GYM, 4U,
      "Spectator", "Master Kael trains harder than anyone here.",
      s_sched_amb_5, { 0U, 4U, 2U, 0U, 2U, 5U, 0U, 0U } },
    { 26U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Runner", "Wide roads make quick work of dusk errands.",
      s_sched_amb_6, { 1U, 1U, 10U, 3U, 10U, 6U, 2U, 0U } },
    { 27U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Gardener", "Rain keeps the river herbs sharp and sweet.",
      s_sched_amb_7, { 1U, 2U, 11U, 1U, 8U, 7U, 0U, 0U } },
    { 28U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Woodcutter", "Oren stacks cedar dry before the mist rises.",
      s_sched_amb_8, { 0U, 5U, 1U, 4U, 11U, 0U, 0U, 0U } },
    { 29U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Angler", "River silverbacks bite best near sundown.",
      s_sched_amb_9, { 0U, 3U, 6U, 2U, 14U, 1U, 0U, 0U } },
    { 30U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Watchman", "All lanterns lit along the south lane.",
      s_sched_amb_10, { 0U, 1U, 8U, 0U, 15U, 2U, 1U, 0U } },
    { 31U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Pilgrim", "Came up the valley road to see the altar.",
      s_sched_amb_11, { 1U, 0U, 9U, 7U, 7U, 3U, 2U, 0U } }
};

const NpcDef *npc_get_def(uint8_t npc_id) {
    if (npc_id >= MAX_TOTAL_NPCS) {
        return NULL;
    }
    return &g_npc_defs[npc_id];
}

const ScheduleEntry *npc_eval_schedule(uint8_t npc_id, uint16_t world_minute) {
    const NpcDef *def = npc_get_def(npc_id);
    const ScheduleEntry *best = NULL;
    uint8_t i;

    if (def == NULL || def->schedule == NULL || def->schedule_count == 0U) {
        return NULL;
    }
    best = &def->schedule[0];
    for (i = 0U; i < def->schedule_count; i++) {
        if (def->schedule[i].start_minute <= world_minute) {
            best = &def->schedule[i];
        } else {
            break;
        }
    }
    return best;
}
