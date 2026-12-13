#include "dms_d1_resources.h"

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static int clip(const DmsD1PigMetadata *m, unsigned long id)
{
    return id < 70UL && m->vclip_frames[id] > 0U;
}

int dms_d1_resource_object(const DmsD1PigMetadata *m, const unsigned char p[264])
{
    unsigned int type = p[4], id = p[5], control = p[10], render = p[12];
    unsigned long v;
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
        v = le32(p + 188U);
        if (v >= m->models) return 0;
        /* Normal AI animation compares joints against the saved model.
           Model equality is not required; other render/control states
           and the weapon-point consumer are separate checks. */
        if (type == 2U && control == 1U && render == 1U &&
            (id >= 30U || v >= 85UL ||
             m->model_submodels[v] < m->robot_joint_min[id])) return 0;
        v = le32(p + 256U);
        if (v != 0xffffffffUL && v >= m->textures) return 0;
    }
    /* Fireballs use object.id; hostage/powerup rendering uses the union.
       Weapon vclips use Weapon_info, not the saved vclip union. */
    if (render == 2U) {
        if (!clip(m, id)) return 0;
        /* FIREBALL.C only draws for signed lifeleft > 0. */
        v = le32(p + 90U);
        if (v > 0UL && v < 0x80000000UL && !m->vclip_positive_play[id]) return 0;
    }
    if (render == 7U) {
        /* VCLIP.C resolves the clip through the already bounded weapon ID.
           Positive play_time is required for wrapping and division. */
        v = m->weapon_vclip[id];
        if (!clip(m, v) || !m->vclip_positive_play[v]) return 0;
    }
    /* POWERUP.C reads vclip_num through the control dispatcher, even
       if rendering is disabled. Hostages also use CT_POWERUP. */
    if (control == 13U) {
        v = le32(p + 188U);
        /* A negative remaining time must advance toward zero. The
           resource duration is a signed 16.16 increment. */
        if (!clip(m, v) || !m->vclip_positive_time[v]) return 0;
        /* GAME.C clamps ordinary gameplay FrameTime to F1_0/5.
           Reject a possible signed 32-bit underflow in the first
           POWERUP.C subtraction, without performing that subtraction. */
        v = le32(p + 192U);
        if (v >= 0x80000000UL && v < 0x80000000UL + 65536UL/5UL) return 0;
    }
    if (render == 4U || render == 5U) {
        v = le32(p + 188U);
        if (!clip(m, v) || p[196] >= m->vclip_frames[v]) return 0;
    }
    return 1;
}

int dms_d1_resource_wall(const DmsD1PigMetadata *m, const unsigned char p[24])
{
    unsigned int id = p[20];
    if (p[16] != 1U && p[16] != 2U) return 1;
    return id < 30U && m->wall_frames[id] > 0U;
}
