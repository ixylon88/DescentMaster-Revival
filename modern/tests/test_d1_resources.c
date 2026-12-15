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

int main(void)
{
    DmsD1PigMetadata m;
    unsigned char o[264], w[24];
    memset(&m, 0, sizeof(m)); memset(o, 0, sizeof(o)); memset(w, 0, sizeof(w));
    explosion_spawn_indices();
    explosion_spawn_payloads();
    explosion_bitmap_consumers();
    explosion_contents();
    powerup_bitmap_consumers();
    powerup_expiry_consumers();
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
