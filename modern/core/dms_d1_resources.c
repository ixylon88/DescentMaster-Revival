#include "dms_d1_resources.h"
#include <stddef.h>

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

/* Compare signed raw 32-bit values without requiring a wider signed
   type on DOS/Win16. The difficulty factor is 2/4 or 3/4; fixmul
   floors negative products (arithmetic right shift). */
static unsigned long scaled_energy(unsigned long raw, unsigned int difficulty)
{
    unsigned long magnitude, result, factor;
    int negative = raw >= 0x80000000UL;
    if (difficulty >= 2U) return raw;
    factor = difficulty + 2U;
    magnitude = negative ? 0xffffffffUL - raw + 1UL : raw;
    result = magnitude / 4UL * factor;
    result += ((magnitude % 4UL) * factor + (negative ? 3UL : 0UL)) / 4UL;
    return negative && result ? 0xffffffffUL - result + 1UL : result;
}

static int signed_ge(unsigned long a, unsigned long b)
{
    return (a ^ 0x80000000UL) >= (b ^ 0x80000000UL);
}

int dms_d1_player_weapon_evidence(const DmsD1PigMetadata *m,
    const DmsD1PlayerWeaponMetadata *w, const unsigned char player[116],
    unsigned int action, unsigned int difficulty, DmsD1PlayerWeaponEvidence *out)
{
    static const unsigned char bill_ids[12] = {0,11,12,13,14,8,15,16,17,18,9,16};
    const DmsD1PlayerWeaponRow *row;
    unsigned int bill, shot, slot, ammo, mask, availability = 0U, flags = 0U;
    unsigned long energy, cost;
    int ammo_ok, energy_ok, first = 0;
    if (out == NULL) return 0;
    out->bill = out->requested = out->constructor_row = 255U;
    out->availability = out->flags = 0U;
    if (!m || !w || !player || m->weapons > 30U || action >= 12U || difficulty >= 5U)
        return 0;
    bill = bill_ids[action];
    shot = action == 0U ? player[42] : (action == 2U ? 20U : bill);
    row = &w->row[bill];
    energy = le32(player + 32U);
    cost = le32(row->energy);
    if (bill < m->weapons) flags |= DMS_D1_PLAYER_BILL_DECLARED;
    if (shot < 30U) flags |= DMS_D1_PLAYER_SHOT_PHYSICAL;
    if (shot < m->weapons) flags |= DMS_D1_PLAYER_SHOT_DECLARED;
    if (action < 10U && row->count > 0U && row->count < 128U)
        flags |= DMS_D1_PLAYER_COUNT_POSITIVE;
    if (action != 10U && le32(row->wait) > 0UL && le32(row->wait) < 0x80000000UL)
        flags |= DMS_D1_PLAYER_WAIT_POSITIVE;
    if (action == 10U) {
        first = energy > 0UL && energy < 0x80000000UL;
    } else {
        slot = action < 5U ? action : (action == 11U ? 2U : action - 5U);
        ammo = le16(player + (action < 5U ? 48U : 58U) + 2U*slot);
        mask = player[action < 5U ? 46U : 47U];
        ammo_ok = row->ammo >= 128U || ammo >= row->ammo;
        energy_ok = signed_ge(energy >= 0x80000000UL ? 0UL : energy, cost);
        if (action < 10U) {
            if (mask & (1U << slot)) availability |= DMS_D1_PLAYER_OWNED;
            if (energy_ok) availability |= DMS_D1_PLAYER_ENERGY;
            if (ammo_ok) availability |= DMS_D1_PLAYER_AMMO;
            if (action < 5U ? (availability & 5U) == 5U : availability == 7U)
                flags |= DMS_D1_PLAYER_SELECTABLE;
        }
        if (action < 5U)
            first = signed_ge(energy, scaled_energy(cost, difficulty)) ||
                (action == 1U && ammo_ok);
        else
            first = ammo > 0U;
    }
    if (first) flags |= DMS_D1_PLAYER_FIRST_TEST;
    out->bill = (unsigned char)bill;
    out->requested = (unsigned char)shot;
    out->constructor_row = (unsigned char)(shot < m->weapons ? shot : 0U);
    out->availability = (unsigned char)availability;
    out->flags = (unsigned char)flags;
    return 1;
}

static int clip(const DmsD1PigMetadata *m, unsigned long id)
{
    return id < 70UL && m->vclip_frames[id] > 0U;
}

/* Consumers of the first render-union word as a vclip ID.
   The control path also reads it when the renderer is inactive. */
static int union_clip(const DmsD1PigMetadata *m, const unsigned char p[264],
    unsigned long v)
{
    if (p[10] == 13U) {
        unsigned long time = le32(p + 192U);
        if (!clip(m, v) || !m->vclip_positive_time[v]) return 0;
        /* GAME.C clamps ordinary gameplay FrameTime to F1_0/5. */
        if (time >= 0x80000000UL && time < 0x80000000UL + 65536UL/5UL) return 0;
    }
    if (p[12] == 4U || p[12] == 5U) {
        if (!clip(m, v) || p[196] >= m->vclip_frames[v]) return 0;
    }
    return 1;
}

/* POLYOBJ.C uses the same saved flags for each draw. Nonzero masks
   bypass LOD; zero selects a whole model with its own checked chain. */
static int model_parts(const DmsD1PigMetadata *m, unsigned long model,
    unsigned long parts)
{
    unsigned int n;
    if (model >= m->models || model >= 85UL) return 0;
    n = m->model_submodels[model];
    return n >= 1U && n <= 10U && parts < (1UL << n);
}

/* Shared polygon draw prerequisites for current and replacement models.
   The override value is checked before choosing the caller-owned list. */
static int model_draw(const DmsD1PigMetadata *m, unsigned long model,
    unsigned long parts, unsigned long override, unsigned int type, unsigned int id)
{
    unsigned int mode, inner;
    if (!model_parts(m, model, parts)) return 0;
    if (override != 0xffffffffUL) {
        mode = parts ? DMS_D1_OVERRIDE_PARTS : DMS_D1_OVERRIDE_WHOLE;
        return override < m->textures && (m->model_override_modes[model] & mode);
    }
    /* The actual saved OBJ_WEAPON selector permits the near inner draw,
       regardless of nominal weapon render type. */
    if (type == 5U) {
        if (id >= m->weapons || id >= 30U) return 0;
        inner = m->weapon_inner_model[id];
        if (inner < 128U && !model_parts(m, inner, parts)) return 0;
    }
    return 1;
}

/* Dead[current] is one lookup, not a chain. A missing replacement
   hides or removes the object, so no new polygon draw is required. */
static int dead_draw(const DmsD1PigMetadata *m, unsigned long model,
    unsigned long parts, unsigned long override, unsigned int type, unsigned int id)
{
    unsigned int link = m->model_dead[model];
    return !link || model_draw(m, link - 1U, parts, override, type, id);
}

/* The scheduled secondary explosion reads Robot_info[id].exp2_sound_num
   without a target type test. Only an active spawn reaches that lookup.
   The loader reads all 30 physical entries, not just declared robots. */
static int active_spawn(const unsigned char p[264], int spawn)
{
    return spawn && p[4] != 255U && !(p[13] & 2U);
}

int dms_d1_resource_explosion_spawn_index(const unsigned char p[264], int spawn)
{
    if (!active_spawn(p, spawn)) return 1;
    return p[5] < 30U;
}

int dms_d1_resource_explosion_spawn_sound(const DmsD1ExplosionMetadata *e,
    const unsigned char p[264], int spawn)
{
    if (!active_spawn(p, spawn)) return 1;
    return p[5] < 30U && e->robot_exp2_sound_ok[p[5]];
}

/* An explosion can reach maybe_delete_object even for a nonpolygon
   target. Dead indexes the first render-union word unconditionally.
   No Dying lookup occurs in that renderer case. */
int dms_d1_resource_explosion_target(const DmsD1PigMetadata *m,
    const unsigned char p[264], int spawn, int deletion)
{
    unsigned long model, parts, override, dying;
    unsigned int type = p[4], id = p[5], link;
    if ((!spawn && !deletion) || type == 255U || (p[13] & 2U)) return 1;
    model = le32(p + 188U);
    if (p[12] != 1U) {
        /* The source need only fit the physical table, not the number
           of declared polygon models. No replacement means no write.
           A replacement preserves the current renderer/controller, so
           validate only the active clip-union consumers. 255 encodes
           other present values (all invalid as clip IDs). */
        if (model >= 85UL) return 0;
        link = m->model_dead[model];
        return !link || union_clip(m, p, (unsigned long)link - 1UL);
    }
    parts = le32(p + 252U);
    override = le32(p + 256U);
    if (!model_draw(m, model, parts, override, type, id)) return 0;
    if (deletion && !dead_draw(m, model, parts, override, type, id)) return 0;
    if (!spawn) return 1;
    link = m->model_dying[model];
    dying = link ? link - 1U : model;
    if (dying >= m->models || dying >= 85UL) return 0;
    if (m->model_submodels[dying] > 1U) {
        /* Every debris bit and the parent bit fit the selected model.
           They share the partial-model override list. The parent may
           also draw its inner weapon model; debris are not weapons. */
        parts = 1UL;
    }
    if (!model_draw(m, dying, parts, override, type, id)) return 0;
    /* A successful secondary explosion can leave the target drawable
       until deletion; allocation failure also calls Dead[dying]. */
    return dead_draw(m, dying, parts, override, type, id);
}

/* VCLIP.C evaluates (nf-1)*timeleft before FIX.H fixdiv, whose
   signed x86 IDIV must produce a signed 32-bit quotient. Work with
   unsigned magnitudes and bound each operation before evaluating it. */
static int lifetime_arithmetic(const DmsD1PigMetadata *m, unsigned long id,
    unsigned long time, int wrap)
{
    unsigned long play = le32(m->vclip_play_time[id]);
    unsigned long factor = m->vclip_frames[id] - 1UL;
    unsigned long magnitude, limit, whole;
    int negative = time >= 0x80000000UL;
    if (play == 0UL || play >= 0x80000000UL) return 0;
    /* Strict > in the original loop keeps exact positive multiples at play. */
    if (wrap && !negative && time > play) time = (time - 1UL) % play + 1UL;
    magnitude = negative ? 0xffffffffUL - time + 1UL : time;
    limit = negative ? 0x80000000UL : 0x7fffffffUL;
    if (factor && magnitude > limit / factor) return 0;
    magnitude *= factor;
    whole = magnitude / play;
    if (!negative) return whole < 32768UL;
    if (whole < 32768UL) return 1;
    /* At the negative quotient limit, the truncated fractional part
       must be zero. Avoid multiplying the remainder by 65536. */
    return whole == 32768UL && magnitude % play <= (play - 1UL) / 65536UL;
}

/* FIREBALL.C selects by target type, independently of the unguarded
   sound lookup. Creating the fireball copies the selected play_time
   to lifeleft. At positive initial time the multiplication is maximal;
   the ordinary draw arithmetic is safe for decreasing positive times.
   Nonpositive time is not drawn, but the initial FrameTime subtraction
   must not underflow before the explosion controller clamps it. */
static unsigned int explosion_vclip(const DmsD1ExplosionMetadata *e,
    const unsigned char p[264])
{
    if (p[4] == 2U) return p[5] < 30U ? e->robot_exp2_vclip[p[5]] : 255U;
    if (p[4] == 4U) return e->player_exp_vclip;
    return 2U;
}

static int initial_fireball(const DmsD1PigMetadata *m, unsigned int id)
{
    unsigned long play;
    if (!clip(m, id)) return 0;
    play = le32(m->vclip_play_time[id]);
    if (play > 0UL && play < 0x80000000UL)
        return lifetime_arithmetic(m, id, play, 0);
    return play < 0x80000000UL || play >= 0x80000000UL + 65536UL/5UL;
}

int dms_d1_resource_explosion_spawn_vclip(const DmsD1PigMetadata *m,
    const DmsD1ExplosionMetadata *e, const unsigned char p[264], int spawn)
{
    if (!active_spawn(p, spawn)) return 1;
    return initial_fireball(m, explosion_vclip(e, p));
}

/* STATE.C restores and links occupied objects before paging their level.
   For a robot, negative raw stage-2 selector skips the preload (not the
   fallback clip); a player uses the ship/default selector in both stages.
   A signed unused (-1) frame count has no paging iterations. */
int dms_d1_resource_secondary_preload(const DmsD1ExplosionMetadata *e,
    const DmsD1ExplosionBitmapMetadata *v, const unsigned char p[264])
{
    unsigned int id;
    if (p[4] == 2U) {
        if (p[5] >= 30U) return 0;
        if (!v->robot_exp2_pages[p[5]]) return 1;
    } else if (p[4] != 4U) return 1;
    id = explosion_vclip(e, p);
    return id < 70U && v->vclip_pages_ok[id];
}

int dms_d1_resource_explosion_spawn_bitmaps(const DmsD1PigMetadata *m,
    const DmsD1ExplosionMetadata *e, const DmsD1ExplosionBitmapMetadata *v,
    const unsigned char p[264], int spawn)
{
    unsigned int id;
    unsigned long play;
    if (!active_spawn(p, spawn)) return 1;
    id = explosion_vclip(e, p);
    if (!clip(m, id)) return 0;
    play = le32(m->vclip_play_time[id]);
    /* Nonpositive fireballs are not drawn; preload is separate. */
    return play == 0UL || play >= 0x80000000UL || v->vclip_draw_ok[id];
}

static int disappearance(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1PowerupExpiryMetadata *x)
{
    unsigned long play = le32(m->vclip_play_time[62]);
    return initial_fireball(m, 62U) && x->disappearance_sound_ok &&
        (play == 0UL || play >= 0x80000000UL || v->vclip_draw_ok[62]);
}

int dms_d1_resource_saved_powerup_expiry(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1PowerupExpiryMetadata *x,
    const unsigned char p[264])
{
    unsigned long life;
    /* OBJECT.C dispatches CT_POWERUP even for a hostage or an inactive
       renderer. Pending removal skips the entire movement tick. */
    if (p[4] == 255U || p[10] != 13U || (p[13] & 2U)) return 1;
    life = le32(p + 90U);
    if (life == 0x3fffffffUL) return 1;
    if (life >= 0x80000000UL && life < 0x80000000UL + 65536UL/5UL) return 0;
    return disappearance(m, v, x);
}

/* Direct payload of explode_badass_weapon. The physical row can be
   addressed by a nonweapon ID or even an undeclared weapon row.
   Parent provenance/identity, visibility, geometry, force/damage
   arithmetic and smart child creation are separate prerequisites. */
static int death_payload(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    unsigned int id, unsigned int difficulty, unsigned int parent)
{
    unsigned int link;
    unsigned long play;
    if (id >= 30U || difficulty >= 5U) return 0;
    link = d->impact[id];
    if (!link) return 1;
    if (link > 70U || !d->sound_ok || !initial_fireball(m, link - 1U)) return 0;
    play = le32(m->vclip_play_time[link - 1U]);
    if (play && play < 0x80000000UL && !v->vclip_draw_ok[link - 1U]) return 0;
    /* Positive damage can reach Objects[parent] through a robot.
       The smart path also may use that slot. Use physical capacity
       rather than requiring current occupancy or matching signature. */
    if (((d->positive_strength[id] & (1U << difficulty)) || id == 17U) &&
        parent >= 350U) return 0;
    return 1;
}

/* A conservative potential generic branch, not a simulated frame. */
static int potential_life_death(const DmsD1PigMetadata *m, const unsigned char p[264])
{
    if (p[4] == 255U || (p[13] & 2U) || p[10] == 2U) return 0;
    return le32(p + 90U) != 0x3fffffffUL ||
        (p[10] == 9U && p[5] < 30U && m->homing[p[5]]);
}

int dms_d1_resource_life_death(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    const unsigned char p[264], unsigned int difficulty)
{
    unsigned long life;
    if (p[4] == 255U || (p[13] & 2U)) return 1;
    life = le32(p + 90U);
    /* This subtraction precedes all controllers, including CT_EXPLOSION. */
    if (life >= 0x80000000UL && life < 0x80000000UL + 65536UL/5UL) return 0;
    if (!potential_life_death(m, p)) return 1;
    return death_payload(m, v, d, p[5], difficulty, le16(p + 160U));
}

/* The child selector uses the saved signed parent_type, not the
   current type at parent_num. A real smart weapon may also collide
   before expiry. Return zero when no studied producer is reachable. */
unsigned int dms_d1_resource_smart_child_id(const DmsD1PigMetadata *m,
    const DmsD1LifeDeathMetadata *d, const unsigned char p[264])
{
    if (p[4] == 255U || (p[13] & 2U) || p[5] != 17U || !d->impact[17])
        return 0U;
    if (p[4] != 5U && !potential_life_death(m, p)) return 0U;
    return le16(p + 158U) == 4U ? 19U : 29U;
}

int dms_d1_resource_smart_child(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    const unsigned char p[264], unsigned int difficulty)
{
    unsigned int id = dms_d1_resource_smart_child_id(m, d, p);
    if (!id) return 1;
    /* Laser_create_new falls back to weapon zero when undeclared.
       Strict validation does not authorize that substitution. */
    return id < m->weapons && death_payload(m, v, d, 17U, difficulty, le16(p + 160U));
}

/* A newly spawned Vclip may be drawn before any tick, and a
   pending-removal weapon may still exist until the next object pass.
   Cover the nonnegative interval and the bounded negative remainder. */
static int smart_vclip_time(const DmsD1PigMetadata *m, unsigned int id,
    unsigned long life, int homing)
{
    unsigned long play = le32(m->vclip_play_time[id]), low, high;
    if (!play || play >= 0x80000000UL) return 0;
    if (life >= 0x80000000UL)
        return lifetime_arithmetic(m, id, life - 65536UL/5UL, 0);
    high = life < play ? life : play;
    if (!lifetime_arithmetic(m, id, high, 0)) return 0;
    if (life == 0x3fffffffUL && !homing) return 1;
    /* Homing subtracts at most four FrameTimes from a nonnegative
       post-countdown value. Nonhoming expiry subtracts at most one. */
    low = 0xffffffffUL - (homing ? 4UL : 1UL)*(65536UL/5UL) + 1UL;
    return lifetime_arithmetic(m, id, low, 0);
}

/* Shared direct renderer/flash/first-sound prerequisites.
   The caller decides whether flash creation is reachable. */
typedef enum WeaponVisualIssue {
    WEAPON_VISUAL_OK = 0, WEAPON_VISUAL_RENDER,
    WEAPON_VISUAL_FLASH, WEAPON_VISUAL_SOUND
} WeaponVisualIssue;

static WeaponVisualIssue weapon_visual_issue(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1SmartChildRow *row,
    unsigned int id, int may_flash)
{
    unsigned int clip_id;
    unsigned long play;
    if (!row->shape_ok) return WEAPON_VISUAL_RENDER;
    if (row->render == 2U) {
        if (!model_draw(m, row->model, 0UL, 0xffffffffUL, 5U, id))
            return WEAPON_VISUAL_RENDER;
    } else if (row->render == 3U) {
        clip_id = m->weapon_vclip[id];
        if (!clip(m, clip_id) || !v->vclip_draw_ok[clip_id])
            return WEAPON_VISUAL_RENDER;
    } else if (row->render != 1U && row->render != 255U) return WEAPON_VISUAL_RENDER;
    if (may_flash && row->flash < 128U) {
        clip_id = row->flash;
        if (!initial_fireball(m, clip_id)) return WEAPON_VISUAL_FLASH;
        play = le32(m->vclip_play_time[clip_id]);
        if (play && play < 0x80000000UL &&
            (!row->flash_size_ok || !v->vclip_draw_ok[clip_id])) return WEAPON_VISUAL_FLASH;
    }
    if (!row->sound_ok) return WEAPON_VISUAL_SOUND;
    return WEAPON_VISUAL_OK;
}

const char *dms_d1_resource_smart_creation(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    const DmsD1SmartChildMetadata *smart, const unsigned char p[264],
    unsigned int difficulty)
{
    unsigned int id = dms_d1_resource_smart_child_id(m, d, p);
    unsigned long life;
    WeaponVisualIssue issue;
    const DmsD1SmartChildRow *child;
    if (!id) return NULL;
    if (id >= m->weapons) return "smart child resource";
    child = &smart->row[id == 19U ? 0U : 1U];
    /* Actual weapon sources suppress muzzle flashes, but not sound. */
    issue = weapon_visual_issue(m, v, child, id, p[4] != 5U);
    if (issue == WEAPON_VISUAL_RENDER) return "smart child render";
    if (issue == WEAPON_VISUAL_FLASH) return "smart child flash";
    if (issue == WEAPON_VISUAL_SOUND) return "smart child sound";
    life = le32(child->life);
    if (life >= 0x80000000UL && life < 0x80000000UL + 65536UL/5UL)
        return "smart child lifetime";
    if (child->render == 3U &&
        !smart_vclip_time(m, m->weapon_vclip[id], life, m->homing[id]))
        return "smart child lifetime";
    if (difficulty >= 5U || !(child->physics_ok & (1U << difficulty)))
        return "smart child physics";
    return NULL;
}

int dms_d1_resource_smart_preload(const DmsD1SmartChildMetadata *smart)
{
    return smart->row[0].paging_ok && smart->row[1].paging_ok;
}

int dms_d1_resource_death_preload(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d)
{
    unsigned int i, link;
    for (i = 0U; i < m->weapons && i < 30U; ++i) {
        link = d->impact[i];
        if (link == 0U || link == 71U) continue;
        if (link > 70U || !v->vclip_pages_ok[link - 1U]) return 0;
    }
    return 1;
}

/* Resource route for a potential explicit player action. The previous
   availability/first branch bits are evidence, not an activation gate:
   the caller may ask about an unavailable action without simulating
   future inventory or camera state. */
const char *dms_d1_resource_player_projectile(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1PlayerWeaponMetadata *equipment,
    const DmsD1ProjectileMetadata *projectiles, const unsigned char player[116],
    unsigned int action, unsigned int difficulty, int may_flash)
{
    DmsD1PlayerWeaponEvidence route;
    WeaponVisualIssue issue;
    const DmsD1SmartChildRow *row;
    unsigned int id;
    if (!v || !projectiles || (may_flash != 0 && may_flash != 1) ||
        !dms_d1_player_weapon_evidence(m, equipment, player, action, difficulty, &route))
        return "player weapon input";
    if (!(route.flags & DMS_D1_PLAYER_BILL_DECLARED)) return "player weapon billing row";
    if (!(route.flags & DMS_D1_PLAYER_SHOT_PHYSICAL)) return "player weapon physical row";
    if (!(route.flags & DMS_D1_PLAYER_SHOT_DECLARED)) return "player weapon undeclared row";
    if (action < 10U && !projectiles->picture_ok[route.bill])
        return "player weapon picture";
    id = route.requested;
    row = &projectiles->row[id];
    issue = weapon_visual_issue(m, v, row, id, may_flash);
    if (issue == WEAPON_VISUAL_RENDER) return "player weapon render";
    if (issue == WEAPON_VISUAL_FLASH) return "player weapon flash";
    if (issue == WEAPON_VISUAL_SOUND) return "player weapon sound";
    /* The renderer wraps lifeleft by play_time and divides by it.
       This is only a resource-constant prerequisite; runtime signed
       lifetime bounds (including flare jitter) are not simulated. */
    if (row->render == 3U) {
        unsigned long play = le32(m->vclip_play_time[m->weapon_vclip[id]]);
        if (!play || play >= 0x80000000UL) return "player weapon vclip time";
    }
    return NULL;
}

int dms_d1_resource_projectile_rows_preload(const DmsD1PigMetadata *m,
    const DmsD1ProjectileMetadata *projectiles)
{
    unsigned int id;
    if (!m || !projectiles || m->weapons > 30U) return 0;
    for (id = 0U; id < m->weapons; ++id)
        if (!projectiles->row[id].paging_ok) return 0;
    return 1;
}

int dms_d1_resource_projectile_preload(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    const DmsD1ProjectileMetadata *projectiles)
{
    return v && d && dms_d1_resource_projectile_rows_preload(m, projectiles) &&
        dms_d1_resource_death_preload(m, v, d);
}

/* Only these four child IDs override obj_create's immortal lifetime. */
static int finite_powerup(unsigned int id)
{
    return id == 1U || id == 2U || id == 10U || id == 11U;
}

static int contained_powerup(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1PowerupBitmapMetadata *b,
    unsigned int id, int boss, int expiry_ok, unsigned long death_bad)
{
    unsigned int v;
    /* Energy from a boss-gated robot is deterministically suppressed. */
    if (boss && id == 1U) return 1;
    if (id >= m->powerups || id >= 29U) return 0;
    if (finite_powerup(id) && (!expiry_ok || (death_bad & (1UL << id)))) return 0;
    v = c->powerup_vclip[id];
    return clip(m, v) && m->vclip_positive_time[v] && (!b || b->vclip_blob_ok[v]);
}

/* One candidate selection shared by all contained-resource consumers.
   0 = no candidate, -1 = invalid parent, 1 = possible child. */
static int contained_candidate(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const unsigned char p[264], int spawn,
    unsigned int *type, unsigned int *id)
{
    unsigned int robot;
    if (!active_spawn(p, spawn)) return 0;
    if (p[88] > 0U && p[88] < 128U) {
        *type = p[86]; *id = p[87];
    } else {
        if (p[4] != 2U) return 0;
        robot = p[5];
        if (robot >= m->robots || robot >= 30U) return -1;
        /* Both fields are signed bytes. Any nonzero count can produce
           one item at a zero count draw, even a negative count. A
           positive probability permits at least one probability bucket. */
        if (!c->robot_contents[robot][1] || !c->robot_contents[robot][2] ||
            c->robot_contents[robot][2] >= 128U) return 0;
        *id = c->robot_contents[robot][0];
        *type = c->robot_contents[robot][3];
    }
    return 1;
}

static unsigned int contained_alternative(unsigned int id)
{
    if (id == 13U) return 22U;
    if (id == 12U || (id >= 14U && id <= 16U)) return 1U;
    return 255U;
}

static int contents_selected(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1PowerupBitmapMetadata *b,
    unsigned int type, unsigned int id, int boss, int expiry_ok, unsigned long death_bad)
{
    unsigned int model, alternative;
    if (type == 2U) {
        /* The original radius selector is independent of the child ID.
           The declared child model is already proved by the PIG reader. */
        model = c->radius_model;
        return id < m->robots && id < 30U && model < m->models &&
            model < 85U && m->model_submodels[model] > 0U;
    }
    if (type != 7U) return 0;
    if (!contained_powerup(m, c, b, id, boss, expiry_ok, death_bad)) return 0;
    /* Over all inventory/proximity/RNG outcomes, an extra candidate can
       replace a weapon or quad laser. A suppressed candidate needs no
       resource; do not require loot to exist or allocate any slots. */
    alternative = contained_alternative(id);
    return alternative == 255U || contained_powerup(m, c, b, alternative, boss, expiry_ok, death_bad);
}

static int explosion_contents(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1PowerupBitmapMetadata *b,
    const unsigned char p[264], int spawn, int expiry_ok, unsigned long death_bad)
{
    unsigned int type, id;
    int candidate = contained_candidate(m, c, p, spawn, &type, &id);
    if (candidate <= 0) return candidate == 0;
    return contents_selected(m, c, b, type, id, p[89] == 255U, expiry_ok, death_bad);
}

int dms_d1_resource_explosion_contents(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const unsigned char p[264], int spawn)
{
    return explosion_contents(m, c, NULL, p, spawn, 1, 0UL);
}

int dms_d1_resource_explosion_content_bitmaps(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1PowerupBitmapMetadata *v,
    const unsigned char p[264], int spawn)
{
    return explosion_contents(m, c, v, p, spawn, 1, 0UL);
}

int dms_d1_resource_explosion_content_expiry(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1ExplosionBitmapMetadata *v,
    const DmsD1PowerupExpiryMetadata *x, const unsigned char p[264], int spawn)
{
    return explosion_contents(m, c, NULL, p, spawn, disappearance(m, v, x), 0UL);
}

static unsigned long finite_death_bad(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    unsigned int difficulty)
{
    unsigned int i;
    unsigned long bad = 0UL;
    /* obj_create zeros the union and sets CT_POWERUP count to 1;
       the overlaid signed parent index is consequently 0. */
    for (i = 1U; i <= 11U; ++i)
        if (finite_powerup(i) && !death_payload(m, v, d, i, difficulty, 0U))
            bad |= 1UL << i;
    return bad;
}

int dms_d1_resource_explosion_content_death(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1ExplosionBitmapMetadata *v,
    const DmsD1LifeDeathMetadata *d, const unsigned char p[264], int spawn,
    unsigned int difficulty)
{
    return explosion_contents(m, c, NULL, p, spawn, 1,
        finite_death_bad(m, v, d, difficulty));
}

/* Raw quick magnitude in the published VECMAT assembly: sort, shift,
   add, then add half of the shifted sum. No signed negation of INT_MIN
   and no overflowing intermediate on a 32-bit C89 implementation. */
int dms_d1_force_quick(unsigned long x, unsigned long y, unsigned long z,
    unsigned long *out)
{
    unsigned long t, q;
    if (x > 0x7fffffffUL || y > 0x7fffffffUL || z > 0x7fffffffUL) return 0;
    if (x < y) { t=x; x=y; y=t; }
    if (y < z) { t=y; y=z; z=t; }
    if (x < y) { t=x; x=y; y=t; }
    q = y/4UL + z/8UL;
    if (q + q/2UL > 0x7fffffffUL - x) return 0;
    if (out) *out = x + q + q/2UL;
    return 1;
}

/* floor(65536 * a / b), saturated at signed MAX. Long division
   of only the 16 fractional bits; 2*remainder fits unsigned 32 bits. */
static unsigned long scaled_limit(unsigned long a, unsigned long b)
{
    unsigned long whole = a/b, remainder = a%b, result;
    unsigned int i;
    if (whole >= 32768UL) return 0x7fffffffUL;
    result = whole;
    for (i=0U; i<16U; ++i) {
        result *= 2UL;
        remainder *= 2UL;
        if (remainder >= b) {
            remainder -= b;
            ++result;
        }
    }
    return result;
}

void dms_d1_force_limits_init(DmsD1ForceLimits *limits)
{
    unsigned int i;
    for (i=0U; i<3U; ++i) {
        limits->low[i]=0xffffffffUL;
        limits->high[i]=0UL;
    }
    limits->radius=limits->strength=0x7fffffffUL;
    limits->targets=limits->robots=limits->bad_mass=0U;
}

void dms_d1_force_limits_record(DmsD1ForceLimits *limits,
    const unsigned char p[264])
{
    unsigned int i, type=p[4];
    unsigned long raw, cap, mass, reciprocal;
    if (type == 255U) return;
    /* Include occupied slots, including pending-removal records: the
       radius loop does not test that flag. The bounding box is a
       conservative snapshot, not a claim about future positions. */
    for (i=0U; i<3U; ++i) {
        raw = le32(p+18U+4U*i)^0x80000000UL;
        if (raw < limits->low[i]) limits->low[i]=raw;
        if (raw > limits->high[i]) limits->high[i]=raw;
    }
    if (type != 2U && type != 4U && type != 9U) return;
    ++limits->targets;
    if (type == 2U) ++limits->robots;
    raw=le32(p+66U); /* pos_hit divides by size + dist, even on reactor. */
    cap=raw && raw < 0x80000000UL ? 0x80000000UL-raw : 0UL;
    if (cap < limits->radius) limits->radius=cap;
    if (type == 9U || p[11] != 1U) return;
    mass=le32(p+118U);
    if (mass < 3UL || mass >= 0x80000000UL) {
        limits->bad_mass=1U;
        return;
    }
    /* Exact floor(2^32 / mass), without an unrepresentable numerator.
       The positive reciprocal is required even for zero force. */
    reciprocal=0xffffffffUL/mass + (0xffffffffUL%mass == mass-1UL);
    for (i=0U; i<3U; ++i) {
        raw=le32(p+94U+4U*i);
        cap=raw < 0x80000000UL ? 0x7fffffffUL-raw : raw-0x80000000UL;
        cap=scaled_limit(cap,reciprocal);
        if (cap < limits->strength) limits->strength=cap;
    }
}

unsigned long dms_d1_force_sources(const DmsD1PigMetadata *m,
    const DmsD1LifeDeathMetadata *d, const unsigned char p[264])
{
    unsigned int child, id=p[5];
    unsigned long rows=0UL;
    if (p[4]==255U || (p[13]&2U)) return 0UL;
    if (id<30U && d->impact[id] && (p[4]==5U || potential_life_death(m,p)))
        rows=1UL<<id;
    child=dms_d1_resource_smart_child_id(m,d,p);
    if (child) rows|=1UL<<child;
    return rows;
}

const char *dms_d1_force_row(const DmsD1ExplosionForceMetadata *f,
    const DmsD1ForceLimits *limits, unsigned int id, unsigned int difficulty)
{
    unsigned long strength, radius;
    if (id >= 30U || difficulty >= 5U) return "explosion force row";
    strength=le32(f->strength[id][difficulty]);
    radius=le32(f->radius[id]);
    if (!radius || !strength || strength >= 0x80000000UL || !limits->targets) return NULL;
    if (!dms_d1_force_quick(limits->high[0]-limits->low[0],
            limits->high[1]-limits->low[1],limits->high[2]-limits->low[2],NULL))
        return "explosion force distance";
    /* A negative signed radius cannot admit a nonnegative distance.
       The distance evaluation still precedes this comparison. */
    if (radius >= 0x80000000UL) return NULL;
    if (radius > limits->radius) return "explosion force size";
    if (limits->robots && strength > 0x7fffffffUL/(2UL*(7UL-difficulty)))
        return "explosion force rotation";
    if (limits->bad_mass) return "explosion force mass";
    if (strength > limits->strength) return "explosion force velocity";
    return NULL;
}

int dms_d1_resource_explosion_content_force(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const unsigned char p[264], int spawn,
    unsigned long force_bad)
{
    /* Reuse the exact same finite drop and substitution candidates as
       the prior death-payload check. */
    return !force_bad || explosion_contents(m,c,NULL,p,spawn,1,force_bad);
}

int dms_d1_resource_saved_powerup_preload(const DmsD1ExplosionBitmapMetadata *v,
    const unsigned char p[264])
{
    unsigned long id;
    if (p[4] == 255U || p[12] != 5U) return 1;
    id = le32(p + 188U);
    return id >= 0x80000000UL || (id < 70UL && v->vclip_pages_ok[id]);
}

/* Sprite rendering fixes the algorithm by RT, not by VF_ROD.
   Check every frame which the saved animation can select. */
int dms_d1_resource_saved_sprite(const DmsD1PigMetadata *m,
    const DmsD1PowerupBitmapMetadata *powerups, const DmsD1ActorMetadata *actors,
    const unsigned char p[264])
{
    unsigned long id;
    if (p[4] == 255U || (p[12] != 4U && p[12] != 5U)) return 1;
    id = le32(p + 188U);
    if (!union_clip(m, p, id)) return 0;
    return p[12] == 5U ? powerups->vclip_blob_ok[id] : actors->vclip_rod_ok[id];
}

int dms_d1_resource_saved_sprite_paging(const DmsD1ExplosionBitmapMetadata *v,
    const unsigned char p[264])
{
    unsigned long id;
    if (p[4] == 255U || p[12] != 4U)
        return dms_d1_resource_saved_powerup_preload(v, p);
    /* Hostage paging lacks the signed-negative guard. */
    id = le32(p + 188U);
    return id < 70UL && v->vclip_pages_ok[id];
}

static int pickup_sound(const DmsD1PigMetadata *m,
    const DmsD1ActorMetadata *actors, unsigned int id)
{
    if (id >= m->powerups || id >= 29U) return 0;
    /* Registered release do_powerup has no successful pickup case
       for these IDs. Negative logical sounds are silent, including keys. */
    if ((id >= 7U && id <= 9U) || id == 24U || id >= 26U) return 1;
    return actors->pickup_sound_ok[id];
}

int dms_d1_resource_saved_pickup_sound(const DmsD1PigMetadata *m,
    const DmsD1ActorMetadata *actors, const unsigned char p[264])
{
    return p[4] != 7U || (p[13] & 2U) || pickup_sound(m, actors, p[5]);
}

static int robot_clip(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, unsigned int raw)
{
    unsigned int id = raw == 254U ? 2U : raw;
    unsigned long play;
    if (!initial_fireball(m, id)) return 0;
    play = le32(m->vclip_play_time[id]);
    return (raw == 254U || v->vclip_pages_ok[id]) &&
        (!play || play >= 0x80000000UL || v->vclip_draw_ok[id]);
}

/* A potential materialized robot: all independent direct resource
   routes, not actual firing/death/contact or recursive boss paging. */
const char *dms_d1_resource_robot_direct(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *death,
    const DmsD1ProjectileMetadata *projectiles, const DmsD1ActorMetadata *actors,
    unsigned int id)
{
    const DmsD1RobotResourceRow *row;
    unsigned int weapon, link;
    if (id >= m->robots || id >= 30U) return "robot id";
    row = &actors->robot[id];
    if (!model_draw(m, row->model, 0UL, 0xffffffffUL, 2U, id) ||
        m->model_submodels[row->model] < m->robot_joint_min[id])
        return "robot default model";
    if (!robot_clip(m, v, row->exp1)) return "robot stage 1 clip";
    if (!robot_clip(m, v, row->exp2)) return "robot stage 2 clip";
    if (!row->hit_sound_ok) return "robot hit sound";
    if (!row->death_sound_ok) return "robot death sound";
    weapon = le16(row->weapon);
    /* AI directly indexes this signed selector, before the projectile
       constructor's fallback. Require a declared row for the proof. */
    if (weapon >= m->weapons || weapon >= 30U) return "robot weapon id";
    if (!projectiles->row[weapon].paging_ok) return "robot weapon paging";
    link = death->impact[weapon];
    if (link > 71U || (link && link != 71U && !v->vclip_pages_ok[link-1U]))
        return "robot weapon impact paging";
    if (weapon_visual_issue(m, v, &projectiles->row[weapon], weapon, 1) != WEAPON_VISUAL_OK)
        return "robot weapon visual or sound";
    if (projectiles->row[weapon].render == 3U) {
        unsigned long play = le32(m->vclip_play_time[m->weapon_vclip[weapon]]);
        if (!play || play >= 0x80000000UL) return "robot weapon vclip time";
    }
    return NULL;
}

const char *dms_d1_resource_robot_drop(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1ContainedMetadata *c,
    const DmsD1LifeDeathMetadata *death, const DmsD1ProjectileMetadata *projectiles,
    const DmsD1ActorMetadata *actors, const unsigned char p[264], int spawn)
{
    unsigned int type, id;
    int candidate = contained_candidate(m, c, p, spawn, &type, &id);
    if (candidate < 0) return "robot drop parent";
    if (!candidate || type != 2U) return NULL;
    if (!model_parts(m, c->radius_model, 0UL)) return "robot drop radius model";
    return dms_d1_resource_robot_direct(m, v, death, projectiles, actors, id);
}

void dms_d1_integrated_checks_init(const DmsD1ResourceSet *s,
    unsigned int difficulty, DmsD1IntegratedChecks *checks)
{
    checks->robots = 0UL;
    checks->morph = 0;
    checks->expiry_ok = disappearance(&s->basic, &s->bitmaps, &s->expiry);
    checks->death_bad = finite_death_bad(&s->basic, &s->bitmaps, &s->death, difficulty);
}

/* The gate selection has 21 weighted entries, but the unique set
   equals the 13 IDs in paging_touch_robot. No RNG or recursive
   creation is needed. A super boss in that very set would re-enter
   the same paging list, so reject the reachable recursive cycle. */
const char *dms_d1_resource_robot_set(const DmsD1ResourceSet *s,
    DmsD1IntegratedChecks *checks, unsigned long mask, int morph)
{
    static const unsigned char gates[13] = {0,1,8,9,10,11,12,15,16,18,19,20,22};
    unsigned int id, i;
    int gate = 0;
    const char *error;
    if (!(mask & ~checks->robots) && (!morph || checks->morph)) return NULL;
    for (id = 0U; id < 32U; ++id) {
        if (!(mask & (1UL << id))) continue;
        if (id >= s->basic.robots || id >= 30U) return "robot candidate id";
        if (s->basic.boss_flags[id] == 2U) gate = 1;
    }
    if (gate) {
        morph = 1;
        for (i = 0U; i < 13U; ++i) {
            id = gates[i];
            if (id >= s->basic.robots) return "robot gate candidate id";
            if (s->basic.boss_flags[id] == 2U) return "robot gate paging cycle";
            mask |= 1UL << id;
        }
    }
    if (morph && !checks->morph) {
        if (!robot_clip(&s->basic, &s->bitmaps, 10U)) return "robot morph clip";
        if (!s->morph_sound_ok) return "robot morph sound";
        checks->morph = 1;
    }
    for (id = 0U; id < 30U; ++id) {
        if (!(mask & (1UL << id)) || (checks->robots & (1UL << id))) continue;
        if (s->basic.boss_flags[id] > 2U) return "robot candidate boss flag";
        error = dms_d1_resource_robot_direct(&s->basic, &s->bitmaps, &s->death,
            &s->projectiles, &s->actors, id);
        if (error) return error;
        checks->robots |= 1UL << id;
    }
    return NULL;
}

const char *dms_d1_resource_integrated_contents(const DmsD1ResourceSet *s,
    DmsD1IntegratedChecks *checks, const unsigned char p[264], int spawn,
    unsigned long force_bad)
{
    unsigned int type, id, alternative;
    int boss = p[89] == 255U;
    int candidate = contained_candidate(&s->basic, &s->contained, p, spawn, &type, &id);
    if (candidate < 0) return "explosion spawn contents";
    if (!candidate) return NULL;
    /* Preserve the legacy passes' diagnostic priority across all
       alternatives, but select the target and drop row only once. */
    if (!contents_selected(&s->basic, &s->contained, NULL, type, id, boss, 1, 0UL))
        return "explosion spawn contents";
    if (type == 2U)
        return dms_d1_resource_robot_set(s, checks, 1UL << id, 0);
    if (!contents_selected(&s->basic, &s->contained, &s->powerups, type, id, boss, 1, 0UL))
        return "explosion spawn powerup bitmap";
    if (!contents_selected(&s->basic, &s->contained, NULL, type, id, boss, checks->expiry_ok, 0UL))
        return "explosion spawn powerup expiry";
    if (!contents_selected(&s->basic, &s->contained, NULL, type, id, boss, 1, checks->death_bad))
        return "explosion spawn powerup death";
    if (!contents_selected(&s->basic, &s->contained, NULL, type, id, boss, 1, force_bad))
        return "explosion spawn powerup force";
    /* Same possible substitute set as the creation checks. Pickup is
       a separate possible action after materialization. */
    if (!(boss && id == 1U) && !pickup_sound(&s->basic, &s->actors, id))
        return "explosion spawn pickup sound";
    alternative = contained_alternative(id);
    if (alternative != 255U && !(boss && alternative == 1U) &&
        !pickup_sound(&s->basic, &s->actors, alternative))
        return "explosion spawn pickup sound";
    return NULL;
}

const char *dms_d1_resource_integrated_player(const DmsD1ResourceSet *s,
    const unsigned char player[116], unsigned int difficulty)
{
    const char *error;
    unsigned int action;
    /* Check all explicit possible actions, including later ownership
       changes. This does not say any action is currently selectable. */
    for (action = 0U; action < 12U; ++action) {
        error = dms_d1_resource_player_projectile(&s->basic, &s->bitmaps, &s->equipment,
            &s->projectiles, player, action, difficulty, 1);
        if (error) return error;
    }
    return NULL;
}

int dms_d1_resource_object(const DmsD1PigMetadata *m, const unsigned char p[264])
{
    unsigned int type = p[4], id = p[5], control = p[10], render = p[12];
    unsigned long v, model, parts;
    if (type == 255U) return 1;
    if ((type == 2U || control == 1U) && id >= m->robots) return 0;
    if (type == 5U || control == 9U || render == 7U || render == 3U) {
        unsigned int goal;
        if (id >= m->weapons || id >= 30U) return 0;
        if (m->homing[id]) {
            goal = le16(p + 172U);
            if (goal != 65535U && goal >= 350U) return 0;
        }
    }
    if (type == 7U && id >= m->powerups) return 0;
    if (p[88] > 0U && p[88] < 128U) {
        if (p[86] == 2U && p[87] >= m->robots) return 0;
        if (p[86] == 7U && p[87] >= m->powerups) return 0;
    }
    if (render == 1U || render == 6U) {
        model = le32(p + 188U);
        if (model >= m->models || model >= 85UL) return 0;
        /* Normal AI animation compares joints against the saved model.
           Model equality is not required; other render/control states
           and the weapon-point consumer are separate checks. */
        if (type == 2U && control == 1U && render == 1U &&
            (id >= 30U || m->model_submodels[model] < m->robot_joint_min[id])) return 0;
        v = le32(p + 256U);
        if (v != 0xffffffffUL && v >= m->textures) return 0;
        /* Only the normal polygon dispatcher uses this mask and
           caller-owned override list. Transient morph saves fail
           the structural object check separately. */
        if (render == 1U) {
            parts = le32(p + 252U);
            if (!model_draw(m, model, parts, v, type, id)) return 0;
        }
    }
    /* Fireballs use object.id; hostage/powerup rendering uses the union.
       Weapon vclips use Weapon_info, not the saved vclip union. */
    if (render == 2U) {
        if (!clip(m, id)) return 0;
        /* FIREBALL.C only draws for signed lifeleft > 0. */
        v = le32(p + 90U);
        if (v > 0UL && v < 0x80000000UL && !lifetime_arithmetic(m, id, v, 0)) return 0;
    }
    if (render == 7U) {
        /* VCLIP.C resolves the clip through the already bounded weapon ID.
           Positive play_time is required for wrapping and division. */
        v = m->weapon_vclip[id];
        if (!clip(m, v) || !lifetime_arithmetic(m, v, le32(p + 90U), 1)) return 0;
    }
    return union_clip(m, p, le32(p + 188U));
}

int dms_d1_resource_wall(const DmsD1PigMetadata *m, const unsigned char p[24])
{
    unsigned int id = p[20];
    unsigned long play;
    if (p[16] != 1U && p[16] != 2U) return 1;
    if (id >= 30U || m->wall_frames[id] == 0U) return 0;
    if (p[16] != 2U) return 1;
    /* WALL.C divides elapsed time by play_time / num_frames.
       Even a positive total duration can yield a zero divisor.
       A closed door can later enter this animation path. */
    play = le32(m->wall_play_time[id]);
    return play < 0x80000000UL && play >= m->wall_frames[id];
}

int dms_d1_resource_wall_paging(const DmsD1WallMetadata *walls,
    const unsigned char wall[24])
{
    unsigned int id;
    if (!walls || !wall) return 0;
    id = wall[20];
    /* PAGING.C compares signed clip_num against -1. */
    return id >= 128U || (id < 30U && walls->row[id].paging_ok);
}

const char *dms_d1_resource_wall_action(const DmsD1PigMetadata *m,
    const DmsD1WallMetadata *walls, const DmsD1ExplosionBitmapMetadata *bitmaps,
    const unsigned char wall[24], unsigned int action)
{
    const DmsD1WallClipRow *row;
    unsigned long play;
    if (!m || !walls || !wall || action > DMS_D1_WALL_BLAST ||
        wall[16] != (action == DMS_D1_WALL_BLAST ? 1U : 2U))
        return "wall action input";
    if (!dms_d1_resource_wall(m, wall)) return "wall animation";
    row = &walls->row[wall[20]];
    if (!row->paging_ok) return "wall frame texture";
    if (!row->frame_write_ok) return "wall secondary texture";
    if (action == DMS_D1_WALL_OPEN && !row->open_sound_ok) return "wall open sound";
    if (action == DMS_D1_WALL_CLOSE && !row->close_sound_ok) return "wall close sound";
    if (action == DMS_D1_WALL_BLAST && row->explodes) {
        if (!walls->explosion_sound_ok || !walls->badass_sound_ok) return "wall explosion sound";
        if (!bitmaps || !initial_fireball(m, 2U)) return "wall explosion clip";
        play = le32(m->vclip_play_time[2]);
        if (play && play < 0x80000000UL && !bitmaps->vclip_draw_ok[2])
            return "wall explosion bitmap";
    }
    return NULL;
}

int dms_d1_door_time(unsigned long elapsed, unsigned int parts,
    unsigned int state)
{
    unsigned long additions;
    if (parts < 1U || parts > 2U || state > 3U) return 0;
    /* WALL.C dispatches using the first front wall. A closed entry
       has no clock consumer in wall_frame_process. */
    if (state == 0U) return 1;
    /* Active clocks start at zero or a clamped reversal. Bound the
       maximum number of ordinary frame additions, even if an early
       transition or a blocked closing door could avoid some of them. */
    additions = state == 2U ? 1UL : (unsigned long)parts;
    return elapsed <= 0x7fffffffUL - additions * (65536UL / 5UL);
}
