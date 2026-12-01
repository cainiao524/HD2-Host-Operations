/* Offline tests of the entry planet by any board index (build 25480438 layout, the fixture of native_candidates.c). */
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
static uint32_t ship(HfMod *mod) { (void)mod; return HF_STATE_SHIP; }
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


static void reset_board(uint32_t definitions)
{
    memset((void *)board, 0, BoardBytes);
    put32(board + DefinitionCount, definitions);
    armed = (ArmedOperation){0};
    active_board = 0; active_changes.count = 0; restore_failed = false;
}
int main(void)
{
    static const HfApi fixture = {.log=log_discard, .game_state=ship, .session=session, .read=fixture_read, .write=fixture_write};
    api = &fixture;
    board = (uintptr_t)calloc(1, BoardBytes);
    game = (uintptr_t)refresh_detour - RefreshBoard;
    game_thread = GetCurrentThreadId();
    original_build = (void *)vanilla_build;
    original_refresh = (void *)vanilla_refresh;
    hook_ready = true;
    OperationPreset p = {.region=HOST_OPERATIONS_NO_INDEX, .template_index=HOST_OPERATIONS_NO_TEMPLATE,
                         .biome=2100206204, .faction=3, .effect_count=2, .effects={1244,1386}};
    /* 1. an index past the catalogue (0..273) with a planet on this board */
    reset_board(300);
    const uint32_t idx = 290;
    put32(definition_hash_address(board, idx), 12345u);
    put32(board + idx * WorldStride + WorldFaction, 2);
    p.planet = idx;
    arm(board, &p, false);
    assert(armed.enabled && armed.preset.planet == idx && armed.settings_hash == 12345u && snapshot_applied);
    assert(get32(definition_hash_address(board, idx) + CampaignSnapshot) == p.biome && get32(definition_hash_address(board, idx)) == 12345u);
    assert(get32(board + idx * WorldStride + CampaignSnapshot + WorldFaction) == 3);
    assert(get32(board + CampaignSnapshot + CampaignCount) == 1 && get32(board + CampaignSnapshot + CampaignRows) == 900000u + idx);
    printf("1 index %u outside catalogue: armed, snapshot has terrain/faction/campaign\n", idx);
    /* 2. an empty slot (hash 0) and 3. an index past the board are refused */
    reset_board(300);
    p.planet = 299; arm(board, &p, false); assert(!armed.enabled);
    p.planet = 300; arm(board, &p, false); assert(!armed.enabled);
    printf("2/3 empty slot and index >= board count refused\n");
    /* 4. a catalogue planet whose hash differs on this war's board */
    reset_board(274);
    put32(definition_hash_address(board, 1), 777u);
    put32(board + 1 * WorldStride + WorldFaction, 2);
    p.planet = 1; arm(board, &p, false);
    assert(armed.enabled && armed.settings_hash == 777u && snapshot_applied);
    printf("4 catalogue planet with another board hash: armed with the board's hash\n");
    /* 5. the active operation row (progress) is never written by arm/refresh/apply_active_world */
    card(board + NativeActive, 1, 7);
    *(uint8_t *)(board + NativeActive + OperationMissionCount) = 2; *(uint8_t *)(board + NativeActive + 52) = 1;
    unsigned char before[OperationStride]; memcpy(before, (void *)(board + NativeActive), OperationStride);
    for (int i = 0; i < 5; ++i) { recheck_active_world = true; apply_active_world(board, HF_STATE_MISSION); refresh(board); }
    assert(active_board == board);
    assert(get32(definition_hash_address(board, 1)) == p.biome); /* live world carries the change during the operation */
    assert(!memcmp(before, (void *)(board + NativeActive), OperationStride));
    printf("5 active operation row unchanged after 5x apply_active_world+refresh\n");
    /* 6. sync code for planet 290, and 512 refused */
    char code[256]; OperationPreset q;
    p.planet = idx;
    assert(menu_preset_code(&p, code, sizeof code) && menu_parse_code(code, &q) && q.planet == idx);
    p.planet = HOST_OPERATIONS_MAX_PLANETS; assert(!menu_preset_code(&p, code, sizeof code));
    printf("6 sync code planet %u round trip; %u refused\nPROBE PASS\n", idx, HOST_OPERATIONS_MAX_PLANETS);
    return 0;
}
