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

/* ---------- Read-Only Dialogue Tables (116 Classic-Adventure Lines) ---------- */
/* Strictly printable ASCII, <= 127 chars per line to fit DialogueState.text[128]. */

/* 0: Bram (Blacksmith) */
static const char s_dlg_bram_0[] = "Basalt dulls weak iron. Bring me dungeon gems and I'll forge a stronger blade.";
static const char s_dlg_bram_1[] = "Harder stone eats cheap picks. Upgrade your pickaxe before tackling obsidian seams.";
static const char s_dlg_bram_2[] = "Hear that steady ring? Morning anvil work wakes the whole plaza better than bells.";
static const char s_dlg_bram_3[] = "Even steel needs rest at dusk. Come see me before you dive back down.";
static const char *const s_lines_bram[4] = {
    s_dlg_bram_0, s_dlg_bram_1, s_dlg_bram_2, s_dlg_bram_3
};

/* 1: Nani Tara (Soup Pavilion) */
static const char s_dlg_tara_0[] = "Sit by the pot, dear. One warm bowl grants swift feet down below.";
static const char s_dlg_tara_1[] = "Ginger root, river thyme, and cracked pepper keep the cavern chill out of your bones.";
static const char s_dlg_tara_2[] = "The market basket brought sweet figs today. Eat well before the sun sinks low.";
static const char s_dlg_tara_3[] = "Nothing mends a weary delver like hot broth and a quiet bench beside the hearth.";
static const char *const s_lines_tara[4] = {
    s_dlg_tara_0, s_dlg_tara_1, s_dlg_tara_2, s_dlg_tara_3
};

/* 2: Oren (Carpenter) */
static const char s_dlg_oren_0[] = "Dry cedar holds the roof tight when autumn rain sweeps the bridge.";
static const char s_dlg_oren_1[] = "A stout plank keeps the river crossing safe, whether carrying timber or fresh fruit.";
static const char s_dlg_oren_2[] = "Cracked temple stone groans like old oak. Never ignore a seam that sounds hollow.";
static const char s_dlg_oren_3[] = "Checked every lantern post along the square this morning. Solid mortise and tenon.";
static const char *const s_lines_oren[4] = {
    s_dlg_oren_0, s_dlg_oren_1, s_dlg_oren_2, s_dlg_oren_3
};

/* 3: Elder Vael (Temple Elder) */
static const char s_dlg_vael_0[] = "Climb the north steps with care. The vault remembers every footstep.";
static const char s_dlg_vael_1[] = "Beneath the quiet altar lie endless halls sealed by forgotten kings.";
static const char s_dlg_vael_2[] = "When dusk turns to night, hear the bell. Surface before midnight shifts the stone.";
static const char s_dlg_vael_3[] = "Take a trusted companion into the deep. A steady lantern is worth ten swords.";
static const char *const s_lines_vael[4] = {
    s_dlg_vael_0, s_dlg_vael_1, s_dlg_vael_2, s_dlg_vael_3
};

/* 4: Master Kael (Gym Master) */
static const char s_dlg_kael_0[] = "Spar inside the Gym whenever you please. Your gems stay safe here.";
static const char s_dlg_kael_1[] = "The true guardians wait inside this ring, never in the digging halls below.";
static const char s_dlg_kael_2[] = "Watch a foe's shoulders before you swing. Footwork wins more bouts than fury.";
static const char s_dlg_kael_3[] = "Step light, strike on the opening, and never rush your third cut.";
static const char *const s_lines_kael[4] = {
    s_dlg_kael_0, s_dlg_kael_1, s_dlg_kael_2, s_dlg_kael_3
};

/* 5: Lina (Tailor) */
static const char s_dlg_lina_0[] = "Check the mirror by your porch if you fancy a fresh cloak color.";
static const char s_dlg_lina_1[] = "Indigo dye sets deepest in cool rain. My vats turned out lovely today.";
static const char s_dlg_lina_2[] = "Brought in saffron silk and dried spice sachets from the valley trader.";
static const char s_dlg_lina_3[] = "A stout hem saves you from snagging on sandstone ledges down in the dark.";
static const char *const s_lines_lina[4] = {
    s_dlg_lina_0, s_dlg_lina_1, s_dlg_lina_2, s_dlg_lina_3
};

/* 6: Rohan (Companion) */
static const char s_dlg_rohan_0[] = "I'll guard the rear lane while you break open the stone ahead.";
static const char s_dlg_rohan_1[] = "If a Stalker locks onto you, pull back behind my shield and catch your breath.";
static const char s_dlg_rohan_2[] = "Good steel and a hot meal from Nani Tara keep me ready from dawn till dusk.";
static const char s_dlg_rohan_3[] = "Hold the hallway corners. Narrow stone favors a steady guard over wild chasing.";
static const char *const s_lines_rohan[4] = {
    s_dlg_rohan_0, s_dlg_rohan_1, s_dlg_rohan_2, s_dlg_rohan_3
};

/* 7: Mira (Companion) */
static const char s_dlg_mira_0[] = "Keep digging those quarry veins. Buried chests hide inside the rock!";
static const char s_dlg_mira_1[] = "Soft earth yields to any pick, but sandstone hides sweeter treasure inside.";
static const char s_dlg_mira_2[] = "Notice loose grit near a cracked wall? Give it a strike and listen for echoes.";
static const char s_dlg_mira_3[] = "Half the dust in my hair comes from chasing shiny veins past dusk.";
static const char *const s_lines_mira[4] = {
    s_dlg_mira_0, s_dlg_mira_1, s_dlg_mira_2, s_dlg_mira_3
};

/* 8: Dax (Companion) */
static const char s_dlg_dax_0[] = "Chain three slashes on the slimes. That third strike hits hardest.";
static const char s_dlg_dax_1[] = "Feel the weight when a blade connects? That brief pause means you struck true.";
static const char s_dlg_dax_2[] = "Scarabs chatter before they lunge. Step aside and answer with a clean combo.";
static const char s_dlg_dax_3[] = "Master Kael says I swing too eager, yet the Gym bell still respects my reach.";
static const char *const s_lines_dax[4] = {
    s_dlg_dax_0, s_dlg_dax_1, s_dlg_dax_2, s_dlg_dax_3
};

/* 9: Sera (Companion) */
static const char s_dlg_sera_0[] = "Walk beside my lantern. Its glow reaches far wider in the dark.";
static const char s_dlg_sera_1[] = "Extra light lets you spot cracked seams and Stalker shadows two paces sooner.";
static const char s_dlg_sera_2[] = "Quiet temple candles burn steady without wind. I refill my wick from them.";
static const char s_dlg_sera_3[] = "When dusk falls over the river, the village lamps guide everyone safely home.";
static const char *const s_lines_sera[4] = {
    s_dlg_sera_0, s_dlg_sera_1, s_dlg_sera_2, s_dlg_sera_3
};

/* 10: Tovin (Companion) */
static const char s_dlg_tovin_0[] = "Drop caltrops around corners to slow the Stalkers when they chase.";
static const char s_dlg_tovin_1[] = "One Stalker always tries to cut ahead of your path. Never sprint blindly.";
static const char s_dlg_tovin_2[] = "A clever trap buys the seconds you need to reach a fallen friend.";
static const char s_dlg_tovin_3[] = "Coiled wire, brass pins, and patience. That's all a good scout ever needs.";
static const char *const s_lines_tovin[4] = {
    s_dlg_tovin_0, s_dlg_tovin_1, s_dlg_tovin_2, s_dlg_tovin_3
};

/* 11: Yuki (Companion) */
static const char s_dlg_yuki_0[] = "Wait for the glint before a blow, roll wide, then answer fast.";
static const char s_dlg_yuki_1[] = "The Gym guardians telegraph every sweep. Trust your eyes, not panic.";
static const char s_dlg_yuki_2[] = "A quick roll clears tight corridors when stone walls leave no room to retreat.";
static const char s_dlg_yuki_3[] = "Cool morning breeze off the bridge keeps my shoulders loose for sparring.";
static const char *const s_lines_yuki[4] = {
    s_dlg_yuki_0, s_dlg_yuki_1, s_dlg_yuki_2, s_dlg_yuki_3
};

/* 12: Old Jorin (Townsfolk) */
static const char s_dlg_jorin_0[] = "Follow soft earth into sandstone veins. Deep rock hides lost vaults.";
static const char s_dlg_jorin_1[] = "In my youth we mapped three chambers just by tapping every mossy wall.";
static const char s_dlg_jorin_2[] = "A dull pick turns an easy dig into wasted daylight. Visit Bram often.";
static const char s_dlg_jorin_3[] = "Warm sun at noon, cool shade at dusk. This square has kept me company years.";
static const char *const s_lines_jorin[4] = {
    s_dlg_jorin_0, s_dlg_jorin_1, s_dlg_jorin_2, s_dlg_jorin_3
};

/* 13: Kavi (Townsfolk) */
static const char s_dlg_kavi_0[] = "The stone towpath slips right under the bridge. Coolest spot in town!";
static const char s_dlg_kavi_1[] = "Market carts rolled in early with ripe plums, golden pears, and cinnamon bark.";
static const char s_dlg_kavi_2[] = "If you race across the cobbles after soup, you'll beat every shadow home.";
static const char s_dlg_kavi_3[] = "I skipped a flat slate five times across the eddy before breakfast today.";
static const char *const s_lines_kavi[4] = {
    s_dlg_kavi_0, s_dlg_kavi_1, s_dlg_kavi_2, s_dlg_kavi_3
};

/* 14: Meera (Townsfolk) */
static const char s_dlg_meera_0[] = "Whenever dusk settles, tiny frogs start singing in the riverbank grass.";
static const char s_dlg_meera_1[] = "Morning mist clings to the willow roots until the forge warms the west lane.";
static const char s_dlg_meera_2[] = "I traded two woven baskets for dried cardamom and fresh orchard apples.";
static const char s_dlg_meera_3[] = "Hear the river murmur? It never hurries, yet it shapes the hardest stone.";
static const char *const s_lines_meera[4] = {
    s_dlg_meera_0, s_dlg_meera_1, s_dlg_meera_2, s_dlg_meera_3
};

/* 15: Scribe Arin (Townsfolk) */
static const char s_dlg_arin_0[] = "The oldest kings sealed treasures in obsidian, far from open halls.";
static const char s_dlg_arin_1[] = "Ledger notes warn of three Stalkers: one hunts, one flanks, one waits silently.";
static const char s_dlg_arin_2[] = "Every cracked chamber holds a record of who built the north temple stairs.";
static const char s_dlg_arin_3[] = "Ink dries fast in cool temple air, so I copy the oldest scrolls before noon.";
static const char *const s_lines_arin[4] = {
    s_dlg_arin_0, s_dlg_arin_1, s_dlg_arin_2, s_dlg_arin_3
};

/* 16: Fenn (Townsfolk) */
static const char s_dlg_fenn_0[] = "The river runs clear today. You can count stones beneath the arch.";
static const char s_dlg_fenn_1[] = "Silverback trout dart straight into shadow whenever a cloud crosses the sun.";
static const char s_dlg_fenn_2[] = "Patience by the water teaches the same calm you need beneath the temple.";
static const char s_dlg_fenn_3[] = "Martha always asks for one fresh catch when the evening pot runs low.";
static const char *const s_lines_fenn[4] = {
    s_dlg_fenn_0, s_dlg_fenn_1, s_dlg_fenn_2, s_dlg_fenn_3
};

/* 17: Garrick (Townsfolk) */
static const char s_dlg_garrick_0[] = "Watch the evening bell. Best to surface before midnight resets the hall.";
static const char s_dlg_garrick_1[] = "I walk the north gate and south bridge twice an hour. All quiet so far.";
static const char s_dlg_garrick_2[] = "If a friend falls below, don't flee right away. Stand close and pull them up.";
static const char s_dlg_garrick_3[] = "Good boots and dry cloak oil make a long watch pass without complaint.";
static const char *const s_lines_garrick[4] = {
    s_dlg_garrick_0, s_dlg_garrick_1, s_dlg_garrick_2, s_dlg_garrick_3
};

/* 18: Hana (Townsfolk) */
static const char s_dlg_hana_0[] = "A little moss and rubble beside a wall often marks a hidden seam.";
static const char s_dlg_hana_1[] = "Swept the fallen leaves off the temple steps so nobody slips at dusk.";
static const char s_dlg_hana_2[] = "Picked sweet pomegranates and fresh mint down by the south cottage wall.";
static const char s_dlg_hana_3[] = "Quiet mornings suit this village best, just birdsong and a distant hammer.";
static const char *const s_lines_hana[4] = {
    s_dlg_hana_0, s_dlg_hana_1, s_dlg_hana_2, s_dlg_hana_3
};

/* 19: Milo (Townsfolk) */
static const char s_dlg_milo_0[] = "Keep moving along the outer loops. One Stalker always cuts ahead!";
static const char s_dlg_milo_1[] = "Try ducking through side passages you dug yourself. It throws off the chase.";
static const char s_dlg_milo_2[] = "Carried a whole crate of honeyed berries across the bridge without spilling one.";
static const char s_dlg_milo_3[] = "Once the evening lanterns glow, the plaza feels like the safest place on earth.";
static const char *const s_lines_milo[4] = {
    s_dlg_milo_0, s_dlg_milo_1, s_dlg_milo_2, s_dlg_milo_3
};

/* 20..31: 12 Ambient Villagers (3 lines each) */
static const char s_dlg_amb0_0[] = "Bram's anvil rings clear across the plaza from dawn till supper.";
static const char s_dlg_amb0_1[] = "Every iron pickaxe leaving that forge shines bright enough to spot in the dark.";
static const char s_dlg_amb0_2[] = "Fine morning for mending brass hinges before the afternoon breeze picks up.";
static const char *const s_lines_amb0[3] = { s_dlg_amb0_0, s_dlg_amb0_1, s_dlg_amb0_2 };

static const char s_dlg_amb1_0[] = "Whoever carved those north temple stairs built them to last ages.";
static const char s_dlg_amb1_1[] = "Look for hairline cracks in sandstone walls. Old masonry always tells secrets.";
static const char s_dlg_amb1_2[] = "Sweeping stone dust away keeps the carved reliefs crisp for the next century.";
static const char *const s_lines_amb1[3] = { s_dlg_amb1_0, s_dlg_amb1_1, s_dlg_amb1_2 };

static const char s_dlg_amb2_0[] = "Smell the hearth? Nani Tara's herb broth warms the whole lane.";
static const char s_dlg_amb2_1[] = "Flatbread brushed with roasted garlic sells out before the midday bell.";
static const char s_dlg_amb2_2[] = "I keep a spare loaf wrapped in linen for anyone heading down the north steps.";
static const char *const s_lines_amb2[3] = { s_dlg_amb2_0, s_dlg_amb2_1, s_dlg_amb2_2 };

static const char s_dlg_amb3_0[] = "Fresh rain brings out the deepest indigo in Lina's dye vats.";
static const char s_dlg_amb3_1[] = "Golden ochre and forest moss make the finest travel cloaks in the valley.";
static const char s_dlg_amb3_2[] = "Check your porch mirror sometime. A bold sash stands out nicely in lantern light.";
static const char *const s_lines_amb3[3] = { s_dlg_amb3_0, s_dlg_amb3_1, s_dlg_amb3_2 };

static const char s_dlg_amb4_0[] = "Even the temple stones stay warm beside these old brass lanterns.";
static const char s_dlg_amb4_1[] = "Ancient seals mark where buried vaults sleep beneath the deepest basalt.";
static const char s_dlg_amb4_2[] = "Scribe Arin says the kings valued quiet craft far more than loud boasts.";
static const char *const s_lines_amb4[3] = { s_dlg_amb4_0, s_dlg_amb4_1, s_dlg_amb4_2 };

static const char s_dlg_amb5_0[] = "Footwork beats strength inside the arena. Watch Master Kael's stance.";
static const char s_dlg_amb5_1[] = "Every guardian inside the Gym tests patience before it tests your blade.";
static const char s_dlg_amb5_2[] = "No shame in stepping back to study a pattern. You keep your gems either way.";
static const char *const s_lines_amb5[3] = { s_dlg_amb5_0, s_dlg_amb5_1, s_dlg_amb5_2 };

static const char s_dlg_amb6_0[] = "Clear skies and a cool breeze over the bridge. Fine day for errands.";
static const char s_dlg_amb6_1[] = "Running spice parcels from the south lane to the north gate keeps me nimble.";
static const char s_dlg_amb6_2[] = "A bowl of hot soup cuts straight through a tired stride.";
static const char *const s_lines_amb6[3] = { s_dlg_amb6_0, s_dlg_amb6_1, s_dlg_amb6_2 };

static const char s_dlg_amb7_0[] = "Last night's mist left the clover shining by the south cottages.";
static const char s_dlg_amb7_1[] = "Trimmed the mint and coriander beds early. The market crowd loves fresh greens.";
static const char s_dlg_amb7_2[] = "Even moss grows in a pattern. Notice how it favors cool stone facing north.";
static const char *const s_lines_amb7[3] = { s_dlg_amb7_0, s_dlg_amb7_1, s_dlg_amb7_2 };

static const char s_dlg_amb8_0[] = "Oren likes the firewood stacked straight before the evening chill.";
static const char s_dlg_amb8_1[] = "Seasoned cedar splits clean with one swing. Wet timber just grumbles back.";
static const char s_dlg_amb8_2[] = "A steady axe arm helps with heavy dungeon stone too, or so Bram tells me.";
static const char *const s_lines_amb8[3] = { s_dlg_amb8_0, s_dlg_amb8_1, s_dlg_amb8_2 };

static const char s_dlg_amb9_0[] = "Silverbacks love the quiet eddy where the bridge shadow falls.";
static const char s_dlg_amb9_1[] = "Best bites come right after dawn or just as dusk turns the water amber.";
static const char s_dlg_amb9_2[] = "Watch the ripples beneath the arch. Sometimes you spot lost coins gleaming.";
static const char *const s_lines_amb9[3] = { s_dlg_amb9_0, s_dlg_amb9_1, s_dlg_amb9_2 };

static const char s_dlg_amb10_0[] = "Every lantern along the south lane is trimmed and burning steady.";
static const char s_dlg_amb10_1[] = "Hear the midnight bell coming? Never linger deep below once the hour turns.";
static const char s_dlg_amb10_2[] = "Strong oil lamps push the dark back farther than a cheap tallow stub.";
static const char *const s_lines_amb10[3] = { s_dlg_amb10_0, s_dlg_amb10_1, s_dlg_amb10_2 };

static const char s_dlg_amb11_0[] = "Came up the valley road to hear the river and see the old altar.";
static const char s_dlg_amb11_1[] = "Packed dried dates, cloves, and trail nuts for the journey north.";
static const char s_dlg_amb11_2[] = "This village feels timeless, like a story carved into weathered limestone.";
static const char *const s_lines_amb11[3] = { s_dlg_amb11_0, s_dlg_amb11_1, s_dlg_amb11_2 };

typedef struct {
    const char *const *lines;
    uint8_t            count;
} NpcDialogueTable;

static const NpcDialogueTable s_npc_dialogues[MAX_TOTAL_NPCS] = {
    { s_lines_bram,    4U },
    { s_lines_tara,    4U },
    { s_lines_oren,    4U },
    { s_lines_vael,    4U },
    { s_lines_kael,    4U },
    { s_lines_lina,    4U },
    { s_lines_rohan,   4U },
    { s_lines_mira,    4U },
    { s_lines_dax,     4U },
    { s_lines_sera,    4U },
    { s_lines_tovin,   4U },
    { s_lines_yuki,    4U },
    { s_lines_jorin,   4U },
    { s_lines_kavi,    4U },
    { s_lines_meera,   4U },
    { s_lines_arin,    4U },
    { s_lines_fenn,    4U },
    { s_lines_garrick, 4U },
    { s_lines_hana,    4U },
    { s_lines_milo,    4U },
    { s_lines_amb0,    3U },
    { s_lines_amb1,    3U },
    { s_lines_amb2,    3U },
    { s_lines_amb3,    3U },
    { s_lines_amb4,    3U },
    { s_lines_amb5,    3U },
    { s_lines_amb6,    3U },
    { s_lines_amb7,    3U },
    { s_lines_amb8,    3U },
    { s_lines_amb9,    3U },
    { s_lines_amb10,   3U },
    { s_lines_amb11,   3U }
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
