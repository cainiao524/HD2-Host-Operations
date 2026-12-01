/* Offline tests of 修改並鎖定 (lock), 取代原詞條, 強制陣營 and the preset/sync-code formats, on the same host-board fixture
 * as native_candidates.c (build 25480438 layout). Build like native_candidates.c. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include "../src/operations.c"

static uintptr_t board;
enum { BoardBytes = CampaignSnapshot + 0x78ee8 };
/* ID, enabled, faction, minimum and maximum difficulty in the pinned build. */
static const uint32_t headers[TemplateCount][5] = {
    {91950620u, 1u, 2u, 1u, 11u},
    {2350081063u, 1u, 2u, 1u, 11u},
    {1991153346u, 1u, 2u, 1u, 11u},
    {3766033139u, 1u, 2u, 1u, 11u},
    {82127679u, 1u, 2u, 1u, 11u},
    {3724394067u, 1u, 2u, 1u, 11u},
    {1536944888u, 1u, 2u, 1u, 11u},
    {3245753142u, 1u, 2u, 1u, 1u},
    {538077316u, 1u, 3u, 1u, 11u},
    {2807074392u, 1u, 3u, 1u, 11u},
    {3204348594u, 1u, 3u, 1u, 11u},
    {2570368464u, 1u, 3u, 1u, 11u},
    {4255408343u, 1u, 3u, 1u, 11u},
    {438618731u, 1u, 3u, 1u, 11u},
    {3866136882u, 1u, 3u, 1u, 11u},
    {2796992372u, 1u, 4u, 1u, 11u},
    {271746735u, 1u, 4u, 1u, 11u},
    {2904619323u, 1u, 4u, 1u, 11u},
    {2452579076u, 1u, 4u, 1u, 11u},
    {152966721u, 0u, 4u, 1u, 11u},
    {3194790369u, 1u, 4u, 1u, 11u},
    {878895250u, 1u, 4u, 1u, 11u},
    {1488366454u, 1u, 4u, 1u, 11u},
    {3120863352u, 1u, 4u, 1u, 11u},
    {1334938443u, 1u, 4u, 1u, 11u}
};
static unsigned calls, writes, template_writes;
static bool fail_generation;
static uintptr_t fail_write_at;
static uint32_t role = HF_SESSION_HOST;
static const uint32_t original_id = 2350081063u;

static bool in_board(uintptr_t address, size_t n)
{
    return address >= board && n <= BoardBytes && address - board <= BoardBytes - n;
}

static int fixture_read(uintptr_t address, void *dest, size_t n)
{
    if (address == game + BoardPointer && n == sizeof board) memcpy(dest, &board, n);
    else if (address >= game + TemplateTable && address < game + TemplateTable + TemplateCount * TemplateStride) {
        size_t offset = address - (game + TemplateTable);
        if (offset % TemplateStride || n > sizeof headers[0]) return 1;
        memcpy(dest, headers[offset / TemplateStride], n);
    } else if (in_board(address, n)) memcpy(dest, (void *)address, n);
    else return 1;
    return 0;
}

static int fixture_write(uintptr_t address, const void *data, size_t n)
{
    if (address == fail_write_at) return 1;
    if (!in_board(address, n)) { ++template_writes; return 1; }
    ++writes;
    memcpy((void *)address, data, n);
    return 0;
}

static uint32_t get32(uintptr_t address)
{
    uint32_t value;
    assert(fixture_read(address, &value, sizeof value) == 0);
    return value;
}

static void put32(uintptr_t address, uint32_t value)
{
    assert(fixture_write(address, &value, sizeof value) == 0);
}

static void log_discard(HfMod *mod, const char *format, ...) { (void)mod; (void)format; }
static uint32_t state = HF_STATE_SHIP;
static uint32_t ship(HfMod *mod) { (void)mod; return state; }
static void session(HfMod *mod, HfSession *out) { (void)mod; out->role = role; }
static bool vanilla_build(uintptr_t row)
{
    ++calls;
    const uint32_t id = get32(row + 8);
    uint32_t index = 1;
    if (id != original_id && id) {
        for (index = 0; index < TemplateCount && headers[index][0] != id; ++index) {}
        if (index == TemplateCount || fail_generation) return false;
    }
    put32(row + 56, index);
    *(uint8_t *)(row + 52) = 1;
    return true;
}

static uintptr_t vanilla_refresh(uintptr_t b)
{
    memcpy((void *)(b + CampaignSnapshot), (void *)b, 0x78ee8);
    put32(b + NativeOperations + 8, original_id);
    build_row_detour(b + NativeOperations);
    return 0;
}

static void card(uintptr_t at, uint16_t planet, uint8_t difficulty)
{
    memset((void *)at, 0, OperationStride);
    memcpy((void *)(at + 16), &planet, sizeof planet);
    *(uint8_t *)(at + 32) = difficulty;
    put32(at + 8, original_id);
    put32(at + 12, 0x12345678);
    put32(at + 36, 2);
}

bool overlay_start(const HfApi *hf, HfMod *mod) { (void)hf; (void)mod; return true; }
void overlay_set_visible(bool visible) { (void)visible; }
void overlay_stop(void) {}


static uint32_t own, planet = 1, war_faction = 2; /* the war's own faction as the backend last wrote it */
static uintptr_t definition, world;

static void tick(uint32_t now)
{
    state = now;
    on_tick(NULL, 0.016f, NULL);
}

static void submit(MenuCommand command, const OperationPreset *p)
{
    tick(HF_STATE_SHIP); /* the menu is enabled while the game is on the ship */
    assert(host_ui_submit(command, p));
    tick(HF_STATE_SHIP);
}

static bool status_has(const wchar_t *text)
{
    wchar_t status[640];
    bool editable, pending;
    host_ui_status(status, ARRAYSIZE(status), &editable, &pending);
    return wcsstr(status, text) != NULL;
}

static void operation(bool running)
{
    if (running) {
        card(board + NativeActive, (uint16_t)planet, 7);
        *(uint8_t *)(board + NativeActive + OperationMissionCount) = 2; /* two missions done */
        *(uint8_t *)(board + NativeActive + 52) = 1;
    } else {
        *(uint8_t *)(board + NativeActive + 52) = 0;
    }
}

static bool live_is_changed(const OperationPreset *p, uint32_t faction)
{
    return get32(definition) == p->biome && get32(world + WorldFaction) == faction && *(uint8_t *)(world + WorldEnabled) == 1;
}

static bool live_is_own(void)
{
    return get32(definition) == own && get32(world + WorldFaction) == war_faction;
}

static void scratch_folder(wchar_t root[MAX_PATH])
{
    wchar_t temp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH, temp) > 0 && GetTempFileNameW(temp, L"HLK", 0, root));
    assert(DeleteFileW(root) && CreateDirectoryW(root, NULL));
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA", root));
}

static void check_formats(void)
{
    /* preset file version 4 keeps the flags; a version 3 file still loads, without them */
    OperationPreset p = {.planet = 300, .region = HOST_OPERATIONS_NO_INDEX, .template_index = 13, .faction = 2,
                         .biome = 2100206204, .effect_count = 1, .effects = {1244},
                         .flags = HOST_OPERATIONS_FLAG_LOCKED | HOST_OPERATIONS_FLAG_REPLACE_EFFECTS | HOST_OPERATIONS_FLAG_FORCE_FACTION};
    OperationPreset q;
    assert(menu_save_preset(&p) && menu_load_saved(&q) && q.flags == p.flags && q.planet == 300 && q.template_index == 13);
    wchar_t path[MAX_PATH];
    assert(GetEnvironmentVariableW(L"LOCALAPPDATA", path, MAX_PATH) > 0);
    wcscat(path, L"\\HellForge\\HostOperationsTest\\presets.ini");
    FILE *file = _wfopen(path, L"wb");
    assert(file);
    fputs("[HostOperations]\r\nversion=3\r\nplanet=1\r\nregion=4294967295\r\ndifficulty=0\r\noperation_template=0\r\n"
          "biome=0\r\nfaction=0\r\ntemplate_index=4294967295\r\nseed=0\r\neffects=1243\r\n", file);
    fclose(file);
    assert(menu_load_saved(&q) && q.flags == 0 && q.planet == 1 && q.effect_count == 1);
    file = _wfopen(path, L"wb");
    fputs("[HostOperations]\r\nversion=3\r\nplanet=1\r\nregion=4294967295\r\ndifficulty=0\r\noperation_template=0\r\n"
          "biome=0\r\nfaction=0\r\ntemplate_index=4294967295\r\nseed=0\r\nlocked=1\r\neffects=1243\r\n", file);
    fclose(file);
    assert(!menu_load_saved(&q)); /* version 3 has no flags */
    assert(menu_clear_saved());

    /* sync codes: version 1 (no shared flag) is unchanged and test23's codes still parse; version 2 carries the flags */
    char code[256];
    assert(menu_parse_code("HF1-040G000000005ZR00000000000000000001DR10001N0A000FRA0", &q) &&
           q.planet == 1 && q.flags == 0 && q.effect_count == 2 && q.effects[0] == 1244 && q.effects[1] == 1386);
    p.flags = HOST_OPERATIONS_FLAG_LOCKED; /* locking doesn't travel */
    assert(menu_preset_code(&p, code, sizeof code) && !strncmp(code, "HF1-0", 5) && menu_parse_code(code, &q) && q.flags == 0);
    p.flags = HOST_OPERATIONS_FLAG_LOCKED | HOST_OPERATIONS_FLAG_REPLACE_EFFECTS | HOST_OPERATIONS_FLAG_FORCE_FACTION;
    assert(menu_preset_code(&p, code, sizeof code) && menu_parse_code(code, &q) &&
           q.flags == HOST_OPERATIONS_FLAGS_SHARED && q.planet == 300 && q.effects[0] == 1244);
    code[12] = code[12] == 'A' ? 'B' : 'A';
    assert(!menu_parse_code(code, &q));
    puts("formats: preset v4 flags, v3 still loads, sync code v1 unchanged (test23 code parses), v2 carries replace/force");
}

int main(void)
{
    static const HfApi fixture = {.log=log_discard, .game_state=ship, .session=session, .read=fixture_read, .write=fixture_write};
    api = &fixture;
    wchar_t root[MAX_PATH];
    scratch_folder(root);
    board = (uintptr_t)calloc(1, BoardBytes);
    assert(board);
    game = (uintptr_t)refresh_detour - RefreshBoard;
    game_thread = GetCurrentThreadId();
    original_build = (void *)vanilla_build;
    original_refresh = (void *)vanilla_refresh;
    original_select = NULL;
    hook_ready = true;
    language_loaded = true;
    set_ui_language(LANG_ZH); /* the reports below are checked in Traditional Chinese */
    own = find_planet(planet)->settings_hash;
    definition = definition_hash_address(board, planet);
    world = board + planet * WorldStride;
    put32(board + DefinitionCount, 274);
    put32(definition, own);
    put32(world + WorldFaction, 2);
    put32(world + WorldEffects, 1243);
    put32(world + WorldEffectCount, 1);

    /* 1. 修改並鎖定 on the ship, no operation: the live world takes it at once, the preset is saved locked */
    OperationPreset p = {.planet = planet, .region = HOST_OPERATIONS_NO_INDEX, .template_index = 13, .faction = 0,
                         .biome = 2100206204, .effect_count = 2, .effects = {1244, 1386}};
    submit(MENU_LOCK_AND_OPEN, &p);
    tick(HF_STATE_SHIP);
    assert(armed.enabled && is_locked() && menu_locked() && armed.preset.template_index == 13 && armed.preset.faction == 3);
    assert(live_is_changed(&p, 3) && get32(world + WorldEffectCount) == 3);
    OperationPreset saved;
    assert(menu_load_saved(&saved) && (saved.flags & HOST_OPERATIONS_FLAG_LOCKED) && saved.faction == 0);
    puts("1 lock: live world changed on the ship without an operation; preset saved with locked=1");

    /* 2. the backend's war update writes over it: written again within a check */
    put32(world + WorldFaction, 4);
    put32(world + WorldEffectCount, 1);
    war_faction = 4; /* restoring later puts back the backend's latest value, not the older one */
    const uint32_t rewrites = lock_rewrites;
    lock_next_check = 0;
    tick(HF_STATE_SHIP);
    assert(live_is_changed(&p, 3) && get32(world + WorldEffectCount) == 3 && lock_rewrites == rewrites + 1);
    puts("2 lock: an outside write (war update) was written again");

    /* 3. an operation runs: its row (progress) is never written, also over many checks and refreshes */
    operation(true);
    unsigned char row[OperationStride];
    memcpy(row, (void *)(board + NativeActive), sizeof row);
    for (int i = 0; i < 6; ++i) {
        lock_next_check = 0;
        tick(i % 2 ? HF_STATE_MISSION : HF_STATE_SHIP);
        refresh(board);
        if (i == 3) put32(world + WorldFaction, 4); /* a war update in the mission */
    }
    lock_next_check = 0;
    tick(HF_STATE_MISSION);
    assert(live_is_changed(&p, 3) && !memcmp(row, (void *)(board + NativeActive), sizeof row));
    puts("3 lock: running operation row byte-identical after 7 ticks + 6 refreshes; mid-mission war update written again");

    /* 4. while it runs, a new template waits for the end; terrain and effects alone apply at once */
    OperationPreset other = p;
    other.template_index = 4; /* a Terminid template */
    submit(MENU_LOCK_AND_OPEN, &other);
    assert(armed.preset.template_index == 13 && after_operation.pending && status_has(L"行動結束後套用"));
    OperationPreset effects_only = p;
    effects_only.effects[1] = 1245;
    submit(MENU_LOCK_AND_OPEN, &effects_only);
    tick(HF_STATE_SHIP);
    assert(armed.preset.template_index == 13 && !after_operation.pending &&
           effect_position((uint32_t *)(world + WorldEffects), get32(world + WorldEffectCount), 1245) < 3 &&
           effect_position((uint32_t *)(world + WorldEffects), get32(world + WorldEffectCount), 1386) == 3);
    submit(MENU_LOCK_AND_OPEN, &other); /* queued again */
    assert(after_operation.pending);
    puts("4 lock: template change queued while the operation runs; an effects-only change applied at once");

    /* 5. the operation ends: nothing is put back, the queued change is applied */
    operation(false);
    tick(HF_STATE_SHIP);
    tick(HF_STATE_SHIP);
    assert(is_locked() && armed.preset.template_index == 4 && armed.preset.faction == 2 && live_is_changed(&p, 2));
    puts("5 lock: after the operation the live world stays changed; the queued template applied");

    /* 6. unlock while an operation runs: restored only after it ends */
    operation(true);
    tick(HF_STATE_SHIP);
    submit(MENU_UNLOCK, NULL);
    assert(!is_locked() && !menu_locked() && armed.enabled && live_is_changed(&p, 2));
    assert(menu_load_saved(&saved) && !(saved.flags & HOST_OPERATIONS_FLAG_LOCKED));
    operation(false);
    tick(HF_STATE_SHIP);
    assert(armed.enabled && live_is_own() && get32(definition + CampaignSnapshot) == p.biome);
    puts("6 unlock during an operation: live world restored after it ended; the planet stays open on the board");

    /* 7. withdraw while locked and running waits for the end */
    submit(MENU_LOCK_AND_OPEN, &p);
    tick(HF_STATE_SHIP);
    operation(true);
    tick(HF_STATE_SHIP);
    submit(MENU_CLOSE_PLANET, NULL);
    assert(armed.enabled && after_operation.pending && live_is_changed(&p, 3));
    operation(false);
    tick(HF_STATE_SHIP);
    tick(HF_STATE_SHIP);
    assert(!armed.enabled && !menu_locked() && live_is_own() && !menu_load_saved(&saved));
    puts("7 withdraw while locked and running: done after the operation ended");

    /* 8. 取代原詞條: the planet's own effects (a mission-stopping 1228 here) go; without it a warning names 1228 */
    put32(world + WorldEffects + 4, 1228);
    put32(world + WorldEffectCount, 2);
    OperationPreset replace = {.planet = planet, .region = HOST_OPERATIONS_NO_INDEX, .template_index = HOST_OPERATIONS_NO_TEMPLATE,
                               .effect_count = 1, .effects = {1244}};
    submit(MENU_OPEN_TEMPORARILY, &replace);
    assert(status_has(L"#1228") && get32(world + CampaignSnapshot + WorldEffectCount) == 3);
    replace.flags = HOST_OPERATIONS_FLAG_REPLACE_EFFECTS;
    submit(MENU_OPEN_TEMPORARILY, &replace);
    assert(!status_has(L"#1228") && get32(world + CampaignSnapshot + WorldEffectCount) == 1 &&
           get32(world + CampaignSnapshot + WorldEffects) == 1244 && get32(world + WorldEffectCount) == 2);
    replace.effect_count = 0; /* replace with nothing: the planet has no effects while open */
    submit(MENU_OPEN_TEMPORARILY, &replace);
    assert(armed.enabled && get32(world + CampaignSnapshot + WorldEffectCount) == 0);
    puts("8 replace effects: planet's own 1228 dropped (warned without replace); empty replace clears them");

    /* 9. 強制陣營: template 13 (Automatons) with Terminids only when forced; template 19 warns */
    OperationPreset forced = {.planet = planet, .region = HOST_OPERATIONS_NO_INDEX, .template_index = 13, .faction = 2};
    submit(MENU_OPEN_TEMPORARILY, &forced);
    assert(armed.preset.template_index != 13 || armed.preset.faction != 2);
    assert(status_has(L"強制陣營"));
    forced.flags = HOST_OPERATIONS_FLAG_FORCE_FACTION;
    submit(MENU_OPEN_TEMPORARILY, &forced);
    assert(armed.preset.template_index == 13 && armed.preset.faction == 2 && status_has(L"和任務組不同的陣營"));
    forced.flags = 0; forced.faction = 0; forced.template_index = 19;
    submit(MENU_OPEN_TEMPORARILY, &forced);
    assert(armed.preset.template_index == 19 && status_has(L"停用"));
    puts("9 force faction: refused unforced, kept when forced (warned); template 19 opens with a warning");

    check_formats();
    assert(!template_writes);
    free((void *)board);
    puts("PASS: lock (outside writes, operation end, queued changes, unlock and withdraw after the operation, operation row untouched), replace effects, force faction, template 19, preset v4, sync code v1/v2");
    return 0;
}
