#include "dms_d1_pig.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

typedef struct PigReader {
    FILE *file;
    unsigned long pos, limit;
} PigReader;

static int take(PigReader *r, unsigned char *p, unsigned int n)
{
    if ((unsigned long)n > r->limit - r->pos || fread(p, 1U, n, r->file) != n)
        return 0;
    r->pos += n;
    return 1;
}

static int skip(PigReader *r, unsigned long n)
{
    if (n > r->limit - r->pos || fseek(r->file, (long)n, SEEK_CUR) != 0)
        return 0;
    r->pos += n;
    return 1;
}

static int seek_to(PigReader *r, unsigned long pos)
{
    if (pos > r->limit || fseek(r->file, (long)pos, SEEK_SET) != 0)
        return 0;
    r->pos = pos;
    return 1;
}

static int count(PigReader *r, unsigned int max, unsigned int *out)
{
    unsigned char b[4];
    unsigned long n;
    if (!take(r, b, 4U)) return 0;
    n = le32(b);
    if (n > max) return 0;
    *out = (unsigned int)n;
    return 1;
}

/* Fixed layout after the variable model payloads, before the directory. */
#define PIG_FIXED_TAIL 6640UL
#define PIG_FINAL_SOUND_MAP 1824UL
#define PIG_PLAYER_EXP_VCLIP 1684UL
#define PIG_ROBOT_RADIUS_ID 2430UL /* ObjId[2] in the fixed tail */
#define PIG_VCLIP_START 22912UL
#define CLIP_SET_BYTES ((70U + 7U) / 8U)
#define PIG_BITMAP_XLAT_BYTES 3600UL
#define SOUND_SET_BYTES ((250U + 7U) / 8U)

/* Bitmap zero is the built-in placeholder, not a directory record.
   Track potential wall and model textures; other consumers differ. */
#define BITMAP_SLOTS 1800U
#define BITMAP_SET_BYTES (BITMAP_SLOTS / 8U)
#define OBJECT_SLOTS 210U
#define OBJECT_SET_BYTES ((OBJECT_SLOTS + 7U) / 8U)
#define MODEL_TEXTURE_CAPACITY 50U

static void set_bit(unsigned char *set, unsigned int i)
{
    set[i / 8U] |= (unsigned char)(1U << (i % 8U));
}

static int is_marked(const unsigned char *set, unsigned int i)
{
    return (set[i / 8U] & (1U << (i % 8U))) != 0U;
}

static int mark_bitmap(unsigned char set[BITMAP_SET_BYTES], unsigned int i)
{
    if (i >= BITMAP_SLOTS) return 0;
    set_bit(set, i);
    return 1;
}

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static int mark_frames(unsigned char set[BITMAP_SET_BYTES], const unsigned char b[130])
{
    unsigned long n = le32(b + 4U), i;
    if (n < 1UL || n > 30UL) return 0;
    for (i = 0UL; i < n; ++i)
        if (!mark_bitmap(set, le16(b + 18U + 2UL*i))) return 0;
    return 1;
}

/* Temporary per-reference safety summaries; directory completeness is
   intentionally distinct from the physical sound-array bound. */
typedef struct SoundReferences {
    unsigned char logical_ok[250], vclip_ok[70];
} SoundReferences;

static int sound_reference(const SoundReferences *sounds, unsigned long raw,
    unsigned long negative)
{
    /* The retail translator returns -1 for any negative signed ID. */
    return raw >= negative || (raw < 250UL && sounds->logical_ok[raw]);
}

static int frames(PigReader *r, unsigned char *out, unsigned int slots,
    unsigned int width, unsigned int max, int short_count, unsigned char *positive_time,
    unsigned char (*play_time)[4], unsigned int *page_max, SoundReferences *sounds)
{
    unsigned int i;
    unsigned long n;
    unsigned char b[4], images[70];
    unsigned int j, bitmap;
    for (i = 0U; i < slots; ++i) {
        if (!take(r, b, 4U)) return 0;
        if (play_time != NULL) memcpy(play_time[i], b, 4U);
        if (!take(r, b, short_count ? 2U : 4U)) return 0;
        n = short_count ? (unsigned long)b[0] + 256UL * b[1] : le32(b);
        if (n == (short_count ? 65535UL : 0xffffffffUL)) out[i] = 0U;
        else if (n < 1UL || n > max) return 0;
        else out[i] = (unsigned char)n;
        if (positive_time != NULL) {
            unsigned long duration;
            if (!take(r, b, 4U)) return 0;
            duration = le32(b);
            positive_time[i] = out[i] != 0U && duration > 0UL && duration < 0x80000000UL;
            if (page_max != NULL) {
                if (width != 82U || !take(r, images, sizeof(images))) return 0;
                if (sounds != NULL)
                    sounds->vclip_ok[i] = (unsigned char)sound_reference(sounds,
                        (unsigned long)images[4] + 256UL * images[5], 0x8000UL);
                page_max[i] = 0U;
                for (j = 0U; j < out[i]; ++j) {
                    bitmap = (unsigned int)images[6U+2U*j] | ((unsigned int)images[7U+2U*j] << 8);
                    if (bitmap > page_max[i]) page_max[i] = bitmap;
                }
            } else if (!skip(r, width - 12U)) return 0;
        } else if (!skip(r, width - (short_count ? 6U : 8U))) return 0;
    }
    return 1;
}

/* The selector returns the small-explosion clip for any signed
   negative value. Do not truncate an out-of-range positive ID. */
static unsigned char explosion_clip(unsigned long raw, unsigned long negative)
{
    if (raw >= negative) return 2U;
    return raw < 70UL ? (unsigned char)raw : 255U;
}

static void robot_explosion(DmsD1ExplosionMetadata *m, DmsD1ExplosionBitmapMetadata *v,
    unsigned int id,
    const unsigned char b[4], const unsigned char sound_slots[SOUND_SET_BYTES])
{
    unsigned int sound = le16(b + 2U);
    m->robot_exp2_vclip[id] = explosion_clip(le16(b), 0x8000UL);
    if (v) v->robot_exp2_pages[id] = le16(b) < 0x8000U;
    m->robot_exp2_sound_ok[id] = sound >= 0x8000U ||
        (sound < 250U && is_marked(sound_slots, sound));
}

/* Record the minimum number of submodels required by active gun and
   joint references. Zero-gun animation lists are not consumed by the
   normal AI animation routine. */
static int robot(PigReader *r, unsigned char *boss, unsigned char *joint_min,
    const unsigned char indices[600], unsigned char required[85],
    unsigned int gun_starts[85], DmsD1ExplosionMetadata *e,
    DmsD1ExplosionBitmapMetadata *v, DmsD1ContainedMetadata *c,
    unsigned char robot_models[30], unsigned int id,
    const unsigned char sound_slots[SOUND_SET_BYTES], DmsD1ActorMetadata *actors,
    DmsD1FviMetadata *fvi)
{
    unsigned char b[486];
    unsigned long guns, model;
    unsigned int i, n, offset, j, index, need = 1U;
    unsigned int joint_need = 0U;
    if (!take(r, b, sizeof(b))) return 0;
    if (e) robot_explosion(e, v, id, b + 116U, sound_slots);
    if (actors) {
        DmsD1RobotResourceRow *row = &actors->robot[id];
        unsigned int first = le16(b + 112U), second = le16(b + 116U);
        unsigned int hit = le16(b + 114U), death = le16(b + 118U);
        row->model = le32(b) < 85UL ? (unsigned char)le32(b) : 255U;
        row->exp1 = first < 70U ? (unsigned char)first : (first >= 32768U ? 254U : 255U);
        row->exp2 = second < 70U ? (unsigned char)second : (second >= 32768U ? 254U : 255U);
        row->hit_sound_ok = hit >= 32768U || (hit < 250U && is_marked(sound_slots, hit));
        row->death_sound_ok = death >= 32768U || (death < 250U && is_marked(sound_slots, death));
        memcpy(row->weapon, b + 120U, 2U);
    }
    guns = le32(b + 4U);
    if (guns > 8UL) return 0;
    *boss = b[298];
    if (fvi) fvi->attack_type[id] = b[297];
    model = le32(b);
    if (model >= 85UL) return 0;
    if (c) {
        memcpy(c->robot_contents[id], b + 122U, 4U);
        robot_models[id] = (unsigned char)model;
    }
    /* Every declared robot may be materialized, even without guns.
       The nonzero minimum also marks its model as a morph candidate. */
    if (required[model] == 0U) required[model] = 1U;
    if (guns == 0UL) return 1;
    for (i = 0U; i < guns; ++i) {
        index = b[104U + i];
        if (index >= 10U) return 0;
        gun_starts[model] |= 1U << index;
        if (index + 1U > need) need = index + 1U;
    }
    for (i = 0U; i < (guns + 1UL) * 5UL; ++i) {
        const unsigned char *p = b + 302U + 4U*i;
        n = (unsigned int)p[0] | ((unsigned int)p[1] << 8);
        offset = (unsigned int)p[2] | ((unsigned int)p[3] << 8);
        if (offset > 600U || n > 600U - offset) return 0;
        for (j = offset; j < offset + n; ++j) {
            index = indices[j];
            if (index >= 10U) return 0;
            if (index + 1U > need) need = index + 1U;
            if (index + 1U > joint_need) joint_need = index + 1U;
        }
    }
    *joint_min = (unsigned char)joint_need;
    if (need > required[model]) required[model] = (unsigned char)need;
    return 1;
}

/* Read all physical joint records once. Invalid signed encodings are
   represented by a sentinel and rejected only when a list refers to them. */
static int joints(PigReader *r, unsigned char indices[600])
{
    unsigned int i, index;
    unsigned char b[8];
    for (i = 0U; i < 600U; ++i) {
        if (!take(r, b, sizeof(b))) return 0;
        index = (unsigned int)b[0] | ((unsigned int)b[1] << 8);
        indices[i] = index < 10U ? (unsigned char)index : 255U;
    }
    return 1;
}

/* Follow only the parent links reachable from defined gun positions.
   A valid chain reaches root zero in at most count-1 edges. */
static int gun_parents(const unsigned char parents[10],
    unsigned int count, unsigned int starts)
{
    unsigned int i, node, steps;
    for (i = 0U; i < 10U; ++i) {
        if (!(starts & (1U << i))) continue;
        node = i;
        steps = 0U;
        while (node != 0U) {
            if (node >= count || steps >= count - 1U) return 0;
            ++steps;
            node = parents[node];
        }
    }
    return 1;
}

/* Direct effects animate; critical alternates also have two independent
   consumers: current-frame substitution and wall-effect bitmap paging.
   Summarize each declared record once, then resolve one-hop references. */
static int effects(PigReader *r, unsigned int n, unsigned int *bitmap_max,
    const DmsD1PigMetadata *m, const unsigned char maps[1600],
    const unsigned int vpage[70], const unsigned char linked[60],
    const unsigned int source_max[60], const SoundReferences *sounds,
    unsigned char texture_bitmaps[BITMAP_SET_BYTES])
{
    unsigned char b[130], needs[60], one_shot[60];
    unsigned int i, j, wall, obj, bitmap, current[60], page[60];
    unsigned long frames_count, duration, frame, critical, flags, target, destroyed, vclip;
    unsigned long start = r->pos, end;
    int direct, runtime, paging;
    /* needs: 1 current, 2 paging, 4 one-shot, 8 wall substitution,
       16 advancing target, 32 direct wall frames already marked. */
    memset(needs, 0, sizeof(needs));
    for (i = n; i < 60U; ++i)
        if (linked[i]) return 0;
    for (i = 0U; i < n; ++i) {
        if (!take(r, b, sizeof(b))) return 0;
        wall = (unsigned int)b[90] | ((unsigned int)b[91] << 8);
        obj = (unsigned int)b[92] | ((unsigned int)b[93] << 8);
        direct = wall != 65535U || obj != 65535U;
        frames_count = le32(b + 4U);
        duration = le32(b + 8U);
        frame = le32(b + 86U);
        flags = le32(b + 94U);
        critical = le32(b + 98U);
        current[i] = 65535U;
        if (frame < 30UL)
            current[i] = (unsigned int)b[18U + 2U*frame] |
                         ((unsigned int)b[19U + 2U*frame] << 8);
        page[i] = 0U;
        /* A signed nonpositive count makes the paging loop empty. */
        if (frames_count > 30UL && frames_count < 0x80000000UL)
            page[i] = 65535U;
        else if (frames_count <= 30UL) {
            for (j = 0U; j < frames_count; ++j) {
                bitmap = (unsigned int)b[18U + 2U*j] |
                         ((unsigned int)b[19U + 2U*j] << 8);
                if (bitmap > page[i]) page[i] = bitmap;
            }
        }
        one_shot[i] = wall > 0U && wall < m->textures;
        /* Every texture-linked effect is a potential ambient source.
           Embedded Vclip sound fields and unlinked effects are not read
           by this consumer. Check both memory modes independently. */
        if (linked[i] && !sound_reference(sounds, le32(b + 118U), 0x80000000UL))
            return 0;
        /* The collision consumer follows TmapInfo, even without a direct
           animation destination. Reset clears EF_ONE_SHOT. */
        destroyed = le32(b + 102U);
        if (linked[i] && destroyed != 0xffffffffUL) {
            if (destroyed == 0UL || destroyed >= m->textures) return 0;
            if (source_max[i] > *bitmap_max) *bitmap_max = source_max[i];
            bitmap = (unsigned int)maps[2UL*destroyed] |
                     ((unsigned int)maps[2UL*destroyed+1UL] << 8);
            if (bitmap > *bitmap_max) *bitmap_max = bitmap;
            vclip = le32(b + 106U);
            if (vclip >= 70UL || m->vclip_frames[vclip] == 0U ||
                le32(m->vclip_play_time[vclip]) == 0UL ||
                le32(m->vclip_play_time[vclip]) >= 0x80000000UL ||
                !sounds->vclip_ok[vclip]) return 0;
            if (vpage[vclip] > *bitmap_max) *bitmap_max = vpage[vclip];
            target = le32(b + 110U);
            if (target != 0xffffffffUL) {
                if (target >= n) return 0;
                needs[target] |= 4U;
            }
        }
        if (!direct) continue;
        if ((wall != 65535U && wall >= 800U) ||
            (obj != 65535U && obj >= 210U) ||
            frames_count < 1UL || frames_count > 30UL ||
            duration == 0UL || duration >= 0x80000000UL ||
            frame >= frames_count) return 0;
        if (page[i] > *bitmap_max) *bitmap_max = page[i];
        needs[i] |= 16U;
        /* Paging consumes each nonnegative destruction link independently. */
        if (wall != 65535U) {
            if (!mark_frames(texture_bitmaps, b)) return 0;
            needs[i] |= 32U;
            target = le32(b + 102U);
            if (target < 0x80000000UL) {
                if (target >= m->textures) return 0;
                bitmap = (unsigned int)maps[2UL*target] |
                         ((unsigned int)maps[2UL*target+1UL] << 8);
                if (bitmap > *bitmap_max) *bitmap_max = bitmap;
            }
            target = le32(b + 106U);
            if (target < 0x80000000UL) {
                if (target >= 70UL) return 0;
                if (vpage[target] > *bitmap_max) *bitmap_max = vpage[target];
            }
            target = le32(b + 110U);
            if (target < 0x80000000UL) {
                if (target >= n) return 0;
                needs[target] |= 2U;
            }
        }
        runtime = !(flags & 1UL) && critical != 0xffffffffUL;
        paging = wall != 65535U && critical < 0x80000000UL;
        if (runtime || paging) {
            /* Require a declared alternate, not merely a physical slot. */
            if (critical >= n) return 0;
            if (runtime) {
                needs[critical] |= 1U;
                if (wall != 65535U) needs[critical] |= 8U;
            }
            if (paging) needs[critical] |= 2U;
        }
    }
    end = r->pos;
    for (i = 0U; i < n; ++i) {
        if ((needs[i] & 4U) && !one_shot[i]) return 0;
        if ((needs[i] & 1U) && current[i] > *bitmap_max)
            *bitmap_max = current[i];
        if ((needs[i] & 2U) && page[i] > *bitmap_max)
            *bitmap_max = page[i];
        if (needs[i] & 8U) {
            if (!(needs[i] & 16U)) {
                if (!mark_bitmap(texture_bitmaps, current[i])) return 0;
            } else if (!(needs[i] & 32U)) {
                /* Object-only advancing target: reread just this record
                   instead of retaining all frame lists. Object texture
                   destinations are handled after the model scan. */
                if (!seek_to(r, start + 130UL*i) || !take(r, b, sizeof(b)) ||
                    !mark_frames(texture_bitmaps, b)) return 0;
            }
        }
    }
    return (r->pos == end || seek_to(r, end)) && skip(r, (60UL - n) * 130UL);
}

/* Every declared texture may be selected by a secondary texture value.
   Index zero is included because orientation bits can make that value nonzero. */
static int texture_effects(PigReader *r, unsigned int textures,
    const unsigned char maps[1600], unsigned char linked[60],
    unsigned int source_max[60], unsigned char texture_bitmaps[BITMAP_SET_BYTES])
{
    unsigned char b[26];
    unsigned int i, bitmap;
    unsigned long e;
    memset(linked, 0, 60U);
    memset(source_max, 0, 60U * sizeof(*source_max));
    for (i = 0U; i < textures; ++i) {
        if (!take(r, b, sizeof(b))) return 0;
        bitmap = le16(maps + 2U*i);
        if (!mark_bitmap(texture_bitmaps, bitmap)) return 0;
        e = le32(b + 22U);
        if (e == 0xffffffffUL) continue;
        if (e >= 60UL) return 0;
        linked[e] = 1U;
        if (bitmap > source_max[e]) source_max[e] = bitmap;
    }
    return skip(r, (800UL - textures) * 26UL);
}

/* BM.C and the Registered DOS loader read both mapping pairs into the
   same arrays. The late pair replaces the first before sound loading.
   Skip the first pair, read the effective pair from the fixed tail,
   then return to the Vclip cursor. The full metadata pass will still
   verify the actual model-payload/tail boundary.
   Low-memory scans all alternate slots; 255 is omission. */
static int sound_mappings(PigReader *r, SoundReferences *sounds)
{
    unsigned char normal[250];
    unsigned int i, alternate;
    unsigned long resume, final;
    if (r->limit < PIG_FIXED_TAIL || !skip(r, 500UL)) return 0;
    resume = r->pos;
    final = r->limit - PIG_FIXED_TAIL + PIG_FINAL_SOUND_MAP;
    if (final < resume || !seek_to(r, final) ||
        !take(r, normal, sizeof(normal)) ||
        !take(r, sounds->logical_ok, sizeof(sounds->logical_ok)) ||
        !seek_to(r, resume)) return 0;
    for (i = 0U; i < sizeof(normal); ++i) {
        alternate = sounds->logical_ok[i];
        if (alternate >= 250U && alternate != 255U) return 0;
        /* Only AltSounds==255 is an omission. Sounds==255 is a
           positive physical index, as are 250..254. No N bound here. */
        sounds->logical_ok[i] = normal[i] < 250U &&
            (alternate == 255U || normal[alternate] < 250U);
    }
    return 1;
}

/* Wclip frames contain signed texture indices, not bitmap IDs.
   The texture/effect pass and directory validation cover every
   declared texture and its possible translated bitmap destinations.
   Sparse Wclip slots are allowed independently of Num_wall_anims. */
static int wall_clips(PigReader *r, DmsD1PigMetadata *m,
    const SoundReferences *sounds, DmsD1WallMetadata *walls)
{
    unsigned char b[66];
    unsigned int i, j, n, frames_count, flags, texture;
    if (!count(r, 30U, &n)) return 0;
    if (walls) {
        walls->explosion_sound_ok = sounds->logical_ok[31];
        walls->badass_sound_ok = sounds->logical_ok[11];
    }
    for (i = 0U; i < 30U; ++i) {
        DmsD1WallClipRow *row = walls ? &walls->row[i] : NULL;
        if (!take(r, b, sizeof(b))) return 0;
        memcpy(m->wall_play_time[i], b, 4U);
        frames_count = le16(b + 4U);
        if (frames_count == 65535U) {
            if (row) row->paging_ok = 1U; /* zero loop iterations */
            continue;
        }
        if (frames_count < 1U || frames_count > 20U) return 0;
        m->wall_frames[i] = (unsigned char)frames_count;
        if (!row) continue;
        flags = le16(b + 50U);
        row->paging_ok = row->frame_write_ok = 1U;
        row->explodes = (flags & 1U) != 0U;
        row->open_sound_ok = (unsigned char)sound_reference(sounds, le16(b + 46U), 32768UL);
        row->close_sound_ok = (unsigned char)sound_reference(sounds, le16(b + 48U), 32768UL);
        for (j = 0U; j < frames_count; ++j) {
            texture = le16(b + 6U + 2U*j);
            if (texture >= m->textures) row->paging_ok = row->frame_write_ok = 0U;
            if (!(flags & 4U) && texture == 0U) row->frame_write_ok = 0U;
        }
    }
    return 1;
}

typedef struct EffectRange {
    unsigned long start;
    unsigned int count;
} EffectRange;

/* Keep full lookup summaries local to the effect section. The robot
   walk only needs one bit per logical sound slot. */
static int effect_resources(PigReader *r, DmsD1PigMetadata *m,
    unsigned int *bitmap_max, unsigned char texture_bitmaps[BITMAP_SET_BYTES],
    EffectRange *range, unsigned char sound_slots[SOUND_SET_BYTES],
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death,
    DmsD1WallMetadata *walls, unsigned char *morph_sound_ok)
{
    unsigned char maps[1600], linked[60];
    SoundReferences sounds;
    unsigned int n, vpage[70], source_max[60];
    if (!(count(r, 800U, &m->textures) && take(r, maps, sizeof(maps)) &&
        texture_effects(r, m->textures, maps, linked, source_max, texture_bitmaps) &&
        sound_mappings(r, &sounds) && count(r, 70U, &n) &&
        frames(r, m->vclip_frames, 70U, 82U, 30U, 0, m->vclip_positive_time,
               m->vclip_play_time, vpage, &sounds) &&
        count(r, 60U, &n))) return 0;
    if (sound_slots) {
        unsigned int i;
        memset(sound_slots, 0, SOUND_SET_BYTES);
        for (i = 0U; i < 250U; ++i)
            if (sounds.logical_ok[i]) set_bit(sound_slots, i);
    }
    if (expiry) expiry->disappearance_sound_ok = sounds.vclip_ok[62];
    if (morph_sound_ok) *morph_sound_ok = sounds.vclip_ok[10];
    if (death) death->sound_ok = sounds.logical_ok[11];
    range->start = r->pos;
    range->count = n;
    return effects(r, n, bitmap_max, m, maps, vpage, linked, source_max, &sounds, texture_bitmaps) &&
        wall_clips(r, m, &sounds, walls);
}

/* The earlier effects pass has already checked direct frame counts,
   destinations, runtime critical IDs and current-frame operands.
   Now select only those object destinations actually used by models. */
static int object_effect_textures(PigReader *r, const EffectRange *range,
    const unsigned char used[OBJECT_SET_BYTES],
    unsigned char textures[BITMAP_SET_BYTES])
{
    unsigned char b[130], alternates[(60U + 7U) / 8U];
    unsigned int i, obj;
    unsigned long link, frame;
    memset(alternates, 0, sizeof(alternates));
    if (!seek_to(r, range->start)) return 0;
    for (i = 0U; i < range->count; ++i) {
        if (!take(r, b, sizeof(b))) return 0;
        obj = le16(b + 92U);
        if (obj == 65535U) continue;
        if (obj >= OBJECT_SLOTS) return 0;
        if (!is_marked(used, obj)) continue;
        if (!mark_frames(textures, b)) return 0;
        link = le32(b + 98U);
        if (!(le32(b + 94U) & 1UL) && link != 0xffffffffUL) {
            if (link >= range->count) return 0;
            set_bit(alternates, (unsigned int)link);
        }
    }
    for (i = 0U; i < range->count; ++i) {
        if (!is_marked(alternates, i)) continue;
        if (!seek_to(r, range->start + 130UL*i) ||
            !take(r, b, sizeof(b))) return 0;
        if (le16(b + 90U) != 65535U || le16(b + 92U) != 65535U) {
            if (!mark_frames(textures, b)) return 0;
        } else {
            frame = le32(b + 86U);
            if (frame >= 30UL || !mark_bitmap(textures, le16(b + 18U + 2UL*frame)))
                return 0;
        }
    }
    return 1;
}

/* Count zero consumes no first_texture. Subtraction avoids overflow
   even when unsigned int is 16 bits. */
static int model_texture_slots(unsigned char used[OBJECT_SET_BYTES],
    unsigned int count, unsigned int first)
{
    unsigned int i;
    if (count == 0U) return 1;
    if (count > MODEL_TEXTURE_CAPACITY || first >= OBJECT_SLOTS ||
        count > OBJECT_SLOTS - first) return 0;
    for (i = 0U; i < count; ++i) set_bit(used, first + i);
    return 1;
}

/* Two fixed signed 32-bit replacement tables follow the gauge IDs.
   Declared source links require -1 or a declared model. Unlike Dying,
   Dead can be indexed through a nonpolygon render union; classify all
   physical Dead slots without rejecting otherwise unused capacity. */
static int model_replacements(PigReader *r, DmsD1PigMetadata *m)
{
    unsigned char b[4];
    unsigned int table, i, sources;
    unsigned char *links;
    unsigned long target;
    if (!skip(r, 160UL)) return 0;
    for (table = 0U; table < 2U; ++table) {
        links = table ? m->model_dead : m->model_dying;
        sources = table ? 85U : m->models;
        for (i = 0U; i < sources; ++i) {
            if (!take(r, b, sizeof(b))) return 0;
            target = le32(b);
            if (target == 0xffffffffUL) continue;
            if (i < m->models && target >= m->models) return 0;
            /* The only other immediate consumer of the written
               union field is a clip index (<70). Retain all values
               that can be physical indices; larger/negative present
               values are equivalent for these bounded consumers. */
            links[i] = target < 85UL ? (unsigned char)(target + 1UL) : 255U;
        }
        if (!skip(r, (85UL - sources) * 4UL)) return 0;
    }
    return 1;
}

/* At the validated fixed tail, map consumed pointer slots to object
   entries, then object entries to bitmap IDs. Reuse a single buffer
   for both tables. Unused entries and network-only ranges are ignored. */
static int object_textures(PigReader *r, const unsigned char pointers[OBJECT_SET_BYTES],
    const EffectRange *range, unsigned char textures[BITMAP_SET_BYTES])
{
    unsigned char table[2U * OBJECT_SLOTS], used[OBJECT_SET_BYTES];
    unsigned long start = r->pos;
    unsigned int i, obj;
    for (i = 0U; i < OBJECT_SET_BYTES; ++i)
        if (pointers[i]) break;
    if (i == OBJECT_SET_BYTES) return skip(r, 2200UL);
    memset(used, 0, sizeof(used));
    if (!skip(r, 420UL) || !take(r, table, sizeof(table))) return 0;
    for (i = 0U; i < OBJECT_SLOTS; ++i) {
        if (!is_marked(pointers, i)) continue;
        obj = le16(table + 2U*i);
        if (obj >= OBJECT_SLOTS) return 0;
        set_bit(used, obj);
    }
    if (!seek_to(r, start) || !take(r, table, sizeof(table))) return 0;
    for (i = 0U; i < OBJECT_SLOTS; ++i)
        if (is_marked(used, i) && !mark_bitmap(textures, le16(table + 2U*i)))
            return 0;
    return object_effect_textures(r, range, used, textures) &&
        seek_to(r, start + 2200UL);
}

/* Keep the original set unchanged during the one-hop translation.
   Unused entries and the translation of built-in bitmap zero are ignored. */
static int texture_translation(PigReader *r, unsigned char textures[BITMAP_SET_BYTES],
    unsigned int *bitmap_max)
{
    unsigned char low[BITMAP_SET_BYTES], b[120];
    unsigned int i, j, index, target;
    memset(low, 0, sizeof(low));
    for (i = 0U; i < BITMAP_SLOTS; i += 60U) {
        if (!take(r, b, sizeof(b))) return 0;
        for (j = 0U; j < 60U; ++j) {
            index = i + j;
            if (index == 0U || !is_marked(textures, index)) continue;
            target = le16(b + 2U*j);
            if (!mark_bitmap(low, target)) return 0;
            if (index > *bitmap_max) *bitmap_max = index;
            if (target > *bitmap_max) *bitmap_max = target;
        }
    }
    for (i = 0U; i < BITMAP_SET_BYTES; ++i)
        textures[i] |= low[i];
    return 1;
}

/* The pending frontier is a consumer validation policy, not a POF
   format capacity. Keep its memory/work bounded on 16-bit targets;
   the original runtime can expand shared calls repeatedly. */
#define MODEL_PENDING 128U
#define MODEL_COMMAND_LIMIT 65536UL
#define MODEL_POINT_CAPACITY 1000U
#define MODEL_MORPH_CAPACITY 200U
#define MODEL_POLYGON_CAPACITY 25U
#define MODEL_ANGLE_CAPACITY 10U
#define MODEL_POINT_BYTES (MODEL_POINT_CAPACITY / 8U)

/* Independent budget for expanded execution and nested interpreter
   calls (validator policies). The normal DOS instance stack has five
   physical slots; the caller consumes one or two before interpreting. */
#define MODEL_EXECUTION_LIMIT 65536UL
#define MODEL_CALL_LIMIT 64U
#define MODEL_INSTANCE_CAPACITY 5U
#define MODEL_ROOT_FULL 1U
#define MODEL_ROOT_SEPARATE 2U

/* Validator policies, not original format or runtime stack limits.
   Reference-counted slots hold only nonempty live summaries. */
#define MODEL_ENTRY_LIMIT 256U
#define MODEL_SUMMARY_LIMIT 32U
#define MODEL_SUMMARY_EMPTY MODEL_SUMMARY_LIMIT
#define MODEL_SUMMARY_NONE (MODEL_SUMMARY_LIMIT + 1U)

typedef struct PointSummary {
    unsigned char required[MODEL_POINT_BYTES], defined[MODEL_POINT_BYTES];
} PointSummary;

/* Pending glow for a one-element, non-NULL caller array.
   Each row is the possible exits for one incoming state, plus
   an absorbing invalid-read flag. The wire operand is unsigned. */
#define MODEL_GLOW_STATES 3U
#define MODEL_GLOW_NONE 1U
#define MODEL_GLOW_ZERO 2U
#define MODEL_GLOW_OTHER 4U
#define MODEL_GLOW_READ_ERROR 8U
#define MODEL_GLOW_STATE_MASK (MODEL_GLOW_NONE | MODEL_GLOW_ZERO | MODEL_GLOW_OTHER)

typedef struct ModelGlow {
    unsigned char exits[MODEL_GLOW_STATES];
} ModelGlow;

typedef struct ModelEntry {
    unsigned long offset, uses, commands;
    unsigned char root, slot, calls, instances;
    unsigned char morph_count; /* Max reachable definition length, capped at 201. */
    ModelGlow glow;
} ModelEntry;

typedef struct ModelCost {
    unsigned long commands;
    unsigned int calls, instances, morph_count;
} ModelCost;

typedef struct ModelFlow {
    ModelEntry entries[MODEL_ENTRY_LIMIT];
    PointSummary summaries[MODEL_SUMMARY_LIMIT];
    unsigned char occupied[MODEL_SUMMARY_LIMIT];
    unsigned int count;
} ModelFlow;

typedef struct ModelCommand {
    unsigned int length, first_call, second_call, point_first, point_count;
    int eof;
} ModelCommand;

/* Compose relations sequentially. An invalid read cannot be
   repaired by a later overwrite; successful paths keep their
   possible pending states. Three states, no execution expansion. */
static void model_glow_then(ModelGlow *sum, const ModelGlow *next)
{
    ModelGlow result;
    unsigned int i, j, mask;
    for (i = 0U; i < MODEL_GLOW_STATES; ++i) {
        mask = sum->exits[i] & MODEL_GLOW_READ_ERROR;
        for (j = 0U; j < MODEL_GLOW_STATES; ++j)
            if (sum->exits[i] & (1U << j)) mask |= next->exits[j];
        result.exits[i] = (unsigned char)mask;
    }
    *sum = result;
}

static void model_glow_set(ModelGlow *sum, unsigned int operand)
{
    unsigned int i, state = operand ? MODEL_GLOW_OTHER : MODEL_GLOW_ZERO;
    for (i = 0U; i < MODEL_GLOW_STATES; ++i)
        if (sum->exits[i] & MODEL_GLOW_STATE_MASK)
            sum->exits[i] = (unsigned char)((sum->exits[i] & MODEL_GLOW_READ_ERROR) | state);
}

/* Only a facing normal TMAPPOLY consumes the pending scalar.
   Facing may depend on the view; conservatively include both
   paths. FLATPOLY, RODBM and other opcodes do not consume it. */
static void model_glow_texture(ModelGlow *sum)
{
    static const ModelGlow texture = {{
        MODEL_GLOW_NONE,
        MODEL_GLOW_ZERO | MODEL_GLOW_NONE,
        MODEL_GLOW_OTHER | MODEL_GLOW_READ_ERROR
    }};
    model_glow_then(sum, &texture);
}

/* Read only the header and consumed index operands. Point vectors,
   normal/color values, pad words and UVLs are extent-checked, not
   interpreted. All arithmetic below is bounded before multiplication. */
static int model_command(PigReader *r, unsigned long start, unsigned long size,
    unsigned long off, unsigned int textures, ModelCommand *cmd, PointSummary *points,
    ModelGlow *glow)
{
    unsigned char b[30U + 2U * MODEL_POLYGON_CAPACITY];
    unsigned long remaining = size - off;
    unsigned int op, n, first, header, i;
    if (remaining < 2UL ||
        (r->pos != start + off && !seek_to(r, start + off)) ||
        !take(r, b, 2U)) return 0;
    op = le16(b);
    cmd->first_call = cmd->second_call = 0U;
    cmd->point_first = cmd->point_count = 0U;
    cmd->eof = op == 0U;
    switch (op) {
    case 0U:
        cmd->length = 2U;
        break;
    case 1U:
    case 7U:
        header = op == 1U ? 4U : 8U;
        if (remaining < header || !take(r, b+2U, header-2U)) return 0;
        n = le16(b+2U);
        first = op == 1U ? 0U : le16(b+4U);
        if (n == 0U || first >= MODEL_POINT_CAPACITY ||
            n > MODEL_POINT_CAPACITY - first) return 0;
        cmd->length = header + 12U*n;
        cmd->point_first = first;
        cmd->point_count = n;
        if (points)
            for (i = first; i < first+n; ++i) set_bit(points->defined, i);
        break;
    case 2U:
    case 3U:
        if (remaining < 4UL || !take(r, b+2U, 2U)) return 0;
        n = le16(b+2U);
        if (n < 3U || n > MODEL_POLYGON_CAPACITY) return 0;
        cmd->length = 30U + 2U*((n & ~1U)+1U);
        if (op == 3U) cmd->length += 12U*n;
        if (remaining < cmd->length || !take(r, b+4U, 26U+2U*n)) return 0;
        if (op == 3U && le16(b+28U) >= textures) return 0;
        for (i = 0U; i < n; ++i) {
            first = le16(b+30U+2U*i);
            if (first >= MODEL_POINT_CAPACITY) return 0;
            if (points && !is_marked(points->defined, first))
                set_bit(points->required, first);
        }
        if (op == 3U && glow) model_glow_texture(glow);
        break;
    case 4U:
        cmd->length = 32U;
        if (remaining < cmd->length || !take(r, b+2U, 30U)) return 0;
        cmd->first_call = le16(b+28U);
        cmd->second_call = le16(b+30U);
        if (!cmd->first_call || !cmd->second_call) return 0;
        break;
    case 5U:
        cmd->length = 36U;
        if (remaining < cmd->length || !take(r, b+2U, 2U) ||
            le16(b+2U) >= textures) return 0;
        break;
    case 6U:
        cmd->length = 20U;
        if (remaining < cmd->length || !take(r, b+2U, 18U) ||
            le16(b+2U) >= MODEL_ANGLE_CAPACITY) return 0;
        cmd->first_call = le16(b+16U);
        if (!cmd->first_call) return 0;
        break;
    case 8U:
        cmd->length = 4U;
        if (glow) {
            if (remaining < 4UL || !take(r, b+2U, 2U)) return 0;
            model_glow_set(glow, le16(b+2U));
        }
        break;
    default:
        return 0;
    }
    return remaining >= cmd->length;
}

/* Sorted descending, deduplicate identical entries (shared calls).
   Pop the smallest. All edges advance, so earlier decoded starts
   cannot reappear. The preceding end suffices to detect overlaps. */
static int model_enqueue(unsigned long pending[MODEL_PENDING],
    unsigned int *count, unsigned long off, unsigned long size)
{
    unsigned int i, j;
    if (size < 2UL || off > size-2UL) return 0;
    for (i = 0U; i < *count && pending[i] > off; ++i) {}
    if (i < *count && pending[i] == off) return 1;
    if (*count == MODEL_PENDING) return 0;
    for (j = *count; j > i; --j) pending[j] = pending[j-1U];
    pending[i] = off;
    ++*count;
    return 1;
}

/* Entry table holds only declared roots and call targets, not every
   command. A linear continuation into an entry is another consumer.
   All references to an entry precede it in the structural sweep. */
static unsigned int model_entry_index(const ModelFlow *flow, unsigned long off)
{
    unsigned int lo = 0U, hi = flow->count, mid;
    while (lo < hi) {
        mid = lo + (hi-lo)/2U;
        if (flow->entries[mid].offset < off) lo = mid+1U;
        else hi = mid;
    }
    return lo;
}

static int model_add_entry(ModelFlow *flow, unsigned long off, unsigned int root)
{
    unsigned int i = model_entry_index(flow, off), j;
    ModelEntry *entry;
    if (i == flow->count || flow->entries[i].offset != off) {
        if (flow->count == MODEL_ENTRY_LIMIT) return 0;
        for (j = flow->count; j > i; --j)
            flow->entries[j] = flow->entries[j-1U];
        ++flow->count;
        entry = &flow->entries[i];
        entry->offset = off;
        entry->uses = 0UL;
        entry->root = 0U;
        entry->slot = MODEL_SUMMARY_NONE;
    }
    entry = &flow->entries[i];
    if (root) entry->root |= (unsigned char)root;
    else ++entry->uses; /* <= 3*MODEL_COMMAND_LIMIT */
    return 1;
}

static int model_stream(PigReader *r, unsigned long start, unsigned long size,
    const unsigned char *roots, unsigned int n, unsigned int textures, ModelFlow *flow)
{
    unsigned long pending[MODEL_PENDING], off, end = 0UL, work = 0UL;
    unsigned int count = 0U, i;
    int continued = 0;
    ModelCommand cmd;
    flow->count = 0U;
    if (!model_enqueue(pending, &count, 0UL, size) ||
        !model_add_entry(flow, 0UL, MODEL_ROOT_FULL)) return 0;
    for (i = 0U; i < n; ++i) {
        off = le32(roots+4U*i);
        if (!model_enqueue(pending, &count, off, size) ||
            !model_add_entry(flow, off, MODEL_ROOT_SEPARATE)) return 0;
    }
    while (count) {
        off = pending[--count];
        if (off < end || work == MODEL_COMMAND_LIMIT ||
            !model_command(r, start, size, off, textures, &cmd, NULL, NULL)) return 0;
        ++work;
        if (continued && off == end) {
            i = model_entry_index(flow, off);
            if (i < flow->count && flow->entries[i].offset == off)
                ++flow->entries[i].uses;
        }
        end = off + cmd.length;
        continued = !cmd.eof;
        if (!continued) continue;
        /* Both calls and the continuation are potential consumers.
           Subtract first, so a hostile displacement cannot wrap. */
        if (!model_enqueue(pending, &count, end, size)) return 0;
        if (cmd.first_call &&
            (cmd.first_call > size - off - 2UL ||
             !model_enqueue(pending, &count, off+cmd.first_call, size) ||
             !model_add_entry(flow, off+cmd.first_call, 0U))) return 0;
        if (cmd.second_call &&
            (cmd.second_call > size - off - 2UL ||
             !model_enqueue(pending, &count, off+cmd.second_call, size) ||
             !model_add_entry(flow, off+cmd.second_call, 0U))) return 0;
    }
    return 1;
}

static const PointSummary *model_summary(const ModelFlow *flow, unsigned int i)
{
    static const PointSummary empty = {{0}, {0}};
    unsigned int slot;
    if (i >= flow->count || !flow->entries[i].uses) return NULL;
    slot = flow->entries[i].slot;
    if (slot == MODEL_SUMMARY_EMPTY) return &empty;
    if (slot >= MODEL_SUMMARY_LIMIT || !flow->occupied[slot]) return NULL;
    return &flow->summaries[slot];
}

static int model_release(ModelFlow *flow, unsigned int i)
{
    ModelEntry *entry = &flow->entries[i];
    if (!entry->uses) return 0;
    if (--entry->uses == 0UL) {
        if (entry->slot < MODEL_SUMMARY_LIMIT)
            flow->occupied[entry->slot] = 0U;
        entry->slot = MODEL_SUMMARY_NONE;
    }
    return 1;
}

/* A called list executes once per edge, even when shared. Its
   nested depths increase on a call, not on a tail continuation.
   Sibling calls return before the next starts: use maxima, not sums.
   Reject before addition; no expanded trace or overflow. */
static int model_include_cost(ModelCost *sum, const ModelEntry *child,
    unsigned int nested, unsigned int instance)
{
    unsigned int depth;
    if (child->commands > MODEL_EXECUTION_LIMIT - sum->commands ||
        child->calls > MODEL_CALL_LIMIT - nested ||
        child->instances > MODEL_INSTANCE_CAPACITY - 1U - instance)
        return 0;
    sum->commands += child->commands;
    if (child->morph_count > sum->morph_count) sum->morph_count = child->morph_count;
    depth = (unsigned int)child->calls + nested;
    if (depth > sum->calls) sum->calls = depth;
    depth = (unsigned int)child->instances + instance;
    if (depth > sum->instances) sum->instances = depth;
    return 1;
}

/* Sequential composition: R |= child.R & ~D; D |= child.D.
   For SORTNORM either child may execute first, so the combined
   R is precisely their union, as is D. Read both before releasing
   either slot (including two calls to the same entry). */
static int model_compose(ModelFlow *flow, PointSummary *sum, ModelCost *cost,
    ModelGlow *glow, unsigned long first, unsigned long second, int both, unsigned int nested)
{
    unsigned int a = model_entry_index(flow, first), b = a, i;
    const PointSummary *x, *y;
    if (a == flow->count || flow->entries[a].offset != first) return 0;
    x = model_summary(flow, a);
    if (!x) return 0;
    y = x;
    if (both) {
        b = model_entry_index(flow, second);
        if (b == flow->count || flow->entries[b].offset != second) return 0;
        y = model_summary(flow, b);
        if (!y) return 0;
    }
    if (!model_include_cost(cost, &flow->entries[a], nested,
            both ? 0U : nested) ||
        (both && !model_include_cost(cost, &flow->entries[b], nested, 0U)))
        return 0;
    for (i = 0U; i < MODEL_POINT_BYTES; ++i) {
        sum->required[i] |= (unsigned char)((x->required[i] | y->required[i]) &
            ~sum->defined[i]);
        sum->defined[i] |= (unsigned char)(x->defined[i] | y->defined[i]);
    }
    if (both) {
        /* Pending glow is global and order-sensitive, unlike the
           union of must-define sets. Compose both orders separately. */
        ModelGlow ab = flow->entries[a].glow, ba = flow->entries[b].glow;
        model_glow_then(&ab, &flow->entries[b].glow);
        model_glow_then(&ba, &flow->entries[a].glow);
        for (i = 0U; i < MODEL_GLOW_STATES; ++i) ab.exits[i] |= ba.exits[i];
        model_glow_then(glow, &ab);
    } else model_glow_then(glow, &flow->entries[a].glow);
    return model_release(flow, a) && (!both || model_release(flow, b));
}

static int model_keep(ModelFlow *flow, unsigned int i, const PointSummary *sum,
    const ModelCost *cost, const ModelGlow *glow)
{
    ModelEntry *entry = &flow->entries[i];
    unsigned int j, any = 0U;
    /* Even when the point summary is empty, entry costs differ.
       Separate drawing has the stricter two-context caller budget. */
    if ((entry->root & MODEL_ROOT_SEPARATE) &&
        cost->instances > MODEL_INSTANCE_CAPACITY - 2U) return 0;
    /* Each normal external interpreter entry starts with no pending
       glow. NULL callers ignore GLOW entirely. Enforce scalar safety
       conservatively for every model, not just observed object uses. */
    if (entry->root && (glow->exits[0] & MODEL_GLOW_READ_ERROR)) return 0;
    entry->glow = *glow;
    entry->commands = cost->commands;
    entry->calls = (unsigned char)cost->calls;
    entry->instances = (unsigned char)cost->instances;
    entry->morph_count = (unsigned char)cost->morph_count;
    for (j = 0U; j < MODEL_POINT_BYTES; ++j) {
        if (entry->root && sum->required[j]) return 0;
        any |= (unsigned int)(sum->required[j] | sum->defined[j]);
    }
    if (!entry->uses) return 1;
    if (!any) {
        entry->slot = MODEL_SUMMARY_EMPTY;
        return 1;
    }
    for (j = 0U; j < MODEL_SUMMARY_LIMIT && flow->occupied[j]; ++j) {}
    if (j == MODEL_SUMMARY_LIMIT) return 0;
    flow->occupied[j] = 1U;
    flow->summaries[j] = *sum;
    entry->slot = (unsigned char)j;
    return 1;
}

/* Reverse entry order, forward within each straight-line segment.
   At the next entry, compose its already-computed suffix and stop.
   Each reachable instruction is decoded at most once in this pass;
   a shared call does not cause expansion, even if executed often. */
static int model_definitions(PigReader *r, unsigned long start, unsigned long size,
    unsigned int textures, ModelFlow *flow)
{
    PointSummary sum;
    ModelCost cost;
    ModelGlow glow;
    ModelCommand cmd;
    unsigned long off, next, work = 0UL;
    unsigned int i = flow->count;
    memset(flow->occupied, 0, sizeof(flow->occupied));
    while (i) {
        --i;
        off = flow->entries[i].offset;
        next = i+1U < flow->count ? flow->entries[i+1U].offset : size;
        memset(&sum, 0, sizeof(sum));
        cost.commands = 0UL;
        cost.calls = cost.instances = cost.morph_count = 0U;
        glow.exits[0] = MODEL_GLOW_NONE;
        glow.exits[1] = MODEL_GLOW_ZERO;
        glow.exits[2] = MODEL_GLOW_OTHER;
        for (;;) {
            if (off >= next || off > size-2UL || work == MODEL_COMMAND_LIMIT ||
                cost.commands == MODEL_EXECUTION_LIMIT ||
                !model_command(r, start, size, off, textures, &cmd, &sum, &glow) ||
                cmd.length > next-off) return 0;
            ++work;
            ++cost.commands;
            if (cmd.point_count > cost.morph_count)
                cost.morph_count = cmd.point_count > MODEL_MORPH_CAPACITY ?
                    MODEL_MORPH_CAPACITY+1U : cmd.point_count;
            if (cmd.eof) break;
            if (cmd.first_call &&
                (cmd.first_call > size-off-2UL ||
                 (cmd.second_call && cmd.second_call > size-off-2UL) ||
                 !model_compose(flow, &sum, &cost, &glow, off+cmd.first_call,
                     off+cmd.second_call, cmd.second_call != 0U, 1U))) return 0;
            off += cmd.length;
            if (off == next) {
                if (i+1U == flow->count ||
                    !model_compose(flow, &sum, &cost, &glow, off, 0UL, 0, 0U)) return 0;
                break;
            }
        }
        if (!model_keep(flow, i, &sum, &cost, &glow)) return 0;
    }
    for (i = 0U; i < flow->count; ++i)
        if (flow->entries[i].uses) return 0;
    return 1;
}

/* A morph call reads every alternate definition from the initial
   root's source base, not from that command's destination index.
   The reverse summaries include the maximum count across shared
   calls and tail continuations. The initial ranges remain live
   while descendants animate; completed visible parts still read them.
   Normal rotated destination bounds and must-define checks already
   passed. No historical unused final fan fetch is required here. */
static int model_morph(PigReader *r, unsigned long start, unsigned long size,
    const unsigned char *roots, const unsigned char parents[10],
    unsigned int n, unsigned int textures, const ModelFlow *flow)
{
    unsigned char occupied[MODEL_MORPH_CAPACITY/8U];
    unsigned int i, j, node, depth, entry;
    unsigned long off;
    ModelCommand cmd;
    memset(occupied, 0, sizeof(occupied));
    /* draw_model scans all children, even index zero. A root
       parent inside the declared tree would allow reactivation. */
    if (parents[0] < n) return 0;
    for (i = 0U; i < n; ++i) {
        node = i;
        depth = 1U; /* Object instance, then each tree edge. */
        while (node != 0U) {
            if (node >= n || depth == MODEL_INSTANCE_CAPACITY) return 0;
            node = parents[node];
            ++depth;
        }
        off = le32(roots+4U*i);
        entry = model_entry_index(flow, off);
        if (entry == flow->count || flow->entries[entry].offset != off ||
            flow->entries[entry].instances > MODEL_INSTANCE_CAPACITY-depth ||
            !model_command(r, start, size, off, textures, &cmd, NULL, NULL) ||
            cmd.point_count == 0U || cmd.point_first >= MODEL_MORPH_CAPACITY ||
            cmd.point_count > MODEL_MORPH_CAPACITY-cmd.point_first ||
            flow->entries[entry].morph_count > cmd.point_count) return 0;
        for (j = cmd.point_first; j < cmd.point_first+cmd.point_count; ++j) {
            if (is_marked(occupied, j)) return 0;
            set_bit(occupied, j);
        }
    }
    return 1;
}

/* Revisit each descriptor instead of retaining 85 root tables or
   allocating a model-sized buffer. The first pass established the
   complete descriptor/payload/tail boundary. */
static int model_payloads(PigReader *r, const DmsD1PigMetadata *m,
    unsigned long descriptors, unsigned long payload, unsigned long tail,
    const unsigned char required[85])
{
    unsigned char b[52], textures, parents[10];
    unsigned int i, n;
    unsigned long desc, size;
    ModelFlow *flow;
    int ok = 1;
    if (!m->models) return payload == tail && seek_to(r, tail);
    flow = (ModelFlow *)malloc(sizeof(*flow));
    if (!flow) return 0;
    for (i = 0U; i < m->models; ++i) {
        desc = descriptors + 734UL*i;
        if (!seek_to(r, desc) || !take(r, b, sizeof(b)) ||
            !seek_to(r, desc+730UL) || !take(r, &textures, 1U)) {
            ok = 0;
            break;
        }
        n = m->model_submodels[i];
        size = le32(b+4U);
        if (le32(b) != n || textures > MODEL_TEXTURE_CAPACITY ||
            size > tail-payload ||
            !model_stream(r, payload, size, b+12U, n, textures, flow) ||
            !model_definitions(r, payload, size, textures, flow) ||
            (required[i] && (!seek_to(r, desc+452UL) ||
                !take(r, parents, sizeof(parents)) ||
                !model_morph(r, payload, size, b+12U, parents, n, textures, flow)))) {
            ok = 0;
            break;
        }
        payload += size;
    }
    free(flow);
    return ok && payload == tail && seek_to(r, tail);
}

/* The DOS chooser compares depth with k*scale*radius in signed
   32-bit arithmetic. Scale <= 50, k starts at one for every draw.
   Store the largest safe stage (capped at 84), not the radius.
   The unsigned raw decode also maps negative radii to limit zero.
   A terminal descriptor never evaluates this operand. */
static unsigned char lod_stage_limit(unsigned long radius)
{
    unsigned long limit = radius ? (0x7fffffffUL / 50UL) / radius : 84UL;
    return (unsigned char)(limit > 84UL ? 84UL : limit);
}

/* Every declared model can be the start. A nonzero stored link is
   target ID + 1. An N-node terminating chain has at most N-1 edges;
   exceeding this bound proves a cycle without a visited allocation.
   Do not impose forward ID order or decreasing texture/radius values. */
static int model_lod(unsigned int count, const unsigned char links[85],
    const unsigned char limits[85], const unsigned char textures[85],
    unsigned char override_modes[85])
{
    unsigned int i, j, stage, link;
    for (i = 0U; i < count; ++i) {
        /* The override caller fills only the starting texture count
           in ten slots; a part draw bypasses LOD. A whole draw may
           consume any later descriptor's count from that same list. */
        override_modes[i] = textures[i] <= 10U ?
            DMS_D1_OVERRIDE_PARTS | DMS_D1_OVERRIDE_WHOLE : 0U;
        j = i;
        for (stage = 1U; links[j]; ++stage) {
            link = links[j];
            if (link > count || stage >= count || stage > limits[j])
                return 0;
            j = link - 1U;
            if (textures[j] > textures[i])
                override_modes[i] &= DMS_D1_OVERRIDE_PARTS;
        }
    }
    return 1;
}

/* DOS fixdiv uses signed IDIV with a 16-bit left shift; bound its
   quotient using unsigned magnitudes without a 64-bit integer type.
   Here the denominator must be strictly positive. */
static int smart_division(unsigned long raw, unsigned long denominator)
{
    unsigned long magnitude, whole;
    int negative = raw >= 0x80000000UL;
    if (!denominator || denominator >= 0x80000000UL) return 0;
    magnitude = negative ? 0xffffffffUL - raw + 1UL : raw;
    whole = magnitude / denominator;
    return whole < 32768UL || (negative && whole == 32768UL &&
        magnitude % denominator <= (denominator - 1UL) / 65536UL);
}

/* tail starts at row offset 22. Store consumer-specific predicates,
   not every weapon row. A fresh child has no inherited parent speed. */
static void weapon_row(DmsD1SmartChildRow *s, unsigned long *ratio,
    const unsigned char b[22], const unsigned char tail[93],
    const unsigned char sound_slots[SOUND_SET_BYTES], int smart_physics)
{
    unsigned long mass = le32(tail + 63U), drag = le32(tail + 67U);
    unsigned long thrust = le32(tail + 71U), speed, size;
    unsigned int i, sound = le16(b + 5U);
    s->render = b[0]; s->model = b[1]; s->flash = b[4]; s->wall = b[10];
    memcpy(s->bitmap, tail + 9U, 2U);
    memcpy(s->picture, tail + 91U, 2U);
    memcpy(s->life, tail + 83U, 4U);
    s->sound_ok = sound >= 32768U || (sound < 250U && is_marked(sound_slots, sound));
    size = le32(tail + 15U);
    s->flash_size_ok = size && size < 0x80000000UL;
    size = le32(tail + 11U);
    s->shape_ok = s->render == 255U || ((s->render == 1U || s->render == 3U) &&
        size && size < 0x80000000UL);
    *ratio = le32(tail + 75U);
    /* Conservative nonnegative dissipative drag, ordinary boolean
       persistence, positive mass with a representable reciprocal.
       The latter is needed if a subsequent force consumer is reached. */
    if (!smart_physics || b[3] > 1U || mass < 3UL || mass >= 0x80000000UL || drag > 65536UL) return;
    for (i = 0U; i < 5U; ++i) {
        speed = le32(tail + 43U + 4U*i);
        if (speed >= 0x80000000UL) continue;
        if (thrust && !smart_division(thrust, speed / 4UL / 2UL)) continue;
        s->physics_ok |= (unsigned char)(1U << i);
    }
}

static void weapon_model_shape(DmsD1SmartChildRow *row, unsigned long ratio,
    unsigned int model, unsigned long radius)
{
    if (row->render == 2U && row->model == model)
        row->shape_ok = radius && radius <= 0x7fffffffUL/2UL &&
            smart_division(radius, ratio) && radius > (ratio - 1UL)/65536UL;
}

static int read_metadata(PigReader *r, DmsD1PigMetadata *m, DmsD1ExplosionMetadata *e,
    DmsD1ExplosionBitmapMetadata *v, DmsD1ContainedMetadata *c,
    DmsD1PowerupBitmapMetadata *p, unsigned char powerup_pages[CLIP_SET_BYTES],
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death,
    DmsD1SmartChildMetadata *smart, DmsD1ExplosionForceMetadata *force, DmsD1PlayerWeaponMetadata *equipment, DmsD1ProjectileMetadata *projectiles, DmsD1WallMetadata *walls, DmsD1ActorMetadata *actors,
    DmsD1FviMetadata *fvi, unsigned char *morph_sound_ok, unsigned int *effect_bitmap_max, unsigned char texture_bitmaps[BITMAP_SET_BYTES])
{
    unsigned int n, i, gun_starts[85];
    unsigned char b[22], indices[600], required[85], parents[10];
    unsigned char pointers[OBJECT_SET_BYTES], model_tail[8];
    unsigned char sound_slots[SOUND_SET_BYTES];
    unsigned char lod_links[85], lod_limits[85], lod_textures[85];
    unsigned char robot_models[30], smart_tail[93];
    unsigned long smart_ratio[2], projectile_ratio[30];
    EffectRange range;
    unsigned long payload = 0UL, size, robot_start, joint_end, descriptors, tail;
    memset(required, 0, sizeof(required));
    memset(gun_starts, 0, sizeof(gun_starts));
    memset(pointers, 0, sizeof(pointers));
    if (!effect_resources(r, m, effect_bitmap_max, texture_bitmaps, &range, (e || smart || projectiles || actors) ? sound_slots : NULL, expiry, death, walls, morph_sound_ok) ||
        !count(r, 30U, &m->robots)) return 0;
    /* Read the joint table first so each robot can contribute its model
       requirement without retaining full lists or rereading records. */
    robot_start = r->pos;
    if (!skip(r, 30UL * 486UL) || !count(r, 600U, &n) ||
        !joints(r, indices)) return 0;
    joint_end = r->pos;
    if (!seek_to(r, robot_start)) return 0;
    /* For undeclared robots read only the two fields that a scheduled
       explosion can address. Do not validate dormant metadata here. */
    for (i = 0U; i < 30U; ++i) {
        if (i < m->robots) {
            if (!robot(r, &m->boss_flags[i], &m->robot_joint_min[i],
                indices, required, gun_starts, e, v, c, robot_models, i, sound_slots, actors, fvi)) return 0;
        } else if (e) {
            if (c) {
                if (!take(r, b, 4U) || !skip(r, 112UL)) return 0;
                size = le32(b);
                robot_models[i] = size < 85UL ? (unsigned char)size : 255U;
            } else if (!skip(r, 116UL)) return 0;
            if (!take(r, b, 4U) || !skip(r, 366UL))
                return 0;
            robot_explosion(e, v, i, b, sound_slots);
        } else if (!skip(r, 486UL)) return 0;
    }
    if (!seek_to(r, joint_end) || !count(r, 30U, &m->weapons)) return 0;
    for (i = 0U; i < 30U; ++i) {
        unsigned int hit, j;
        if (!take(r, b, 22U)) return 0;
        hit = b[7];
        if (i < m->weapons) {
            m->weapon_inner_model[i] = b[2];
            m->homing[i] = b[19] != 0U;
            m->weapon_vclip[i] = b[15];
        }
        if (equipment || ((projectiles || fvi) && i < m->weapons) || (smart && (i == 19U || i == 29U))) {
            if (!take(r, smart_tail, sizeof(smart_tail))) return 0;
            if (fvi && i < m->weapons) {
                fvi->weapon_thrust_nonzero[i] = le32(smart_tail+71U) != 0UL;
                memcpy(fvi->weapon_speed[i],smart_tail+43U,20U);
            }
            if (equipment) {
                DmsD1PlayerWeaponRow *w = &equipment->row[i];
                w->count = b[13]; w->ammo = b[14];
                memcpy(w->energy, smart_tail + 1U, 4U);
                memcpy(w->wait, smart_tail + 5U, 4U);
            }
            if (smart && (i == 19U || i == 29U)) {
                unsigned int slot = i == 19U ? 0U : 1U;
                weapon_row(&smart->row[slot], &smart_ratio[slot], b, smart_tail, sound_slots, 1);
            }
            if (projectiles && i < m->weapons)
                weapon_row(&projectiles->row[i], &projectile_ratio[i], b, smart_tail, sound_slots, 0);
            if (force) {
                memcpy(force->strength[i], smart_tail + 23U, 20U);
                memcpy(force->radius[i], smart_tail + 87U, 4U);
            }
            if (death) {
                for (j = 0U; j < 5U; ++j) {
                    size = le32(smart_tail + 23U + 4U*j);
                    if (size && size < 0x80000000UL)
                        death->positive_strength[i] |= (unsigned char)(1U << j);
                }
                if (le32(smart_tail + 87U))
                    death->impact[i] = hit < 70U ? (unsigned char)(hit + 1U) :
                        (hit >= 128U ? 71U : 255U);
            }
        } else if (death || force) {
            /* Read the five strength words and the radius of every
               physical row, not only the declared weapon types. */
            if (!skip(r, 23UL) || !take(r, b, 20U)) return 0;
            if (force) memcpy(force->strength[i], b, 20U);
            for (j = 0U; death && j < 5U; ++j) {
                size = le32(b + 4U*j);
                if (size && size < 0x80000000UL)
                    death->positive_strength[i] |= (unsigned char)(1U << j);
            }
            if (!skip(r, 44UL) || !take(r, b, 4U) || !skip(r, 2UL)) return 0;
            if (force) memcpy(force->radius[i], b, 4U);
            if (death && le32(b))
                death->impact[i] = hit < 70U ? (unsigned char)(hit + 1U) :
                    (hit >= 128U ? 71U : 255U);
        } else if (!skip(r, 115UL - 22UL)) return 0;
    }
    if (!count(r, 29U, &m->powerups)) return 0;
    if (c || p || actors) {
        for (i = 0U; i < 29U; ++i) {
            if (!take(r, b, 8U) || !skip(r, 8UL)) return 0;
            size = le32(b);
            if (actors) {
                unsigned long sound = le32(b + 4U);
                actors->pickup_sound_ok[i] = sound >= 0x80000000UL ||
                    (sound < 250UL && is_marked(sound_slots, (unsigned int)sound));
            }
            if (c) c->powerup_vclip[i] = size < 70UL ? (unsigned char)size : 255U;
            /* The level paging loop visits declared slots only and
               skips every negative signed selector, not just -1. */
            if (p && i < m->powerups && size < 0x80000000UL) {
                if (size >= 70UL) p->declared_pages_ok = 0U;
                else set_bit(powerup_pages, (unsigned int)size);
            }
        }
    } else if (!skip(r, 29UL * 16UL)) return 0;
    if (!count(r, 85U, &m->models)) return 0;
    for (i = m->models; i < 85U; ++i)
        if (required[i] != 0U) return 0;
    descriptors = r->pos;
    for (i = 0U; i < m->models; ++i) {
        /* Packed polymodel: parents 452..461, radius 726..729,
           textures 730..732, simpler-model link 733. */
        if (!take(r, b, 8U) || !skip(r, 444UL) ||
            !take(r, parents, 10U) || !skip(r, 264UL) ||
            !take(r, model_tail, sizeof(model_tail)) ||
            !model_texture_slots(pointers, model_tail[4], le16(model_tail + 5U)))
            return 0;
        if (smart || projectiles) {
            unsigned int j;
            if (smart) for (j = 0U; j < 2U; ++j)
                weapon_model_shape(&smart->row[j], smart_ratio[j], i, le32(model_tail));
            if (projectiles) for (j = 0U; j < m->weapons; ++j)
                weapon_model_shape(&projectiles->row[j], projectile_ratio[j], i, le32(model_tail));
        }
        lod_links[i] = model_tail[7];
        lod_limits[i] = lod_links[i] ? lod_stage_limit(le32(model_tail)) : 0U;
        lod_textures[i] = model_tail[4];
        if (le32(b) < 1UL || le32(b) > 10UL || le32(b) < required[i]) return 0;
        if (!gun_parents(parents, (unsigned int)le32(b), gun_starts[i])) return 0;
        m->model_submodels[i] = (unsigned char)le32(b);
        size = le32(b + 4U);
        if (size == 0UL || size > r->limit - payload) return 0;
        payload += size;
    }
    if (!model_lod(m->models, lod_links, lod_limits, lod_textures,
        m->model_override_modes)) return 0;
    /* Remaining fixed tables and bitmap translation in this DOS ABI. */
    if (r->limit - r->pos < PIG_FIXED_TAIL ||
        payload != r->limit - r->pos - PIG_FIXED_TAIL) return 0;
    tail = r->pos + payload;
    if (!model_payloads(r, m, descriptors, r->pos, tail, required)) return 0;
    /* The fixed tail has now been proved independently. Read the
       signed player_ship selector and restore the existing tail walk. */
    if (e) {
        if (!seek_to(r, tail + PIG_PLAYER_EXP_VCLIP) || !take(r, b, 4U) ||
            !seek_to(r, tail)) return 0;
        e->player_exp_vclip = explosion_clip(le32(b), 0x80000000UL);
    }
    if (c) {
        if (!seek_to(r, tail + PIG_ROBOT_RADIUS_ID) || !take(r, b, 1U) ||
            !seek_to(r, tail)) return 0;
        c->radius_model = b[0] < 30U ? robot_models[b[0]] : 255U;
    }
    return model_replacements(r, m) &&
        object_textures(r, pointers, &range, texture_bitmaps) &&
        texture_translation(r, texture_bitmaps, effect_bitmap_max) && r->pos == r->limit;
}

/* A row ends only at an E0 token, not an E0 run operand. Count
   pixels without materializing them, never read a second row. */
static int rle_row(const unsigned char *row, unsigned int n, unsigned int width)
{
    unsigned int i = 0U, pixels = 0U, token, count;
    while (i < n) {
        token = row[i++];
        if (token == 224U) return i == n && pixels == width;
        if (token < 224U) count = 1U;
        else {
            count = token - 224U;
            if (i == n) return 0;
            ++i; /* Value byte, including E0 and FF. */
        }
        if (count > width - pixels) return 0;
        pixels += count;
    }
    return 0;
}

/* The size word has already been read and bounded against the file.
   Check all row lengths before consuming any encoded row bytes. */
static int rle_rows(PigReader *r, unsigned long size,
    unsigned int width, unsigned int height)
{
    unsigned char lengths[255], row[255];
    unsigned int i, n;
    unsigned long remaining = size - 4UL;
    if ((unsigned long)height > remaining ||
        !take(r, lengths, height)) return 0;
    remaining -= height;
    for (i = 0U; i < height; ++i) {
        n = lengths[i];
        if (n == 0U || (unsigned long)n > remaining) return 0;
        remaining -= n;
    }
    if (remaining != 0UL) return 0;
    for (i = 0U; i < height; ++i) {
        n = lengths[i];
        if (!take(r, row, n) || !rle_row(row, n, width)) return 0;
    }
    return 1;
}

/* Read bounded blocks of headers; seek to each RLE block and validate
   its encoded rows, then restore the header position once per block.
   Do not expand pixels or require unrelated shapes to be 64x64. */
static int bitmap_headers(PigReader *r, unsigned long bitmaps, unsigned long sounds,
    const unsigned char textures[BITMAP_SET_BYTES],
    unsigned char *positive, unsigned char *square)
{
    unsigned char headers[17U * 16U], raw[4];
    const unsigned char *h;
    unsigned int i, j, n, width, height;
    unsigned long payload, available, end, offset, size;
    payload = r->pos + bitmaps * 17UL + sounds * 20UL;
    available = r->limit - payload;
    for (i = 0U; i < bitmaps; i += n) {
        n = (unsigned int)(bitmaps - i);
        if (n > 16U) n = 16U;
        if (!take(r, headers, 17U*n)) return 0;
        end = r->pos;
        for (j = 0U; j < n; ++j) {
            h = headers + 17U*j;
            width = (unsigned int)h[9] + ((h[8] & 128U) ? 256U : 0U);
            height = h[10];
            if (positive && width && height) set_bit(positive, i+j+1U);
            if (square && width == 64U && height == 64U) set_bit(square, i+j+1U);
            if (is_marked(textures, i+j+1U) && (width != 64U || height != 64U))
                return 0;
            offset = le32(h + 13U);
            if (offset > available) return 0;
            if (h[11] & 8U) {
                if (available - offset < 4UL ||
                    !seek_to(r, payload + offset) || !take(r, raw, sizeof(raw)))
                    return 0;
                size = le32(raw);
                if (size < 4UL || size > available - offset ||
                    !rle_rows(r, size, width, height)) return 0;
            } else if ((unsigned long)width * height > available - offset)
                return 0;
        }
        if (r->pos != end && !seek_to(r, end)) return 0;
    }
    return 1;
}

static unsigned char weapon_pages(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, DmsD1SmartChildRow *row,
    unsigned int weapon, unsigned int count, const unsigned char page[BITMAP_SET_BYTES],
    const unsigned char blob[BITMAP_SET_BYTES])
{
    unsigned int picture = le16(row->picture), bitmap = le16(row->bitmap);
    unsigned int frame = m->weapon_vclip[weapon];
    int picture_ok = picture <= count && is_marked(page, picture);
    int ok = picture_ok;
    if (row->flash < 128U && (row->flash >= 70U || !v->vclip_pages_ok[row->flash])) ok = 0;
    if (row->wall < 128U && (row->wall >= 70U || !v->vclip_pages_ok[row->wall])) ok = 0;
    if (row->render == 1U) {
        if (bitmap > count || !is_marked(page, bitmap)) ok = 0;
        if (bitmap > count || !is_marked(blob, bitmap)) row->shape_ok = 0U;
    } else if (row->render == 2U) {
        if (row->model >= m->models) ok = 0;
    } else if (row->render == 3U && frame < 128U &&
        (frame >= 70U || !v->vclip_pages_ok[frame])) ok = 0;
    row->paging_ok = weapon >= m->weapons || ok;
    return (unsigned char)picture_ok;
}

/* Only one translation hop; bitmap zero is resident and never translated.
   The directory and payload checks have already proved every registered
   bitmap's raw/RLE span and row grammar. Keep shape requirements local
   to each clip consumer, not the global wall/model texture set. */
static int explosion_bitmap_summary(PigReader *r, const DmsD1PigMetadata *m,
    DmsD1ExplosionBitmapMetadata *v, DmsD1PowerupBitmapMetadata *p,
    DmsD1SmartChildMetadata *smart, DmsD1ProjectileMetadata *projectiles, const unsigned char powerup_pages[CLIP_SET_BYTES], unsigned long directory, unsigned int count,
    const unsigned char positive[BITMAP_SET_BYTES],
    const unsigned char square[BITMAP_SET_BYTES], DmsD1ActorMetadata *actors)
{
    unsigned char page[BITMAP_SET_BYTES], blob[BITMAP_SET_BYTES], rod[BITMAP_SET_BYTES], b[120];
    unsigned int i, j, id, target, clip;
    memset(page, 0, sizeof(page));
    memset(blob, 0, sizeof(blob));
    memset(rod, 0, sizeof(rod));
    set_bit(page, 0U); set_bit(blob, 0U); set_bit(rod, 0U);
    if (directory < PIG_BITMAP_XLAT_BYTES ||
        !seek_to(r, directory - PIG_BITMAP_XLAT_BYTES)) return 0;
    for (i = 0U; i < BITMAP_SLOTS; i += 60U) {
        if (!take(r, b, sizeof(b))) return 0;
        for (j = 0U; j < 60U; ++j) {
            id = i + j;
            if (id == 0U || id > count) continue;
            target = le16(b + 2U*j);
            if (target > count) continue;
            set_bit(page, id);
            if (is_marked(positive, id) && is_marked(positive, target)) set_bit(blob, id);
            if (is_marked(square, id) && is_marked(square, target)) set_bit(rod, id);
        }
    }
    if (!seek_to(r, PIG_VCLIP_START)) return 0;
    for (clip = 0U; clip < 70U; ++clip) {
        const unsigned char *draw;
        if (!take(r, b, 82U)) return 0;
        draw = (le32(b + 12U) & 1UL) ? rod : blob;
        /* Signed -1 count makes paging loop empty; no draw is defined. */
        v->vclip_pages_ok[clip] = 1U;
        v->vclip_draw_ok[clip] = m->vclip_frames[clip] != 0U;
        if (p) p->vclip_blob_ok[clip] = m->vclip_frames[clip] != 0U;
        if (actors) actors->vclip_rod_ok[clip] = m->vclip_frames[clip] != 0U;
        for (j = 0U; j < m->vclip_frames[clip]; ++j) {
            id = le16(b + 18U + 2U*j);
            if (id > count || !is_marked(page, id)) v->vclip_pages_ok[clip] = 0U;
            if (id > count || !is_marked(draw, id)) v->vclip_draw_ok[clip] = 0U;
            if (p && (id > count || !is_marked(blob, id))) p->vclip_blob_ok[clip] = 0U;
            if (actors && (id > count || !is_marked(rod, id))) actors->vclip_rod_ok[clip] = 0U;
        }
        if (p && is_marked(powerup_pages, clip) && !v->vclip_pages_ok[clip])
            p->declared_pages_ok = 0U;
    }
    if (smart) for (i = 0U; i < 2U; ++i)
        weapon_pages(m, v, &smart->row[i], i ? 29U : 19U, count, page, blob);
    if (projectiles) for (i = 0U; i < m->weapons; ++i)
        projectiles->picture_ok[i] = weapon_pages(m, v, &projectiles->row[i],
            i, count, page, blob);
    return 1;
}

/* Header cursor is now at the first sound record. The DOS loader sums
   all declared signed sound lengths before adding 16. */
static int sound_headers(PigReader *r, unsigned long sounds)
{
    unsigned char b[20];
    unsigned long i, available, length, offset, total = 0UL;
    if (sounds == 0UL) return 1;
    available = r->limit - r->pos - sounds * 20UL;
    for (i = 0UL; i < sounds; ++i) {
        if (!take(r, b, sizeof(b))) return 0;
        length = le32(b + 8U);
        offset = le32(b + 16U);
        /* Explicit signed-32-bit allocation bound, even on LP64 hosts.
           The file-size bound also excludes negative signed offsets. */
        if (offset > available || length > available - offset ||
            length > 0x7fffffefUL - total) return 0;
        total += length;
    }
    return 1;
}

static int metadata_extended(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmap_info,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death,
    DmsD1SmartChildMetadata *smart, DmsD1ExplosionForceMetadata *force,
    DmsD1PlayerWeaponMetadata *equipment, DmsD1ProjectileMetadata *projectiles,
    DmsD1WallMetadata *walls, DmsD1ActorMetadata *actors, DmsD1FviMetadata *fvi,
    unsigned char *morph_sound_ok, DmsReadAccess *access)
{
    PigReader r;
    DmsD1PigMetadata m;
    DmsD1ExplosionMetadata e;
    DmsD1ExplosionBitmapMetadata v;
    DmsD1ContainedMetadata c;
    DmsD1PowerupBitmapMetadata p;
    DmsD1PowerupExpiryMetadata x;
    DmsD1LifeDeathMetadata y;
    DmsD1SmartChildMetadata z;
    DmsD1ExplosionForceMetadata f;
    DmsD1PlayerWeaponMetadata w;
    unsigned char powerup_pages[CLIP_SET_BYTES];
    unsigned char raw[8], textures[BITMAP_SET_BYTES];
    unsigned char positive[BITMAP_SET_BYTES], square[BITMAP_SET_BYTES];
    long length;
    unsigned long bitmaps, sounds, directory;
    unsigned int effect_bitmap_max = 0U;
    int ok = 0;
    if (explosion) memset(explosion, 0, sizeof(*explosion));
    if (bitmap_info) memset(bitmap_info, 0, sizeof(*bitmap_info));
    if (contained) memset(contained, 0, sizeof(*contained));
    if (powerups) memset(powerups, 0, sizeof(*powerups));
    if (expiry) memset(expiry, 0, sizeof(*expiry));
    if (death) memset(death, 0, sizeof(*death));
    if (smart) memset(smart, 0, sizeof(*smart));
    if (force) memset(force, 0, sizeof(*force));
    if (equipment) memset(equipment, 0, sizeof(*equipment));
    if (projectiles) memset(projectiles, 0, sizeof(*projectiles));
    if (walls) memset(walls, 0, sizeof(*walls));
    if (actors) memset(actors, 0, sizeof(*actors));
    if (fvi) memset(fvi, 0, sizeof(*fvi));
    if (morph_sound_ok) *morph_sound_ok = 0U;
    if (out == NULL) return 0;
    memset(out, 0, sizeof(*out));
    if (path == NULL || !*path) return 0;
    r.file = DMS_READ_OPEN(access, path);
    if (r.file == NULL) return 0;
    memset(&m, 0, sizeof(m));
    memset(&e, 0, sizeof(e));
    memset(&v, 0, sizeof(v));
    memset(&c, 0, sizeof(c));
    memset(&p, 0, sizeof(p));
    memset(&x, 0, sizeof(x));
    memset(&y, 0, sizeof(y));
    memset(&z, 0, sizeof(z));
    memset(&f, 0, sizeof(f));
    memset(&w, 0, sizeof(w));
    p.declared_pages_ok = 1U;
    memset(powerup_pages, 0, sizeof(powerup_pages));
    memset(positive, 0, sizeof(positive)); memset(square, 0, sizeof(square));
    set_bit(positive, 0U); set_bit(square, 0U);
    memset(textures, 0, sizeof(textures));
    if (fseek(r.file, 0L, SEEK_END) != 0 || (length = ftell(r.file)) < 12L ||
        (unsigned long)length > 0x7fffffffUL ||
        fseek(r.file, 0L, SEEK_SET) != 0 || fread(raw, 1U, 4U, r.file) != 4U) goto done;
    directory = r.limit = le32(raw);
    r.pos = 4UL;
    if (r.limit < 4UL || r.limit > (unsigned long)length - 8UL ||
        !read_metadata(&r, &m, (explosion || bitmap_info || contained) ? &e : NULL,
            (bitmap_info || smart || projectiles || actors) ? &v : NULL, contained ? &c : NULL, powerups ? &p : NULL,
            powerup_pages, expiry ? &x : NULL, death ? &y : NULL, smart ? &z : NULL, force ? &f : NULL, equipment ? &w : NULL, projectiles, walls, actors, fvi, morph_sound_ok, &effect_bitmap_max, textures)) goto done;
    /* The original CFILE size and raw position are signed 32-bit. */
    r.limit = (unsigned long)length;
    if (!take(&r, raw, sizeof(raw))) goto done;
    bitmaps = le32(raw);
    sounds = le32(raw + 4U);
    if (bitmaps >= 1800UL || sounds > 250UL || effect_bitmap_max > bitmaps ||
        bitmaps * 17UL + sounds * 20UL > r.limit - r.pos ||
        !bitmap_headers(&r, bitmaps, sounds, textures, (bitmap_info || powerups || smart || projectiles || actors) ? positive : NULL,
            (bitmap_info || powerups || smart || projectiles || actors) ? square : NULL) || !sound_headers(&r, sounds)) goto done;
    if ((bitmap_info || powerups || smart || projectiles || actors) && !explosion_bitmap_summary(&r, &m, &v,
        powerups ? &p : NULL, smart ? &z : NULL, projectiles, powerup_pages, directory,
        (unsigned int)bitmaps, positive, square, actors)) goto done;
    ok = 1;
done:
    if (DMS_READ_CLOSE(access, r.file) != 0) ok = 0;
    if (ok) {
        *out = m;
        if (explosion) *explosion = e;
        if (bitmap_info) *bitmap_info = v;
        if (contained) *contained = c;
        if (powerups) *powerups = p;
        if (expiry) *expiry = x;
        if (death) *death = y;
        if (smart) *smart = z;
        if (force) *force = f;
        if (equipment) *equipment = w;
    } else {
        if (projectiles) memset(projectiles, 0, sizeof(*projectiles));
        if (walls) memset(walls, 0, sizeof(*walls));
        if (actors) memset(actors, 0, sizeof(*actors));
        if (fvi) memset(fvi, 0, sizeof(*fvi));
        if (morph_sound_ok) *morph_sound_ok = 0U;
    }
    return ok;
}

int dms_d1_pig_resource_set_access(const char *path, DmsD1ResourceSet *set, DmsReadAccess *access)
{
    int ok;
    if (!set) return 0;
    memset(set, 0, sizeof(*set));
    ok = metadata_extended(path, &set->basic, &set->explosion, &set->bitmaps,
        &set->contained, &set->powerups, &set->expiry, &set->death, &set->smart,
        &set->force, &set->equipment, &set->projectiles, &set->walls,
        &set->actors, &set->fvi, &set->morph_sound_ok, access);
    if (!ok) memset(set, 0, sizeof(*set));
    return ok;
}

int dms_d1_pig_resource_set(const char *path, DmsD1ResourceSet *set)
{
    return dms_d1_pig_resource_set_access(path, set, NULL);
}

int dms_d1_pig_snapshot_set(const char *path, DmsD1ResourceSet *set)
{
    int ok;
    if (!set) return 0;
    memset(set,0,sizeof(*set));
    ok = metadata_extended(path, &set->basic, &set->explosion, &set->bitmaps,
        &set->contained, &set->powerups, &set->expiry, &set->death, &set->smart,
        &set->force, NULL, NULL, NULL, NULL, &set->fvi, NULL, NULL);
    if (!ok) memset(set,0,sizeof(*set));
    return ok;
}

int dms_d1_pig_metadata_with_explosion_force(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmap_info,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death,
    DmsD1SmartChildMetadata *smart, DmsD1ExplosionForceMetadata *force)
{
    return metadata_extended(path, out, explosion, bitmap_info, contained,
        powerups, expiry, death, smart, force, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
}

int dms_d1_pig_metadata_with_player_weapons(const char *path,
    DmsD1PigMetadata *out, DmsD1PlayerWeaponMetadata *weapons)
{
    return metadata_extended(path, out, NULL, NULL, NULL, NULL,
        NULL, NULL, NULL, NULL, weapons, NULL, NULL, NULL, NULL, NULL, NULL);
}

int dms_d1_pig_metadata_with_projectiles(const char *path,
    DmsD1PigMetadata *out, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1LifeDeathMetadata *death, DmsD1PlayerWeaponMetadata *equipment,
    DmsD1ProjectileMetadata *projectiles)
{
    return metadata_extended(path, out, NULL, bitmaps, NULL, NULL,
        NULL, death, NULL, NULL, equipment, projectiles, NULL, NULL, NULL, NULL, NULL);
}

int dms_d1_pig_metadata_with_walls(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionBitmapMetadata *bitmaps, DmsD1WallMetadata *walls)
{
    return metadata_extended(path, out, NULL, bitmaps, NULL, NULL,
        NULL, NULL, NULL, NULL, NULL, NULL, walls, NULL, NULL, NULL, NULL);
}

int dms_d1_pig_metadata_with_actors(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionBitmapMetadata *bitmaps, DmsD1ContainedMetadata *contained,
    DmsD1PowerupBitmapMetadata *powerups, DmsD1LifeDeathMetadata *death,
    DmsD1ProjectileMetadata *projectiles, DmsD1ActorMetadata *actors)
{
    return metadata_extended(path, out, NULL, bitmaps, contained, powerups,
        NULL, death, NULL, NULL, NULL, projectiles, NULL, actors, NULL, NULL, NULL);
}

int dms_d1_pig_metadata_with_smart_children(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmap_info,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death,
    DmsD1SmartChildMetadata *smart)
{
    return dms_d1_pig_metadata_with_explosion_force(path, out, explosion, bitmap_info,
        contained, powerups, expiry, death, smart, NULL);
}

int dms_d1_pig_metadata_with_life_death(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmap_info,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death)
{
    return dms_d1_pig_metadata_with_smart_children(path, out, explosion, bitmap_info,
        contained, powerups, expiry, death, NULL);
}

int dms_d1_pig_metadata_with_powerup_expiry(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry)
{
    return dms_d1_pig_metadata_with_life_death(path, out, explosion, bitmaps,
        contained, powerups, expiry, NULL);
}

int dms_d1_pig_metadata_with_powerup_bitmaps(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmap_info,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups)
{
    return dms_d1_pig_metadata_with_powerup_expiry(path, out, explosion, bitmap_info,
        contained, powerups, NULL);
}

int dms_d1_pig_metadata_with_contained(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmap_info,
    DmsD1ContainedMetadata *contained)
{
    return dms_d1_pig_metadata_with_powerup_bitmaps(path, out, explosion, bitmap_info,
        contained, NULL);
}

int dms_d1_pig_metadata_with_explosion_bitmaps(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmap_info)
{
    return dms_d1_pig_metadata_with_contained(path, out, explosion, bitmap_info, NULL);
}

int dms_d1_pig_metadata_with_explosion(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion)
{
    return dms_d1_pig_metadata_with_explosion_bitmaps(path, out, explosion, NULL);
}

int dms_d1_pig_metadata(const char *path, DmsD1PigMetadata *out)
{
    return dms_d1_pig_metadata_with_explosion(path, out, NULL);
}
