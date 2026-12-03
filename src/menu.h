#ifndef HOST_OPERATIONS_MENU_H
#define HOST_OPERATIONS_MENU_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HOST_OPERATIONS_MAX_EFFECTS 32
#define HOST_OPERATIONS_TEMPLATES 25u
/* Planet indices the war board can hold (its campaign/definition capacity); any of them may be the entry. */
#define HOST_OPERATIONS_MAX_PLANETS 512u
#define HOST_OPERATIONS_NO_TEMPLATE UINT32_MAX
#define HOST_OPERATIONS_MISSION_SLOTS 3u
/* Template 19 is disabled in build 25480438 (its header's enabled word is 0); it can still be picked, with a warning. */
#define HOST_OPERATIONS_DISABLED_TEMPLATE 19u

/* OperationPreset.flags */
#define HOST_OPERATIONS_FLAG_LOCKED 1u          /* 修改並鎖定: the entry planet is kept changed in every state */
#define HOST_OPERATIONS_FLAG_REPLACE_EFFECTS 2u /* the selected effects replace the planet's own instead of joining them */
#define HOST_OPERATIONS_FLAG_FORCE_FACTION 4u   /* the chosen faction stays even where the template has another */
#define HOST_OPERATIONS_FLAGS_KNOWN 7u
/* The flags a sync code carries; locking is each game's own choice. */
#define HOST_OPERATIONS_FLAGS_SHARED (HOST_OPERATIONS_FLAG_REPLACE_EFFECTS | HOST_OPERATIONS_FLAG_FORCE_FACTION)

/* Effects that stop a planet from offering missions: HellForge 0.5's PlanetModifiers.NoMissions
 * (src/HellForge.Core/PlanetModifiers.cs). They are allowed, with a warning. */
static inline bool effect_stops_missions(uint32_t id)
{
    static const uint32_t ids[] = {1228, 1229, 1230, 1241, 1252, 1352, 1418};
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i)
        if (ids[i] == id) return true;
    return false;
}

/* HellForge 0.5's own /WarSeason/GalacticWarEffects (its embedded galactic-war-effects.json, 25 records; 0.4.0-beta had
 * 24, without 1386) defines only these, so they are the effects a joiner without mods can name; others still reach
 * joiners as IDs but show as a question mark. */
static inline bool joiner_knows_effect(uint32_t id)
{
    static const uint32_t ids[] = {1202, 1203, 1243, 1244, 1245, 1248, 1249, 1303, 1306, 1307, 1308, 1309,
                                   1310, 1360, 1361, 1377, 1378, 1379, 1380, 1386, 1400, 1401, 1402, 1403, 1413};
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i)
        if (ids[i] == id) return true;
    return false;
}

typedef struct OperationPreset {
    uint32_t planet;
    uint32_t region;
    uint32_t difficulty;
    uint32_t operation_template;
    /* The settingsHash the planet takes while it is open (any planet's or template's); 0 keeps its own. */
    uint32_t biome;
    uint32_t faction;
    /* Operation template 0..24 written into the planet's native operations, or HOST_OPERATIONS_NO_TEMPLATE. */
    uint32_t template_index;
    /* Operation seed written with it; 0 keeps the game's. */
    uint32_t seed;
    /* Unique native planet-effect IDs, including every selected member of a variant. */
    uint32_t effect_count;
    uint32_t effects[HOST_OPERATIONS_MAX_EFFECTS];
    /* Missions 1-3 of the entry planet's operations, by mission ID (0: the template's own draw). Only the host's game
     * uses them: joiners without this mod derive the missions from the template and the seed. */
    uint32_t missions[HOST_OPERATIONS_MISSION_SLOTS];
    /* HOST_OPERATIONS_FLAG_* */
    uint32_t flags;
    uint32_t removed_count;
    uint32_t removed[HOST_OPERATIONS_MAX_EFFECTS];
} OperationPreset;

typedef struct PlanetEffects {
    uint32_t ids[HOST_OPERATIONS_MAX_EFFECTS];
    uint32_t count;
} PlanetEffects;

bool host_effect_baseline(uint32_t planet, PlanetEffects *out);
uint32_t host_withdraw_revision(void);

typedef enum MenuCommand {
    MENU_OPEN_TEMPORARILY,
    MENU_SAVE_AND_OPEN,
    MENU_CLOSE_PLANET,
    /* 修改並鎖定: open, save, and keep the entry planet changed in every state until unlocked. */
    MENU_LOCK_AND_OPEN,
    /* 解鎖: back to the normal opening; while the planet's operation runs, its live world is put back when it ends. */
    MENU_UNLOCK
} MenuCommand;

/* All calls made by the mod return quickly and may run on the game thread. */
bool menu_toggle(void);
void menu_hide(void);
void menu_shutdown(void);
void menu_load_language(void);
void menu_save_language(void);
void host_ui_status(wchar_t *status, size_t capacity, bool *editable, bool *pending);
bool host_ui_submit(MenuCommand command, const OperationPreset *preset);
void host_ui_closed(void);
bool menu_take_request(MenuCommand *command, OperationPreset *preset);
void menu_report(const wchar_t *status);
void menu_set_enabled(bool enabled);
bool menu_load_saved(OperationPreset *preset);
bool menu_save_preset(const OperationPreset *preset);
bool menu_clear_saved(void);
/* Whether the opened planet is locked, for the menu (set by the game thread). */
void menu_set_locked(bool locked);
bool menu_locked(void);
/* Sync code: the whole preset as text ("HF1-" + Crockford Base32, CRC-16 checked) for friends with this mod. */
bool menu_preset_code(const OperationPreset *preset, char *out, size_t capacity);
bool menu_parse_code(const char *text, OperationPreset *preset);

#endif
