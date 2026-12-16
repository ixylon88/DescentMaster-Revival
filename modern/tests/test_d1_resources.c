#include "../core/dms_d1_resources.h"
#include <stdio.h>
#include <string.h>

static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}
static void put32(unsigned char *p, unsigned long v)
{
    unsigned int i;
    for (i = 0U; i < 4U; ++i) p[i] = (unsigned char)(v >> (8U*i));
}

static void weapon_inner_models(void)
{
    DmsD1PigMetadata m;
    unsigned char o[264];
    memset(&m, 0, sizeof(m)); memset(o, 0, sizeof(o));
    m.weapons = 2U; m.models = 3U; m.textures = 584U; m.robots = 2U;
    m.model_submodels[0] = 4U; m.model_submodels[1] = 2U;
    m.model_submodels[2] = 1U;
    m.model_override_modes[0] = DMS_D1_OVERRIDE_PARTS | DMS_D1_OVERRIDE_WHOLE;
    o[4] = 5U; o[5] = 1U; o[12] = 1U;
    put32(o + 256U, 0xffffffffUL);
    m.weapon_inner_model[1] = 1U;
    check(dms_d1_resource_object(&m,o), "inner whole draw with independent normal list");
    put32(o + 252U, 3UL);
    check(dms_d1_resource_object(&m,o), "part mask fits both models");
    put32(o + 252U, 4UL);
    check(!dms_d1_resource_object(&m,o), "part fits outer but not inner");
    m.weapon_inner_model[1] = 0U;
    check(dms_d1_resource_object(&m,o), "model zero is a valid inner reference");
    m.weapon_inner_model[1] = 2U;
    put32(o + 252U, 1UL);
    check(dms_d1_resource_object(&m,o), "last declared inner ID and first root");
    put32(o + 252U, 2UL);
    check(!dms_d1_resource_object(&m,o), "inner exclusive part-mask limit");
    m.weapon_inner_model[1] = 3U;
    put32(o + 252U, 0UL);
    check(!dms_d1_resource_object(&m,o), "one past declared inner model");
    m.weapon_inner_model[1] = 127U;
    check(!dms_d1_resource_object(&m,o), "maximum positive signed byte invalid");
    m.models = 100U; m.weapon_inner_model[1] = 85U;
    check(!dms_d1_resource_object(&m,o), "physical inner model bound");
    m.models = 3U;
    m.weapon_inner_model[1] = 255U;
    put32(o + 252U, 15UL);
    check(dms_d1_resource_object(&m,o), "minus one skips inner draw");
    m.weapon_inner_model[1] = 254U;
    check(dms_d1_resource_object(&m,o), "minus two also skips inner draw");
    m.weapon_inner_model[1] = 128U;
    check(dms_d1_resource_object(&m,o), "signed byte minimum skips inner draw");
    m.weapon_inner_model[1] = 127U;
    put32(o + 256U, 0UL);
    check(dms_d1_resource_object(&m,o), "active override skips invalid inner");
    put32(o + 252U, 0UL);
    check(dms_d1_resource_object(&m,o), "whole override skips invalid inner");
    put32(o + 256U, 0xffffffffUL);
    o[12] = 0U;
    check(dms_d1_resource_object(&m,o), "inactive polygon render skips inner");
    o[12] = 1U; o[4] = 2U; o[10] = 9U;
    check(dms_d1_resource_object(&m,o), "weapon control alone does not draw inner");
    o[4] = 255U;
    check(dms_d1_resource_object(&m,o), "unused slot skips inner");
    o[4] = 5U; o[10] = 0U; o[5] = 2U;
    check(!dms_d1_resource_object(&m,o), "weapon ID bounded before inner lookup");
    o[5] = 1U; m.weapon_inner_model[1] = 1U;
    m.model_submodels[1] = 0U;
    check(!dms_d1_resource_object(&m,o), "inner requires a declared root");
    m.model_submodels[1] = 11U;
    check(!dms_d1_resource_object(&m,o), "inner physical root capacity");
    m.model_submodels[1] = 2U;
    put32(o + 252U, 0x80000000UL);
    check(!dms_d1_resource_object(&m,o), "high bit still rejected on outer mask");
}

static void explosion_models(void)
{
    DmsD1PigMetadata m;
    unsigned char o[264];
    memset(&m, 0, sizeof(m)); memset(o, 0, sizeof(o));
    m.models = 4U; m.textures = 1U; m.weapons = 1U;
    m.model_submodels[0] = 4U; m.model_submodels[1] = 2U;
    m.model_submodels[2] = 1U; m.model_submodels[3] = 3U;
    m.model_override_modes[0] = m.model_override_modes[2] =
        DMS_D1_OVERRIDE_PARTS | DMS_D1_OVERRIDE_WHOLE;
    m.model_override_modes[1] = DMS_D1_OVERRIDE_PARTS;
    m.model_override_modes[3] = 0U;
    m.model_dying[0] = 2U; m.model_dead[0] = 3U; m.model_dead[1] = 3U;
    o[4] = 4U; o[12] = 1U;
    put32(o + 256U, 0xffffffffUL);
    put32(o + 252U, 8UL);
    check(dms_d1_resource_explosion_target(&m,o,1,0), "dying model resets mask before dead");
    check(!dms_d1_resource_explosion_target(&m,o,0,1), "direct dead preserves old mask");
    check(!dms_d1_resource_explosion_target(&m,o,1,1), "both possible stages tested");
    check(dms_d1_resource_explosion_target(&m,o,0,0), "no scheduled stage");
    m.model_dying[0] = 3U;
    check(!dms_d1_resource_explosion_target(&m,o,1,0), "single-root dying preserves old mask");
    put32(o + 252U, 1UL);
    check(dms_d1_resource_explosion_target(&m,o,1,0), "single-root dying fits exactly");
    m.model_dying[0] = 2U;
    put32(o + 252U, 0UL); put32(o + 256U, 0UL);
    check(dms_d1_resource_explosion_target(&m,o,1,0), "whole to partial skips LOD");
    m.model_dead[0] = 2U;
    check(!dms_d1_resource_explosion_target(&m,o,0,1), "direct whole draws LOD");
    m.model_dead[1] = 4U;
    check(!dms_d1_resource_explosion_target(&m,o,1,0), "post-dying target override too large");
    m.model_dead[1] = 0U;
    check(dms_d1_resource_explosion_target(&m,o,1,0), "absent dead replacement");
    m.model_dying[0] = 4U;
    check(!dms_d1_resource_explosion_target(&m,o,1,0), "debris and parent partial override");
    m.model_dying[0] = 0U; m.model_dead[0] = 0U;
    check(dms_d1_resource_explosion_target(&m,o,1,1), "absent dying and dead use current model");
    m.model_dying[0] = 1U; m.model_dead[0] = 1U;
    check(dms_d1_resource_explosion_target(&m,o,1,1), "zero target is a real self-link");
    m.model_dying[0] = 86U;
    check(!dms_d1_resource_explosion_target(&m,o,1,0), "invalid encoded target rejected");
    check(dms_d1_resource_explosion_target(&m,o,0,1), "inactive dying link ignored");
    o[13] = 2U;
    check(dms_d1_resource_explosion_target(&m,o,1,0), "already removed target out of scope");
    o[13] = 0U; o[12] = 2U;
    check(dms_d1_resource_explosion_target(&m,o,1,0), "nonpolygon target out of draw scope");
    o[12] = 1U; o[4] = 255U;
    check(dms_d1_resource_explosion_target(&m,o,1,0), "unused target out of draw scope");
    o[4] = 5U; m.weapon_inner_model[0] = 2U;
    m.model_dying[0] = 2U; m.model_dead[0] = 3U;
    put32(o + 256U, 0xffffffffUL);
    check(dms_d1_resource_explosion_target(&m,o,1,0), "inner draw shares reset mask");
}

static void explosion_union(void)
{
    DmsD1PigMetadata m;
    unsigned char o[264];
    memset(&m, 0, sizeof(m)); memset(o, 0, sizeof(o));
    m.models = 2U; m.vclip_frames[0] = 5U; m.vclip_frames[69] = 2U;
    m.vclip_frames[65] = 3U; m.vclip_positive_time[65] = 1U;
    m.vclip_positive_time[0] = 1U;
    o[4] = 4U; o[12] = 0U;
    put32(o+188U, 85UL);
    check(!dms_d1_resource_explosion_target(&m,o,0,1), "nonpolygon physical source 85 rejected");
    check(!dms_d1_resource_explosion_target(&m,o,1,0), "spawn can reach deletion on nonpolygon");
    check(dms_d1_resource_explosion_target(&m,o,0,0), "inactive stages ignore stale union");
    put32(o+188U, 0xffffffffUL);
    check(!dms_d1_resource_explosion_target(&m,o,0,1), "negative source is not sentinel");
    o[13] = 2U;
    check(dms_d1_resource_explosion_target(&m,o,0,1), "flagged target outside scope");
    o[13] = 0U; o[4] = 255U;
    check(dms_d1_resource_explosion_target(&m,o,1,0), "unused target outside scope");
    o[4] = 4U;
    put32(o+188U, 84UL);
    check(dms_d1_resource_explosion_target(&m,o,1,1), "physical source 84 not declared is valid");
    m.model_dead[84] = 255U;
    check(dms_d1_resource_explosion_target(&m,o,1,1), "unconsumed new union word out of scope");
    o[12] = 4U;
    check(!dms_d1_resource_explosion_target(&m,o,0,1), "visible clip cannot consume unknown dead value");
    m.model_dead[84] = 70U;
    o[196] = 1U;
    check(dms_d1_resource_explosion_target(&m,o,0,1), "new sparse clip 69 frame valid");
    o[196] = 2U;
    check(!dms_d1_resource_explosion_target(&m,o,1,0), "new clip frame exclusive bound");
    m.model_dead[84] = 71U;
    o[196] = 0U;
    check(!dms_d1_resource_explosion_target(&m,o,1,0), "new clip 70 out of range");
    m.model_dead[84] = 2U;
    check(!dms_d1_resource_explosion_target(&m,o,0,1), "undefined clip slot");
    m.model_dead[84] = 1U;
    check(dms_d1_resource_explosion_target(&m,o,0,1), "zero replacement is clip zero");
    m.model_dead[84] = 0U;
    check(dms_d1_resource_explosion_target(&m,o,0,1), "absent link has no new clip consumer");
    o[12] = 0U; o[10] = 13U;
    m.model_dead[84] = 70U;
    check(!dms_d1_resource_explosion_target(&m,o,0,1), "hidden clip must advance");
    m.model_dead[84] = 66U;
    check(dms_d1_resource_explosion_target(&m,o,0,1), "hidden clip with positive duration");
    put32(o+192U, 0x80000000UL);
    check(!dms_d1_resource_explosion_target(&m,o,1,0), "hidden clip time bound reused");
    put32(o+192U, 0UL);
    o[12] = 5U; o[196] = 3U;
    check(!dms_d1_resource_explosion_target(&m,o,0,1), "visible and control require both checks");
    o[12] = 2U; o[10] = 0U;
    m.model_dead[84] = 255U;
    check(dms_d1_resource_explosion_target(&m,o,0,1), "fireball draws via object ID");
    o[12] = 7U;
    check(dms_d1_resource_explosion_target(&m,o,0,1), "weapon draw uses weapon definition");
    m.model_dying[1] = 255U; m.model_dead[1] = 1U;
    put32(o+188U, 1UL);
    check(dms_d1_resource_explosion_target(&m,o,1,0), "nonpolygon spawn bypasses dying");
}

static void explosion_spawn_indices(void)
{
    unsigned char o[264];
    unsigned int i;
    memset(o, 0, sizeof(o));
    o[4] = 4U;
    o[5] = 0U;
    check(dms_d1_resource_explosion_spawn_index(o, 1), "player id zero fits robot table");
    o[5] = 29U;
    check(dms_d1_resource_explosion_spawn_index(o, 1), "last physical robot slot");
    o[5] = 30U;
    check(!dms_d1_resource_explosion_spawn_index(o, 1), "one past physical robot table");
    check(dms_d1_resource_explosion_spawn_index(o, 0), "delete alone never reads robot sound");
    o[5] = 255U;
    check(!dms_d1_resource_explosion_spawn_index(o, 1), "unsigned high ID is not sentinel");
    o[4] = 255U;
    check(dms_d1_resource_explosion_spawn_index(o, 1), "unused target outside snapshot scope");
    o[4] = 2U; o[13] = 2U;
    check(dms_d1_resource_explosion_spawn_index(o, 1), "flagged target outside snapshot scope");
    o[13] = 0U;
    check(!dms_d1_resource_explosion_spawn_index(o, 1), "robot also needs physical bound");
    o[4] = 11U; o[12] = 1U;
    check(!dms_d1_resource_explosion_spawn_index(o, 1), "polygon clutter shares sound lookup");
    o[12] = 0U;
    check(!dms_d1_resource_explosion_spawn_index(o, 1), "hidden clutter shares sound lookup");
    o[4] = 9U; o[5] = 29U;
    check(dms_d1_resource_explosion_spawn_index(o, 128), "nonzero bitset flag activates check");
    o[5] = 30U;
    check(!dms_d1_resource_explosion_spawn_index(o, 128), "bitset flag rejects index 30");
    o[4] = 1U;
    for (i = 0U; i < 256U; ++i) {
        o[5] = (unsigned char)i;
        check(dms_d1_resource_explosion_spawn_index(o, 1) == (i < 30U),
            "all unsigned object IDs");
    }
}

static void explosion_spawn_payloads(void)
{
    DmsD1PigMetadata m;
    DmsD1ExplosionMetadata e;
    unsigned char o[264];
    memset(&m, 0, sizeof(m)); memset(&e, 0, sizeof(e));
    memset(o, 0, sizeof(o));
    m.vclip_frames[0] = 1U; m.vclip_frames[2] = 3U; m.vclip_frames[69] = 2U;
    put32(m.vclip_play_time[0], 0x7fffffffUL);
    put32(m.vclip_play_time[2], 0x3fffffffUL);
    put32(m.vclip_play_time[69], 1UL);
    e.robot_exp2_vclip[29] = 69U;
    e.player_exp_vclip = 0U;
    e.robot_exp2_sound_ok[29] = 1U;
    o[4] = 2U; o[5] = 29U;
    check(dms_d1_resource_explosion_spawn_sound(&e,o,1), "physical last robot sound");
    check(dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "robot uses secondary clip");
    o[4] = 4U;
    check(dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "player uses own single-frame clip");
    o[4] = 11U;
    check(dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "other target uses clip 2");
    put32(m.vclip_play_time[2], 0x40000000UL);
    check(!dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "initial fireball multiply overflow");
    put32(m.vclip_play_time[2], 0UL);
    check(dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "zero initial lifetime not drawn");
    put32(m.vclip_play_time[2], 0x80000000UL + 65536UL/5UL);
    check(dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "minimum safe initial subtraction");
    put32(m.vclip_play_time[2], 0x80000000UL + 65536UL/5UL - 1UL);
    check(!dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "initial subtraction underflows");
    put32(m.vclip_play_time[2], 1UL);
    e.robot_exp2_vclip[29] = 255U;
    check(dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "nonrobot ignores robot clip");
    o[4] = 2U;
    check(!dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "robot rejects invalid resolved clip");
    e.robot_exp2_vclip[29] = 68U;
    check(!dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "undefined selected physical clip");
    e.robot_exp2_vclip[29] = 69U;
    e.player_exp_vclip = 255U; o[4] = 4U;
    check(!dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "invalid ship clip");
    e.robot_exp2_sound_ok[29] = 0U;
    check(!dms_d1_resource_explosion_spawn_sound(&e,o,1), "player still consumes robot sound");
    check(dms_d1_resource_explosion_spawn_sound(&e,o,0) &&
          dms_d1_resource_explosion_spawn_vclip(&m,&e,o,0), "delete alone ignores both fields");
    o[13] = 2U;
    check(dms_d1_resource_explosion_spawn_sound(&e,o,1) &&
          dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "flagged target ignores both");
    o[13] = 0U; o[4] = 255U; o[5] = 255U;
    check(dms_d1_resource_explosion_spawn_sound(&e,o,1) &&
          dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "unused target ignores both");
    o[4] = 2U; o[5] = 30U;
    check(!dms_d1_resource_explosion_spawn_sound(&e,o,1) &&
          !dms_d1_resource_explosion_spawn_vclip(&m,&e,o,1), "bounded independent helper calls");
}

static void explosion_bitmap_consumers(void)
{
    DmsD1PigMetadata m;
    DmsD1ExplosionMetadata e;
    DmsD1ExplosionBitmapMetadata v;
    unsigned char o[264];
    memset(&m, 0, sizeof(m)); memset(&e, 0, sizeof(e));
    memset(&v, 0, sizeof(v)); memset(o, 0, sizeof(o));
    m.vclip_frames[2] = m.vclip_frames[69] = 1U;
    put32(m.vclip_play_time[2], 1UL);
    put32(m.vclip_play_time[69], 1UL);
    o[4] = 2U; o[5] = 29U; e.robot_exp2_vclip[29] = 69U;
    check(dms_d1_resource_secondary_preload(&e,&v,o), "negative robot selector skips direct preload");
    v.robot_exp2_pages[29] = 1U;
    check(!dms_d1_resource_secondary_preload(&e,&v,o), "nonnegative robot selector needs paging");
    o[13] = 2U;
    check(!dms_d1_resource_secondary_preload(&e,&v,o), "restore paging does not skip deletion-flagged robot");
    check(dms_d1_resource_explosion_spawn_bitmaps(&m,&e,&v,o,1), "deletion-flagged target not drawn by spawn");
    o[13] = 0U; v.vclip_pages_ok[69] = 1U;
    check(dms_d1_resource_secondary_preload(&e,&v,o), "page-safe not necessarily draw-safe");
    check(!dms_d1_resource_explosion_spawn_bitmaps(&m,&e,&v,o,1), "active secondary needs drawable frames");
    put32(m.vclip_play_time[69], 0UL);
    check(dms_d1_resource_explosion_spawn_bitmaps(&m,&e,&v,o,1), "zero lifetime skips secondary draw");
    o[4] = 4U; e.player_exp_vclip = 2U;
    check(!dms_d1_resource_secondary_preload(&e,&v,o), "player always pages selected clip");
    o[4] = 11U;
    check(dms_d1_resource_secondary_preload(&e,&v,o), "other type no direct secondary preload");
    check(!dms_d1_resource_explosion_spawn_bitmaps(&m,&e,&v,o,128), "other type selects default draw clip");
    v.vclip_draw_ok[2] = 1U;
    check(dms_d1_resource_explosion_spawn_bitmaps(&m,&e,&v,o,128), "default drawable clip accepted");
    o[4] = 255U;
    check(dms_d1_resource_explosion_spawn_bitmaps(&m,&e,&v,o,1), "unused target ignored");
}

static void explosion_contents(void)
{
    DmsD1PigMetadata m;
    DmsD1ContainedMetadata c;
    unsigned char o[264];
    memset(&m, 0, sizeof(m)); memset(&c, 0, sizeof(c)); memset(o, 0, sizeof(o));
    m.robots = 24U; m.powerups = 28U; m.models = 1U;
    m.model_submodels[0] = 1U; m.vclip_frames[0] = 1U;
    m.vclip_positive_time[0] = 1U;
    o[4] = 11U; o[86] = 99U; o[87] = 255U; o[88] = 1U;
    check(!dms_d1_resource_explosion_contents(&m,&c,o,1), "unsupported active content type");
    check(dms_d1_resource_explosion_contents(&m,&c,o,0), "delete only ignores content");
    o[13] = 2U;
    check(dms_d1_resource_explosion_contents(&m,&c,o,1), "discarded target ignores content");
    o[13] = 0U; o[88] = 255U;
    check(dms_d1_resource_explosion_contents(&m,&c,o,1), "negative explicit count is inactive");
    o[4] = 2U; o[5] = 23U;
    c.robot_contents[23][0] = 255U; c.robot_contents[23][1] = 255U;
    c.robot_contents[23][2] = 128U; c.robot_contents[23][3] = 7U;
    check(dms_d1_resource_explosion_contents(&m,&c,o,1), "negative probability never selects");
    c.robot_contents[23][2] = 1U;
    check(!dms_d1_resource_explosion_contents(&m,&c,o,1), "negative template count can produce one");
    c.robot_contents[23][1] = 0U;
    check(dms_d1_resource_explosion_contents(&m,&c,o,1), "zero template count skips");
    c.robot_contents[23][1] = 1U;
    o[86] = 2U; o[87] = 23U; o[88] = 127U;
    check(dms_d1_resource_explosion_contents(&m,&c,o,1), "explicit contents shadow template");
    c.radius_model = 255U;
    check(!dms_d1_resource_explosion_contents(&m,&c,o,1), "independent radius model invalid");
    c.radius_model = 0U; o[87] = 24U;
    check(!dms_d1_resource_explosion_contents(&m,&c,o,1), "child robot must be declared");
    o[86] = 7U; o[87] = 13U;
    c.powerup_vclip[22] = 70U;
    check(!dms_d1_resource_explosion_contents(&m,&c,o,1), "possible Vulcan ammo replacement");
    c.powerup_vclip[22] = 0U; o[87] = 12U; c.powerup_vclip[1] = 255U;
    check(!dms_d1_resource_explosion_contents(&m,&c,o,1), "possible energy replacement");
    o[89] = 255U;
    check(dms_d1_resource_explosion_contents(&m,&c,o,1), "boss-gated energy suppressed");
    o[89] = 0U; o[87] = 2U; m.vclip_positive_time[0] = 0U;
    check(!dms_d1_resource_explosion_contents(&m,&c,o,1), "active child animation needs duration");
    o[4] = 255U;
    check(dms_d1_resource_explosion_contents(&m,&c,o,1), "unused target ignores content");
}

static void powerup_bitmap_consumers(void)
{
    DmsD1PigMetadata m;
    DmsD1ContainedMetadata c;
    DmsD1PowerupBitmapMetadata b;
    DmsD1ExplosionBitmapMetadata v;
    unsigned char o[264];
    memset(&m,0,sizeof(m)); memset(&c,0,sizeof(c)); memset(&b,0,sizeof(b));
    memset(&v,0,sizeof(v)); memset(o,0,sizeof(o));
    m.powerups=28U; m.robots=24U; m.models=1U; m.model_submodels[0]=1U;
    m.vclip_frames[0]=m.vclip_frames[69]=3U;
    m.vclip_positive_time[0]=m.vclip_positive_time[69]=1U;
    o[4]=11U; o[86]=7U; o[87]=2U; o[88]=1U;
    c.powerup_vclip[2]=69U; v.vclip_draw_ok[69]=1U;
    check(!dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,1), "fireball predicate not sufficient for child");
    b.vclip_blob_ok[69]=1U; v.vclip_draw_ok[69]=0U;
    check(dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,1), "child ignores rod drawing predicate");
    b.vclip_blob_ok[69]=0U;
    check(dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,0), "no spawn skips child bitmap");
    o[13]=2U;
    check(dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,1), "pending removal skips child bitmap");
    o[13]=0U; o[87]=13U; b.vclip_blob_ok[0]=1U; c.powerup_vclip[22]=69U;
    check(!dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,1), "ammo substitute needs blob frames");
    o[87]=14U; c.powerup_vclip[1]=69U;
    check(!dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,1), "energy substitute needs blob frames");
    o[89]=255U;
    check(dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,1), "suppressed boss energy needs no blob frames");
    o[4]=2U; o[88]=0U; c.robot_contents[0][0]=2U; c.robot_contents[0][1]=1U;
    c.robot_contents[0][2]=1U; c.robot_contents[0][3]=7U;
    check(!dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,1), "template powerup needs blob frames");
    o[86]=2U; o[87]=0U; o[88]=1U;
    check(dms_d1_resource_explosion_content_bitmaps(&m,&c,&b,o,1), "child robot no powerup bitmap obligation");
    o[4]=7U; o[12]=5U; put32(o+188U,69UL);
    check(!dms_d1_resource_saved_powerup_preload(&v,o), "saved render selector independently paged");
    v.vclip_pages_ok[69]=1U;
    check(dms_d1_resource_saved_powerup_preload(&v,o), "saved powerup preload needs no draw shape");
    put32(o+188U,70UL);
    check(!dms_d1_resource_saved_powerup_preload(&v,o), "signed nonnegative out of range");
    put32(o+188U,0x80000000UL);
    check(dms_d1_resource_saved_powerup_preload(&v,o), "signed negative skips paging");
    o[12]=0U; put32(o+188U,70UL);
    check(dms_d1_resource_saved_powerup_preload(&v,o), "no saved powerup renderer no preload");
    o[12]=5U; o[4]=255U;
    check(dms_d1_resource_saved_powerup_preload(&v,o), "unused saved record ignored");
}

static void powerup_expiry_consumers(void)
{
    DmsD1PigMetadata m;
    DmsD1ContainedMetadata c;
    DmsD1ExplosionBitmapMetadata v;
    DmsD1PowerupExpiryMetadata x;
    unsigned char o[264];
    memset(&m,0,sizeof(m)); memset(&c,0,sizeof(c)); memset(&v,0,sizeof(v));
    memset(&x,0,sizeof(x)); memset(o,0,sizeof(o));
    m.powerups=28U; m.vclip_frames[0]=1U; m.vclip_positive_time[0]=1U;
    o[4]=3U; o[10]=13U;
    check(!dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "finite hostage controller uses expiry");
    put32(o+90U,0x3fffffffUL);
    check(dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "immortal sentinel");
    put32(o+90U,0x40000000UL);
    check(!dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "larger value is not sentinel");
    o[13]=2U;
    check(dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "pending removal skips tick");
    o[13]=0U; o[10]=0U;
    check(dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "no powerup controller");
    o[10]=13U; x.disappearance_sound_ok=1U; m.vclip_frames[62]=3U;
    put32(m.vclip_play_time[62],100UL);
    check(!dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "positive fireball needs its own draw");
    v.vclip_draw_ok[62]=1U;
    check(dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "valid disappearance");
    put32(o+90U,0x80000000UL+13106UL);
    check(!dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "saved life decrement underflow");
    put32(o+90U,0x80000000UL+13107UL);
    check(dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "saved life decrement boundary");
    put32(m.vclip_play_time[62],0x7fffffffUL);
    check(!dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "fireball multiply overflow");
    put32(m.vclip_play_time[62],0UL); v.vclip_draw_ok[62]=0U;
    check(dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "zero fireball life not drawn");
    x.disappearance_sound_ok=0U;
    check(!dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "sound independent of visual life");
    o[4]=255U;
    check(dms_d1_resource_saved_powerup_expiry(&m,&v,&x,o), "unused slot ignores expiry");
    o[4]=11U; o[86]=7U; o[88]=1U; o[87]=10U;
    check(!dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "single missile finite");
    o[87]=11U;
    check(!dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "four missile finite");
    o[87]=2U;
    check(!dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "shield finite");
    o[87]=13U;
    check(dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "vulcan and ammo immortal");
    o[87]=12U;
    check(!dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "possible energy substitute finite");
    o[89]=255U;
    check(dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "boss suppresses energy");
    o[87]=1U;
    check(dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "boss suppresses direct energy");
    o[89]=0U;
    check(!dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "energy finite");
    check(dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,0), "inactive spawn");
    x.disappearance_sound_ok=1U;
    check(dms_d1_resource_explosion_content_expiry(&m,&c,&v,&x,o,1), "safe finite child");
}

static void life_death_consumers(void)
{
    DmsD1PigMetadata m;
    DmsD1ExplosionBitmapMetadata v;
    DmsD1LifeDeathMetadata d;
    DmsD1ContainedMetadata c;
    unsigned char o[264];
    memset(&m,0,sizeof(m)); memset(&v,0,sizeof(v)); memset(&d,0,sizeof(d));
    memset(&c,0,sizeof(c)); memset(o,0,sizeof(o));
    m.weapons=28U; m.powerups=28U; m.vclip_frames[0]=1U; m.vclip_positive_time[0]=1U;
    o[4]=11U; o[5]=29U;
    check(dms_d1_resource_life_death(&m,&v,&d,o,0), "physical undeclared row with zero radius");
    o[5]=30U;
    check(!dms_d1_resource_life_death(&m,&v,&d,o,0), "generic weapon index physical boundary");
    o[10]=2U;
    check(dms_d1_resource_life_death(&m,&v,&d,o,0), "explosion clamp bypasses generic lookup");
    put32(o+90U,0x80000000UL+13106UL);
    check(!dms_d1_resource_life_death(&m,&v,&d,o,0), "countdown precedes clamp");
    put32(o+90U,0x80000000UL+13107UL);
    check(dms_d1_resource_life_death(&m,&v,&d,o,0), "safe countdown boundary");
    o[10]=0U; o[13]=2U;
    check(dms_d1_resource_life_death(&m,&v,&d,o,0), "pending removal skips tick");
    o[13]=0U; o[4]=255U;
    check(dms_d1_resource_life_death(&m,&v,&d,o,0), "empty record skips tick");
    o[4]=11U; put32(o+90U,0x3fffffffUL);
    check(dms_d1_resource_life_death(&m,&v,&d,o,0), "exact immortal sentinel");
    put32(o+90U,0x40000000UL);
    check(!dms_d1_resource_life_death(&m,&v,&d,o,0), "greater than sentinel not immortal");
    o[5]=29U; d.impact[29]=71U;
    check(!dms_d1_resource_life_death(&m,&v,&d,o,0), "negative hit clip cannot create fireball");
    d.impact[29]=70U; m.vclip_frames[69]=3U; put32(m.vclip_play_time[69],100UL);
    check(!dms_d1_resource_life_death(&m,&v,&d,o,0), "fixed sound required");
    d.sound_ok=1U;
    check(!dms_d1_resource_life_death(&m,&v,&d,o,0), "positive lifetime needs draw");
    v.vclip_draw_ok[69]=1U;
    check(dms_d1_resource_life_death(&m,&v,&d,o,0), "valid physical row payload");
    o[160]=255U; o[161]=255U;
    d.positive_strength[29]=2U;
    check(dms_d1_resource_life_death(&m,&v,&d,o,0), "zero damage needs no parent");
    check(!dms_d1_resource_life_death(&m,&v,&d,o,1), "positive selected strength requires parent");
    o[160]=93U; o[161]=1U;
    check(dms_d1_resource_life_death(&m,&v,&d,o,1), "physical final parent 349");
    o[160]=94U;
    check(!dms_d1_resource_life_death(&m,&v,&d,o,1), "physical parent 350 rejected");
    check(dms_d1_resource_death_preload(&m,&v,&d), "undeclared row not in global loop");
    m.weapons=30U;
    check(!dms_d1_resource_death_preload(&m,&v,&d), "declared damage clip preloaded");
    d.impact[29]=71U;
    check(dms_d1_resource_death_preload(&m,&v,&d), "negative selector skips paging");
    d.impact[29]=255U;
    check(!dms_d1_resource_death_preload(&m,&v,&d), "nonnegative invalid selector");
    d.impact[29]=70U; v.vclip_pages_ok[69]=1U;
    check(dms_d1_resource_death_preload(&m,&v,&d), "page predicate independent of draw");
    o[5]=17U; d.impact[17]=70U;
    check(!dms_d1_resource_life_death(&m,&v,&d,o,0), "potential smart child parent");
    o[5]=29U; o[10]=9U; put32(o+90U,0x3fffffffUL); m.homing[29]=1U;
    check(!dms_d1_resource_life_death(&m,&v,&d,o,1), "homing can consume sentinel life");
    o[10]=0U; o[4]=11U; o[86]=7U; o[87]=2U; o[88]=1U;
    d.impact[2]=71U;
    check(!dms_d1_resource_explosion_content_death(&m,&c,&v,&d,o,1,0), "finite child direct payload");
    o[87]=13U;
    check(dms_d1_resource_explosion_content_death(&m,&c,&v,&d,o,1,0), "immortal vulcan child");
    o[87]=14U; d.impact[1]=71U;
    check(!dms_d1_resource_explosion_content_death(&m,&c,&v,&d,o,1,0), "finite replacement energy");
    o[89]=255U;
    check(dms_d1_resource_explosion_content_death(&m,&c,&v,&d,o,1,0), "boss suppression");
    o[89]=0U; o[87]=2U; d.impact[2]=70U; d.positive_strength[2]=1U;
    check(dms_d1_resource_explosion_content_death(&m,&c,&v,&d,o,1,0), "new child parent overlay zero");
}

static void smart_selectors(void)
{
    DmsD1PigMetadata m;
    DmsD1ExplosionBitmapMetadata v;
    DmsD1LifeDeathMetadata d;
    unsigned char o[264];
    memset(&m,0,sizeof(m)); memset(&v,0,sizeof(v)); memset(&d,0,sizeof(d)); memset(o,0,sizeof(o));
    m.weapons=30U; m.vclip_frames[0]=1U; d.sound_ok=1U;
    o[4]=5U; o[5]=17U; o[10]=9U; o[158]=4U;
    put32(o+90U,0x3fffffffUL);
    check(!dms_d1_resource_smart_child_id(&m,&d,o), "zero radius not a Smart producer");
    d.impact[17]=1U;
    check(dms_d1_resource_smart_child_id(&m,&d,o)==19U, "player child even for immortal collision");
    check(dms_d1_resource_smart_child(&m,&v,&d,o,0), "declared player child");
    m.weapons=19U;
    check(!dms_d1_resource_smart_child(&m,&v,&d,o,0), "strict player child count boundary");
    m.weapons=20U;
    check(dms_d1_resource_smart_child(&m,&v,&d,o,0), "player child exact count");
    o[159]=1U;
    check(dms_d1_resource_smart_child_id(&m,&d,o)==29U, "signed word not low byte owner");
    check(!dms_d1_resource_smart_child(&m,&v,&d,o,0), "undeclared nonplayer child");
    m.weapons=30U;
    check(dms_d1_resource_smart_child(&m,&v,&d,o,0), "declared nonplayer child");
    o[160]=255U; o[161]=255U;
    check(!dms_d1_resource_smart_child(&m,&v,&d,o,0), "immortal collision direct parent bound");
    o[160]=o[161]=0U;
    d.sound_ok=0U;
    check(!dms_d1_resource_smart_child(&m,&v,&d,o,0), "immortal collision fixed sound prerequisite");
    d.sound_ok=1U;
    o[4]=11U; o[10]=0U;
    check(!dms_d1_resource_smart_child_id(&m,&d,o), "immortal nonweapon no generic producer");
    put32(o+90U,0UL);
    check(dms_d1_resource_smart_child_id(&m,&d,o)==29U, "finite nonweapon overlays Smart ID");
    o[10]=2U;
    check(!dms_d1_resource_smart_child_id(&m,&d,o), "clamped nonweapon");
    o[10]=0U; o[4]=5U; o[13]=2U;
    check(!dms_d1_resource_smart_child_id(&m,&d,o), "pending weapon not producer");
    o[13]=0U; o[4]=255U;
    check(!dms_d1_resource_smart_child_id(&m,&d,o), "vacant not producer");
}

static void smart_creation(void)
{
    DmsD1PigMetadata m;
    DmsD1ExplosionBitmapMetadata v;
    DmsD1LifeDeathMetadata d;
    DmsD1SmartChildMetadata s;
    DmsD1SmartChildRow *r = &s.row[0];
    unsigned char o[264];
    const char *error;
    memset(&m,0,sizeof(m)); memset(&v,0,sizeof(v));
    memset(&d,0,sizeof(d)); memset(&s,0,sizeof(s)); memset(o,0,sizeof(o));
    m.weapons=30U; d.impact[17]=1U; o[4]=5U; o[5]=17U; o[158]=4U;
    r->render=255U; r->shape_ok=1U; r->sound_ok=1U; r->flash=255U;
    r->physics_ok=31U; r->paging_ok=1U; s.row[1].paging_ok=1U;
    put32(r->life,65536UL);
    check(!dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0), "invisible child");
    check(!dms_d1_resource_smart_creation(&m,&v,&d,&s,o,4), "difficulty four");
    error=dms_d1_resource_smart_creation(&m,&v,&d,&s,o,5);
    check(error && !strcmp(error,"smart child physics"), "difficulty bound");
    r->sound_ok=0U;
    error=dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0);
    check(error && !strcmp(error,"smart child sound"), "weapon source still consumes sound");
    r->sound_ok=1U; r->flash=70U;
    check(!dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0), "weapon flash skipped");
    o[4]=11U;
    error=dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0);
    check(error && !strcmp(error,"smart child flash"), "nonweapon flash consumed");
    o[4]=5U; r->flash=255U; r->render=3U; m.weapon_vclip[19]=2U;
    v.vclip_draw_ok[2]=1U; m.vclip_frames[2]=2U;
    put32(m.vclip_play_time[2],65536UL);
    check(!dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0), "wrapped Vclip life");
    put32(m.vclip_play_time[2],0UL);
    error=dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0);
    check(error && !strcmp(error,"smart child lifetime"), "zero clip play time");
    put32(m.vclip_play_time[2],1UL);
    put32(r->life,0x3fffffffUL);
    check(!dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0), "nonhoming immortal no residual");
    m.homing[19]=1U;
    error=dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0);
    check(error && !strcmp(error,"smart child lifetime"), "homing residual quotient");
    check(dms_d1_resource_smart_preload(&s), "both rows page safe");
    s.row[1].paging_ok=0U;
    check(!dms_d1_resource_smart_preload(&s), "independent other row preloading");
    o[4]=255U;
    check(!dms_d1_resource_smart_creation(&m,&v,&d,&s,o,0), "free source has no child");
}

static void explosion_force(void)
{
    DmsD1ForceLimits l;
    DmsD1ExplosionForceMetadata f;
    unsigned char o[264];
    unsigned long q;
    const char *error;
    memset(o,0,sizeof(o)); memset(&f,0,sizeof(f));
    put32(f.strength[17][0],65536UL); put32(f.radius[17],65536UL);
    dms_d1_force_limits_init(&l);
    check(dms_d1_force_quick(65536UL,65536UL,65536UL,&q) && q==102400UL, "quick diagonal weight");
    check(dms_d1_force_quick(7UL,3UL,2UL,&q) && q==7UL, "quick shift order");
    check(!dms_d1_force_quick(0x80000000UL,0UL,0UL,&q), "quick abs INT_MIN");
    check(!dms_d1_force_quick(0x7fffffffUL,8UL,0UL,&q), "quick addition overflow");
    check(!dms_d1_force_row(&f,&l,17U,0U), "no targets");
    o[4]=4U; o[11]=1U; put32(o+66U,65536UL); put32(o+118U,65536UL);
    dms_d1_force_limits_record(&l,o);
    check(!dms_d1_force_row(&f,&l,17U,0U), "unit mass impulse");
    dms_d1_force_limits_init(&l); put32(o+118U,2UL);
    dms_d1_force_limits_record(&l,o);
    error=dms_d1_force_row(&f,&l,17U,0U);
    check(error && !strcmp(error,"explosion force mass"), "invalid reciprocal");
    dms_d1_force_limits_init(&l); put32(o+118U,65536UL); put32(o+94U,0x7fff0000UL);
    dms_d1_force_limits_record(&l,o);
    error=dms_d1_force_row(&f,&l,17U,0U);
    check(error && !strcmp(error,"explosion force velocity"), "positive velocity headroom");
    dms_d1_force_limits_init(&l); put32(o+94U,0x7ffeffffUL);
    dms_d1_force_limits_record(&l,o);
    check(!dms_d1_force_row(&f,&l,17U,0U), "exact velocity headroom");
    dms_d1_force_limits_init(&l); o[4]=2U; o[11]=0U;
    dms_d1_force_limits_record(&l,o);
    put32(f.strength[17][0],0x7fffffffUL/14UL+1UL);
    error=dms_d1_force_row(&f,&l,17U,0U);
    check(error && !strcmp(error,"explosion force rotation"), "robot rotation intermediate even without physics");
    put32(f.strength[17][0],0x7fffffffUL/14UL);
    check(!dms_d1_force_row(&f,&l,17U,0U), "robot rotation boundary");
    dms_d1_force_limits_init(&l); o[4]=9U; put32(o+66U,0UL);
    dms_d1_force_limits_record(&l,o);
    error=dms_d1_force_row(&f,&l,17U,0U);
    check(error && !strcmp(error,"explosion force size"), "reactor size even without force");
    put32(f.radius[17],0xffffffffUL);
    check(!dms_d1_force_row(&f,&l,17U,0U), "negative radius excludes nonnegative distance");
    put32(o+18U,0x80000000UL); dms_d1_force_limits_record(&l,o);
    error=dms_d1_force_row(&f,&l,17U,0U);
    check(error && !strcmp(error,"explosion force distance"), "negative radius still computes distance");
    put32(f.strength[17][0],0UL);
    check(!dms_d1_force_row(&f,&l,17U,0U), "zero damage skips target loop");
}

static void player_weapon_routes(void)
{
    DmsD1PigMetadata m;
    DmsD1PlayerWeaponMetadata w;
    DmsD1PlayerWeaponEvidence e;
    unsigned char p[116];
    memset(&m, 0, sizeof(m)); memset(&w, 0, sizeof(w));
    memset(p, 0, sizeof(p));
    m.weapons = 28U;
    w.row[0].count = 1U; put32(w.row[0].energy, 65536UL);
    put32(w.row[0].wait, 8192UL);
    p[42] = 3U; p[46] = 1U; put32(p+32U, 32768UL);
    check(dms_d1_player_weapon_evidence(&m,&w,p,0U,0U,&e), "player route decoded");
    check(e.bill == 0U && e.requested == 3U && e.constructor_row == 3U, "laser bill and raw level differ");
    check(e.availability == 5U && (e.flags & DMS_D1_PLAYER_FIRST_TEST), "half energy at easiest difficulty permits first branch");
    check(e.flags & DMS_D1_PLAYER_SELECTABLE, "manual primary selection ignores energy");
    dms_d1_player_weapon_evidence(&m,&w,p,0U,2U,&e);
    check(!(e.flags & DMS_D1_PLAYER_FIRST_TEST), "normal difficulty energy test");
    p[42] = 29U; dms_d1_player_weapon_evidence(&m,&w,p,0U,0U,&e);
    check(e.constructor_row == 0U && (e.flags & DMS_D1_PLAYER_SHOT_PHYSICAL)
        && !(e.flags & DMS_D1_PLAYER_SHOT_DECLARED), "undeclared physical laser type");
    p[42] = 30U; dms_d1_player_weapon_evidence(&m,&w,p,0U,0U,&e);
    check(e.constructor_row == 0U && !(e.flags & DMS_D1_PLAYER_SHOT_PHYSICAL), "fallback does not fix original type");
    p[42] = 255U; dms_d1_player_weapon_evidence(&m,&w,p,1U,2U,&e);
    check(e.requested == 11U && (e.flags & DMS_D1_PLAYER_SHOT_DECLARED), "nonlaser ignores laser level");
    w.row[11].ammo = 2U;
    check(e.bill == 11U, "vulcan bill");
    dms_d1_player_weapon_evidence(&m,&w,p,1U,2U,&e);
    check((e.flags & DMS_D1_PLAYER_FIRST_TEST) && !(e.availability & DMS_D1_PLAYER_AMMO)
        && !(e.flags & DMS_D1_PLAYER_SELECTABLE), "primary OR differs from selection");
    put32(p+32U,0xffffffffUL); p[50] = 2U;
    dms_d1_player_weapon_evidence(&m,&w,p,1U,2U,&e);
    check((e.flags & DMS_D1_PLAYER_FIRST_TEST) && e.availability == 6U, "negative energy and vulcan ammo");
    dms_d1_player_weapon_evidence(&m,&w,p,2U,2U,&e);
    check(e.bill == 12U && e.requested == 20U, "spreadfire separate billing and projectile");
    w.row[16].ammo = 2U; p[62] = 1U;
    dms_d1_player_weapon_evidence(&m,&w,p,7U,2U,&e);
    check((e.flags & DMS_D1_PLAYER_FIRST_TEST) && !(e.flags & DMS_D1_PLAYER_SELECTABLE), "secondary test ignores mask and declared cost");
    dms_d1_player_weapon_evidence(&m,&w,p,11U,2U,&e);
    check(e.bill == 16U && e.requested == 16U && e.availability == 0U &&
        (e.flags & DMS_D1_PLAYER_FIRST_TEST), "direct bomb key");
    dms_d1_player_weapon_evidence(&m,&w,p,10U,2U,&e);
    check(e.bill == 9U && !(e.flags & DMS_D1_PLAYER_FIRST_TEST), "flare needs positive energy");
    put32(p+32U,1UL); dms_d1_player_weapon_evidence(&m,&w,p,10U,2U,&e);
    check(e.flags & DMS_D1_PLAYER_FIRST_TEST, "flare positive energy branch");
    check(!dms_d1_player_weapon_evidence(&m,&w,p,12U,0U,&e) && e.bill == 255U,
        "invalid action clears evidence");
    check(!dms_d1_player_weapon_evidence(&m,&w,p,0U,5U,&e), "invalid difficulty");
    m.weapons = 31U;
    check(!dms_d1_player_weapon_evidence(&m,&w,p,0U,0U,&e), "invalid declaration");
}

static void player_projectile_resources(void)
{
    DmsD1PigMetadata m;
    DmsD1ExplosionBitmapMetadata v;
    DmsD1LifeDeathMetadata d;
    DmsD1PlayerWeaponMetadata w;
    DmsD1ProjectileMetadata q;
    DmsD1SmartChildRow *r = &q.row[20];
    unsigned char p[116];
    unsigned int i;
    const char *problem;
    memset(&m,0,sizeof(m)); memset(&v,0,sizeof(v)); memset(&d,0,sizeof(d));
    memset(&w,0,sizeof(w)); memset(&q,0,sizeof(q)); memset(p,0,sizeof(p));
    m.weapons = 30U;
    for (i=0U;i<30U;++i) {
        q.row[i].render = q.row[i].flash = 255U;
        q.row[i].shape_ok = q.row[i].sound_ok = q.row[i].paging_ok = q.picture_ok[i] = 1U;
        m.weapon_inner_model[i] = 255U;
    }
    check(!dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,1), "spreadfire route");
    q.picture_ok[12]=0U;
    problem=dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,1);
    check(problem && !strcmp(problem,"player weapon picture"), "spreadfire billing picture");
    q.picture_ok[12]=1U; q.picture_ok[20]=0U;
    check(!dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,1), "projectile picture not cockpit picture");
    r->shape_ok=0U;
    problem=dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,1);
    check(problem && !strcmp(problem,"player weapon render"), "spreadfire projectile renderer");
    r->shape_ok=1U; r->flash=70U;
    check(!dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,0), "viewer suppresses flash");
    problem=dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,1);
    check(problem && !strcmp(problem,"player weapon flash"), "possible flash checked");
    r->flash=255U; r->sound_ok=0U;
    problem=dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,0);
    check(problem && !strcmp(problem,"player weapon sound"), "viewer still uses sound");
    r->sound_ok=1U; r->render=3U; m.weapon_vclip[20]=2U;
    m.vclip_frames[2]=1U; v.vclip_draw_ok[2]=1U;
    problem=dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,1);
    check(problem && !strcmp(problem,"player weapon vclip time"), "zero vclip time");
    put32(m.vclip_play_time[2],1UL);
    check(!dms_d1_resource_player_projectile(&m,&v,&w,&q,p,2U,0U,1), "positive clip time");
    p[42]=30U;
    problem=dms_d1_resource_player_projectile(&m,&v,&w,&q,p,0U,0U,0);
    check(problem && !strcmp(problem,"player weapon physical row"), "physical raw level");
    p[42]=29U; m.weapons=29U;
    problem=dms_d1_resource_player_projectile(&m,&v,&w,&q,p,0U,0U,0);
    check(problem && !strcmp(problem,"player weapon undeclared row"), "undeclared raw level");
    m.weapons=11U;
    problem=dms_d1_resource_player_projectile(&m,&v,&w,&q,p,1U,0U,0);
    check(problem && !strcmp(problem,"player weapon billing row"), "undeclared billing row");
    m.weapons=30U; q.picture_ok[9]=q.picture_ok[16]=0U;
    check(!dms_d1_resource_player_projectile(&m,&v,&w,&q,p,10U,0U,0), "flare has no new cockpit picture");
    check(!dms_d1_resource_player_projectile(&m,&v,&w,&q,p,11U,0U,0), "bomb key has no new cockpit picture");
    check(dms_d1_resource_projectile_preload(&m,&v,&d,&q), "all declared pages");
    q.row[29].paging_ok=0U;
    check(!dms_d1_resource_projectile_preload(&m,&v,&d,&q), "all declared rows independent of action");
    m.weapons=29U;
    check(dms_d1_resource_projectile_preload(&m,&v,&d,&q), "undeclared paging ignored");
    d.impact[20]=3U;
    check(!dms_d1_resource_projectile_preload(&m,&v,&d,&q), "impact paging separate");
    v.vclip_pages_ok[2]=1U;
    check(dms_d1_resource_projectile_preload(&m,&v,&d,&q), "impact page fixed");
    check(dms_d1_resource_player_projectile(&m,&v,&w,&q,p,12U,0U,0)!=NULL, "bad action");
}

static void wall_resource_actions(void)
{
    DmsD1PigMetadata m;
    DmsD1WallMetadata w;
    DmsD1ExplosionBitmapMetadata v;
    unsigned char p[24];
    const char *error;
    DmsD1WallClipRow *r = &w.row[29];
    memset(&m, 0, sizeof(m)); memset(&w, 0, sizeof(w));
    memset(&v, 0, sizeof(v)); memset(p, 0, sizeof(p));
    p[20] = 128U;
    check(dms_d1_resource_wall_paging(&w, p), "negative paging selector ignored");
    p[20] = 30U;
    check(!dms_d1_resource_wall_paging(&w, p), "nonanimated paging physical bound");
    p[20] = 29U; r->paging_ok = 1U;
    check(dms_d1_resource_wall_paging(&w, p), "nonanimated wall paging");
    p[16] = 2U;
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_OPEN);
    check(error && !strcmp(error, "wall animation"), "undefined sparse clip cannot animate");
    m.wall_frames[29] = 2U; put32(m.wall_play_time[29], 1UL);
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_OPEN);
    check(error && !strcmp(error, "wall animation"), "zero door frame divisor");
    put32(m.wall_play_time[29], 2UL); r->paging_ok = 0U;
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_OPEN);
    check(error && !strcmp(error, "wall frame texture"), "frame texture reference");
    r->paging_ok = 1U;
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_OPEN);
    check(error && !strcmp(error, "wall secondary texture"), "zero overlay write");
    r->frame_write_ok = r->open_sound_ok = 1U;
    check(!dms_d1_resource_wall_action(&m, &w, NULL, p, DMS_D1_WALL_OPEN),
        "opening independent of close sound and explosion data");
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_CLOSE);
    check(error && !strcmp(error, "wall close sound"), "closing sound separately checked");
    r->close_sound_ok = 1U; r->open_sound_ok = 0U;
    check(!dms_d1_resource_wall_action(&m, &w, NULL, p, DMS_D1_WALL_CLOSE),
        "closing independent of open sound");
    check(dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_BLAST)!=NULL,
        "action type mismatch");
    p[16] = 1U; put32(m.wall_play_time[29], 0UL);
    check(!dms_d1_resource_wall_action(&m, &w, NULL, p, DMS_D1_WALL_BLAST),
        "ordinary blast uses frames not door duration or sound");
    r->explodes = 1U;
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_BLAST);
    check(error && !strcmp(error, "wall explosion sound"), "exploding wall long sound");
    w.explosion_sound_ok = 1U;
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_BLAST);
    check(error && !strcmp(error, "wall explosion sound"), "damaging explosion sound");
    w.badass_sound_ok = 1U;
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_BLAST);
    check(error && !strcmp(error, "wall explosion clip"), "fixed small explosion clip");
    m.vclip_frames[2] = 2U; put32(m.vclip_play_time[2],65536UL);
    error = dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_BLAST);
    check(error && !strcmp(error, "wall explosion bitmap"), "fixed clip renderer");
    v.vclip_draw_ok[2] = 1U;
    check(!dms_d1_resource_wall_action(&m, &w, &v, p, DMS_D1_WALL_BLAST),
        "exploding wall resources");
    check(dms_d1_resource_wall_action(&m, &w, NULL, p, DMS_D1_WALL_BLAST)!=NULL,
        "required explosion metadata absent");
    check(!dms_d1_resource_wall_paging(NULL, p), "null paging input");
    check(dms_d1_resource_wall_action(&m, &w, &v, NULL, 3U)!=NULL, "null action input");
}

static void actor_resources(void)
{
    DmsD1PigMetadata m;
    DmsD1ExplosionBitmapMetadata v;
    DmsD1PowerupBitmapMetadata b;
    DmsD1ActorMetadata a;
    DmsD1ContainedMetadata c;
    DmsD1LifeDeathMetadata d;
    DmsD1ProjectileMetadata w;
    unsigned char o[264];
    const char *error;
    memset(&m,0,sizeof(m)); memset(&v,0,sizeof(v)); memset(&b,0,sizeof(b));
    memset(&a,0,sizeof(a)); memset(&c,0,sizeof(c)); memset(&d,0,sizeof(d));
    memset(&w,0,sizeof(w)); memset(o,0,sizeof(o));
    m.robots=2U; m.models=2U; m.weapons=2U; m.powerups=28U;
    m.vclip_frames[0]=m.vclip_frames[2]=1U;
    m.vclip_positive_time[0]=m.vclip_positive_time[2]=1U;
    v.vclip_pages_ok[0]=v.vclip_draw_ok[0]=1U;
    b.vclip_blob_ok[0]=1U;
    o[4]=7U; o[12]=5U;
    check(dms_d1_resource_saved_sprite(&m,&b,&a,o), "saved blob ignores rod flag");
    o[12]=4U;
    check(!dms_d1_resource_saved_sprite(&m,&b,&a,o), "hostage requires rod not blob");
    a.vclip_rod_ok[0]=1U;
    check(dms_d1_resource_saved_sprite(&m,&b,&a,o), "saved hostage rod");
    o[196]=1U;
    check(!dms_d1_resource_saved_sprite(&m,&b,&a,o), "saved frame invalid");
    put32(o+188U,0xffffffffUL);
    check(!dms_d1_resource_saved_sprite_paging(&v,o), "hostage negative paging unsafe");
    o[12]=5U;
    check(dms_d1_resource_saved_sprite_paging(&v,o), "powerup negative paging skipped");
    check(!dms_d1_resource_saved_sprite(&m,&b,&a,o), "powerup negative draw unsafe");
    o[5]=4U;
    check(!dms_d1_resource_saved_pickup_sound(&m,&a,o), "key uses row sound");
    a.pickup_sound_ok[4]=1U;
    check(dms_d1_resource_saved_pickup_sound(&m,&a,o), "key sound safe");
    o[5]=7U;
    check(dms_d1_resource_saved_pickup_sound(&m,&a,o), "unimplemented pickup no row sound");
    o[5]=25U;
    check(!dms_d1_resource_saved_pickup_sound(&m,&a,o), "invulnerability pickup sound");
    o[13]=2U;
    check(dms_d1_resource_saved_pickup_sound(&m,&a,o), "pending removal no pickup");
    m.model_submodels[0]=m.model_submodels[1]=1U;
    a.robot[1].model=1U; a.robot[1].exp1=254U; a.robot[1].exp2=0U;
    a.robot[1].hit_sound_ok=a.robot[1].death_sound_ok=1U;
    a.robot[1].weapon[0]=1U;
    w.row[1].render=255U; w.row[1].flash=255U; w.row[1].shape_ok=1U;
    w.row[1].sound_ok=w.row[1].paging_ok=1U;
    check(!dms_d1_resource_robot_direct(&m,&v,&d,&w,&a,1U), "robot default clip no raw preload");
    a.robot[1].exp1=2U;
    error=dms_d1_resource_robot_direct(&m,&v,&d,&w,&a,1U);
    check(error && !strcmp(error,"robot stage 1 clip"), "robot explicit clip requires paging");
    a.robot[1].exp1=254U;
    a.robot[1].weapon[1]=255U;
    error=dms_d1_resource_robot_direct(&m,&v,&d,&w,&a,1U);
    check(error && !strcmp(error,"robot weapon id"), "negative signed weapon id");
    a.robot[1].weapon[1]=0U;
    a.robot[1].death_sound_ok=0U;
    error=dms_d1_resource_robot_direct(&m,&v,&d,&w,&a,1U);
    check(error && !strcmp(error,"robot death sound"), "robot death sound independent");
    a.robot[1].death_sound_ok=1U;
    d.impact[1]=3U;
    error=dms_d1_resource_robot_direct(&m,&v,&d,&w,&a,1U);
    check(error && !strcmp(error,"robot weapon impact paging"), "weapon radius uses impact clip paging");
    d.impact[1]=0U;
    memset(o,0,sizeof(o)); o[4]=2U; o[86]=2U; o[87]=1U; o[88]=1U;
    check(!dms_d1_resource_robot_drop(&m,&v,&c,&d,&w,&a,o,1), "drop model and radius may differ");
    c.radius_model=2U;
    error=dms_d1_resource_robot_drop(&m,&v,&c,&d,&w,&a,o,1);
    check(error && !strcmp(error,"robot drop radius model"), "drop separate original radius");
    check(!dms_d1_resource_robot_drop(&m,&v,&c,&d,&w,&a,o,0), "no scheduled drop");
    o[88]=0U; c.robot_contents[0][0]=1U; c.robot_contents[0][1]=255U;
    c.robot_contents[0][2]=1U; c.robot_contents[0][3]=2U;
    error=dms_d1_resource_robot_drop(&m,&v,&c,&d,&w,&a,o,1);
    check(error && !strcmp(error,"robot drop radius model"), "signed negative template count can spawn");
    c.robot_contents[0][2]=255U;
    check(!dms_d1_resource_robot_drop(&m,&v,&c,&d,&w,&a,o,1), "negative template probability skips");
}

static void integrated_resources(void)
{
    static DmsD1ResourceSet s;
    DmsD1IntegratedChecks checks;
    const char *error;
    unsigned int i;
    unsigned char p[264], player[116];
    memset(&s,0,sizeof(s)); memset(p,0,sizeof(p)); memset(player,0,sizeof(player));
    s.basic.robots=24U; s.basic.models=1U; s.basic.weapons=30U; s.basic.powerups=28U;
    s.basic.model_submodels[0]=1U;
    s.basic.vclip_frames[0]=s.basic.vclip_frames[2]=s.basic.vclip_frames[10]=1U;
    s.basic.vclip_positive_time[0]=1U;
    s.bitmaps.vclip_pages_ok[10]=1U;
    s.powerups.vclip_blob_ok[0]=1U; s.morph_sound_ok=1U;
    for (i=0U; i<30U; ++i) {
        s.projectiles.row[i].render=s.projectiles.row[i].flash=255U;
        s.projectiles.row[i].shape_ok=s.projectiles.row[i].sound_ok=1U;
        s.projectiles.row[i].paging_ok=s.projectiles.picture_ok[i]=1U;
        if (i<24U) {
            s.actors.robot[i].exp1=s.actors.robot[i].exp2=254U;
            s.actors.robot[i].hit_sound_ok=s.actors.robot[i].death_sound_ok=1U;
        }
    }
    check(!dms_d1_resource_integrated_player(&s,player,0U), "all explicit player routes");
    s.projectiles.row[20].sound_ok=0U;
    error=dms_d1_resource_integrated_player(&s,player,0U);
    check(error && !strcmp(error,"player weapon sound"), "player spreadfire requested row");
    s.projectiles.row[20].sound_ok=1U;
    dms_d1_integrated_checks_init(&s,0U,&checks);
    check(!dms_d1_resource_robot_set(&s,&checks,1UL,0) && checks.robots==1UL &&
        !checks.morph, "single candidate without morph");
    check(!dms_d1_resource_robot_set(&s,&checks,1UL,0) && checks.robots==1UL,
        "same robot set idempotent");
    check(!dms_d1_resource_robot_set(&s,&checks,0UL,1) && checks.morph, "empty factory still morph");
    error=dms_d1_resource_robot_set(&s,&checks,1UL<<31U,0);
    check(error && !strcmp(error,"robot candidate id"), "factory bit 31 bounds");
    s.basic.boss_flags[23]=2U;
    dms_d1_integrated_checks_init(&s,0U,&checks);
    check(!dms_d1_resource_robot_set(&s,&checks,1UL<<23U,0) &&
        checks.robots==0x00dd9f03UL && checks.morph, "unique gate closure and morph");
    s.basic.boss_flags[8]=2U;
    dms_d1_integrated_checks_init(&s,0U,&checks);
    error=dms_d1_resource_robot_set(&s,&checks,1UL<<23U,0);
    check(error && !strcmp(error,"robot gate paging cycle"), "gate recursive dependency");
    s.basic.boss_flags[8]=0U;
    s.morph_sound_ok=0U;
    dms_d1_integrated_checks_init(&s,0U,&checks);
    error=dms_d1_resource_robot_set(&s,&checks,0UL,1);
    check(error && !strcmp(error,"robot morph sound"), "empty factory morph sound");
    s.morph_sound_ok=1U;
    p[4]=2U; p[86]=2U; p[87]=5U; p[88]=1U;
    check(!dms_d1_resource_integrated_contents(&s,&checks,p,1,0UL) &&
        checks.robots==(1UL<<5U), "contained robot shares checked mask");
    p[86]=7U; p[87]=13U;
    s.actors.pickup_sound_ok[13]=1U;
    error=dms_d1_resource_integrated_contents(&s,&checks,p,1,0UL);
    check(error && !strcmp(error,"explosion spawn pickup sound"), "substitute pickup sound");
    s.actors.pickup_sound_ok[22]=1U;
    check(!dms_d1_resource_integrated_contents(&s,&checks,p,1,0UL), "substitute pickup passed");
    check(!dms_d1_resource_integrated_contents(&s,&checks,p,0,0xffffffffUL), "inactive drop ignores force");
}

int main(void)
{
    DmsD1PigMetadata m;
    unsigned char o[264], w[24];
    memset(&m, 0, sizeof(m)); memset(o, 0, sizeof(o)); memset(w, 0, sizeof(w));
    player_weapon_routes();
    player_projectile_resources();
    wall_resource_actions();
    actor_resources();
    integrated_resources();
    explosion_spawn_indices();
    explosion_spawn_payloads();
    explosion_bitmap_consumers();
    explosion_contents();
    powerup_bitmap_consumers();
    powerup_expiry_consumers();
    life_death_consumers();
    smart_selectors();
    smart_creation();
    explosion_force();
    weapon_inner_models();
    explosion_models();
    explosion_union();
    m.robots = 24U; m.weapons = 30U; m.powerups = 28U; m.models = 78U; m.textures = 584U;
    m.vclip_frames[65] = 10U; m.vclip_positive_time[65] = 1U;
    m.wall_frames[25] = 7U; m.homing[15] = 1U;
    put32(m.wall_play_time[25], 7UL);
    put32(m.vclip_play_time[65], 1UL);
    m.weapon_vclip[14] = m.weapon_vclip[15] = 65U;
    m.model_submodels[77] = 4U;
    m.model_override_modes[77] = DMS_D1_OVERRIDE_PARTS | DMS_D1_OVERRIDE_WHOLE;
    o[4] = 255U; o[5] = 255U; o[12] = 1U;
    put32(o + 188U, 0xffffffffUL); check(dms_d1_resource_object(&m,o), "unused slot");
    o[4] = 2U; o[5] = 23U; put32(o + 188U,77UL); put32(o + 256U,0xffffffffUL);
    check(dms_d1_resource_object(&m,o), "robot model and no override");
    o[10] = 1U; m.robot_joint_min[23] = 4U;
    m.model_submodels[77] = 4U; m.model_submodels[76] = 5U; m.model_submodels[75] = 3U;
    check(dms_d1_resource_object(&m,o), "active AI exact minimum");
    put32(o + 188U,76UL); check(dms_d1_resource_object(&m,o), "different sufficient model");
    put32(o + 188U,75UL); check(!dms_d1_resource_object(&m,o), "insufficient saved model");
    o[10] = 0U; check(dms_d1_resource_object(&m,o), "inert robot exempt");
    o[10] = 1U; o[12] = 6U; check(dms_d1_resource_object(&m,o), "morph scope unchanged");
    o[12] = 0U; put32(o + 188U,0xffffffffUL); check(dms_d1_resource_object(&m,o), "inactive render union ignored");
    o[12] = 1U; put32(o + 188U,75UL); m.robot_joint_min[23] = 0U;
    check(dms_d1_resource_object(&m,o), "no animation joint requirement");
    o[10] = 0U; put32(o + 188U,77UL);
    o[5] = 24U; check(!dms_d1_resource_object(&m,o), "robot bound"); o[5] = 23U;
    put32(o + 188U,78UL); check(!dms_d1_resource_object(&m,o), "model bound");
    put32(o + 188U,77UL); put32(o + 256U,583UL); check(dms_d1_resource_object(&m,o), "texture upper bound");
    put32(o + 256U,584UL); check(!dms_d1_resource_object(&m,o), "texture out of range");
    put32(o + 256U,0UL); check(dms_d1_resource_object(&m,o), "texture zero is valid override");
    m.model_override_modes[77] = DMS_D1_OVERRIDE_PARTS;
    check(!dms_d1_resource_object(&m,o), "whole override cannot consume uninitialized LOD slots");
    put32(o + 252U,8UL); check(dms_d1_resource_object(&m,o), "valid part mask bypasses LOD");
    put32(o + 252U,15UL); check(dms_d1_resource_object(&m,o), "all four parts fit");
    put32(o + 252U,16UL); check(!dms_d1_resource_object(&m,o), "part mask beyond model");
    put32(o + 252U,0x80000000UL); check(!dms_d1_resource_object(&m,o), "negative part mask");
    put32(o + 252U,0xffffffffUL); check(!dms_d1_resource_object(&m,o), "all high bits rejected");
    put32(o + 252U,1UL); m.model_override_modes[77] = 0U;
    check(!dms_d1_resource_object(&m,o), "part override exceeds physical list");
    put32(o + 256U,0xffffffffUL);
    check(dms_d1_resource_object(&m,o), "without override no caller-list restriction");
    put32(o + 252U,16UL);
    check(!dms_d1_resource_object(&m,o), "normal separate draw also requires valid mask");
    o[12] = 0U; check(dms_d1_resource_object(&m,o), "inactive polygon mask ignored");
    o[12] = 1U; o[4] = 255U; check(dms_d1_resource_object(&m,o), "unused polygon mask ignored");
    o[4] = 2U; put32(o + 252U,0UL);
    m.model_override_modes[77] = DMS_D1_OVERRIDE_PARTS | DMS_D1_OVERRIDE_WHOLE;
    put32(o + 256U,0xffffffffUL); o[86]=7U; o[87]=28U; o[88]=1U;
    check(!dms_d1_resource_object(&m,o), "contained powerup bound");
    o[88]=255U; check(dms_d1_resource_object(&m,o), "negative contains count ignored");
    o[86]=2U; o[87]=24U; o[88]=1U; check(!dms_d1_resource_object(&m,o), "contained robot bound"); o[88]=0U;
    o[4]=5U; o[5]=15U; o[12]=7U; o[172]=93U; o[173]=1U;
    check(dms_d1_resource_object(&m,o), "homing stale slot 349");
    o[172]=94U; check(!dms_d1_resource_object(&m,o), "homing slot 350");
    o[172]=o[173]=255U; check(dms_d1_resource_object(&m,o), "homing sentinel");
    o[5]=14U; o[172]=0U; check(dms_d1_resource_object(&m,o), "nonhoming union ignored");
    o[5]=30U; check(!dms_d1_resource_object(&m,o), "weapon bound");
    o[4]=7U; o[5]=27U; o[12]=5U; put32(o+188U,65UL); o[196]=9U;
    check(dms_d1_resource_object(&m,o), "sparse defined clip");
    o[196]=10U; check(!dms_d1_resource_object(&m,o), "clip frame bound"); o[196]=0U;
    put32(o+188U,64UL); check(!dms_d1_resource_object(&m,o), "undefined clip");
    put32(o+188U,65UL); o[5]=28U; check(!dms_d1_resource_object(&m,o), "powerup bound");
    o[4]=1U; o[5]=65U; o[12]=2U; put32(o+188U,0xffffffffUL);
    check(dms_d1_resource_object(&m,o), "fireball uses id not union");
    o[5]=64U; check(!dms_d1_resource_object(&m,o), "undefined fireball clip");
    memset(o, 0, sizeof(o));
    o[4]=3U; o[5]=0U; o[10]=13U; o[12]=4U; m.powerups=0U;
    put32(o+188U,65UL); o[196]=9U;
    check(dms_d1_resource_object(&m,o), "hostage shares powerup animation, not powerup ID");
    o[12]=0U; check(dms_d1_resource_object(&m,o), "hidden active animation uses clip");
    m.vclip_positive_time[65]=0U;
    check(!dms_d1_resource_object(&m,o), "hidden animation requires positive duration");
    o[12]=4U; check(!dms_d1_resource_object(&m,o), "visible animation requires positive duration");
    o[10]=0U; check(dms_d1_resource_object(&m,o), "render-only clip need not advance");
    o[12]=0U; check(dms_d1_resource_object(&m,o), "inactive timing ignored");
    o[10]=13U; m.vclip_positive_time[65]=1U;
    check(dms_d1_resource_object(&m,o), "positive duration restored");
    put32(o+192U,0x80000000UL); check(!dms_d1_resource_object(&m,o), "timer signed minimum");
    put32(o+192U,0x80003332UL); check(!dms_d1_resource_object(&m,o), "timer one below safe bound");
    put32(o+192U,0x80003333UL); check(dms_d1_resource_object(&m,o), "timer at safe bound");
    put32(o+192U,0xffffffffUL); check(dms_d1_resource_object(&m,o), "negative timer allowed");
    put32(o+192U,0x7fffffffUL); check(dms_d1_resource_object(&m,o), "positive timer not capped");
    o[12]=4U; put32(o+192U,0x80000000UL);
    check(!dms_d1_resource_object(&m,o), "visible active timer underflow risk");
    o[10]=0U; check(dms_d1_resource_object(&m,o), "render-only timer ignored");
    o[4]=255U; o[10]=13U; check(dms_d1_resource_object(&m,o), "unused timer ignored");
    o[4]=3U; o[12]=0U; put32(o+192U,0UL);
    o[196]=255U; check(dms_d1_resource_object(&m,o), "hidden frame not a draw index");
    put32(o+188U,64UL); check(!dms_d1_resource_object(&m,o), "hidden undefined clip");
    put32(o+188U,70UL); check(!dms_d1_resource_object(&m,o), "hidden clip outside array");
    put32(o+188U,0xffffffffUL); check(!dms_d1_resource_object(&m,o), "hidden negative clip");
    o[10]=0U; check(dms_d1_resource_object(&m,o), "inactive control and render union ignored");
    o[4]=255U; o[10]=13U; check(dms_d1_resource_object(&m,o), "unused powerup control ignored");
    w[16]=2U; w[20]=25U; check(dms_d1_resource_wall(&m,w), "defined wall animation");
    w[20]=24U; check(!dms_d1_resource_wall(&m,w), "undefined wall animation");
    w[20]=255U; check(!dms_d1_resource_wall(&m,w), "invalid animated wall clip");
    w[16]=4U; check(dms_d1_resource_wall(&m,w), "open wall ignores clip");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
