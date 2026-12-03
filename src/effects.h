#ifndef HOST_OPERATIONS_EFFECTS_H
#define HOST_OPERATIONS_EFFECTS_H

#include "catalog.h"
#include "menu.h"

static inline bool known_effect_id(uint32_t id)
{
    for (size_t i = 0; i < planet_effect_count; ++i)
        if (planet_effects[i].id == id)
            return true;
    return false;
}

static inline uint32_t effect_position(const uint32_t *ids, uint32_t count, uint32_t id)
{
    for (uint32_t i = 0; i < count; ++i)
        if (ids[i] == id)
            return i;
    return count;
}

static inline bool append_effect_id(uint32_t *ids, uint32_t *count, uint32_t id)
{
    if (effect_position(ids, *count, id) < *count)
        return true;
    if (*count >= HOST_OPERATIONS_MAX_EFFECTS)
        return false;
    ids[(*count)++] = id;
    return true;
}

static inline bool resolve_effects(const OperationPreset *p, const PlanetEffects *base, PlanetEffects *out)
{
    PlanetEffects next = { {0}, 0 };
    if (!(p->flags & HOST_OPERATIONS_FLAG_REPLACE_EFFECTS)) {
        for (uint32_t i = 0; i < base->count; ++i) {
            uint32_t id = base->ids[i];
            if (effect_position(p->removed, p->removed_count, id) == p->removed_count &&
                !append_effect_id(next.ids, &next.count, id)) return false;
        }
    }
    for (uint32_t i = 0; i < p->effect_count; ++i)
        if (!append_effect_id(next.ids, &next.count, p->effects[i])) return false;
    *out = next;
    return true;
}

#endif
