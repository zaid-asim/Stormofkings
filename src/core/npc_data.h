#ifndef RELIC_NPC_DATA_H
#define RELIC_NPC_DATA_H

#include <stdint.h>
#include "engine_types.h"

/* NPC category constants (matches NpcDef.category) */
enum {
    NPC_CAT_SERVICE   = 0,
    NPC_CAT_COMPANION = 1,
    NPC_CAT_TOWNSFOLK = 2,
    NPC_CAT_AMBIENT   = 3
};

/* Named NPC IDs (exact roster from docs/01_GDD.md Section 6.1) */
enum {
    NPC_BRAM = 0,
    NPC_NANI_TARA,
    NPC_OREN,
    NPC_ELDER_VAEL,
    NPC_MASTER_KAEL,
    NPC_LINA,
    NPC_ROHAN,
    NPC_MIRA,
    NPC_DAX,
    NPC_SERA,
    NPC_TOVIN,
    NPC_YUKI,
    NPC_OLD_JORIN,
    NPC_KAVI,
    NPC_MEERA,
    NPC_SCRIBE_ARIN,
    NPC_FENN,
    NPC_GARRICK,
    NPC_HANA,
    NPC_MILO,
    NPC_NAMED_COUNT
};

/* Read-only ROM table of all 20 named + 12 ambient villagers */
extern const NpcDef g_npc_defs[MAX_TOTAL_NPCS];

const NpcDef *npc_get_def(uint8_t npc_id);
const ScheduleEntry *npc_eval_schedule(uint8_t npc_id, uint16_t world_minute);
uint8_t npc_get_dialogue_count(uint8_t npc_id);
const char *npc_get_dialogue_line(uint8_t npc_id, uint8_t line_idx);

#endif /* RELIC_NPC_DATA_H */
