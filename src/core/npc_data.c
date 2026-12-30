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

/* ---------- 6 Townsfolk (Living Villagers, 5-Stop Schedules) ---------- */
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

/* ---------- Read-Only Dialogue Tables (282 Classic-Adventure Lines) ---------- */
/* Strictly printable ASCII, <= 96 chars per line (fits DialogueState.text[128]). */

/* 0: Bram (Blacksmith) - 10 lines */
static const char s_dlg_bram_0[] = "Basalt dulls weak iron. Bring dungeon gems and I'll forge a stronger blade.";
static const char s_dlg_bram_1[] = "Harder stone eats cheap picks. Upgrade pick speed before deep obsidian seams.";
static const char s_dlg_bram_2[] = "Hear that steady ring? Morning anvil work wakes the plaza better than bells.";
static const char s_dlg_bram_3[] = "Even steel needs rest at dusk. Stop by my forge before you dive back down.";
static const char s_dlg_bram_4[] = "Browse my ledger when you visit: blades, pickaxes, and custom armor trims.";
static const char s_dlg_bram_5[] = "Thick bronze plates turn away Hunter claws better than a thin traveler tunic.";
static const char s_dlg_bram_6[] = "Quenched river water gives steel a fine temper. Better than harsh well brine.";
static const char s_dlg_bram_7[] = "Don't chip raw basalt bare-handed. A tempered edge saves hours of daylight.";
static const char s_dlg_bram_8[] = "The old furnace never goes truly cold. Coal glows right through rainy nights.";
static const char s_dlg_bram_9[] = "Keep your edge oiled and your shield strapped tight. Good luck down below.";
static const char *const s_lines_bram[10] = {
    s_dlg_bram_0, s_dlg_bram_1, s_dlg_bram_2, s_dlg_bram_3, s_dlg_bram_4,
    s_dlg_bram_5, s_dlg_bram_6, s_dlg_bram_7, s_dlg_bram_8, s_dlg_bram_9
};

/* 1: Martha (Soup Pavilion) - 10 lines */
static const char s_dlg_tara_0[] = "Sit by the pot, dear. One warm bowl grants swift feet down below.";
static const char s_dlg_tara_1[] = "Ginger root, river thyme, and pepper keep cavern chill out of your bones.";
static const char s_dlg_tara_2[] = "The market basket brought sweet figs today. Eat well before dusk arrives.";
static const char s_dlg_tara_3[] = "Nothing mends a weary delver like hot broth and a quiet hearthside bench.";
static const char s_dlg_tara_4[] = "Check my evening dinner menu! Roast stew and herb soup fill you right up.";
static const char s_dlg_tara_5[] = "Pack a bowl for the vaults. Sip safely inside a barrel when monsters prowl.";
static const char s_dlg_tara_6[] = "Fenn promised me a silverback trout before the lamps flicker on tonight.";
static const char s_dlg_tara_7[] = "Steam curls right out the pavilion eaves when cool wind blows off the river.";
static const char s_dlg_tara_8[] = "My grandmother kept this copper kettle shining long before the north road.";
static const char s_dlg_tara_9[] = "Never skip a meal before descending. Empty bellies make clumsy feet.";
static const char *const s_lines_tara[10] = {
    s_dlg_tara_0, s_dlg_tara_1, s_dlg_tara_2, s_dlg_tara_3, s_dlg_tara_4,
    s_dlg_tara_5, s_dlg_tara_6, s_dlg_tara_7, s_dlg_tara_8, s_dlg_tara_9
};

/* 2: Oren (Carpenter) - 10 lines */
static const char s_dlg_oren_0[] = "Dry cedar holds the roof tight when autumn rain sweeps across the bridge.";
static const char s_dlg_oren_1[] = "A stout plank keeps the river crossing safe, timber wagon or fruit cart.";
static const char s_dlg_oren_2[] = "Cracked temple stone groans like old oak. Never ignore a hollow seam.";
static const char s_dlg_oren_3[] = "Checked every lantern post along the square. Solid mortise and tenon.";
static const char s_dlg_oren_4[] = "Built the Community Center rafters myself. Fine place for village gatherings.";
static const char s_dlg_oren_5[] = "Fitted new hinges on your cottage door. Rest easy in your own bed tonight.";
static const char s_dlg_oren_6[] = "Empty oak barrels in the vaults make fine cover if you slip inside quietly.";
static const char s_dlg_oren_7[] = "The barn fence keeps the bull and sheep cozy while the piglet naps inside.";
static const char s_dlg_oren_8[] = "Keep sawdust swept away from the bridge rails. Wet shavings turn slippery.";
static const char s_dlg_oren_9[] = "A level beam and a sharp plane never ask for applause, just honest craft.";
static const char *const s_lines_oren[10] = {
    s_dlg_oren_0, s_dlg_oren_1, s_dlg_oren_2, s_dlg_oren_3, s_dlg_oren_4,
    s_dlg_oren_5, s_dlg_oren_6, s_dlg_oren_7, s_dlg_oren_8, s_dlg_oren_9
};

/* 3: Elder Vael (Temple Elder) - 10 lines */
static const char s_dlg_vael_0[] = "Climb the north steps with care. The vault remembers every footstep.";
static const char s_dlg_vael_1[] = "Beneath the quiet altar lie endless halls sealed by forgotten kings.";
static const char s_dlg_vael_2[] = "When dusk turns to night, hear the bell. Surface before midnight shifts stone.";
static const char s_dlg_vael_3[] = "A steady lantern is worth ten swords when the deep halls grow silent.";
static const char s_dlg_vael_4[] = "Arcane scholars bless strong hearts and steady arms for those who seek them.";
static const char s_dlg_vael_5[] = "Three Stalkers guard the old vaults: the Hunter, the Trapper, and the Lurker.";
static const char s_dlg_vael_6[] = "Old miners still chip forgotten rock down below, caring naught for chests.";
static const char s_dlg_vael_7[] = "Stone remembers patience. Listen for hollow echoes before you swing your pick.";
static const char s_dlg_vael_8[] = "Return to your cottage bed whenever weariness weighs heavy on your shoulders.";
static const char s_dlg_vael_9[] = "May the temple lamps keep your path bright from dawn until the evening bell.";
static const char *const s_lines_vael[10] = {
    s_dlg_vael_0, s_dlg_vael_1, s_dlg_vael_2, s_dlg_vael_3, s_dlg_vael_4,
    s_dlg_vael_5, s_dlg_vael_6, s_dlg_vael_7, s_dlg_vael_8, s_dlg_vael_9
};

/* 4: Master Kael (Gym Master) - 10 lines */
static const char s_dlg_kael_0[] = "Spar inside the Gym whenever you please. Your gems stay safe here.";
static const char s_dlg_kael_1[] = "The true guardians wait inside this ring, never in the digging halls below.";
static const char s_dlg_kael_2[] = "Watch a foe's shoulders before you swing. Footwork wins more than fury.";
static const char s_dlg_kael_3[] = "Step light, strike on the opening, and never rush your third cut.";
static const char s_dlg_kael_4[] = "Strength charms from the wizard help, yet timing breaks the toughest guard.";
static const char s_dlg_kael_5[] = "A crisp dash slips cleanly past wide sweeps. Save stamina for the counter.";
static const char s_dlg_kael_6[] = "No shame in pausing behind cover to mend a wound and catch your breath.";
static const char s_dlg_kael_7[] = "Even the rooster down by the barn keeps better morning discipline than Dax.";
static const char s_dlg_kael_8[] = "Listen to the brass bell at dusk. Tomorrow always brings a cleaner bout.";
static const char s_dlg_kael_9[] = "When you feel ready, step onto the mat and test the iron in your wrists.";
static const char *const s_lines_kael[10] = {
    s_dlg_kael_0, s_dlg_kael_1, s_dlg_kael_2, s_dlg_kael_3, s_dlg_kael_4,
    s_dlg_kael_5, s_dlg_kael_6, s_dlg_kael_7, s_dlg_kael_8, s_dlg_kael_9
};

/* 5: Lina (Tailor) - 10 lines */
static const char s_dlg_lina_0[] = "Check the mirror inside your home if you fancy a fresh cloak color.";
static const char s_dlg_lina_1[] = "Indigo dye sets deepest in cool rain. My vats turned out lovely today.";
static const char s_dlg_lina_2[] = "Brought in saffron silk and dried spice sachets from the valley trader.";
static const char s_dlg_lina_3[] = "A stout hem saves you from snagging on sandstone ledges down in the dark.";
static const char s_dlg_lina_4[] = "The mirror belongs indoors by your bed, safe from dusty road puddles.";
static const char s_dlg_lina_5[] = "Sheared wool from the pasture sheep makes warm linings for winter delves.";
static const char s_dlg_lina_6[] = "Bram trims sturdy leather shoulders to match any tunic tint you choose.";
static const char s_dlg_lina_7[] = "The village cat loves napping right on top of my folded bolt of crimson.";
static const char s_dlg_lina_8[] = "Bright forest green looks wonderful under the warm lanterns in the plaza.";
static const char s_dlg_lina_9[] = "Sew a spare patch into your pocket. Barrels can be dusty hiding spots.";
static const char *const s_lines_lina[10] = {
    s_dlg_lina_0, s_dlg_lina_1, s_dlg_lina_2, s_dlg_lina_3, s_dlg_lina_4,
    s_dlg_lina_5, s_dlg_lina_6, s_dlg_lina_7, s_dlg_lina_8, s_dlg_lina_9
};

/* 6: Aldric (Townsfolk) - 9 lines */
static const char s_dlg_rohan_0[] = "Hold the hallway corners. Narrow stone favors a steady guard over chasing.";
static const char s_dlg_rohan_1[] = "If a Hunter locks onto you, break line of sight around a thick pillar.";
static const char s_dlg_rohan_2[] = "Good steel and a hot meal from Martha keep me ready from dawn till dusk.";
static const char s_dlg_rohan_3[] = "Upgraded armor softens heavy blows. Stop by Bram's shop when you can.";
static const char s_dlg_rohan_4[] = "An empty oak barrel buys precious quiet while a Stalker stalks right past.";
static const char s_dlg_rohan_5[] = "The village dog barked at midnight wind last night. Loyal little watchman.";
static const char s_dlg_rohan_6[] = "Old veterans still gather at the Community Center when rain hits the roof.";
static const char s_dlg_rohan_7[] = "Never linger in the deep vaults once the dusk bell tolls across the water.";
static const char s_dlg_rohan_8[] = "Keep your shield high and your footing dry. The bridge cobbles slick up fast.";
static const char *const s_lines_rohan[9] = {
    s_dlg_rohan_0, s_dlg_rohan_1, s_dlg_rohan_2, s_dlg_rohan_3, s_dlg_rohan_4,
    s_dlg_rohan_5, s_dlg_rohan_6, s_dlg_rohan_7, s_dlg_rohan_8
};

/* 7: Mira (Townsfolk) - 9 lines */
static const char s_dlg_mira_0[] = "Keep digging those quarry veins. Buried chests hide inside the rock!";
static const char s_dlg_mira_1[] = "Soft earth yields to any pick, but sandstone hides sweeter treasure inside.";
static const char s_dlg_mira_2[] = "Notice loose grit near a cracked wall? Strike it and listen for echoes.";
static const char s_dlg_mira_3[] = "Half the dust in my hair comes from chasing shiny veins past dusk.";
static const char s_dlg_mira_4[] = "Odd miners wander the vaults chipping stone. They never leave gems behind.";
static const char s_dlg_mira_5[] = "Better pickaxes from Bram chew through basalt in half the swings.";
static const char s_dlg_mira_6[] = "The little piglet by the barn roots through clover like a tiny prospector.";
static const char s_dlg_mira_7[] = "Hidden rooms love sitting just two tiles behind unremarkable brown earth.";
static const char s_dlg_mira_8[] = "Brush dust off your tunic at the mirror inside your home before supper.";
static const char *const s_lines_mira[9] = {
    s_dlg_mira_0, s_dlg_mira_1, s_dlg_mira_2, s_dlg_mira_3, s_dlg_mira_4,
    s_dlg_mira_5, s_dlg_mira_6, s_dlg_mira_7, s_dlg_mira_8
};

/* 8: Dax (Townsfolk) - 9 lines */
static const char s_dlg_dax_0[] = "Chain three slashes on the slimes. That third strike hits hardest.";
static const char s_dlg_dax_1[] = "Feel the weight when a blade connects? That brief pause means true steel.";
static const char s_dlg_dax_2[] = "Scarabs chatter before they lunge. Step aside and answer with a clean cut.";
static const char s_dlg_dax_3[] = "Master Kael says I swing too eager, yet the Gym bell respects my reach.";
static const char s_dlg_dax_4[] = "A bit of wizard strength charm turns even a bronze blade into a hammer.";
static const char s_dlg_dax_5[] = "If your hearts run low, duck inside a barrel and eat something from Martha.";
static const char s_dlg_dax_6[] = "The old bull in the pasture glared at my practice sword this morning.";
static const char s_dlg_dax_7[] = "Sprint across open bridges when sunlight hits them. Best breeze in town.";
static const char s_dlg_dax_8[] = "Check your weapon tier at Bram's forge. Sharp steel makes shorter fights.";
static const char *const s_lines_dax[9] = {
    s_dlg_dax_0, s_dlg_dax_1, s_dlg_dax_2, s_dlg_dax_3, s_dlg_dax_4,
    s_dlg_dax_5, s_dlg_dax_6, s_dlg_dax_7, s_dlg_dax_8
};

/* 9: Sera (Townsfolk) - 9 lines */
static const char s_dlg_sera_0[] = "Keep your lantern wick trimmed. A wider glow shows traps two paces sooner.";
static const char s_dlg_sera_1[] = "Extra light lets you spot cracked seams and Lurker shadows early.";
static const char s_dlg_sera_2[] = "Quiet temple candles burn steady without wind. I refill my oil from them.";
static const char s_dlg_sera_3[] = "When dusk falls over the river, village lamps guide everyone safely home.";
static const char s_dlg_sera_4[] = "The Lurker stays silent in dark corners until footsteps echo close by.";
static const char s_dlg_sera_5[] = "Warm hearthlight from the Community Center paints the stone lane amber.";
static const char s_dlg_sera_6[] = "A striped cat follows my lantern beam across the square after sundown.";
static const char s_dlg_sera_7[] = "Even hidden barrels catch a faint glint if you look closely near walls.";
static const char s_dlg_sera_8[] = "Morning fog fades quickly once the forge chimney sends smoke skyward.";
static const char *const s_lines_sera[9] = {
    s_dlg_sera_0, s_dlg_sera_1, s_dlg_sera_2, s_dlg_sera_3, s_dlg_sera_4,
    s_dlg_sera_5, s_dlg_sera_6, s_dlg_sera_7, s_dlg_sera_8
};

/* 10: Tovin (Townsfolk) - 9 lines */
static const char s_dlg_tovin_0[] = "The Trapper always tries to cut ahead of your path. Never sprint blindly.";
static const char s_dlg_tovin_1[] = "Dug tunnels make great escape loops when the Hunter closes in fast.";
static const char s_dlg_tovin_2[] = "Listen before rounding corners. Silent stone often hides a waiting Lurker.";
static const char s_dlg_tovin_3[] = "Coiled wire, brass pins, and patience. That's all a scout ever needs.";
static const char s_dlg_tovin_4[] = "Slip into a dungeon barrel once you break sight. Wait till footsteps fade.";
static const char s_dlg_tovin_5[] = "Wizard stamina charms let you shrug off long runs across the lower halls.";
static const char s_dlg_tovin_6[] = "Check under the bridge rails at noon. Coolest shade anywhere in the valley.";
static const char s_dlg_tovin_7[] = "Even the baby chick darts under the barn shadow when a hawk drifts high.";
static const char s_dlg_tovin_8[] = "Always leave yourself a second doorway. Dead ends belong to the Stalkers.";
static const char *const s_lines_tovin[9] = {
    s_dlg_tovin_0, s_dlg_tovin_1, s_dlg_tovin_2, s_dlg_tovin_3, s_dlg_tovin_4,
    s_dlg_tovin_5, s_dlg_tovin_6, s_dlg_tovin_7, s_dlg_tovin_8
};

/* 11: Rowan (Townsfolk) - 9 lines */
static const char s_dlg_yuki_0[] = "Wait for the glint before a blow, roll wide, then answer fast.";
static const char s_dlg_yuki_1[] = "The Gym guardians telegraph every sweep. Trust your eyes, not panic.";
static const char s_dlg_yuki_2[] = "A quick dash clears tight corridors when stone leaves no room to back up.";
static const char s_dlg_yuki_3[] = "Cool morning breeze off the bridge keeps my shoulders loose for sparring.";
static const char s_dlg_yuki_4[] = "Higher max health from arcane blessings buys room for a bold mistake.";
static const char s_dlg_yuki_5[] = "Save your best dinner dish from Martha for right after a tough floor.";
static const char s_dlg_yuki_6[] = "The Community Center noticeboard stays busy whenever a festival draws near.";
static const char s_dlg_yuki_7[] = "Sheep stay remarkably calm in thunder. I try to borrow that stillness.";
static const char s_dlg_yuki_8[] = "Head home and sleep when dusk hits. Clear eyes win every morning duel.";
static const char *const s_lines_yuki[9] = {
    s_dlg_yuki_0, s_dlg_yuki_1, s_dlg_yuki_2, s_dlg_yuki_3, s_dlg_yuki_4,
    s_dlg_yuki_5, s_dlg_yuki_6, s_dlg_yuki_7, s_dlg_yuki_8
};

/* 12: Old Jorin (Townsfolk) - 9 lines */
static const char s_dlg_jorin_0[] = "Follow soft earth into sandstone veins. Deep rock hides lost vaults.";
static const char s_dlg_jorin_1[] = "In my youth we mapped three chambers just by tapping every mossy wall.";
static const char s_dlg_jorin_2[] = "A dull pick turns an easy dig into wasted daylight. Visit Bram often.";
static const char s_dlg_jorin_3[] = "Warm sun at noon, cool shade at dusk. This square has kept me company.";
static const char s_dlg_jorin_4[] = "Back when the temple stairs were fresh, nobody dared stay past midnight.";
static const char s_dlg_jorin_5[] = "I hid inside a salt barrel once until a Hunter sniffed right past my nose.";
static const char s_dlg_jorin_6[] = "Martha's broth tastes just like the pot her mother hung forty years ago.";
static const char s_dlg_jorin_7[] = "Old miners down below aren't unfriendly. They just care for stone alone.";
static const char s_dlg_jorin_8[] = "A good dog sleeps by the porch and knows when rain is coming before us.";
static const char *const s_lines_jorin[9] = {
    s_dlg_jorin_0, s_dlg_jorin_1, s_dlg_jorin_2, s_dlg_jorin_3, s_dlg_jorin_4,
    s_dlg_jorin_5, s_dlg_jorin_6, s_dlg_jorin_7, s_dlg_jorin_8
};

/* 13: Corin (Townsfolk) - 9 lines */
static const char s_dlg_kavi_0[] = "The stone towpath slips right under the bridge. Coolest spot in town!";
static const char s_dlg_kavi_1[] = "Market carts rolled in early with ripe plums, golden pears, and cinnamon.";
static const char s_dlg_kavi_2[] = "If you race across the cobbles after soup, you'll beat every shadow home.";
static const char s_dlg_kavi_3[] = "I skipped a flat slate five times across the eddy before breakfast today.";
static const char s_dlg_kavi_4[] = "Chased the piglet around the barn fence twice until it hid in the hay.";
static const char s_dlg_kavi_5[] = "The new mirror in your cottage beats checking reflections in the river.";
static const char s_dlg_kavi_6[] = "Even the rooster wakes up faster when Bram hits that iron anvil at dawn.";
static const char s_dlg_kavi_7[] = "Rain makes the temple stones gleam dark silver from across the plaza.";
static const char s_dlg_kavi_8[] = "If you hear the dusk bell, hustle north before the market awnings close.";
static const char *const s_lines_kavi[9] = {
    s_dlg_kavi_0, s_dlg_kavi_1, s_dlg_kavi_2, s_dlg_kavi_3, s_dlg_kavi_4,
    s_dlg_kavi_5, s_dlg_kavi_6, s_dlg_kavi_7, s_dlg_kavi_8
};

/* 14: Elara (Townsfolk) - 9 lines */
static const char s_dlg_meera_0[] = "Whenever dusk settles, tiny frogs start singing in the riverbank grass.";
static const char s_dlg_meera_1[] = "Morning mist clings to the willows until the forge warms the west lane.";
static const char s_dlg_meera_2[] = "I traded two woven baskets for dried cardamom and fresh orchard apples.";
static const char s_dlg_meera_3[] = "Hear the river murmur? It never hurries, yet it shapes the hardest stone.";
static const char s_dlg_meera_4[] = "Picked wild thyme for Martha's soup pavilion before the dew dried off.";
static const char s_dlg_meera_5[] = "A sleepy cat purred on the Community Center steps for half the afternoon.";
static const char s_dlg_meera_6[] = "Soft wool from the pasture sheep holds warmth on damp autumn evenings.";
static const char s_dlg_meera_7[] = "Folks say the wizard blends river herbs into charms for lasting strength.";
static const char s_dlg_meera_8[] = "Keep a gentle pace when evening falls. Lantern light feels warmer then.";
static const char *const s_lines_meera[9] = {
    s_dlg_meera_0, s_dlg_meera_1, s_dlg_meera_2, s_dlg_meera_3, s_dlg_meera_4,
    s_dlg_meera_5, s_dlg_meera_6, s_dlg_meera_7, s_dlg_meera_8
};

/* 15: Scribe Arin (Townsfolk) - 9 lines */
static const char s_dlg_arin_0[] = "The oldest kings sealed treasures in obsidian, far from open halls.";
static const char s_dlg_arin_1[] = "Notes warn of three Stalkers: Hunter, Trapper, and the silent Lurker.";
static const char s_dlg_arin_2[] = "Every cracked chamber holds a record of who built the temple stairs.";
static const char s_dlg_arin_3[] = "Ink dries fast in cool temple air, so I copy old scrolls before noon.";
static const char s_dlg_arin_4[] = "Vault blueprints list hollow hideout barrels tucked beside side corridors.";
static const char s_dlg_arin_5[] = "Guild records mention wandering miners whose picks never shatter gem veins.";
static const char s_dlg_arin_6[] = "Arcane tomes speak of wards that bolster a delver's health and stamina.";
static const char s_dlg_arin_7[] = "At midnight the ancient lock turns once and reshapes every carved hall.";
static const char s_dlg_arin_8[] = "Our Community Center archives preserve maps going back three generations.";
static const char *const s_lines_arin[9] = {
    s_dlg_arin_0, s_dlg_arin_1, s_dlg_arin_2, s_dlg_arin_3, s_dlg_arin_4,
    s_dlg_arin_5, s_dlg_arin_6, s_dlg_arin_7, s_dlg_arin_8
};

/* 16: Fenn (Townsfolk) - 9 lines */
static const char s_dlg_fenn_0[] = "The river runs clear today. You can count stones beneath the bridge arch.";
static const char s_dlg_fenn_1[] = "Silverback trout dart into shadow whenever a cloud crosses the sun.";
static const char s_dlg_fenn_2[] = "Patience by the water teaches the same calm needed beneath the temple.";
static const char s_dlg_fenn_3[] = "Martha always asks for one fresh catch when the evening pot runs low.";
static const char s_dlg_fenn_4[] = "The barn dog sits beside my tackle basket hoping for a stray minnow.";
static const char s_dlg_fenn_5[] = "Dusk bell echoes straight down the river channel. Time to reel in then.";
static const char s_dlg_fenn_6[] = "Saw a bright gem glint on the riverbed once, just a trick of sunlight.";
static const char s_dlg_fenn_7[] = "Good boots keep the chill off when you stand ankle-deep by the reeds.";
static const char s_dlg_fenn_8[] = "Quiet water hides deep pools, much like cracked walls hide buried vaults.";
static const char *const s_lines_fenn[9] = {
    s_dlg_fenn_0, s_dlg_fenn_1, s_dlg_fenn_2, s_dlg_fenn_3, s_dlg_fenn_4,
    s_dlg_fenn_5, s_dlg_fenn_6, s_dlg_fenn_7, s_dlg_fenn_8
};

/* 17: Garrick (Townsfolk) - 9 lines */
static const char s_dlg_garrick_0[] = "Watch the evening bell. Surface before midnight resets the stone hall.";
static const char s_dlg_garrick_1[] = "I walk the north gate and south bridge twice an hour. All quiet today.";
static const char s_dlg_garrick_2[] = "If a friend falls below, stand close and help pull them back upright.";
static const char s_dlg_garrick_3[] = "Good boots and dry cloak oil make a long watch pass without complaint.";
static const char s_dlg_garrick_4[] = "Barrels along dungeon corridors beat fighting three Stalkers at once.";
static const char s_dlg_garrick_5[] = "The Community Center stays lit late whenever travelers arrive on foot.";
static const char s_dlg_garrick_6[] = "Make sure the barn latch clicks shut before fog rolls in off the valley.";
static const char s_dlg_garrick_7[] = "A sturdy sword from Bram earns respect from even the boldest scarabs.";
static const char s_dlg_garrick_8[] = "Sleep well inside your cottage tonight. The watch has the square covered.";
static const char *const s_lines_garrick[9] = {
    s_dlg_garrick_0, s_dlg_garrick_1, s_dlg_garrick_2, s_dlg_garrick_3, s_dlg_garrick_4,
    s_dlg_garrick_5, s_dlg_garrick_6, s_dlg_garrick_7, s_dlg_garrick_8
};

/* 18: Hana (Townsfolk) - 9 lines */
static const char s_dlg_hana_0[] = "A little moss and rubble beside a wall often marks a hidden seam.";
static const char s_dlg_hana_1[] = "Swept the fallen leaves off the temple steps so nobody slips at dusk.";
static const char s_dlg_hana_2[] = "Picked sweet pomegranates and fresh mint down by the south cottage wall.";
static const char s_dlg_hana_3[] = "Quiet mornings suit this village best, just birdsong and Bram's hammer.";
static const char s_dlg_hana_4[] = "Left a handful of cracked grain out for the rooster and tiny yellow chick.";
static const char s_dlg_hana_5[] = "Your cottage smells lovely with fresh cedar and a tidy bed to come home to.";
static const char s_dlg_hana_6[] = "Rain beads on the bridge rails like tiny pearls before sliding to the river.";
static const char s_dlg_hana_7[] = "Martha saves the warmest corner stool for anyone returning from the ruins.";
static const char s_dlg_hana_8[] = "Look closely at pale dust on the floor. It whispers where treasure hides.";
static const char *const s_lines_hana[9] = {
    s_dlg_hana_0, s_dlg_hana_1, s_dlg_hana_2, s_dlg_hana_3, s_dlg_hana_4,
    s_dlg_hana_5, s_dlg_hana_6, s_dlg_hana_7, s_dlg_hana_8
};

/* 19: Milo (Townsfolk) - 9 lines */
static const char s_dlg_milo_0[] = "Keep moving along the outer loops. The Trapper always cuts ahead!";
static const char s_dlg_milo_1[] = "Duck through side passages you dug yourself. It throws off any chase.";
static const char s_dlg_milo_2[] = "Carried a crate of honeyed berries across the bridge without spilling one.";
static const char s_dlg_milo_3[] = "Once evening lanterns glow, the plaza feels like the safest place around.";
static const char s_dlg_milo_4[] = "Ever duck inside a barrel with a stew bowl? Quietest meal you'll ever eat.";
static const char s_dlg_milo_5[] = "I tried petting the bull once. Better to stick with the dog and the sheep.";
static const char s_dlg_milo_6[] = "Wizards charge a fair sum, yet extra strength saves plenty of swings.";
static const char s_dlg_milo_7[] = "Heard the dusk bell echo twice from the temple ridge. Storm rolling in?";
static const char s_dlg_milo_8[] = "Drop by the Community Center sometime. Someone always has a fine story.";
static const char *const s_lines_milo[9] = {
    s_dlg_milo_0, s_dlg_milo_1, s_dlg_milo_2, s_dlg_milo_3, s_dlg_milo_4,
    s_dlg_milo_5, s_dlg_milo_6, s_dlg_milo_7, s_dlg_milo_8
};

/* 20..31: 12 Ambient Villagers (8 lines each = 96 lines) */
static const char s_dlg_amb0_0[] = "Bram's anvil rings clear across the plaza from dawn till supper.";
static const char s_dlg_amb0_1[] = "Every iron pickaxe from that forge shines bright enough in the dark.";
static const char s_dlg_amb0_2[] = "Fine morning for mending brass hinges before the breeze picks up.";
static const char s_dlg_amb0_3[] = "Fresh armor clasps make a world of difference down in deep basalt.";
static const char s_dlg_amb0_4[] = "Hammer sparks look like fireflies whenever dusk settles over the lane.";
static const char s_dlg_amb0_5[] = "Keep your pick head wedged tight so it won't rattle on hard sandstone.";
static const char s_dlg_amb0_6[] = "Oren dropped off seasoned ash handles for the blacksmith this morning.";
static const char s_dlg_amb0_7[] = "Good metalwork lasts longer than the mason who laid the square.";
static const char *const s_lines_amb0[8] = {
    s_dlg_amb0_0, s_dlg_amb0_1, s_dlg_amb0_2, s_dlg_amb0_3,
    s_dlg_amb0_4, s_dlg_amb0_5, s_dlg_amb0_6, s_dlg_amb0_7
};

static const char s_dlg_amb1_0[] = "Whoever carved those north temple stairs built them to last ages.";
static const char s_dlg_amb1_1[] = "Look for hairline cracks in sandstone walls. Old masonry tells secrets.";
static const char s_dlg_amb1_2[] = "Sweeping stone dust away keeps carved reliefs crisp for another century.";
static const char s_dlg_amb1_3[] = "Limestone warms slowly in the sun and stays cozy long past dusk.";
static const char s_dlg_amb1_4[] = "The bridge arch holds ten times the weight of any market cart in town.";
static const char s_dlg_amb1_5[] = "Old dungeon miners swing sturdy picks, though they never touch vaults.";
static const char s_dlg_amb1_6[] = "We patched two loose cobblestones right outside the Community Center.";
static const char s_dlg_amb1_7[] = "Tap a wall gently with the pommel. Hollow stone answers straight back.";
static const char *const s_lines_amb1[8] = {
    s_dlg_amb1_0, s_dlg_amb1_1, s_dlg_amb1_2, s_dlg_amb1_3,
    s_dlg_amb1_4, s_dlg_amb1_5, s_dlg_amb1_6, s_dlg_amb1_7
};

static const char s_dlg_amb2_0[] = "Smell the hearth? Martha's herb broth warms the entire west lane.";
static const char s_dlg_amb2_1[] = "Flatbread brushed with roasted garlic sells out before the midday bell.";
static const char s_dlg_amb2_2[] = "I wrap a spare loaf in linen for anyone heading down the north steps.";
static const char s_dlg_amb2_3[] = "Order a full dinner at the pavilion before venturing into basalt halls.";
static const char s_dlg_amb2_4[] = "Even the stray cat hangs around the bakery sill hoping for a crust.";
static const char s_dlg_amb2_5[] = "Sweet fig tarts taste best beside a warm fire after a rainy walk.";
static const char s_dlg_amb2_6[] = "Flour dust settles everywhere, yet it smells far better than cave grit.";
static const char s_dlg_amb2_7[] = "Food stays fresh inside a pack if you need a quiet bite in a barrel.";
static const char *const s_lines_amb2[8] = {
    s_dlg_amb2_0, s_dlg_amb2_1, s_dlg_amb2_2, s_dlg_amb2_3,
    s_dlg_amb2_4, s_dlg_amb2_5, s_dlg_amb2_6, s_dlg_amb2_7
};

static const char s_dlg_amb3_0[] = "Fresh rain brings out the deepest indigo in Lina's dye vats.";
static const char s_dlg_amb3_1[] = "Golden ochre and forest moss make the finest cloaks in the valley.";
static const char s_dlg_amb3_2[] = "Check your home mirror sometime. A bold sash shines in lantern light.";
static const char s_dlg_amb3_3[] = "The barn sheep give soft wool every spring for warm traveling linings.";
static const char s_dlg_amb3_4[] = "Tight linen stitching keeps wind out when you cross the stone bridge.";
static const char s_dlg_amb3_5[] = "A tailor's mirror belongs inside the cottage, never out in the street.";
static const char s_dlg_amb3_6[] = "Dried lavender sachets keep cloak chests smelling fresh through winter.";
static const char s_dlg_amb3_7[] = "Earth tones hide well in shadowed halls, though crimson looks bolder.";
static const char *const s_lines_amb3[8] = {
    s_dlg_amb3_0, s_dlg_amb3_1, s_dlg_amb3_2, s_dlg_amb3_3,
    s_dlg_amb3_4, s_dlg_amb3_5, s_dlg_amb3_6, s_dlg_amb3_7
};

static const char s_dlg_amb4_0[] = "Even the temple stones stay warm beside these old brass lanterns.";
static const char s_dlg_amb4_1[] = "Ancient seals mark where buried vaults sleep beneath the deep basalt.";
static const char s_dlg_amb4_2[] = "Scribe Arin says the kings valued quiet craft over loud boasts.";
static const char s_dlg_amb4_3[] = "Study arcane blessings if you seek stronger health and steadier vigor.";
static const char s_dlg_amb4_4[] = "Three Stalkers share the ruins: Hunter chases, Trapper flanks, Lurker waits.";
static const char s_dlg_amb4_5[] = "Midnight resets every carved corridor below. Never ignore the dusk bell.";
static const char s_dlg_amb4_6[] = "Hollow storage barrels near arches once kept messengers out of sight.";
static const char s_dlg_amb4_7[] = "Old scrolls mention hidden chambers just off every sandstone seam.";
static const char *const s_lines_amb4[8] = {
    s_dlg_amb4_0, s_dlg_amb4_1, s_dlg_amb4_2, s_dlg_amb4_3,
    s_dlg_amb4_4, s_dlg_amb4_5, s_dlg_amb4_6, s_dlg_amb4_7
};

static const char s_dlg_amb5_0[] = "Footwork beats strength inside the arena. Watch Master Kael's stance.";
static const char s_dlg_amb5_1[] = "Every guardian inside the Gym tests patience before it tests your blade.";
static const char s_dlg_amb5_2[] = "No shame in stepping back to study a pattern. You keep your gems anyway.";
static const char s_dlg_amb5_3[] = "A crisp roll through the gap turns a fierce sweep into an open back.";
static const char s_dlg_amb5_4[] = "Wizard strength charms shine brightest inside the third-hit combo.";
static const char s_dlg_amb5_5[] = "You can hear the Gym bell ring halfway to the barn when a bout ends.";
static const char s_dlg_amb5_6[] = "Rowan drills footwork at dawn before the bridge fog even lifts.";
static const char s_dlg_amb5_7[] = "Sharp steel from Bram helps, yet calm breathing wins the hardest fights.";
static const char *const s_lines_amb5[8] = {
    s_dlg_amb5_0, s_dlg_amb5_1, s_dlg_amb5_2, s_dlg_amb5_3,
    s_dlg_amb5_4, s_dlg_amb5_5, s_dlg_amb5_6, s_dlg_amb5_7
};

static const char s_dlg_amb6_0[] = "Clear skies and a cool breeze over the bridge. Fine day for errands.";
static const char s_dlg_amb6_1[] = "Running spice parcels to the Community Center keeps my stride nimble.";
static const char s_dlg_amb6_2[] = "A bowl of Martha's hot soup cuts straight through a tired walk.";
static const char s_dlg_amb6_3[] = "The village dog trotted beside me all the way past the south lane.";
static const char s_dlg_amb6_4[] = "Saw dark clouds crest the north ridge. Might rain before the dusk bell.";
static const char s_dlg_amb6_5[] = "A quick dash gets you across wide streets before the drizzle starts.";
static const char s_dlg_amb6_6[] = "Every cottage door in town opens onto warm hearthlight after sundown.";
static const char s_dlg_amb6_7[] = "Stay safe on the cobbles when evening mist settles around the lanterns.";
static const char *const s_lines_amb6[8] = {
    s_dlg_amb6_0, s_dlg_amb6_1, s_dlg_amb6_2, s_dlg_amb6_3,
    s_dlg_amb6_4, s_dlg_amb6_5, s_dlg_amb6_6, s_dlg_amb6_7
};

static const char s_dlg_amb7_0[] = "Last night's mist left the clover shining by the south cottages.";
static const char s_dlg_amb7_1[] = "Trimmed the mint and coriander early. Market folks love fresh greens.";
static const char s_dlg_amb7_2[] = "Even moss grows in a pattern. Notice how it favors cool north stone.";
static const char s_dlg_amb7_3[] = "The piglet sneaks past the fence whenever I set down a carrot basket.";
static const char s_dlg_amb7_4[] = "A tiny yellow chick chased a beetle across the herb bed all morning.";
static const char s_dlg_amb7_5[] = "Martha drops dried rosemary into every pot of evening dinner stew.";
static const char s_dlg_amb7_6[] = "Soft soil digs easy with a trowel; soft earth below yields to a pick.";
static const char s_dlg_amb7_7[] = "Sweet rain fills the garden barrels and saves me twenty trips to the river.";
static const char *const s_lines_amb7[8] = {
    s_dlg_amb7_0, s_dlg_amb7_1, s_dlg_amb7_2, s_dlg_amb7_3,
    s_dlg_amb7_4, s_dlg_amb7_5, s_dlg_amb7_6, s_dlg_amb7_7
};

static const char s_dlg_amb8_0[] = "Oren likes the firewood stacked straight before the evening chill.";
static const char s_dlg_amb8_1[] = "Seasoned cedar splits clean with one swing. Wet timber grumbles back.";
static const char s_dlg_amb8_2[] = "A steady axe arm helps with heavy dungeon stone, or so Bram tells me.";
static const char s_dlg_amb8_3[] = "We repaired the barn gate last week. That bull has a broad shoulder.";
static const char s_dlg_amb8_4[] = "Oak staves from our yard make tight, sturdy dungeon hideout barrels.";
static const char s_dlg_amb8_5[] = "Fresh pine needles scent the whole pasture after a brisk breeze.";
static const char s_dlg_amb8_6[] = "Stop by your home hearth after chopping wood. Nothing beats a warm bed.";
static const char s_dlg_amb8_7[] = "Hear the rooster crow from the ridge? Means my stack is half done.";
static const char *const s_lines_amb8[8] = {
    s_dlg_amb8_0, s_dlg_amb8_1, s_dlg_amb8_2, s_dlg_amb8_3,
    s_dlg_amb8_4, s_dlg_amb8_5, s_dlg_amb8_6, s_dlg_amb8_7
};

static const char s_dlg_amb9_0[] = "Silverbacks love the quiet eddy where the bridge shadow falls.";
static const char s_dlg_amb9_1[] = "Best bites come after dawn or just as dusk turns the water amber.";
static const char s_dlg_amb9_2[] = "Watch the ripples beneath the arch. Sometimes old coins glint below.";
static const char s_dlg_amb9_3[] = "Fenn lent me his brass hook after a stubborn carp snapped mine.";
static const char s_dlg_amb9_4[] = "The village cat sits quietly behind me waiting for a dropped perch.";
static const char s_dlg_amb9_5[] = "Cool river air feels wonderful after a long hour beside the forge.";
static const char s_dlg_amb9_6[] = "Dusk bell always sends the trout diving deep under the mossy stones.";
static const char s_dlg_amb9_7[] = "Fishing teaches patience: wait for the bob, never yank on a ripple.";
static const char *const s_lines_amb9[8] = {
    s_dlg_amb9_0, s_dlg_amb9_1, s_dlg_amb9_2, s_dlg_amb9_3,
    s_dlg_amb9_4, s_dlg_amb9_5, s_dlg_amb9_6, s_dlg_amb9_7
};

static const char s_dlg_amb10_0[] = "Every lantern along the south lane is trimmed and burning steady.";
static const char s_dlg_amb10_1[] = "Hear the midnight bell coming? Never linger deep once the hour turns.";
static const char s_dlg_amb10_2[] = "Strong oil lamps push dark back farther than a cheap tallow stub.";
static const char s_dlg_amb10_3[] = "The Lurker hates bright lanes and waits silently in unlit alcoves.";
static const char s_dlg_amb10_4[] = "Checked the Community Center lock twice. Everything is snug tonight.";
static const char s_dlg_amb10_5[] = "The barn dog gave one polite woof when I passed the pasture gate.";
static const char s_dlg_amb10_6[] = "Rest up in your own bed if a long delve leaves your shoulders sore.";
static const char s_dlg_amb10_7[] = "Morning always returns, quiet and bright, right behind the temple hill.";
static const char *const s_lines_amb10[8] = {
    s_dlg_amb10_0, s_dlg_amb10_1, s_dlg_amb10_2, s_dlg_amb10_3,
    s_dlg_amb10_4, s_dlg_amb10_5, s_dlg_amb10_6, s_dlg_amb10_7
};

static const char s_dlg_amb11_0[] = "Came up the valley road to hear the river and see the old altar.";
static const char s_dlg_amb11_1[] = "Packed dried dates, cloves, and trail nuts for the journey north.";
static const char s_dlg_amb11_2[] = "This village feels timeless, like a story carved in weathered limestone.";
static const char s_dlg_amb11_3[] = "Found a warm welcome at the Community Center as soon as I crossed in.";
static const char s_dlg_amb11_4[] = "One bowl at Martha's pavilion cured a week of dusty road travel.";
static const char s_dlg_amb11_5[] = "Saw sheep grazing quietly beneath the willow trees near the barn.";
static const char s_dlg_amb11_6[] = "Folks here say a smart delver knows when to hide inside a stout barrel.";
static const char s_dlg_amb11_7[] = "Heard talk of a wise wizard who strengthens heart and arm for explorers.";
static const char *const s_lines_amb11[8] = {
    s_dlg_amb11_0, s_dlg_amb11_1, s_dlg_amb11_2, s_dlg_amb11_3,
    s_dlg_amb11_4, s_dlg_amb11_5, s_dlg_amb11_6, s_dlg_amb11_7
};

typedef struct {
    const char *const *lines;
    uint8_t            count;
} NpcDialogueTable;

static const NpcDialogueTable s_npc_dialogues[MAX_TOTAL_NPCS] = {
    { s_lines_bram,    10U },
    { s_lines_tara,    10U },
    { s_lines_oren,    10U },
    { s_lines_vael,    10U },
    { s_lines_kael,    10U },
    { s_lines_lina,    10U },
    { s_lines_rohan,    9U },
    { s_lines_mira,     9U },
    { s_lines_dax,      9U },
    { s_lines_sera,     9U },
    { s_lines_tovin,    9U },
    { s_lines_yuki,     9U },
    { s_lines_jorin,    9U },
    { s_lines_kavi,     9U },
    { s_lines_meera,    9U },
    { s_lines_arin,     9U },
    { s_lines_fenn,     9U },
    { s_lines_garrick,  9U },
    { s_lines_hana,     9U },
    { s_lines_milo,     9U },
    { s_lines_amb0,     8U },
    { s_lines_amb1,     8U },
    { s_lines_amb2,     8U },
    { s_lines_amb3,     8U },
    { s_lines_amb4,     8U },
    { s_lines_amb5,     8U },
    { s_lines_amb6,     8U },
    { s_lines_amb7,     8U },
    { s_lines_amb8,     8U },
    { s_lines_amb9,     8U },
    { s_lines_amb10,    8U },
    { s_lines_amb11,    8U }
};

/* ---------- Master Read-Only ROM Roster (20 Named + 12 Ambient) ---------- */
const NpcDef g_npc_defs[MAX_TOTAL_NPCS] = {
    /* 0..5: Village Services */
    { NPC_BRAM, NPC_CAT_SERVICE, ROOM_ID_VILLAGE, 5U,
      "Bram", s_dlg_bram_0,
      s_sched_bram, { 0U, 3U, 1U, 1U, 1U, 2U, 0U, 0U } },
    { NPC_NANI_TARA, NPC_CAT_SERVICE, ROOM_ID_VILLAGE, 5U,
      "Martha", s_dlg_tara_0,
      s_sched_nani_tara, { 1U, 2U, 4U, 3U, 4U, 1U, 1U, 0U } },
    { NPC_OREN, NPC_CAT_SERVICE, ROOM_ID_VILLAGE, 5U,
      "Oren", s_dlg_oren_0,
      s_sched_oren, { 0U, 1U, 2U, 4U, 5U, 0U, 0U, 0U } },
    { NPC_ELDER_VAEL, NPC_CAT_SERVICE, ROOM_ID_TEMPLE, 5U,
      "Elder Vael", s_dlg_vael_0,
      s_sched_elder_vael, { 0U, 2U, 6U, 6U, 7U, 3U, 2U, 0U } },
    { NPC_MASTER_KAEL, NPC_CAT_SERVICE, ROOM_ID_GYM, 5U,
      "Master Kael", s_dlg_kael_0,
      s_sched_master_kael, { 0U, 3U, 3U, 0U, 2U, 4U, 3U, 0U } },
    { NPC_LINA, NPC_CAT_SERVICE, ROOM_ID_VILLAGE, 5U,
      "Lina", s_dlg_lina_0,
      s_sched_lina, { 1U, 1U, 5U, 2U, 6U, 2U, 1U, 0U } },

    /* 6..11: Regular Townsfolk (former companions converted; 5-stop daily schedules) */
    { NPC_ROHAN, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Aldric", s_dlg_rohan_0,
      s_sched_rohan, { 0U, 2U, 0U, 5U, 3U, 0U, 3U, 0U } },
    { NPC_MIRA, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Mira", s_dlg_mira_0,
      s_sched_mira, { 1U, 1U, 7U, 1U, 8U, 5U, 2U, 0U } },
    { NPC_DAX, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Dax", s_dlg_dax_0,
      s_sched_dax, { 0U, 4U, 8U, 0U, 9U, 1U, 4U, 0U } },
    { NPC_SERA, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Sera", s_dlg_sera_0,
      s_sched_sera, { 1U, 0U, 9U, 7U, 10U, 6U, 1U, 0U } },
    { NPC_TOVIN, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Tovin", s_dlg_tovin_0,
      s_sched_tovin, { 0U, 3U, 10U, 4U, 11U, 2U, 2U, 0U } },
    { NPC_YUKI, NPC_CAT_TOWNSFOLK, ROOM_ID_GYM, 5U,
      "Rowan", s_dlg_yuki_0,
      s_sched_yuki, { 1U, 0U, 11U, 0U, 12U, 7U, 5U, 0U } },

    /* 12..19: Townsfolk & Story Villagers */
    { NPC_OLD_JORIN, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Old Jorin", s_dlg_jorin_0,
      s_sched_old_jorin, { 0U, 4U, 6U, 6U, 13U, 3U, 0U, 0U } },
    { NPC_KAVI, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Corin", s_dlg_kavi_0,
      s_sched_kavi, { 0U, 2U, 2U, 1U, 14U, 4U, 0U, 0U } },
    { NPC_MEERA, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Elara", s_dlg_meera_0,
      s_sched_meera, { 1U, 3U, 3U, 2U, 15U, 5U, 0U, 0U } },
    { NPC_SCRIBE_ARIN, NPC_CAT_TOWNSFOLK, ROOM_ID_TEMPLE, 5U,
      "Scribe Arin", s_dlg_arin_0,
      s_sched_scribe_arin, { 0U, 1U, 4U, 5U, 7U, 6U, 2U, 0U } },
    { NPC_FENN, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Fenn", s_dlg_fenn_0,
      s_sched_fenn, { 0U, 2U, 5U, 4U, 3U, 1U, 0U, 0U } },
    { NPC_GARRICK, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Garrick", s_dlg_garrick_0,
      s_sched_garrick, { 0U, 3U, 1U, 0U, 1U, 0U, 3U, 0U } },
    { NPC_HANA, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Hana", s_dlg_hana_0,
      s_sched_hana, { 1U, 1U, 8U, 3U, 8U, 2U, 1U, 0U } },
    { NPC_MILO, NPC_CAT_TOWNSFOLK, ROOM_ID_VILLAGE, 5U,
      "Milo", s_dlg_milo_0,
      s_sched_milo, { 0U, 4U, 9U, 7U, 12U, 4U, 4U, 0U } },

    /* 20..31: 12 Ambient Villagers */
    { 20U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Artisan", s_dlg_amb0_0,
      s_sched_amb_0, { 0U, 1U, 0U, 1U, 5U, 0U, 0U, 0U } },
    { 21U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Mason", s_dlg_amb1_0,
      s_sched_amb_1, { 0U, 2U, 3U, 4U, 13U, 2U, 0U, 0U } },
    { 22U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Baker", s_dlg_amb2_0,
      s_sched_amb_2, { 1U, 3U, 5U, 2U, 4U, 1U, 0U, 0U } },
    { 23U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Weaver", s_dlg_amb3_0,
      s_sched_amb_3, { 1U, 0U, 7U, 5U, 9U, 3U, 0U, 0U } },
    { 24U, NPC_CAT_AMBIENT, ROOM_ID_TEMPLE, 4U,
      "Scholar", s_dlg_amb4_0,
      s_sched_amb_4, { 0U, 2U, 4U, 6U, 6U, 4U, 1U, 0U } },
    { 25U, NPC_CAT_AMBIENT, ROOM_ID_GYM, 4U,
      "Spectator", s_dlg_amb5_0,
      s_sched_amb_5, { 0U, 4U, 2U, 0U, 2U, 5U, 0U, 0U } },
    { 26U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Runner", s_dlg_amb6_0,
      s_sched_amb_6, { 1U, 1U, 10U, 3U, 10U, 6U, 2U, 0U } },
    { 27U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Gardener", s_dlg_amb7_0,
      s_sched_amb_7, { 1U, 2U, 11U, 1U, 8U, 7U, 0U, 0U } },
    { 28U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Woodcutter", s_dlg_amb8_0,
      s_sched_amb_8, { 0U, 5U, 1U, 4U, 11U, 0U, 0U, 0U } },
    { 29U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Angler", s_dlg_amb9_0,
      s_sched_amb_9, { 0U, 3U, 6U, 2U, 14U, 1U, 0U, 0U } },
    { 30U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Watchman", s_dlg_amb10_0,
      s_sched_amb_10, { 0U, 1U, 8U, 0U, 15U, 2U, 1U, 0U } },
    { 31U, NPC_CAT_AMBIENT, ROOM_ID_VILLAGE, 4U,
      "Pilgrim", s_dlg_amb11_0,
      s_sched_amb_11, { 1U, 0U, 9U, 7U, 7U, 3U, 2U, 0U } }
};

const NpcDef *npc_get_def(uint8_t npc_id) {
    if (npc_id >= MAX_TOTAL_NPCS) {
        return NULL;
    }
    return &g_npc_defs[npc_id];
}

uint8_t npc_get_dialogue_count(uint8_t npc_id) {
    if (npc_id >= MAX_TOTAL_NPCS) {
        return 0U;
    }
    return s_npc_dialogues[npc_id].count;
}

const char *npc_get_dialogue_line(uint8_t npc_id, uint8_t line_idx) {
    const NpcDialogueTable *tbl;
    if (npc_id >= MAX_TOTAL_NPCS) {
        return NULL;
    }
    tbl = &s_npc_dialogues[npc_id];
    if (tbl->lines == NULL || tbl->count == 0U) {
        return NULL;
    }
    return tbl->lines[line_idx % tbl->count];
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
