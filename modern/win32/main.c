/* Read-only Win32 overview for the two independently decoded DGSS layouts.
   Classic Windows controls only; the shared ANSI C89 reader owns all parsing. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <stdio.h>
#include <string.h>

#include "../core/dms_probe.h"
#include "../core/dms_format.h"
#include "../core/dms_fields.h"
#include "../core/dms_fixed16.h"
#include "../core/dms_laser_labels.h"
#include "../core/dms_pilot_slots.h"
#include "dms_build_info.h"
#include "dms_save_copy.h"

/* This is the build target, not the detected host operating system.
   Keep it separate from the generated PR/commit provenance label. */
#if defined(DMS_TARGET_WIN9XNT4)
#define DMS_TARGET_LABEL "9x/NT4"
#elif defined(DMS_TARGET_W2K)
#define DMS_TARGET_LABEL "W2K"
#elif defined(DMS_TARGET_XP)
#define DMS_TARGET_LABEL "XP"
#elif defined(DMS_TARGET_MODERN)
#define DMS_TARGET_LABEL "Win10/11"
#else
#define DMS_TARGET_LABEL "unspecified"
#endif
#include "dms_pilot_discovery.h"

#if defined(_WIN64)
#error This target must be compiled for Win32 (x86).
#endif

#define DMS_WINDOW_CLASS "DmsEditorWin32"
#define DMS_BUTTON_OPEN 1001
#define DMS_BUTTON_INFO 1002
#define DMS_BUTTON_WEAPONS 1003
#define DMS_COMBO_LASER_EDITION 1004
#define DMS_COMBO_LASER_SELECTION 1018
#define DMS_EDIT_LIVES 1006
#define DMS_EDIT_ENERGY 1007
#define DMS_EDIT_SHIELDS 1008
#define DMS_EDIT_VULCAN_AMMO 1017
#define DMS_EDIT_SECONDARY_AMMO_START 1200
#define DMS_BUTTON_PILOT_PAGE 1009
#define DMS_BUTTON_PILOT_OPEN 1010
#define DMS_BUTTON_PILOT_SLOT_OPEN 1011
#define DMS_LIST_PILOT_SLOTS 1012
#define DMS_LIST_PILOTS 1013
#define DMS_BUTTON_SAVE_DIRECT 1014
#define DMS_BUTTON_OPEN_FILE 1015
#define DMS_BUTTON_RESTORE_BACKUP 1016
#define DMS_PRIMARY_CHECK_START 1100
#define DMS_SECONDARY_CHECK_START 1300
#define DMS_INVENTORY_CHECK_START 1400
#define DMS_BUTTON_PRIMARY_GAME_MAX 1501
#define DMS_BUTTON_PRIMARY_TYPE_MAX 1502
#define DMS_BUTTON_SECONDARY_GAME_MAX 1503
#define DMS_BUTTON_SECONDARY_TYPE_MAX 1504
#define DMS_COMBO_TIMED_INVULNERABLE 1505
#define DMS_COMBO_TIMED_CLOAKED 1506

#define DMS_DEFAULT_DPI 96
#define DMS_CLIENT_WIDTH 780
#define DMS_CLIENT_HEIGHT 490
#define DMS_PAGE_INFO 0
#define DMS_PAGE_WEAPONS 1
#define DMS_PAGE_PILOT 2
#define DMS_PAGE_COUNT 3
/* Controls are registered per page, including the additional
   ammunition status labels and preset buttons. Keep a checked limit
   so a failed control creation aborts startup instead of hiding bugs. */
#define DMS_PAGE_CONTROLS_MAX 128
#define DMS_INFO_COUNT 9
#define DMS_SHIP_COUNT 12
#define DMS_INVENTORY_COUNT 11

enum DmsInfoField {
    DMS_INFO_DESCRIPTION = 0,
    DMS_INFO_MISSION,
    DMS_INFO_GAME,
    DMS_INFO_PLAYER,
    DMS_INFO_LEVEL,
    DMS_INFO_PLAYER_LEVEL,
    DMS_INFO_SCORE,
    DMS_INFO_LEVEL_TIME,
    DMS_INFO_TOTAL_TIME
};

enum DmsShipField {
    DMS_SHIP_SHIELDS = 0,
    DMS_SHIP_ENERGY,
    DMS_SHIP_LIVES,
    DMS_SHIP_INVULNERABLE,
    DMS_SHIP_CLOAKED,
    DMS_SHIP_SELECTED_PRIMARY,
    DMS_SHIP_SELECTED_SECONDARY,
    DMS_SHIP_DIFFICULTY,
    DMS_SHIP_CHEATS,
    DMS_SHIP_TURBO,
    DMS_SHIP_AFTERBURNER_CHARGE,
    DMS_SHIP_OMEGA_CHARGE
};

static const char *const primary_names[DMS_MAX_WEAPONS] = {
    "Laser", "Vulcan cannon", "Spreadfire cannon", "Plasma cannon",
    "Fusion cannon", "Super laser", "Gauss cannon", "Helix cannon",
    "Phoenix cannon", "Omega cannon"
};

static const char *const secondary_names[DMS_MAX_WEAPONS] = {
    "Concussion", "Homing", "Proximity", "Smart missiles", "Mega",
    "Flash", "Guided", "Smart mines", "Mercury", "Earthshaker"
};

static const char *const inventory_names[DMS_INVENTORY_COUNT] = {
    "Invulnerable", "Cloaked", "Blue key", "Yellow key", "Red key",
    "Full map", "Quad lasers", "Ammo rack", "Energy converter",
    "Afterburner", "Headlights"
};

static const unsigned long inventory_masks[DMS_INVENTORY_COUNT] = {
    DMS_FLAG_INVULNERABLE, DMS_FLAG_CLOAKED, DMS_FLAG_BLUE_KEY,
    DMS_FLAG_GOLD_KEY, DMS_FLAG_RED_KEY, DMS_FLAG_FULL_MAP,
    DMS_FLAG_QUAD_LASERS, DMS_D2_FLAG_AMMO_RACK,
    DMS_D2_FLAG_CONVERTER, DMS_D2_FLAG_AFTERBURNER,
    DMS_D2_FLAG_HEADLIGHT
};

static HWND info_fields[DMS_INFO_COUNT];
static HWND ship_fields[DMS_SHIP_COUNT];
static HWND primary_fields[DMS_MAX_WEAPONS];
static HWND primary_name_controls[DMS_MAX_WEAPONS];
static HWND vulcan_ammo_control = NULL;
static HWND vulcan_shared_caption_control = NULL;
static HWND vulcan_raw_caption_control = NULL;
static HWND vulcan_game_caption_control = NULL;
static HWND vulcan_limit_caption_control = NULL;
static HWND secondary_limit_caption_control = NULL;
static HWND vulcan_game_value_control = NULL;
static HWND vulcan_game_warning_control = NULL;
static HWND secondary_fields[DMS_MAX_WEAPONS];
static HWND secondary_name_controls[DMS_MAX_WEAPONS];
static HWND secondary_ammo_controls[DMS_MAX_WEAPONS];
static HWND secondary_ammo_status[DMS_MAX_WEAPONS];
static HWND d2_bomb_safety_note = NULL;
static HWND ammo_preset_buttons[4];
static HWND inventory_fields[DMS_INVENTORY_COUNT];
static HWND inventory_name_controls[DMS_INVENTORY_COUNT];
static HWND laser_selection_control = NULL;
static HWND laser_level_caption_control = NULL;
static HWND laser_edition_control = NULL;
static DmsSaveFields displayed_fields;
static int has_displayed_fields = 0;
static HWND status_control = NULL;
static HWND file_control = NULL;
static HWND lives_edit_control = NULL;
static HWND energy_edit_control = NULL;
static HWND shields_edit_control = NULL;
static HWND restore_backup_button = NULL;
static HWND save_direct_button = NULL;
static int refreshing_values = 0;
static int save_in_progress = 0;

static int is_edit_dirty(void);
static void update_save_button(void);
static const char *primary_weapon_row_name(unsigned int index);
static void update_vulcan_game_preview(void);
static void update_secondary_ammo_hints(void);
static void format_ammo_limit(char text[32], unsigned int maximum,
                              int above_normal_max);
static int apply_ammo_preset(int secondary, int type_max);
static unsigned long collect_inventory_flags(void);
static int parse_laser_raw(unsigned int *value);
static void refresh_laser_choices(const DmsSaveFields *fields);
static void update_path_displays(void);
static void clear_pilot_context(void);
static char current_save_path[MAX_PATH];
static DmsPilotInfo selected_pilot;
static DmsPilotCatalog available_pilots;
static char selected_game_directory[MAX_PATH];
static HWND pilot_directory_control = NULL;
static HWND opened_save_control = NULL;
static HWND footer_folder_control = NULL;
static HWND footer_save_control = NULL;
static HWND footer_folder_label = NULL;
static HWND footer_save_label = NULL;
static HWND pilot_list_control = NULL;
static HWND pilot_list_label_control = NULL;
static HWND pilot_slots_label_control = NULL;
static int pilot_selected = 0;
static HWND pilot_slots_control = NULL;
static HWND pilot_slot_open_button = NULL;
static char pilot_slot_paths[DMS_PILOT_MAX_SLOTS][MAX_PATH];
static int pilot_slot_valid[DMS_PILOT_MAX_SLOTS];
static HWND page_controls[DMS_PAGE_COUNT][DMS_PAGE_CONTROLS_MAX];
static int page_control_count[DMS_PAGE_COUNT] = { 0, 0, 0 };
static HFONT ui_font = NULL;
static int system_dpi_x = DMS_DEFAULT_DPI;
static int system_dpi_y = DMS_DEFAULT_DPI;
static int active_page = DMS_PAGE_PILOT;

static int scale_x(int value)
{
    return MulDiv(value, system_dpi_x, DMS_DEFAULT_DPI);
}

static int scale_y(int value)
{
    return MulDiv(value, system_dpi_y, DMS_DEFAULT_DPI);
}

static void initialize_system_dpi(void)
{
    HDC screen = GetDC(NULL);

    if (screen != NULL) {
        int x = GetDeviceCaps(screen, LOGPIXELSX);
        int y = GetDeviceCaps(screen, LOGPIXELSY);

        if (x > 0) {
            system_dpi_x = x;
        }
        if (y > 0) {
            system_dpi_y = y;
        }
        ReleaseDC(NULL, screen);
    }
}

static HWND create_control(HWND window, const char *class_name,
                           const char *caption, DWORD style,
                           int x, int y, int width, int height,
                           HMENU identifier, int page)
{
    HWND control = CreateWindowA(
        class_name, caption, WS_CHILD | WS_VISIBLE | style,
        scale_x(x), scale_y(y), scale_x(width), scale_y(height),
        window, identifier, (HINSTANCE)GetModuleHandleA(NULL), NULL);

    if (control == NULL) {
        return NULL;
    }
    if (ui_font != NULL) {
        SendMessageA(control, WM_SETFONT, (WPARAM)ui_font, (LPARAM)TRUE);
    }
    if (page >= 0 && page < DMS_PAGE_COUNT) {
        if (page_control_count[page] >= DMS_PAGE_CONTROLS_MAX) {
            DestroyWindow(control);
            return NULL;
        }
        page_controls[page][page_control_count[page]++] = control;
        if (page != active_page) {
            ShowWindow(control, SW_HIDE);
        }
    }
    return control;
}

static HWND static_text(HWND window, const char *text,
                        int x, int y, int width, int page)
{
    return create_control(window, "STATIC", text, SS_LEFT,
                          x, y, width, 22, NULL, page);
}

/* Label names must stay on one line in the narrower inventory column.
   SS_LEFTNOWORDWRAP is supported by legacy Win32 static controls. */
static HWND static_text_single_line(HWND window, const char *text,
                                     int x, int y, int width, int page)
{
    return create_control(window, "STATIC", text, SS_LEFTNOWORDWRAP,
                          x, y, width, 22, NULL, page);
}

/* Full paths must never be silently truncated. Multiline readonly edits
   wrap long paths and allow the complete value to be selected/copied.
   Both the classic EDIT class and these styles work on Windows 95. */
static HWND path_text(HWND window, int x, int y, int width,
                      int height, int multiline, int page)
{
    DWORD style = ES_READONLY | WS_BORDER;
    if (multiline) {
        style |= ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL;
    } else {
        style |= ES_AUTOHSCROLL;
    }
    return create_control(window, "EDIT", "", style, x, y,
                          width, height, NULL, page);
}

static int create_info_row(HWND window, const char *caption, HWND *value,
                           int x, int y, int name_width, int total_width,
                           int page)
{
    HWND label = static_text(window, caption, x, y, name_width, page);

    *value = static_text(window, "-", x + name_width + 6,
                         y, total_width - name_width - 6, page);
    return label != NULL && *value != NULL;
}

static void select_page(int page)
{
    int i, p;
    if (page < 0 || page >= DMS_PAGE_COUNT) {
        return;
    }
    active_page = page;
    for (p = 0; p < DMS_PAGE_COUNT; ++p) {
        for (i = 0; i < page_control_count[p]; ++i) {
            ShowWindow(page_controls[p][i],
                       p == active_page ? SW_SHOW : SW_HIDE);
        }
    }
    update_path_displays();
}

static const char *mission_display_name(const DmsSaveFields *fields)
{
    if (fields->mission[0] != '\0') {
        return fields->mission;
    }
    if (fields->format == DMS_FORMAT_DESCENT1_SAVE) {
        return "Descent: First Strike (inferred)";
    }
    return "(empty in save)";
}

static void set_numeric(HWND control, long value)
{
    char text[48];
    sprintf(text, "%ld", value);
    SetWindowTextA(control, text);
}

static void set_selected_weapon(HWND control, unsigned int slot,
                                unsigned int count,
                                const char *const *names)
{
    char text[64];

    if (slot < count) {
        sprintf(text, "%u - %s", slot, names[slot]);
    } else {
        /* Preserve raw values even for edited or unusual save files. */
        sprintf(text, "%u (nonstandard)", slot);
    }
    SetWindowTextA(control, text);
}

static void set_toggle(HWND control, long value)
{
    char text[48];

    if (value == 0L) {
        SetWindowTextA(control, "Off (0)");
    } else if (value == 1L) {
        SetWindowTextA(control, "On (1)");
    } else {
        /* In the original C code any nonzero value is true.
           Keep the exact 32-bit bytes visible for investigation. */
        sprintf(text, "On (0x%08lX)",
                ((unsigned long)value) & 0xFFFFFFFFUL);
        SetWindowTextA(control, text);
    }
}

/* Both original D2 charges use 16.16 fixed point and nominally have a
   maximum of F1_0 (100%). Display out-of-range values without clamping. */
static void set_charge(HWND control, long raw_value)
{
    char text[48];
    double percent = (double)raw_value * (100.0 / 65536.0);

    sprintf(text, "%.1f%%", percent);
    SetWindowTextA(control, text);
}

static void clear_values(void)
{
    unsigned int i;

    refreshing_values = 1;
    has_displayed_fields = 0;

    for (i = 0U; i < DMS_INFO_COUNT; ++i) {
        SetWindowTextA(info_fields[i], "-");
    }
    for (i = 0U; i < DMS_SHIP_COUNT; ++i) {
        if (i == DMS_SHIP_INVULNERABLE || i == DMS_SHIP_CLOAKED) {
            SendMessageA(ship_fields[i], CB_RESETCONTENT, 0, 0);
            EnableWindow(ship_fields[i], FALSE);
        } else {
            SetWindowTextA(ship_fields[i], "-");
        }
    }
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        /* Standard Laser ownership has no editable checkbox. */
        if (primary_fields[i] != NULL) {
            SendMessageA(primary_fields[i], BM_SETCHECK, BST_UNCHECKED, 0);
            EnableWindow(primary_fields[i], FALSE);
        }
        if (primary_name_controls[i] != NULL) {
            SetWindowTextA(primary_name_controls[i],
                           primary_weapon_row_name(i));
        }
        SendMessageA(secondary_fields[i], BM_SETCHECK, BST_UNCHECKED, 0);
        EnableWindow(secondary_fields[i], FALSE);
        SetWindowTextA(secondary_ammo_controls[i], "");
        EnableWindow(secondary_ammo_controls[i], FALSE);
        SetWindowTextA(secondary_ammo_status[i], "");
    }
    SetWindowTextA(d2_bomb_safety_note, "");
    SetWindowTextA(vulcan_ammo_control, "");
    EnableWindow(vulcan_ammo_control, FALSE);
    SetWindowTextA(vulcan_game_value_control, "-");
    SetWindowTextA(vulcan_game_warning_control, "");
    for (i = 0U; i < DMS_INVENTORY_COUNT; ++i) {
        if (i < 2U) {
            SetWindowTextA(inventory_fields[i], "-");
        } else {
            SendMessageA(inventory_fields[i], BM_SETCHECK,
                         BST_UNCHECKED, 0);
            EnableWindow(inventory_fields[i], FALSE);
        }
    }
    SetWindowTextA(inventory_name_controls[DMS_INVENTORY_COUNT - 1U], "Headlights");
    for (i = 0U; i < 4U; ++i) {
        EnableWindow(ammo_preset_buttons[i], FALSE);
    }
    current_save_path[0] = '\0';
    update_path_displays();
    if (lives_edit_control != NULL) {
        SetWindowTextA(lives_edit_control, "");
    }
    if (energy_edit_control != NULL) {
        SetWindowTextA(energy_edit_control, "");
    }
    if (shields_edit_control != NULL) {
        SetWindowTextA(shields_edit_control, "");
    }
    if (restore_backup_button != NULL) {
        EnableWindow(restore_backup_button, FALSE);
    }
    SendMessageA(laser_selection_control, CB_RESETCONTENT, 0, 0);
    EnableWindow(laser_selection_control, FALSE);
    SendMessageA(laser_edition_control, CB_RESETCONTENT, 0, 0);
    EnableWindow(laser_edition_control, FALSE);
    if (save_direct_button != NULL) {
        EnableWindow(save_direct_button, FALSE);
    }
    refreshing_values = 0;
}

/* Timed invulnerability/cloak are shown read-only: their expiration
   fields must be handled explicitly before offering an edit. All
   persistent inventory checkboxes reflect exactly the stored flags. */
static void display_inventory(const DmsSaveFields *fields)
{
    unsigned int i;
    int d2 = fields->format == DMS_FORMAT_DESCENT2_SAVE;

    for (i = 0U; i < DMS_INVENTORY_COUNT; ++i) {
        if (i < 2U) {
            SetWindowTextA(inventory_fields[i],
                (fields->player_flags & inventory_masks[i]) != 0UL
                    ? "Yes" : "No");
            continue;
        }
        /* D1 bits 0x80/0x100 have *different* meanings from D2's
           ammo rack and converter. Never present them as D2 items. */
        if (!d2 && i >= 7U) {
            SendMessageA(inventory_fields[i], BM_SETCHECK,
                         BST_UNCHECKED, 0);
            EnableWindow(inventory_fields[i], FALSE);
            continue;
        }
        SendMessageA(inventory_fields[i], BM_SETCHECK,
            (fields->player_flags & inventory_masks[i]) != 0UL
                ? BST_CHECKED : BST_UNCHECKED, 0);
        EnableWindow(inventory_fields[i], TRUE);
    }
    /* The ON state is deliberately read-only. Display it beside the
       name, avoiding another narrow text column or line wrapping. */
    SetWindowTextA(inventory_name_controls[DMS_INVENTORY_COUNT - 1U],
        d2 ? ((fields->player_flags & DMS_D2_FLAG_HEADLIGHT_ON) != 0UL
                ? "Headlights (on)" : "Headlights (off)")
           : "Headlights");
}

/* Only the reference edition belongs on the pilot page. It changes
   descriptions, never D1/D2 save bytes or the selected raw laser level. */
static void refresh_laser_choices(const DmsSaveFields *fields)
{
    DmsLaserEdition edition;
    const char *name;
    char caption[100];
    LRESULT prior_selection;
    int choice;
    int d2;
    unsigned int index;
    unsigned int selected;
    LRESULT added;

    if (laser_selection_control == NULL || fields == NULL) {
        return;
    }
    d2 = fields->format == DMS_FORMAT_DESCENT2_SAVE;
    choice = (int)SendMessageA(laser_edition_control, CB_GETCURSEL, 0, 0);
    edition = choice == 0
            ? (d2 ? DMS_LASER_D2_DEMO : DMS_LASER_D1_SHAREWARE)
            : (d2 ? DMS_LASER_D2_REGISTERED : DMS_LASER_D1_REGISTERED);

    /* Changing the reference edition only replaces the descriptions.
       Preserve the selected RAW byte, never an ordinal in a sparse list.
       On loading another save, the empty combo falls back to its byte. */
    prior_selection = SendMessageA(laser_selection_control,
                                  CB_GETCURSEL, 0, 0);
    selected = prior_selection >= 0 && prior_selection <= 255
             ? (unsigned int)prior_selection : fields->laser_level;

    SendMessageA(laser_selection_control, CB_RESETCONTENT, 0, 0);
    for (index = 0U; index <= 255U; ++index) {
        name = dms_laser_name(edition, index);
        if (name == NULL) {
            sprintf(caption, "%u - (not listed)", index);
        } else if (!d2 && index == 7U &&
                   edition == DMS_LASER_D1_REGISTERED) {
            /* The tester reports a crash with this legacy entry.
               Warning only; retain the exact raw byte for round-trips. */
            sprintf(caption, "%u - %s (may crash)", index, name);
        } else {
            sprintf(caption, "%u - %s", index, name);
        }
        /* CBS_SORT is not set: the raw number MUST equal the actual
           Win32 combobox index, including gaps in the reference list. */
        added = SendMessageA(laser_selection_control, CB_ADDSTRING, 0,
                             (LPARAM)caption);
        if (added < 0 || added != (LRESULT)index) {
            SendMessageA(laser_selection_control, CB_RESETCONTENT, 0, 0);
            EnableWindow(laser_selection_control, FALSE);
            return;
        }
    }
    SendMessageA(laser_selection_control, CB_SETCURSEL,
                 (WPARAM)selected, 0);
    EnableWindow(laser_selection_control, TRUE);
}

static void select_laser_edition(const DmsSaveFields *fields)
{
    int d2 = fields->format == DMS_FORMAT_DESCENT2_SAVE;
    DmsSaveEditionHint hint = dms_infer_save_edition(fields);

    SendMessageA(laser_edition_control, CB_RESETCONTENT, 0, 0);
    SendMessageA(laser_edition_control, CB_ADDSTRING, 0,
                 (LPARAM)(d2 ? "Descent II Demo" : "Descent I Shareware"));
    SendMessageA(laser_edition_control, CB_ADDSTRING, 0,
                 (LPARAM)(d2 ? "Descent II Registered" : "Descent I Registered"));
    SendMessageA(laser_edition_control, CB_SETCURSEL,
                 hint == DMS_SAVE_EDITION_D2_DEMO_MISSION ? 0U : 1U, 0);
    EnableWindow(laser_edition_control, TRUE);
    refresh_laser_choices(fields);
}

/* Shared-ammo markers are part of the static weapon-row captions, not
   added only after loading a save. The Game / ship names stay unchanged. */
static const char *primary_weapon_row_name(unsigned int index)
{
    if (index == 1U) {
        return "Vulcan cannon (*)";
    }
    if (index == DMS_D2_SUPER_LASER_SLOT) {
        return "Super laser (level)";
    }
    if (index == 6U) {
        return "Gauss cannon (*)";
    }
    return primary_names[index];
}

/* The selected primary cannot be deselected. Show that next to the
   specific weapon, not on a permanently hard-coded Vulcan label. */
static void set_primary_caption(unsigned int index, int selected)
{
    const char *name = primary_weapon_row_name(index);
    const char *shared = (index == 1U || index == 6U) ? " (*)" : "";
    const char *cannon;
    char short_name[48];
    char caption[80];
    HDC dc;
    HFONT previous = NULL;
    SIZE extent;
    RECT bounds;
    int fits = 0;
    size_t length;

    if (!selected || index == DMS_D2_SUPER_LASER_SLOT) {
        /* The Super Laser is a level-based upgrade, not a separately
           selected gun; never annotate its internal slot as primary.
           Static labels already contain the shared-ammo marker so it is
           visible before Load and remains present after Clear. */
        SetWindowTextA(primary_name_controls[index], name);
        return;
    }

    /* Abbreviate "... cannon" only for the annotated selected row,
       retaining the normal full weapon name otherwise. */
    cannon = strstr(name, " cannon");
    length = cannon != NULL ? (size_t)(cannon - name) : strlen(name);
    if (length >= sizeof(short_name)) {
        length = sizeof(short_name) - 1U;
    }
    memcpy(short_name, name, length);
    short_name[length] = '\0';

    sprintf(caption, "%s (primary weapon)%s", short_name, shared);
    dc = GetDC(primary_name_controls[index]);
    if (dc != NULL) {
        if (ui_font != NULL) {
            previous = (HFONT)SelectObject(dc, ui_font);
        }
        if (GetClientRect(primary_name_controls[index], &bounds) &&
            GetTextExtentPoint32A(dc, caption, (int)strlen(caption), &extent)) {
            fits = extent.cx <= bounds.right - bounds.left - scale_x(2);
        }
        if (previous != NULL) {
            SelectObject(dc, previous);
        }
        ReleaseDC(primary_name_controls[index], dc);
    }

    if (!fits) {
        /* Keep the meaning: the *primary* is locked. If even this is
           too wide, a short P marker is used for long weapon names. */
        sprintf(caption, "%s (primary)%s", short_name, shared);
        dc = GetDC(primary_name_controls[index]);
        if (dc != NULL) {
            previous = ui_font != NULL
                     ? (HFONT)SelectObject(dc, ui_font) : NULL;
            if (GetClientRect(primary_name_controls[index], &bounds) &&
                GetTextExtentPoint32A(dc, caption,
                                      (int)strlen(caption), &extent) &&
                extent.cx > bounds.right - bounds.left - scale_x(2)) {
                sprintf(caption, "%s (P)%s", short_name, shared);
            }
            if (previous != NULL) {
                SelectObject(dc, previous);
            }
            ReleaseDC(primary_name_controls[index], dc);
        }
    }
    SetWindowTextA(primary_name_controls[index], caption);
}

static void display_weapon_values(const DmsSaveFields *fields)
{
    unsigned int i;
    char label[72];

    /* One directly numbered drop-down: reference number and saved raw
       byte agree exactly; no separate textbox or duplicate caption. */
    select_laser_edition(fields);

    /* Raw laser choice and selected primary ownership are different fields.
       Standard Laser ownership stays in the saved mask without a checkbox. */
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        int available = i < fields->weapon_count;
        int owned = available &&
                    (fields->primary_weapon_flags & (1U << i)) != 0U;
        int locked = i == 0U || i == fields->selected_primary_weapon ||
                     (fields->format == DMS_FORMAT_DESCENT2_SAVE &&
                      i == DMS_D2_SUPER_LASER_SLOT);

        if (primary_fields[i] != NULL) {
            SendMessageA(primary_fields[i], BM_SETCHECK,
                         owned ? BST_CHECKED : BST_UNCHECKED, 0);
            EnableWindow(primary_fields[i], available && !locked);
        }
        if (primary_name_controls[i] != NULL) {
            set_primary_caption(i, available &&
                                i == fields->selected_primary_weapon);
        }
        if (!available) {
            SendMessageA(secondary_fields[i], BM_SETCHECK,
                         BST_UNCHECKED, 0);
            EnableWindow(secondary_fields[i], FALSE);
            SetWindowTextA(secondary_ammo_controls[i], "");
            EnableWindow(secondary_ammo_controls[i], FALSE);
            continue;
        }
        SendMessageA(secondary_fields[i], BM_SETCHECK,
                     (fields->secondary_weapon_flags & (1U << i))
                         ? BST_CHECKED : BST_UNCHECKED, 0);
        /* The equipped secondary cannot be removed while selected. */
        EnableWindow(secondary_fields[i],
                     i != fields->selected_secondary_weapon);
        sprintf(label, "%u", fields->secondary_ammo[i]);
        SetWindowTextA(secondary_ammo_controls[i], label);
        EnableWindow(secondary_ammo_controls[i], TRUE);
    }
    /* Always display the exact raw u16 save-file value in the editor.
       The original game's scaled HUD value is a separate read-only
       preview below it, never parsed back into the saved bytes. */
    sprintf(label, "%u", fields->primary_ammo[1]);
    SetWindowTextA(vulcan_ammo_control, label);
    EnableWindow(vulcan_ammo_control, TRUE);
    /* Initialize the Ammo Rack checkbox before calculating its
       format/equipment-specific maximum; no stale state on reload. */
    display_inventory(fields);
    SetWindowTextA(d2_bomb_safety_note,
        fields->format == DMS_FORMAT_DESCENT2_SAVE
          ? "D2 bombs: max 99 (memory safety)" : "");
    update_vulcan_game_preview();
    update_secondary_ammo_hints();
}

/* An existing unusual timestamp must survive unchanged unless the user
   selects an explicit action. An unknown remaining time is NOT reported
   as a definite number of seconds. Both controls default to Keep. */
static void display_timed_effect(HWND combo, const DmsSaveFields *fields,
                                 unsigned long flag, long start_raw)
{
    unsigned int remaining;
    char caption[48];

    if ((fields->player_flags & flag) == 0UL) {
        strcpy(caption, "Keep (off)");
    } else if (dms_effect_remaining_seconds(
                   fields->game_time_raw, start_raw, &remaining)) {
        sprintf(caption, "Keep (~%u s)", remaining);
    } else {
        strcpy(caption, "Keep (on, time ?)");
    }

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)caption);
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"Turn off");
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"Renew 30 s");
    SendMessageA(combo, CB_SETCURSEL, 0, 0);
    EnableWindow(combo, TRUE);
}

static void display_save_fields(const DmsSaveFields *fields)
{
    char duration[72];

    SetWindowTextA(info_fields[DMS_INFO_DESCRIPTION], fields->description);
    SetWindowTextA(info_fields[DMS_INFO_MISSION], mission_display_name(fields));
    /* Source evidence gives an edition hint, not a dedicated magic number.
       The user can still override the reference-list selection. */
    {
        DmsSaveEditionHint hint = dms_infer_save_edition(fields);
        const char *edition_text;

        if (hint == DMS_SAVE_EDITION_D1_REGISTERED_STYLE) {
            edition_text = "Descent I v7 (registered-style)";
        } else if (hint == DMS_SAVE_EDITION_D2_DEMO_MISSION) {
            edition_text = "Descent II v22 (demo mission)";
        } else if (hint == DMS_SAVE_EDITION_D2_REGISTERED_FOOTER) {
            edition_text = "Descent II v22 (registered-like)";
        } else {
            edition_text = "Descent II v22 (edition unknown)";
        }
        SetWindowTextA(info_fields[DMS_INFO_GAME], edition_text);
    }
    SetWindowTextA(info_fields[DMS_INFO_PLAYER], fields->callsign);
    set_numeric(info_fields[DMS_INFO_LEVEL], fields->current_level);
    set_numeric(info_fields[DMS_INFO_PLAYER_LEVEL],
                (long)fields->player_level);
    set_numeric(info_fields[DMS_INFO_SCORE], fields->score);

    sprintf(duration, "%.0f s + %u h",
            fields->time_level_seconds, fields->hours_level);
    SetWindowTextA(info_fields[DMS_INFO_LEVEL_TIME], duration);

    sprintf(duration, "%.0f s + %u h",
            fields->time_total_seconds, fields->hours_total);
    SetWindowTextA(info_fields[DMS_INFO_TOTAL_TIME], duration);

    /* The values are edited in place. Source raw bits are formatted
       with five decimal digits to prevent rounding on an unchanged save. */
    {
        char energy_text[40];
        char shields_text[40];
        if (dms_format_fixed16(fields->energy_raw, energy_text,
                               sizeof(energy_text)) &&
            dms_format_fixed16(fields->shields_raw, shields_text,
                               sizeof(shields_text))) {
            SetWindowTextA(energy_edit_control, energy_text);
            SetWindowTextA(shields_edit_control, shields_text);
        }
        set_numeric(lives_edit_control, (long)fields->lives);
    }

    display_timed_effect(ship_fields[DMS_SHIP_INVULNERABLE], fields,
                         DMS_FLAG_INVULNERABLE,
                         fields->invulnerable_time_raw);
    display_timed_effect(ship_fields[DMS_SHIP_CLOAKED], fields,
                         DMS_FLAG_CLOAKED, fields->cloak_time_raw);

    set_selected_weapon(ship_fields[DMS_SHIP_SELECTED_PRIMARY],
                        fields->selected_primary_weapon,
                        fields->weapon_count, primary_names);
    set_selected_weapon(ship_fields[DMS_SHIP_SELECTED_SECONDARY],
                        fields->selected_secondary_weapon,
                        fields->weapon_count, secondary_names);
    set_numeric(ship_fields[DMS_SHIP_DIFFICULTY],
                fields->difficulty_level);
    set_toggle(ship_fields[DMS_SHIP_CHEATS], fields->cheats_enabled);
    if (fields->format == DMS_FORMAT_DESCENT1_SAVE) {
        set_toggle(ship_fields[DMS_SHIP_TURBO], fields->game_turbo_mode);
    } else {
        SetWindowTextA(ship_fields[DMS_SHIP_TURBO], "(D1 only)");
    }

    if (fields->format == DMS_FORMAT_DESCENT2_SAVE &&
        fields->has_d2_charge_data) {
        set_charge(ship_fields[DMS_SHIP_AFTERBURNER_CHARGE],
                   fields->afterburner_charge_raw);
        set_charge(ship_fields[DMS_SHIP_OMEGA_CHARGE],
                   fields->omega_charge_raw);
    } else {
        const char *note = fields->format == DMS_FORMAT_DESCENT1_SAVE
                         ? "(D2 only)" : "(unverified footer)";
        SetWindowTextA(ship_fields[DMS_SHIP_AFTERBURNER_CHARGE], note);
        SetWindowTextA(ship_fields[DMS_SHIP_OMEGA_CHARGE], note);
    }

    display_weapon_values(fields);
}

static const char *base_name(const char *path)
{
    const char *part = path;
    const char *slash = strrchr(path, '/');
    const char *backslash = strrchr(path, '\\');

    if (slash != NULL) {
        part = slash + 1;
    }
    if (backslash != NULL && backslash >= part) {
        part = backslash + 1;
    }
    return part;
}

/* Load any path selected explicitly or through the pilot slot browser.
   The source remains the only editable input; writes still create NEW files. */
static void load_save_path(const char *file_name)
{
    char message[360];
    DmsProbeResult probe;
    DmsProbeStatus probe_status;
    DmsFormatKind kind;
    DmsSaveFields fields;
    DmsFieldsStatus field_status;
    unsigned long version;

    if (has_displayed_fields && !save_in_progress &&
        lstrcmpiA(current_save_path, file_name) != 0 &&
        is_edit_dirty() &&
        MessageBoxA(GetActiveWindow(),
            "Unsaved edits will be discarded. Open another save?",
            "Unsaved changes", MB_YESNO | MB_ICONEXCLAMATION) != IDYES) {
        return;
    }

    clear_values();
    SetWindowTextA(file_control, base_name(file_name));

    probe_status = dms_probe_file(file_name, &probe);
    if (probe_status != DMS_PROBE_OK) {
        SetWindowTextA(status_control, dms_probe_status_text(probe_status));
        return;
    }

    kind = dms_identify_format(&probe, &version);
    if (kind != DMS_FORMAT_DESCENT1_SAVE &&
        kind != DMS_FORMAT_DESCENT2_SAVE) {
        sprintf(message, "%s (version %lu, %lu bytes).\r\n"
                         "Not a supported DGSS single-player save.",
                dms_format_kind_name(kind), version, probe.file_size);
        SetWindowTextA(status_control, message);
        return;
    }

    field_status = dms_read_save_fields(file_name, &fields);
    if (field_status != DMS_FIELDS_OK) {
        sprintf(message, "%s: %s.\r\n"
                         "The file was not modified.",
                dms_format_kind_name(kind),
                dms_fields_status_text(field_status));
        SetWindowTextA(status_control, message);
        return;
    }

    /* Format/version is a file property, not a tab property.
       Show it beside the save name in the shared window header only
       after the complete supported save record was validated. */
    sprintf(message, "%s  |  DGSS v%lu (%s)",
            base_name(file_name), version,
            fields.format == DMS_FORMAT_DESCENT1_SAVE
                ? "Descent I" : "Descent II");
    SetWindowTextA(file_control, message);

    displayed_fields = fields;
    has_displayed_fields = 1;
    strcpy(current_save_path, file_name);
    update_path_displays();
    EnableWindow(restore_backup_button, TRUE);
    refreshing_values = 1;
    display_save_fields(&fields);
    refreshing_values = 0;
    update_save_button();
    sprintf(message, "%s  |  %lu bytes  |  %u+%u weapon slots\r\n"
                     "Edit fields, then Save with a verified UTC backup. Unsupported formats remain read-only.",
            dms_format_kind_name(fields.format), probe.file_size,
            fields.weapon_count, fields.weapon_count);
    SetWindowTextA(status_control, message);
}

static void show_file_dialog(HWND window)
{
    OPENFILENAMEA dialog;
    char file_name[MAX_PATH];

    memset(&dialog, 0, sizeof(dialog));
    memset(file_name, 0, sizeof(file_name));
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window;
    dialog.lpstrFilter = "Descent saves (*.sg?;*.mg?)\0*.sg?;*.mg?\0"
                         "All files (*.*)\0*.*\0\0";
    dialog.lpstrFile = file_name;
    dialog.nMaxFile = sizeof(file_name);
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

    if (!GetOpenFileNameA(&dialog)) {
        if (CommDlgExtendedError() != 0U) {
            SetWindowTextA(status_control, "Cannot open the file dialog.");
        }
        return;
    }
    /* The dialog is for a standalone save, not a pilot's selected slot.
       Only reset the context after a successful load; cancellation,
       rejection of dirty edits and unsupported files leave it alone. */
    if (has_displayed_fields &&
        lstrcmpiA(current_save_path, file_name) == 0 &&
        is_edit_dirty() &&
        MessageBoxA(window,
            "Reloading this file discards the current unsaved edits. Continue?",
            "Unsaved changes", MB_YESNO | MB_ICONEXCLAMATION |
            MB_DEFBUTTON2) != IDYES) {
        return;
    }
    load_save_path(file_name);
    if (has_displayed_fields &&
        lstrcmpiA(current_save_path, file_name) == 0) {
        clear_pilot_context();
    }
}

static int create_info_page(HWND window)
{
    static const char *const labels[DMS_INFO_COUNT] = {
        "Save description:", "Mission:", "Game:", "Player:",
        "Current level:", "Player level:", "Score:",
        "Time in level:", "Time in game:"
    };
    static const char *const ship_labels[DMS_SHIP_COUNT] = {
        "Shields:", "Energy:", "Lives (total):", "Invulnerable:", "Cloaked:",
        "Primary slot:", "Secondary slot:", "Difficulty:", "Cheats:",
        "Turbo (D1):", "Afterburner:", "Omega charge:"
    };
    int i;

    if (create_control(window, "BUTTON", "Game information", BS_GROUPBOX,
                       16, 106, 430, 343, NULL, DMS_PAGE_INFO) == NULL ||
        create_control(window, "BUTTON", "Game / ship settings", BS_GROUPBOX,
                       460, 106, 304, 343, NULL, DMS_PAGE_INFO) == NULL) {
        return 0;
    }
    for (i = 0; i < DMS_INFO_COUNT; ++i) {
        if (!create_info_row(window, labels[i], &info_fields[i],
                             31, 135 + i * 30, 117, 400,
                             DMS_PAGE_INFO)) {
            return 0;
        }
    }
    for (i = 0; i < DMS_SHIP_COUNT; ++i) {
        int y = 135 + i * 26;

        if (i <= DMS_SHIP_LIVES) {
            DWORD style = WS_BORDER | ES_AUTOHSCROLL;
            HMENU id;
            HWND label = static_text(window, ship_labels[i], 475, y,
                                     119, DMS_PAGE_INFO);

            if (i == DMS_SHIP_LIVES) {
                style |= ES_NUMBER;
                id = (HMENU)DMS_EDIT_LIVES;
            } else if (i == DMS_SHIP_ENERGY) {
                id = (HMENU)DMS_EDIT_ENERGY;
            } else {
                id = (HMENU)DMS_EDIT_SHIELDS;
            }
            ship_fields[i] = create_control(window, "EDIT", "", style,
                                            600, y, 150, 24, id,
                                            DMS_PAGE_INFO);
            if (label == NULL || ship_fields[i] == NULL) {
                return 0;
            }
            if (i == DMS_SHIP_LIVES) {
                lives_edit_control = ship_fields[i];
            } else if (i == DMS_SHIP_ENERGY) {
                energy_edit_control = ship_fields[i];
            } else {
                shields_edit_control = ship_fields[i];
            }
        } else if (i == DMS_SHIP_INVULNERABLE ||
                   i == DMS_SHIP_CLOAKED) {
            if (static_text(window, ship_labels[i], 475, y, 119,
                            DMS_PAGE_INFO) == NULL) {
                return 0;
            }
            ship_fields[i] = create_control(
                window, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
                600, y, 150, 112,
                (HMENU)(i == DMS_SHIP_INVULNERABLE
                        ? DMS_COMBO_TIMED_INVULNERABLE
                        : DMS_COMBO_TIMED_CLOAKED),
                DMS_PAGE_INFO);
            if (ship_fields[i] == NULL) {
                return 0;
            }
            EnableWindow(ship_fields[i], FALSE);
        } else if (!create_info_row(window, ship_labels[i],
                                    &ship_fields[i], 475, y, 119, 276,
                                    DMS_PAGE_INFO)) {
            return 0;
        }
    }

    if (lives_edit_control == NULL || energy_edit_control == NULL ||
        shields_edit_control == NULL) {
        return 0;
    }
    return 1;
}

static int create_weapons_page(HWND window)
{
    unsigned int i;
    int y;

    /* Three nonoverlapping columns in the original 780 px client area.
       Narrower inventory rows use one-line labels; the recovered space
       lets every missile show its own max/invalid status. */
    if (create_control(window, "BUTTON", "Primary weapons", BS_GROUPBOX,
                       16, 106, 265, 343, NULL, DMS_PAGE_WEAPONS) == NULL ||
        create_control(window, "BUTTON", "Secondary weapons", BS_GROUPBOX,
                       288, 106, 276, 343, NULL, DMS_PAGE_WEAPONS) == NULL ||
        create_control(window, "BUTTON", "Item inventory", BS_GROUPBOX,
                       571, 106, 193, 343, NULL, DMS_PAGE_WEAPONS) == NULL) {
        return 0;
    }

    /* Keep the actual caption control for DPI-aware alignment tests. */
    laser_level_caption_control = static_text_single_line(
        window, "Laser level", 32, 133, 72, DMS_PAGE_WEAPONS);
    if (laser_level_caption_control == NULL) {
        return 0;
    }
    laser_selection_control = create_control(
        window, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
        106, 131, 150, 235, (HMENU)DMS_COMBO_LASER_SELECTION,
        DMS_PAGE_WEAPONS);
    if (laser_selection_control == NULL) {
        return 0;
    }
    /* Widen the CLOSED control and its popup equally by half the
       native scrollbar width. Use physical pixels throughout to avoid
       double DPI scaling; keep the original position and popup height. */
    {
        RECT bounds;
        int extra = GetSystemMetrics(SM_CXVSCROLL) / 2;
        int widened;

        if (!GetWindowRect(laser_selection_control, &bounds)) {
            return 0;
        }
        widened = bounds.right - bounds.left + extra;
        if (!SetWindowPos(laser_selection_control, NULL, 0, 0,
                          widened, bounds.bottom - bounds.top,
                          SWP_NOMOVE | SWP_NOZORDER |
                          SWP_NOACTIVATE) ||
            SendMessageA(laser_selection_control, CB_SETDROPPEDWIDTH,
                         (WPARAM)widened, 0) == CB_ERR) {
            return 0;
        }
    }
    EnableWindow(laser_selection_control, FALSE);

    if (static_text(window, "Flag", 390, 127, 22,
                    DMS_PAGE_WEAPONS) == NULL ||
        static_text(window, "Ammo", 415, 127, 50,
                    DMS_PAGE_WEAPONS) == NULL ||
        (secondary_limit_caption_control = static_text_single_line(
             window, "Limit", 470, 127, 90,
             DMS_PAGE_WEAPONS)) == NULL) {
        return 0;
    }
    /* Read-only limit headings are subdued, unlike editable ammo fields. */
    EnableWindow(secondary_limit_caption_control, FALSE);

    /* Start just below the closed laser selector. Using 19-pixel primary
       rows moves free space to the intentional gap before shared ammo;
       secondary rows stay at 25 pixels for the complete D2 weapon list. */
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        HWND name;
        HWND secondary_name;
        int second_y = 153 + (int)i * 25;

        /* The mandatory base Laser (slot 0) already has its own
           raw-level selector above. Omit the entire duplicate row.
           Preserve slot 0 in the original ownership mask. */
        name = NULL;
        primary_name_controls[i] = NULL;
        primary_fields[i] = NULL;
        if (i != 0U) {
            y = 163 + ((int)i - 1) * 19;
            name = create_control(
                window, "STATIC", primary_weapon_row_name(i), SS_LEFTNOWORDWRAP,
                32, y, 169, 19, NULL, DMS_PAGE_WEAPONS);
            primary_name_controls[i] = name;
            primary_fields[i] = create_control(
                window, "BUTTON", "", BS_AUTOCHECKBOX,
                205, y, 20, 19, (HMENU)(DMS_PRIMARY_CHECK_START + i),
                DMS_PAGE_WEAPONS);
        }

        secondary_name = static_text_single_line(
            window, secondary_names[i], 304, second_y, 82,
            DMS_PAGE_WEAPONS);
        secondary_name_controls[i] = secondary_name;
        secondary_fields[i] = create_control(
            window, "BUTTON", "", BS_AUTOCHECKBOX,
            391, second_y + 1, 20, 20,
            (HMENU)(DMS_SECONDARY_CHECK_START + i),
            DMS_PAGE_WEAPONS);
        secondary_ammo_controls[i] = create_control(
            window, "EDIT", "", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL,
            415, second_y, 50, 22,
            (HMENU)(DMS_EDIT_SECONDARY_AMMO_START + i),
            DMS_PAGE_WEAPONS);
        secondary_ammo_status[i] = static_text_single_line(
            window, "", 470, second_y, 90, DMS_PAGE_WEAPONS);

        if ((i != 0U &&
             (name == NULL || primary_fields[i] == NULL)) ||
            secondary_name == NULL || secondary_fields[i] == NULL ||
            secondary_ammo_controls[i] == NULL ||
            secondary_ammo_status[i] == NULL) {
            return 0;
        }
        if (primary_fields[i] != NULL) {
            EnableWindow(primary_fields[i], FALSE);
        }
        EnableWindow(secondary_fields[i], FALSE);
        EnableWindow(secondary_ammo_controls[i], FALSE);
    }

    /* Both primary guns share the same stored raw u16 ammunition. The
       ASCII (*) marker is legible with Win9x fonts and also appears on
       both weapon rows. Put the requested gap after the last weapon. */
    vulcan_shared_caption_control = create_control(
        window, "STATIC", "(*) Vulcan/Gauss", SS_LEFTNOWORDWRAP,
        32, 350, 190, 20, NULL, DMS_PAGE_WEAPONS);
    vulcan_raw_caption_control = create_control(
        window, "STATIC", "Raw", SS_LEFTNOWORDWRAP,
        32, 373, 50, 16, NULL, DMS_PAGE_WEAPONS);
    vulcan_game_caption_control = create_control(
        window, "STATIC", "In game", SS_LEFTNOWORDWRAP,
        92, 373, 70, 16, NULL, DMS_PAGE_WEAPONS);
    vulcan_limit_caption_control = create_control(
        window, "STATIC", "Limit", SS_LEFTNOWORDWRAP,
        169, 373, 100, 16, NULL, DMS_PAGE_WEAPONS);
    vulcan_ammo_control = create_control(
        window, "EDIT", "", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL,
        32, 392, 50, 22, (HMENU)DMS_EDIT_VULCAN_AMMO,
        DMS_PAGE_WEAPONS);
    /* The native edit box insets its text; align both read-only values
       with the same baseline and allow the entire maximum in the hint. */
    vulcan_game_value_control = static_text_single_line(
        window, "-", 92, 394, 70, DMS_PAGE_WEAPONS);
    vulcan_game_warning_control = static_text_single_line(
        window, "", 169, 394, 100, DMS_PAGE_WEAPONS);
    if (vulcan_shared_caption_control == NULL ||
        vulcan_raw_caption_control == NULL ||
        vulcan_game_caption_control == NULL ||
        vulcan_limit_caption_control == NULL ||
        vulcan_ammo_control == NULL ||
        vulcan_game_value_control == NULL ||
        vulcan_game_warning_control == NULL) {
        return 0;
    }
    EnableWindow(vulcan_ammo_control, FALSE);
    EnableWindow(vulcan_limit_caption_control, FALSE);

    /* Original D2 show_bomb_count uses char txt[5] with "B:%02d".
       Explain the safety exception directly below the ammo list. */
    d2_bomb_safety_note = create_control(
        window, "STATIC", "", SS_LEFTNOWORDWRAP,
        300, 400, 256, 16, NULL, DMS_PAGE_WEAPONS);
    if (d2_bomb_safety_note == NULL) {
        return 0;
    }

    /* Two actions per group, never an immediate file write. */
    ammo_preset_buttons[0] = create_control(
        window, "BUTTON", "Game max", BS_PUSHBUTTON,
        29, 418, 106, 24, (HMENU)DMS_BUTTON_PRIMARY_GAME_MAX,
        DMS_PAGE_WEAPONS);
    ammo_preset_buttons[1] = create_control(
        window, "BUTTON", "Type max", BS_PUSHBUTTON,
        142, 418, 106, 24, (HMENU)DMS_BUTTON_PRIMARY_TYPE_MAX,
        DMS_PAGE_WEAPONS);
    ammo_preset_buttons[2] = create_control(
        window, "BUTTON", "Game max", BS_PUSHBUTTON,
        300, 418, 112, 24, (HMENU)DMS_BUTTON_SECONDARY_GAME_MAX,
        DMS_PAGE_WEAPONS);
    ammo_preset_buttons[3] = create_control(
        window, "BUTTON", "Type max", BS_PUSHBUTTON,
        427, 418, 112, 24, (HMENU)DMS_BUTTON_SECONDARY_TYPE_MAX,
        DMS_PAGE_WEAPONS);
    for (i = 0U; i < 4U; ++i) {
        if (ammo_preset_buttons[i] == NULL) {
            return 0;
        }
        EnableWindow(ammo_preset_buttons[i], FALSE);
    }

    for (i = 0U; i < DMS_INVENTORY_COUNT; ++i) {
        int row_y = 133 + (int)i * 26;
        HWND name = static_text_single_line(
            window, inventory_names[i], 587, row_y, 135,
            DMS_PAGE_WEAPONS);

        inventory_name_controls[i] = name;
        if (i < 2U) {
            inventory_fields[i] = static_text_single_line(
                window, "-", 725, row_y, 32, DMS_PAGE_WEAPONS);
        } else {
            inventory_fields[i] = create_control(
                window, "BUTTON", "", BS_AUTOCHECKBOX,
                728, row_y, 22, 22,
                (HMENU)(DMS_INVENTORY_CHECK_START + i),
                DMS_PAGE_WEAPONS);
        }
        if (name == NULL || inventory_fields[i] == NULL) {
            return 0;
        }
        if (i >= 2U) {
            EnableWindow(inventory_fields[i], FALSE);
        }
    }
    return static_text_single_line(window, "Timed: Game / ship tab",
                                   583, 423, 171,
                                   DMS_PAGE_WEAPONS) != NULL;
}

/* CI smoke-test the *real* inventory label widths, not just a
   successful CreateWindowA. A single-line label must fit completely
   at the current font and DPI. The headlight label includes ON/OFF. */
static int single_line_label_fits(HWND control, const char *caption)
{
    RECT bounds;
    SIZE extent;
    HDC dc;
    HFONT previous = NULL;
    int fits;

    if (control == NULL || !GetClientRect(control, &bounds)) {
        return 0;
    }
    dc = GetDC(control);
    if (dc == NULL) {
        return 0;
    }
    if (ui_font != NULL) {
        previous = (HFONT)SelectObject(dc, ui_font);
    }
    fits = GetTextExtentPoint32A(dc, caption, (int)strlen(caption),
                                 &extent) &&
           extent.cx + scale_x(3) <= bounds.right - bounds.left &&
           extent.cy <= bounds.bottom - bounds.top;
    if (previous != NULL) {
        SelectObject(dc, previous);
    }
    ReleaseDC(control, dc);
    return fits;
}

/* Measure the same font and DPI used to render inventory and the D2
   bomb-safety footnote. A start-smoke failure catches actual clipping. */
static int inventory_labels_fit(void)
{
    unsigned int i;

    for (i = 0U; i < DMS_INVENTORY_COUNT; ++i) {
        const char *caption = i == DMS_INVENTORY_COUNT - 1U
                            ? "Headlights (off)" : inventory_names[i];
        if (!single_line_label_fits(inventory_name_controls[i], caption)) {
            return 0;
        }
    }
    return single_line_label_fits(
        d2_bomb_safety_note, "D2 bombs: max 99 (memory safety)");
}

/* Check native control rectangles and text widths on modern and legacy
   Windows with the actual font and host DPI. The ammo badge and the live
   limit values must not clip or overlap neighbouring weapon controls. */
static int vulcan_layout_smoke(void)
{
    RECT shared, raw_caption, game_caption, limit_caption, secondary_limit;
    RECT raw, game, warning, first_weapon, last_weapon, buttons, secondary_ammo;
    RECT laser, laser_caption, primary_check, secondary_name, secondary_check;
    RECT secondary_limit_row, inventory_name, name_row, check_row;
    char actual[80];
    char formatted[32];
    long origin_x;
    long laser_center_delta;
    long primary_baseline_delta;
    long secondary_baseline_delta;
    long primary_inset, secondary_inset, inventory_inset;
    unsigned int i;

    if (!GetWindowRect(vulcan_shared_caption_control, &shared) ||
        !GetWindowRect(vulcan_raw_caption_control, &raw_caption) ||
        !GetWindowRect(vulcan_game_caption_control, &game_caption) ||
        !GetWindowRect(vulcan_limit_caption_control, &limit_caption) ||
        !GetWindowRect(secondary_limit_caption_control, &secondary_limit) ||
        !GetWindowRect(vulcan_ammo_control, &raw) ||
        !GetWindowRect(vulcan_game_value_control, &game) ||
        !GetWindowRect(vulcan_game_warning_control, &warning) ||
        !GetWindowRect(primary_name_controls[1], &first_weapon) ||
        !GetWindowRect(primary_name_controls[DMS_MAX_WEAPONS - 1U],
                       &last_weapon) ||
        !GetWindowRect(secondary_ammo_controls[0], &secondary_ammo) ||
        !GetWindowRect(ammo_preset_buttons[0], &buttons) ||
        !GetWindowRect(laser_selection_control, &laser) ||
        !GetWindowRect(laser_level_caption_control, &laser_caption) ||
        !GetWindowRect(primary_fields[1], &primary_check) ||
        !GetWindowRect(secondary_name_controls[0], &secondary_name) ||
        !GetWindowRect(secondary_fields[0], &secondary_check) ||
        !GetWindowRect(secondary_ammo_status[0], &secondary_limit_row) ||
        !GetWindowRect(inventory_name_controls[0], &inventory_name)) {
        return 0;
    }

    /* The entire Laser label/selector line is centred in the primary
       group. Every primary weapon name and the shared-ammo title begin
       at the same left edge, rather than indenting just the weapon rows.
       All three groups use the SAME 16-unit left inset. */
    origin_x = laser_caption.left - scale_x(32);
    laser_center_delta = laser_caption.left + laser.right -
                         (2L * origin_x + scale_x(16) + scale_x(281));
    primary_inset = laser_caption.left - origin_x - scale_x(16);
    secondary_inset = secondary_name.left - origin_x - scale_x(288);
    inventory_inset = inventory_name.left - origin_x - scale_x(571);
    primary_baseline_delta = first_weapon.top + first_weapon.bottom -
                             primary_check.top - primary_check.bottom;
    secondary_baseline_delta = secondary_name.top + secondary_name.bottom -
                               secondary_check.top - secondary_check.bottom;

    if (laser_center_delta < -2 || laser_center_delta > 2 ||
        primary_inset < scale_x(16) - 2 ||
        primary_inset > scale_x(16) + 2 ||
        secondary_inset < primary_inset - 2 ||
        secondary_inset > primary_inset + 2 ||
        inventory_inset < primary_inset - 2 ||
        inventory_inset > primary_inset + 2 ||
        first_weapon.left != laser_caption.left ||
        shared.left != laser_caption.left ||
        raw_caption.left != laser_caption.left ||
        raw.left != laser_caption.left ||
        laser.left <= laser_caption.right ||
        laser.left - laser_caption.right > scale_x(5) ||
        !single_line_label_fits(laser_level_caption_control,
                                "Laser level") ||
        primary_check.left <= first_weapon.right ||
        primary_check.left - first_weapon.right > scale_x(6) ||
        secondary_check.left <= secondary_name.right ||
        secondary_check.left - secondary_name.right > scale_x(7) ||
        secondary_check.right >= secondary_ammo.left ||
        secondary_limit_row.right > origin_x + scale_x(564) ||
        primary_baseline_delta < -3 || primary_baseline_delta > 3 ||
        secondary_baseline_delta < -3 || secondary_baseline_delta > 3) {
        return 0;
    }

    /* Regression check the left edge and complete text of every weapon
       name, not merely the first row, so a future re-layout cannot
       silently reintroduce unequal indentation or clipped captions. */
    for (i = 1U; i < DMS_MAX_WEAPONS; ++i) {
        if (!GetWindowRect(primary_name_controls[i], &name_row) ||
            !GetWindowRect(primary_fields[i], &check_row) ||
            name_row.left != laser_caption.left ||
            check_row.left <= name_row.right ||
            check_row.left - name_row.right > scale_x(6)) {
            return 0;
        }
    }
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        if (!GetWindowRect(secondary_name_controls[i], &name_row) ||
            !GetWindowRect(secondary_fields[i], &check_row) ||
            name_row.left != secondary_name.left ||
            check_row.left <= name_row.right ||
            !single_line_label_fits(secondary_name_controls[i],
                                    secondary_names[i]) ||
            !GetWindowRect(inventory_name_controls[i], &name_row) ||
            name_row.left != inventory_name.left) {
            return 0;
        }
    }

    /* Laser's rect includes the DROP height, not its closed height:
       compare the top origins only. 19px primary rows leave the bigger
       gap after Omega, not before Vulcan. */
    if (first_weapon.top - laser.top < scale_y(28) ||
        first_weapon.top - laser.top > scale_y(36) ||
        shared.top - last_weapon.bottom < scale_y(12) ||
        shared.top - last_weapon.bottom > scale_y(20) ||
        shared.bottom >= raw_caption.top ||
        raw_caption.top != game_caption.top ||
        raw_caption.top != limit_caption.top ||
        raw_caption.bottom >= raw.top ||
        game_caption.bottom >= game.top ||
        limit_caption.bottom >= warning.top ||
        raw.left != raw_caption.left ||
        game.left != game_caption.left ||
        warning.left != limit_caption.left ||
        raw.right >= game.left ||
        game.right >= warning.left ||
        game.top != warning.top ||
        game.top - raw.top < scale_y(1) ||
        game.top - raw.top > scale_y(3) ||
        raw.right - raw.left != secondary_ammo.right - secondary_ammo.left ||
        raw.bottom >= buttons.top ||
        game.bottom >= buttons.top ||
        warning.bottom >= buttons.top ||
        IsWindowEnabled(vulcan_limit_caption_control) ||
        IsWindowEnabled(secondary_limit_caption_control)) {
        return 0;
    }

    if (!single_line_label_fits(vulcan_shared_caption_control,
                                "(*) Vulcan/Gauss") ||
        !single_line_label_fits(vulcan_raw_caption_control, "Raw") ||
        !single_line_label_fits(vulcan_game_caption_control, "In game") ||
        !single_line_label_fits(vulcan_limit_caption_control, "Limit") ||
        !single_line_label_fits(secondary_limit_caption_control, "Limit") ||
        !single_line_label_fits(vulcan_game_value_control, "-16077") ||
        !single_line_label_fits(vulcan_game_warning_control,
                                "over max (3136)") ||
        !single_line_label_fits(vulcan_game_warning_control, "invalid") ||
        !single_line_label_fits(secondary_ammo_status[0],
                                "over max (40)") ||
        !single_line_label_fits(secondary_ammo_status[2],
                                "unsafe (99)")) {
        return 0;
    }

    /* Verify the markers are already present immediately after startup,
       before any file has ever been loaded or captions refreshed. */
    if (GetWindowTextA(primary_name_controls[1], actual,
                       sizeof(actual)) == 0 ||
        strcmp(actual, "Vulcan cannon (*)") != 0 ||
        GetWindowTextA(primary_name_controls[6], actual,
                       sizeof(actual)) == 0 ||
        strcmp(actual, "Gauss cannon (*)") != 0) {
        return 0;
    }

    /* The D2 pseudo-slot is displayed for legacy byte visibility but
       must never look like a separately editable Super Laser weapon. */
    if (GetWindowTextA(
            primary_name_controls[DMS_D2_SUPER_LASER_SLOT], actual,
            sizeof(actual)) == 0 ||
        strcmp(actual, "Super laser (level)") != 0 ||
        IsWindowEnabled(primary_fields[DMS_D2_SUPER_LASER_SLOT])) {
        return 0;
    }

    /* Unselected and selected primary labels must retain the shared-ammo
       marker and stay fully visible, including the locked-primary suffix. */
    set_primary_caption(1U, 0);
    set_primary_caption(6U, 0);
    if (GetWindowTextA(primary_name_controls[1], actual,
                       sizeof(actual)) == 0 ||
        strcmp(actual, "Vulcan cannon (*)") != 0 ||
        !single_line_label_fits(primary_name_controls[1], actual) ||
        GetWindowTextA(primary_name_controls[6], actual,
                       sizeof(actual)) == 0 ||
        strcmp(actual, "Gauss cannon (*)") != 0 ||
        !single_line_label_fits(primary_name_controls[6], actual)) {
        return 0;
    }
    set_primary_caption(1U, 1);
    if (GetWindowTextA(primary_name_controls[1], actual,
                       sizeof(actual)) == 0 ||
        strstr(actual, " (*)") == NULL ||
        !single_line_label_fits(primary_name_controls[1], actual)) {
        return 0;
    }
    set_primary_caption(1U, 0);
    set_primary_caption(6U, 1);
    if (GetWindowTextA(primary_name_controls[6], actual,
                       sizeof(actual)) == 0 ||
        strstr(actual, " (*)") == NULL ||
        !single_line_label_fits(primary_name_controls[6], actual)) {
        return 0;
    }
    set_primary_caption(6U, 0);

    /* Narrower but centred primary labels must fit for every edition,
       whether the slot is currently selected or only owned. */
    for (i = 1U; i < DMS_MAX_WEAPONS; ++i) {
        set_primary_caption(i, 0);
        if (GetWindowTextA(primary_name_controls[i], actual,
                           sizeof(actual)) == 0 ||
            !single_line_label_fits(primary_name_controls[i], actual)) {
            return 0;
        }
        set_primary_caption(i, 1);
        if (GetWindowTextA(primary_name_controls[i], actual,
                           sizeof(actual)) == 0 ||
            !single_line_label_fits(primary_name_controls[i], actual)) {
            return 0;
        }
        set_primary_caption(i, 0);
    }

    /* Same formatter is used for both original-game cap columns. */
    format_ammo_limit(formatted, 5U, 1);
    if (strcmp(formatted, "over max (5)") != 0) {
        return 0;
    }
    format_ammo_limit(formatted, 3136U, 1);
    if (strcmp(formatted, "over max (3136)") != 0) {
        return 0;
    }
    format_ammo_limit(formatted, 40U, 0);
    return strcmp(formatted, "40") == 0;
}

/* Exercise the real native Win32 dropdown in GUI smoke tests, not only
   the portable descriptive tables. This catches inadvertent sorting or
   a reintroduced index offset on historical compilers. */
static int laser_smoke_caption(unsigned int raw, const char *expected)
{
    char caption[100];

    if (SendMessageA(laser_selection_control, CB_GETLBTEXT,
                     (WPARAM)raw, (LPARAM)caption) < 0) {
        return 0;
    }
    return strcmp(caption, expected) == 0;
}

static int laser_smoke_choice(unsigned int raw, const char *expected)
{
    return SendMessageA(laser_selection_control, CB_GETCURSEL, 0, 0) ==
               (LRESULT)raw &&
           laser_smoke_caption(raw, expected);
}

static int laser_dropdown_smoke(void)
{
    DmsSaveFields test;
    RECT bounds;
    LRESULT popup_width;
    int expected_width;
    unsigned int raw;

    /* At the actual DPI, both the closed field and popup must be
       wider by the SAME half-scrollbar amount, not two increments. */
    if (!GetWindowRect(laser_selection_control, &bounds)) {
        return 0;
    }
    expected_width = scale_x(150) + GetSystemMetrics(SM_CXVSCROLL) / 2;
    popup_width = SendMessageA(laser_selection_control,
                               CB_GETDROPPEDWIDTH, 0, 0);
    if (bounds.right - bounds.left != expected_width ||
        popup_width != (LRESULT)expected_width) {
        return 0;
    }

    memset(&test, 0, sizeof(test));
    test.format = DMS_FORMAT_DESCENT1_SAVE;
    test.laser_level = 17U;
    select_laser_edition(&test);
    if (SendMessageA(laser_selection_control, CB_GETCOUNT, 0, 0) != 256 ||
        !laser_smoke_caption(0U, "0 - Laser 1") ||
        !laser_smoke_caption(1U, "1 - Laser 2") ||
        !laser_smoke_caption(3U, "3 - Laser 4") ||
        !laser_smoke_caption(4U, "4 - Blue plasma shot") ||
        !laser_smoke_caption(28U, "28 - Boss mega missile") ||
        !laser_smoke_caption(30U, "30 - (not listed)") ||
        !laser_smoke_choice(17U, "17 - Smart missile")) {
        return 0;
    }
    /* Similar-looking Spreadfire projectiles retain distinct raw IDs,
       even when their descriptions are edited. */
    SendMessageA(laser_selection_control, CB_SETCURSEL, 20U, 0);
    if (!laser_smoke_choice(20U, "20 - Spreadfire bullet")) {
        return 0;
    }
    SendMessageA(laser_selection_control, CB_SETCURSEL, 23U, 0);
    if (!laser_smoke_choice(23U, "23 - Silent spreadfire bullet")) {
        return 0;
    }

    /* Shareware's one-based historical descriptors are translated
       to real D1 projectile IDs, without changing the selected RAW
       index. Raw 26 is not a configured shareware projectile. */
    SendMessageA(laser_selection_control, CB_SETCURSEL, 26U, 0);
    SendMessageA(laser_edition_control, CB_SETCURSEL, 0U, 0);
    refresh_laser_choices(&test);
    if (!parse_laser_raw(&raw) || raw != 26U ||
        !laser_smoke_caption(4U, "4 - Blue plasma shot") ||
        !laser_smoke_caption(8U, "8 - Concussion missile") ||
        !laser_smoke_caption(25U, "25 - Green robot laser") ||
        !laser_smoke_caption(27U, "27 - Strong yellow drone fireball") ||
        !laser_smoke_choice(26U, "26 - (not listed)")) {
        return 0;
    }
    SendMessageA(laser_edition_control, CB_SETCURSEL, 1U, 0);
    refresh_laser_choices(&test);
    if (!laser_smoke_choice(26U, "26 - Slow plasma shot")) {
        return 0;
    }

    SendMessageA(laser_selection_control, CB_SETCURSEL, 7U, 0);
    if (!laser_smoke_choice(7U, "7 - Screw up (may crash)")) {
        return 0;
    }

    /* A fresh game load resets the choices and chooses its own raw byte. */
    SendMessageA(laser_selection_control, CB_RESETCONTENT, 0, 0);
    test.format = DMS_FORMAT_DESCENT2_SAVE;
    test.laser_level = 32U;
    select_laser_edition(&test);
    if (!laser_smoke_caption(0U, "0 - Laser 1") ||
        !laser_smoke_caption(3U, "3 - Laser 4") ||
        !laser_smoke_caption(4U, "4 - Super laser 5") ||
        !laser_smoke_caption(5U, "5 - Super laser 6") ||
        !laser_smoke_caption(6U, "6 - Gauss bullet") ||
        !laser_smoke_caption(22U, "22 - Green plasma ball") ||
        !laser_smoke_caption(31U, "31 - Robot smart missile") ||
        !laser_smoke_choice(32U, "32 - Robot earthshaker missile")) {
        return 0;
    }
    SendMessageA(laser_selection_control, CB_SETCURSEL, 0U, 0);
    if (!laser_smoke_choice(0U, "0 - Laser 1") ||
        !parse_laser_raw(&raw) || raw != 0U) {
        return 0;
    }
    /* D2 Demo may list textual names for unconfigured HAM weapon slots;
       selecting a description must not reinterpret or clamp the raw byte. */
    SendMessageA(laser_edition_control, CB_SETCURSEL, 0U, 0);
    refresh_laser_choices(&test);
    if (!laser_smoke_caption(26U, "26 - Robot gauss bullet")) {
        return 0;
    }

    SendMessageA(laser_selection_control, CB_SETCURSEL, 255U, 0);
    return laser_smoke_choice(255U, "255 - (not listed)");
}

/* Display files associated by the *original game's naming rule*:
   PILOT.PLR -> PILOT.SG0..SG9. No editable index is stored in PLR v7/v24. */
static void refresh_pilot_slots(void)
{
    unsigned int slot;
    char label[300];
    DmsSaveFields fields;
    DmsFormatKind expected;

    if (!pilot_selected) {
        return;
    }
    expected = selected_pilot.kind == DMS_FORMAT_DESCENT1_PLAYER
             ? DMS_FORMAT_DESCENT1_SAVE : DMS_FORMAT_DESCENT2_SAVE;

    SendMessageA(pilot_slots_control, LB_RESETCONTENT, 0, 0);
    for (slot = 0U; slot < DMS_PILOT_MAX_SLOTS; ++slot) {
        const char *note = dms_pilot_is_backup_slot(&selected_pilot, slot)
                         ? " [automatic backup]" : "";

        pilot_slot_valid[slot] = 0;
        pilot_slot_paths[slot][0] = '\0';
        if (!dms_pilot_slot_path(&selected_pilot, slot,
                                pilot_slot_paths[slot],
                                sizeof(pilot_slot_paths[slot]))) {
            sprintf(label, "Slot %u%s - path too long", slot, note);
        } else if (GetFileAttributesA(pilot_slot_paths[slot]) ==
                   INVALID_FILE_ATTRIBUTES) {
            sprintf(label, "Slot %u%s - empty", slot, note);
        } else if (dms_read_save_fields(pilot_slot_paths[slot], &fields) !=
                   DMS_FIELDS_OK || fields.format != expected) {
            sprintf(label, "Slot %u%s - incompatible or damaged file",
                    slot, note);
        } else {
            pilot_slot_valid[slot] = 1;
            sprintf(label, "Slot %u%s - %s (level %ld)",
                    slot, note, fields.description, fields.current_level);
        }
        SendMessageA(pilot_slots_control, LB_ADDSTRING, 0, (LPARAM)label);
    }
    SendMessageA(pilot_slots_control, LB_SETCURSEL, 0, 0);
    EnableWindow(pilot_slot_open_button, pilot_slot_valid[0]);
}

/* Directory and save paths are distinct states. A folder selection never
   pretends to have opened an SG file; a direct file can be used without
   selecting any game directory. Every shown field retains its full text. */
static void update_path_displays(void)
{
    const char *folder = selected_game_directory;
    const char *save = current_save_path;

    if (pilot_directory_control != NULL) {
        SetWindowTextA(pilot_directory_control, folder);
        ShowWindow(pilot_directory_control,
                   folder[0] != '\0' && active_page == DMS_PAGE_PILOT
                   ? SW_SHOW : SW_HIDE);
    }
    if (opened_save_control != NULL) {
        SetWindowTextA(opened_save_control, save);
        ShowWindow(opened_save_control,
                   save[0] != '\0' && active_page == DMS_PAGE_PILOT
                   ? SW_SHOW : SW_HIDE);
    }
    if (footer_folder_label != NULL) {
        SetWindowTextA(footer_folder_label, folder[0] != '\0' ? "Folder:" : "");
    }
    if (footer_save_label != NULL) {
        SetWindowTextA(footer_save_label, save[0] != '\0' ? "Save:" : "");
    }
    if (footer_folder_control != NULL) {
        SetWindowTextA(footer_folder_control, folder);
        ShowWindow(footer_folder_control, folder[0] != '\0' ? SW_SHOW : SW_HIDE);
    }
    if (footer_save_control != NULL) {
        SetWindowTextA(footer_save_control, save);
        ShowWindow(footer_save_control, save[0] != '\0' ? SW_SHOW : SW_HIDE);
    }
}

/* A directly opened SG file is independent of the selected pilot folder.
   Resetting the pilot context unconditionally avoids false associations,
   even if a filename happens to be inside that folder. This only changes
   UI state, never deletes or modifies any files. */
static void clear_pilot_context(void)
{
    unsigned int i;

    selected_game_directory[0] = '\0';
    pilot_selected = 0;
    memset(&selected_pilot, 0, sizeof(selected_pilot));
    available_pilots.count = 0U;
    available_pilots.truncated = 0;
    SendMessageA(pilot_list_control, LB_RESETCONTENT, 0, 0);
    SendMessageA(pilot_slots_control, LB_RESETCONTENT, 0, 0);

    for (i = 0U; i < DMS_PILOT_MAX_SLOTS; ++i) {
        pilot_slot_valid[i] = 0;
        pilot_slot_paths[i][0] = '\0';
    }
    EnableWindow(pilot_list_label_control, FALSE);
    EnableWindow(pilot_slots_label_control, FALSE);
    EnableWindow(pilot_list_control, FALSE);
    EnableWindow(pilot_slots_control, FALSE);
    EnableWindow(pilot_slot_open_button, FALSE);
    update_path_displays();
}

static void show_pilot_directory(void)
{
    unsigned int i;
    char text[88];
    DmsPilotInfo *pilot;

    pilot_selected = 0;
    EnableWindow(pilot_list_label_control,
                 selected_game_directory[0] != '\0');
    EnableWindow(pilot_slots_label_control,
                 selected_game_directory[0] != '\0');
    EnableWindow(pilot_list_control, selected_game_directory[0] != '\0');
    EnableWindow(pilot_slots_control, selected_game_directory[0] != '\0');
    update_path_displays();
    SendMessageA(pilot_list_control, LB_RESETCONTENT, 0, 0);
    SendMessageA(pilot_slots_control, LB_RESETCONTENT, 0, 0);
    EnableWindow(pilot_slot_open_button, FALSE);
    for (i = 0U; i < DMS_PILOT_MAX_SLOTS; ++i) {
        pilot_slot_valid[i] = 0;
        pilot_slot_paths[i][0] = '\0';
    }

    for (i = 0U; i < available_pilots.count; ++i) {
        pilot = &available_pilots.entries[i];
        sprintf(text, "%s  (%s)%s", pilot->callsign,
                pilot->kind == DMS_FORMAT_DESCENT1_PLAYER
                    ? "Descent I" : "Descent II",
                strstr(pilot->directory, "Players\\") != NULL ||
                strstr(pilot->directory, "players\\") != NULL
                    ? "  [Players]" : "");
        SendMessageA(pilot_list_control, LB_ADDSTRING, 0, (LPARAM)text);
    }

    if (available_pilots.count == 0U) {
        SetWindowTextA(status_control,
                       "Folder selected, but no supported D1 v7 or D2 v24 pilots were found.");
    } else if (available_pilots.truncated) {
        SetWindowTextA(status_control,
                       "Pilot list capped at 64 entries. Select one to view its fixed save slots.");
    } else {
        SetWindowTextA(status_control,
                       "Choose a pilot, then choose one of its fixed SG slots. Pilot files are read-only.");
    }
}

/* Use the classic Shell folder browser, available on Windows 95.
   Do not use BIF_NEWDIALOGSTYLE: it is not supported on early systems. */
static void choose_game_directory(HWND window)
{
    BROWSEINFOA browse;
    LPITEMIDLIST folder_id;
    LPMALLOC allocator;
    char folder[MAX_PATH];
    char display[MAX_PATH];

    memset(&browse, 0, sizeof(browse));
    memset(folder, 0, sizeof(folder));
    memset(display, 0, sizeof(display));
    browse.hwndOwner = window;
    browse.pszDisplayName = display;
    browse.lpszTitle = "Select the Descent game directory containing pilots";
    browse.ulFlags = BIF_RETURNONLYFSDIRS;

    folder_id = SHBrowseForFolderA(&browse);
    if (folder_id == NULL) {
        return; /* Cancel keeps the previously selected directory. */
    }

    if (!SHGetPathFromIDListA(folder_id, folder)) {
        folder[0] = '\0';
    }
    if (SUCCEEDED(SHGetMalloc(&allocator))) {
        allocator->lpVtbl->Free(allocator, folder_id);
        allocator->lpVtbl->Release(allocator);
    }

    if (folder[0] == '\0') {
        MessageBoxA(window, "Could not resolve the selected game directory.",
                    "Pilot directory", MB_OK | MB_ICONEXCLAMATION);
        return;
    }
    if (is_edit_dirty() &&
        MessageBoxA(window,
            "Unsaved edits will be discarded when changing game directories. Continue?",
            "Unsaved changes", MB_YESNO | MB_ICONEXCLAMATION |
            MB_DEFBUTTON2) != IDYES) {
        return;
    }
    if (!dms_discover_pilots(folder, &available_pilots)) {
        MessageBoxA(window, "Could not read the selected game directory.",
                    "Pilot directory", MB_OK | MB_ICONEXCLAMATION);
        return;
    }
    /* Opening a game folder selects pilots, not an individual save.
       Clear the old selection and its path so the header stays truthful. */
    clear_values();
    SetWindowTextA(file_control, "No save selected");
    strcpy(selected_game_directory, folder);
    show_pilot_directory();
    select_page(DMS_PAGE_PILOT);
}

static void choose_pilot_from_list(void)
{
    LRESULT row;

    row = SendMessageA(pilot_list_control, LB_GETCURSEL, 0, 0);
    if (row == LB_ERR || row < 0 ||
        row >= (LRESULT)available_pilots.count) {
        return;
    }

    selected_pilot = available_pilots.entries[(unsigned int)row];
    pilot_selected = 1;
    refresh_pilot_slots();
    SetWindowTextA(status_control,
                   "Pilot selected. SG slots are files named from this callsign, not an index inside PLR.");
}

static void open_pilot_slot(void)
{
    LRESULT row;

    if (!pilot_selected) {
        return;
    }
    row = SendMessageA(pilot_slots_control, LB_GETCURSEL, 0, 0);
    if (row == LB_ERR || row < 0 ||
        row >= (LRESULT)DMS_PILOT_MAX_SLOTS ||
        !pilot_slot_valid[(unsigned int)row]) {
        return;
    }
    load_save_path(pilot_slot_paths[(unsigned int)row]);
    /* A declined unsaved-edit warning leaves the previous save selected;
       do not navigate as though the requested slot was opened. */
    if (has_displayed_fields &&
        lstrcmpiA(current_save_path,
                  pilot_slot_paths[(unsigned int)row]) == 0) {
        select_page(DMS_PAGE_INFO);
    }
}

static int create_pilot_page(HWND window)
{
    if (create_control(window, "BUTTON", "Pilots / savegames",
                       BS_GROUPBOX, 16, 106, 748, 343, NULL,
                       DMS_PAGE_PILOT) == NULL ||
        create_control(window, "BUTTON", "Open game directory...",
                       BS_PUSHBUTTON, 31, 133, 219, 30,
                       (HMENU)DMS_BUTTON_OPEN, DMS_PAGE_PILOT) == NULL ||
        create_control(window, "BUTTON", "Open individual save...",
                       BS_PUSHBUTTON, 285, 133, 218, 30,
                       (HMENU)DMS_BUTTON_OPEN_FILE, DMS_PAGE_PILOT) == NULL ||
        static_text(window, "Game directory:", 31, 167, 320,
                    DMS_PAGE_PILOT) == NULL ||
        static_text(window, "Opened save:", 414, 167, 330,
                    DMS_PAGE_PILOT) == NULL) {
        return 0;
    }

    /* No extra caption needed: the selected Descent I/II edition is
       explicit in the dropdown. Align it with the other two controls. */
    laser_edition_control = create_control(
        window, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
        526, 133, 218, 160, (HMENU)DMS_COMBO_LASER_EDITION,
        DMS_PAGE_PILOT);
    if (laser_edition_control == NULL) {
        return 0;
    }
    EnableWindow(laser_edition_control, FALSE);

    pilot_directory_control = path_text(window, 31, 185, 344, 45,
                                         1, DMS_PAGE_PILOT);
    opened_save_control = path_text(window, 414, 185, 330, 45,
                                    1, DMS_PAGE_PILOT);
    pilot_list_label_control = static_text(
        window, "Pilots (.PLR)", 31, 232, 224, DMS_PAGE_PILOT);
    pilot_slots_label_control = static_text(
        window, "Save slots (D2 SG9 = backup)", 285, 232,
        459, DMS_PAGE_PILOT);
    if (pilot_list_label_control == NULL ||
        pilot_slots_label_control == NULL) {
        return 0;
    }

    pilot_list_control = create_control(
        window, "LISTBOX", "", LBS_NOTIFY | WS_BORDER | WS_VSCROLL,
        31, 253, 234, 135, (HMENU)DMS_LIST_PILOTS,
        DMS_PAGE_PILOT);
    pilot_slots_control = create_control(
        window, "LISTBOX", "", LBS_NOTIFY | WS_BORDER | WS_VSCROLL,
        285, 253, 459, 135, (HMENU)DMS_LIST_PILOT_SLOTS,
        DMS_PAGE_PILOT);
    restore_backup_button = create_control(
        window, "BUTTON", "Restore backup...", BS_PUSHBUTTON,
        31, 399, 234, 35, (HMENU)DMS_BUTTON_RESTORE_BACKUP,
        DMS_PAGE_PILOT);
    pilot_slot_open_button = create_control(
        window, "BUTTON", "Open selected save", BS_PUSHBUTTON,
        362, 399, 222, 35, (HMENU)DMS_BUTTON_PILOT_SLOT_OPEN,
        DMS_PAGE_PILOT);
    save_direct_button = create_control(
        window, "BUTTON", "Save", BS_PUSHBUTTON,
        594, 399, 150, 35, (HMENU)DMS_BUTTON_SAVE_DIRECT,
        DMS_PAGE_PILOT);
    if (pilot_directory_control == NULL || opened_save_control == NULL ||
        pilot_list_control == NULL || pilot_slots_control == NULL ||
        pilot_slot_open_button == NULL || restore_backup_button == NULL ||
        save_direct_button == NULL) {
        return 0;
    }

    clear_pilot_context();
    EnableWindow(restore_backup_button, FALSE);
    EnableWindow(save_direct_button, FALSE);
    return 1;
}

static int create_overview(HWND window)
{
    /* Navigation order follows the workflow: pick a pilot/save first,
       then inspect/edit ship values and weapons. */
    if (create_control(window, "BUTTON", "Pilots / savegames",
                       BS_PUSHBUTTON, 16, 14, 240, 29,
                       (HMENU)DMS_BUTTON_PILOT_PAGE, -1) == NULL ||
        create_control(window, "BUTTON", "Game / ship", BS_PUSHBUTTON,
                       264, 14, 238, 29, (HMENU)DMS_BUTTON_INFO, -1) == NULL ||
        create_control(window, "BUTTON", "Weapons / items", BS_PUSHBUTTON,
                       510, 14, 240, 29, (HMENU)DMS_BUTTON_WEAPONS, -1) == NULL) {
        return 0;
    }

    /* Shared tab-independent header: validated file name and DGSS version. */
    file_control = static_text_single_line(
        window, "No save selected", 16, 55, 744, -1);
    status_control = create_control(window, "STATIC",
        "Choose a game folder and save, or open an individual save.",
        SS_LEFT, 16, 76, 744, 27, NULL, -1);

    if (file_control == NULL || status_control == NULL ||
        !create_info_page(window) || !create_weapons_page(window) ||
        !create_pilot_page(window)) {
        return 0;
    }

    /* Compact, nonoverlapping footer: the complete paths remain scrollable
       and copyable even when the game folder is deeply nested. */
    footer_folder_label = static_text(window, "", 340, 454, 64, -1);
    footer_save_label = static_text(window, "", 340, 474, 64, -1);
    footer_folder_control = path_text(window, 407, 452, 343, 19, 0, -1);
    footer_save_control = path_text(window, 407, 472, 343, 18, 0, -1);
    if (footer_folder_label == NULL || footer_save_label == NULL ||
        footer_folder_control == NULL || footer_save_control == NULL ||
        static_text(window, "Save creates a verified UTC backup.",
                    16, 461, 316, -1) == NULL) {
        return 0;
    }

    update_path_displays();
    return 1;
}

/* Validate the lives edit control using unsigned decimal digits only. */
static int parse_lives_input(unsigned int *value)
{
    char text[24];
    unsigned int number;
    unsigned int i;

    if (GetWindowTextA(lives_edit_control, text, sizeof(text)) <= 0) {
        return 0;
    }

    number = 0U;
    for (i = 0U; text[i] != '\0'; ++i) {
        unsigned int digit;
        if (text[i] < '0' || text[i] > '9') {
            return 0;
        }
        digit = (unsigned int)(text[i] - '0');
        if (number > (255U - digit) / 10U) {
            return 0;
        }
        number = number * 10U + digit;
    }
    *value = number;
    return 1;
}

/* Strict, locale-independent unsigned 16-bit ammunition input.
   Validate even pasted text: ES_NUMBER alone is not a sufficient guard. */
static int parse_ammo_decimal(const char *text, unsigned long *number)
{
    unsigned long result = 0UL;
    unsigned int i;

    if (text == NULL || text[0] == '\0' || number == NULL) {
        return 0;
    }
    for (i = 0U; text[i] != '\0'; ++i) {
        unsigned int digit;
        if (text[i] < '0' || text[i] > '9') {
            return 0;
        }
        digit = (unsigned int)(text[i] - '0');
        if (result > (65535UL - (unsigned long)digit) / 10UL) {
            return 0;
        }
        result = result * 10UL + (unsigned long)digit;
    }
    *number = result;
    return 1;
}

static int read_ammo_text(HWND control, char text[24])
{
    int length;

    if (control == NULL) {
        return 0;
    }
    length = GetWindowTextLengthA(control);
    return length > 0 && length < 24 &&
           GetWindowTextA(control, text, 24) == length;
}

static int parse_ammunition(HWND control, unsigned long *number)
{
    char text[24];

    return read_ammo_text(control, text) &&
           parse_ammo_decimal(text, number);
}

static int parse_laser_raw(unsigned int *value)
{
    LRESULT selection;

    if (value == NULL || laser_selection_control == NULL) {
        return 0;
    }
    selection = SendMessageA(laser_selection_control, CB_GETCURSEL, 0, 0);
    if (selection < 0 || selection > 255) {
        return 0;
    }
    *value = (unsigned int)selection;
    return 1;
}

/* Keep the original-game cap visible even if no warning is active.
   Above it, show both the warning and the cap (e.g. "over max (5)").
   The actual u16 value is never clamped or silently rewritten. */
static void format_ammo_limit(char text[32], unsigned int maximum,
                              int above_normal_max)
{
    if (above_normal_max) {
        sprintf(text, "over max (%u)", maximum);
    } else {
        sprintf(text, "%u", maximum);
    }
}

/* Show original game caps next to every secondary ammo field, including
   live D2 Ammo Rack adjustments. Unsafe D2 bomb values remain a separate
   save-blocking warning; 99 is the memory-safety ceiling, not a pickup cap. */
static void update_secondary_ammo_hints(void)
{
    unsigned int i;
    unsigned long flags = has_displayed_fields
                        ? collect_inventory_flags() : 0UL;

    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        unsigned long raw;
        unsigned int maximum;
        char hint[32];

        if (!has_displayed_fields ||
            i >= displayed_fields.weapon_count) {
            SetWindowTextA(secondary_ammo_status[i], "");
            continue;
        }
        if (!dms_ammo_game_max(displayed_fields.format, flags, 1,
                                i, &maximum) ||
            !parse_ammunition(secondary_ammo_controls[i], &raw)) {
            strcpy(hint, "invalid");
        } else if (!dms_ammo_value_safe_for_save(displayed_fields.format,
                                                 i, raw)) {
            if (dms_is_d2_bomb_slot(displayed_fields.format, i)) {
                sprintf(hint, "unsafe (%u)", DMS_D2_BOMB_SAFE_MAX);
            } else {
                strcpy(hint, "unsafe");
            }
        } else {
            format_ammo_limit(hint, maximum,
                              raw > (unsigned long)maximum);
        }
        SetWindowTextA(secondary_ammo_status[i], hint);
    }
}

/* Live preview of the game's original 32-bit HUD calculation.
   The raw textbox is always the only editable value; for unusual saved
   raw counts we show the wrapped game value and flag the over-max state
   rather than clamp or alter the player's stored ammunition. */
static void update_vulcan_game_preview(void)
{
    unsigned long raw;
    unsigned long flags;
    unsigned int maximum;
    long game_shots;
    int above_normal_max;
    char text[32];
    char hint[32];

    if (!has_displayed_fields) {
        SetWindowTextA(vulcan_game_value_control, "-");
        SetWindowTextA(vulcan_game_warning_control, "");
        return;
    }
    flags = collect_inventory_flags();
    if (!parse_ammunition(vulcan_ammo_control, &raw) ||
        !dms_vulcan_game_display(displayed_fields.format, raw, flags,
                                 &game_shots, &above_normal_max) ||
        !dms_ammo_game_max(displayed_fields.format, flags, 0, 1U,
                            &maximum)) {
        SetWindowTextA(vulcan_game_value_control, "-");
        SetWindowTextA(vulcan_game_warning_control, "invalid");
        return;
    }
    sprintf(text, "%ld", game_shots);
    format_ammo_limit(hint, maximum, above_normal_max);
    SetWindowTextA(vulcan_game_value_control, text);
    SetWindowTextA(vulcan_game_warning_control, hint);
}

static int read_ammunition(unsigned long *vulcan,
                           unsigned long secondary[DMS_MAX_WEAPONS])
{
    unsigned int i;

    if (!parse_ammunition(vulcan_ammo_control, vulcan)) {
        return 0;
    }
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        if (i < displayed_fields.weapon_count) {
            if (!parse_ammunition(secondary_ammo_controls[i],
                                  &secondary[i]) ||
                !dms_ammo_value_safe_for_save(displayed_fields.format,
                                               i, secondary[i])) {
                return 0;
            }
        } else {
            secondary[i] = (unsigned long)displayed_fields.secondary_ammo[i];
        }
    }
    return 1;
}

/* A "dirty" check compares parsed values to the exact loaded bytes,
   never to two-decimal display strings. Invalid numeric input still marks
   the editor dirty so that Save can explain the validation failure. */
static unsigned int collect_primary_flags(void)
{
    unsigned int flags = displayed_fields.primary_weapon_flags;
    unsigned int i;

    /* Preserve the original base Laser bit: there is no slot-0 checkbox. */
    for (i = 1U; i < displayed_fields.weapon_count; ++i) {
        /* Preserve D2's historical pseudo-bit even if it was set in
           an unusual old save; Laser level is edited separately. */
        if (displayed_fields.format == DMS_FORMAT_DESCENT2_SAVE &&
            i == DMS_D2_SUPER_LASER_SLOT) {
            continue;
        }
        if (SendMessageA(primary_fields[i], BM_GETCHECK, 0, 0) ==
            BST_CHECKED) {
            flags |= 1U << i;
        } else {
            flags &= ~(1U << i);
        }
    }
    return flags;
}

static unsigned int collect_secondary_flags(void)
{
    unsigned int flags = displayed_fields.secondary_weapon_flags;
    unsigned int i;

    for (i = 0U; i < displayed_fields.weapon_count; ++i) {
        if (SendMessageA(secondary_fields[i], BM_GETCHECK, 0, 0) ==
            BST_CHECKED) {
            flags |= 1U << i;
        } else {
            flags &= ~(1U << i);
        }
    }
    return flags;
}

static unsigned long collect_inventory_flags(void)
{
    unsigned long flags = displayed_fields.player_flags;
    unsigned int i;

    /* The two timed effects (indices 0, 1) remain read-only. */
    for (i = 2U; i < DMS_INVENTORY_COUNT; ++i) {
        if (displayed_fields.format == DMS_FORMAT_DESCENT1_SAVE &&
            i >= 7U) {
            continue;
        }
        if (SendMessageA(inventory_fields[i], BM_GETCHECK, 0, 0) ==
            BST_CHECKED) {
            flags |= inventory_masks[i];
        } else {
            flags &= ~inventory_masks[i];
        }
    }
    return flags;
}

/* Presets are display-only edits until the user presses Save.
   One action fills Vulcan or all available secondary slots; no
   possession flag, selected weapon, backup or save is touched here. */
static int apply_ammo_preset(int secondary, int type_max)
{
    unsigned long flags;
    unsigned int limit;
    unsigned int i;
    char text[16];

    if (!has_displayed_fields || save_in_progress ||
        refreshing_values) {
        return 0;
    }
    flags = collect_inventory_flags();
    refreshing_values = 1;
    if (secondary) {
        for (i = 0U; i < displayed_fields.weapon_count; ++i) {
            if (!dms_ammo_preset_value(displayed_fields.format, flags,
                                       1, i, type_max, &limit)) {
                refreshing_values = 0;
                return 0;
            }
            sprintf(text, "%u", limit);
            SetWindowTextA(secondary_ammo_controls[i], text);
        }
    } else {
        if (!dms_ammo_preset_value(displayed_fields.format, flags, 0,
                                   1U, type_max, &limit)) {
            refreshing_values = 0;
            return 0;
        }
        sprintf(text, "%u", limit);
        SetWindowTextA(vulcan_ammo_control, text);
    }
    refreshing_values = 0;
    update_vulcan_game_preview();
    update_secondary_ammo_hints();
    update_save_button();
    /* D2 bomb Type max stops at 99; only other ammunition can be
       filled to the raw u16 maximum. Save still requires one click. */
    if (secondary && type_max &&
        displayed_fields.format == DMS_FORMAT_DESCENT2_SAVE) {
        SetWindowTextA(status_control,
            "Type max: D2 bombs capped at 99 for HUD safety; other ammo 65535. Save to apply.");
    } else {
        SetWindowTextA(status_control,
            type_max
                ? "Type max = raw 65535 (may exceed game limits). Save to apply."
                : "Game max filled for this game/equipment. Save to apply.");
    }
    return 1;
}

static int is_edit_dirty(void)
{
    unsigned int lives;
    unsigned int laser_raw;
    long energy_raw;
    long shields_raw;
    char energy[40];
    char shields[40];
    unsigned long vulcan;
    unsigned long secondary[DMS_MAX_WEAPONS];
    unsigned int i;

    if (!has_displayed_fields) {
        return 0;
    }
    if (!parse_lives_input(&lives) ||
        !parse_laser_raw(&laser_raw) ||
        !read_ammunition(&vulcan, secondary)) {
        return 1;
    }
    if (GetWindowTextA(energy_edit_control, energy, sizeof(energy)) <= 0 ||
        GetWindowTextA(shields_edit_control, shields, sizeof(shields)) <= 0 ||
        !dms_parse_fixed16(energy, &energy_raw) ||
        !dms_parse_fixed16(shields, &shields_raw)) {
        return 1;
    }
    if (vulcan != (unsigned long)displayed_fields.primary_ammo[1]) {
        return 1;
    }
    for (i = 0U; i < displayed_fields.weapon_count; ++i) {
        if (secondary[i] !=
            (unsigned long)displayed_fields.secondary_ammo[i]) {
            return 1;
        }
    }
    return lives != displayed_fields.lives ||
           laser_raw != displayed_fields.laser_level ||
           energy_raw != displayed_fields.energy_raw ||
           shields_raw != displayed_fields.shields_raw ||
           collect_primary_flags() != displayed_fields.primary_weapon_flags ||
           collect_secondary_flags() != displayed_fields.secondary_weapon_flags ||
           collect_inventory_flags() != displayed_fields.player_flags ||
           SendMessageA(ship_fields[DMS_SHIP_INVULNERABLE],
                        CB_GETCURSEL, 0, 0) != 0 ||
           SendMessageA(ship_fields[DMS_SHIP_CLOAKED],
                        CB_GETCURSEL, 0, 0) != 0;
}

static void update_save_button(void)
{
    unsigned int i;
    int can_edit = has_displayed_fields &&
                   !save_in_progress && !refreshing_values;

    if (save_direct_button != NULL) {
        EnableWindow(save_direct_button,
                     can_edit && is_edit_dirty());
    }
    for (i = 0U; i < 4U; ++i) {
        if (ammo_preset_buttons[i] != NULL) {
            EnableWindow(ammo_preset_buttons[i], can_edit);
        }
    }
}

static int read_edited_values(HWND window, unsigned int *lives,
                              char energy[40], char shields[40],
                              unsigned int *primary_flags,
                              unsigned int *secondary_flags,
                              unsigned long *player_flags,
                              unsigned long *vulcan,
                              unsigned long secondary[DMS_MAX_WEAPONS],
                              DmsTimedEffectEdits *effects,
                              unsigned int *laser_raw)
{
    LRESULT invul_choice;
    LRESULT cloak_choice;
    long raw_energy;
    long raw_shields;

    if (current_save_path[0] == '\0' || !has_displayed_fields) {
        return 0;
    }
    if (!parse_lives_input(lives)) {
        MessageBoxA(window, "Enter whole lives from 0 to 255.",
                    "Invalid lives", MB_OK | MB_ICONEXCLAMATION);
        return 0;
    }
    if (!parse_laser_raw(laser_raw)) {
        MessageBoxA(window, "Choose a laser level from 0 to 255.",
                    "Invalid laser level", MB_OK | MB_ICONEXCLAMATION);
        return 0;
    }
    if (GetWindowTextA(energy_edit_control, energy, 40) <= 0 ||
        GetWindowTextA(shields_edit_control, shields, 40) <= 0 ||
        !dms_parse_fixed16(energy, &raw_energy) ||
        !dms_parse_fixed16(shields, &raw_shields)) {
        MessageBoxA(window, "Energy and shields must be signed decimals "
                    "with up to five digits after the dot.",
                    "Invalid fixed-point value", MB_OK | MB_ICONEXCLAMATION);
        return 0;
    }
    if (!read_ammunition(vulcan, secondary)) {
        MessageBoxA(window,
                    "Enter raw ammunition as whole numbers from 0 to 65535. "
                    "In Descent II, Proximity and Smart Mines are limited "
                    "to 99: the original game's bomb counter has a small "
                    "buffer and larger values may corrupt memory. "
                    "The Vulcan/Gauss in-game preview is shown separately.",
                    "Invalid or unsafe ammunition", MB_OK | MB_ICONEXCLAMATION);
        return 0;
    }
    *primary_flags = collect_primary_flags();
    *secondary_flags = collect_secondary_flags();
    *player_flags = collect_inventory_flags();
    invul_choice = SendMessageA(ship_fields[DMS_SHIP_INVULNERABLE],
                                CB_GETCURSEL, 0, 0);
    cloak_choice = SendMessageA(ship_fields[DMS_SHIP_CLOAKED],
                                CB_GETCURSEL, 0, 0);
    if (effects == NULL ||
        invul_choice < 0 ||
        invul_choice > (LRESULT)DMS_EFFECT_RENEW_30 ||
        cloak_choice < 0 ||
        cloak_choice > (LRESULT)DMS_EFFECT_RENEW_30) {
        MessageBoxA(window, "Choose Keep, Turn off or Renew 30 s.",
                    "Invalid timed effect", MB_OK | MB_ICONEXCLAMATION);
        return 0;
    }
    effects->invulnerable = (unsigned int)invul_choice;
    effects->cloaked = (unsigned int)cloak_choice;
    return 1;
}

/* One-click save at the original slot name. The existing source is first
   backed up under a UTC timestamp, then the verified output is moved
   into the game's expected filename. No Save As dialog is needed. */
static void save_direct(HWND window)
{
    char source[MAX_PATH];
    char backup[MAX_PATH];
    char energy[40];
    char shields[40];
    /* Both source and backup paths appear in the success message. */
    char message[MAX_PATH * 2 + 220];
    unsigned int lives;
    unsigned int laser_raw;
    unsigned int primary_flags;
    unsigned int secondary_flags;
    unsigned long player_flags;
    unsigned long vulcan_ammo;
    unsigned long secondary_ammo[DMS_MAX_WEAPONS];
    DmsTimedEffectEdits effects;
    DmsSaveCopyStatus status;

    if (!has_displayed_fields || !is_edit_dirty() ||
        save_in_progress) {
        return;
    }
    if (!read_edited_values(window, &lives, energy, shields,
                            &primary_flags, &secondary_flags,
                            &player_flags, &vulcan_ammo, secondary_ammo,
                            &effects, &laser_raw)) {
        return;
    }
    strcpy(source, current_save_path);
    backup[0] = '\0';

    save_in_progress = 1;
    update_save_button();
    status = dms_save_laser_level_with_backup(
        source, lives, energy, shields, primary_flags,
        secondary_flags, player_flags, vulcan_ammo, secondary_ammo,
        &effects, laser_raw, backup, sizeof(backup));
    save_in_progress = 0;

    if (status != DMS_SAVE_COPY_OK) {
        if (status == DMS_SAVE_COPY_ROLLBACK_FAILED &&
            backup[0] != '\0') {
            sprintf(message, "Save could not be completed or verified.\r\n"
                    "The preserved prior version is at:\r\n%s\r\n\r\n"
                    "Check the current save and backup before retrying.\r\n"
                    "DO NOT overwrite or remove the backup.", backup);
            MessageBoxA(window, message, "Recovery required",
                        MB_OK | MB_ICONSTOP);
        } else {
            MessageBoxA(window, dms_save_copy_status_text(status),
                        "Save failed", MB_OK | MB_ICONEXCLAMATION);
        }
        update_save_button();
        return;
    }

    /* Use a separate source path: load_save_path resets current_save_path. */
    load_save_path(source);
    if (pilot_selected) {
        refresh_pilot_slots();
    }
    sprintf(message, "Saved and verified:\r\n%s\r\n\r\n"
                     "Original preserved at:\r\n%s",
            source, backup);
    MessageBoxA(window, message, "Save completed",
                MB_OK | MB_ICONINFORMATION);
    SetWindowTextA(status_control,
                   "Saved with UTC backup. All edited bytes independently verified.");
    update_save_button();
}


/* Restore a UTC backup of the open save. The filesystem layer enforces
   same-slot naming, format checks, staging, exact comparison and rollback.
   The original backup selected by the user is never modified. */
static void restore_backup_dialog(HWND window)
{
    OPENFILENAMEA dialog;
    DmsSaveCopyStatus status;
    DmsSaveFields backup_fields;
    char selected_backup[MAX_PATH];
    char current_backup[MAX_PATH];
    char directory[MAX_PATH];
    char source[MAX_PATH];
    char message[MAX_PATH * 2 + 320];
    char *slash;
    char *other;

    if (save_in_progress || !has_displayed_fields) {
        return;
    }
    if (is_edit_dirty() &&
        MessageBoxA(window,
            "There are unsaved edits. Restoring a backup will discard them. Continue?",
            "Unsaved edits", MB_YESNO | MB_ICONEXCLAMATION |
            MB_DEFBUTTON2) != IDYES) {
        return;
    }
    strcpy(source, current_save_path);
    strcpy(directory, source);
    slash = strrchr(directory, '\\');
    other = strrchr(directory, '/');
    if (other != NULL && (slash == NULL || other > slash)) {
        slash = other;
    }
    if (slash != NULL) {
        *slash = '\0';
    } else {
        directory[0] = '\0';
    }

    memset(selected_backup, 0, sizeof(selected_backup));
    memset(&dialog, 0, sizeof(dialog));
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window;
    dialog.lpstrFilter =
        "Descent timestamped backups (*.sg?-*)\0*.sg?-*\0"
        "All files (*.*)\0*.*\0\0";
    dialog.lpstrFile = selected_backup;
    dialog.nMaxFile = sizeof(selected_backup);
    dialog.lpstrTitle = "Select a UTC backup of the OPEN save";
    if (directory[0] != '\0') {
        dialog.lpstrInitialDir = directory;
    }
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
                   OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    if (!GetOpenFileNameA(&dialog)) {
        if (CommDlgExtendedError() != 0U) {
            MessageBoxA(window, "Could not select a backup file.",
                        "Restore backup", MB_OK | MB_ICONEXCLAMATION);
        }
        return;
    }

    if (dms_read_save_fields(selected_backup, &backup_fields) !=
        DMS_FIELDS_OK) {
        MessageBoxA(window, "The selected backup cannot be read as a known save.",
                    "Restore rejected", MB_OK | MB_ICONEXCLAMATION);
        return;
    }
    sprintf(message,
            "Restore selected backup?\r\n\r\n"
            "Backup: %s\r\n"
            "Save slot: %s\r\n\r\n"
            "Backup description: %.20s\r\n"
            "Backup level: %ld\r\n\r\n"
            "The CURRENT save will first be preserved under a NEW UTC backup.\r\n"
            "The selected backup will remain untouched.\r\n"
            "Close Descent before restoring.",
            selected_backup, source, backup_fields.description,
            backup_fields.current_level);
    if (MessageBoxA(window, message, "Confirm restore",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    current_backup[0] = '\0';
    save_in_progress = 1;
    update_save_button();
    EnableWindow(restore_backup_button, FALSE);
    status = dms_restore_save_from_backup(
        source, selected_backup, current_backup, sizeof(current_backup));
    save_in_progress = 0;
    EnableWindow(restore_backup_button, TRUE);

    if (status == DMS_SAVE_COPY_NO_CHANGES) {
        MessageBoxA(window, "The selected backup is byte-identical to the current save. No change.",
                    "Restore not needed", MB_OK | MB_ICONINFORMATION);
        update_save_button();
        return;
    }
    if (status != DMS_SAVE_COPY_OK) {
        if (status == DMS_SAVE_COPY_ROLLBACK_FAILED &&
            current_backup[0] != '\0') {
            sprintf(message,
                "Restore could not be completed or verified.\r\n"
                "The previous current save is preserved at:\r\n%s\r\n\r\n"
                "Check the current save and backup before retrying.\r\n"
                "Do not remove or overwrite the backup.", current_backup);
            MessageBoxA(window, message, "Recovery required",
                        MB_OK | MB_ICONSTOP);
        } else {
            MessageBoxA(window, dms_save_copy_status_text(status),
                        "Restore failed", MB_OK | MB_ICONEXCLAMATION);
        }
        update_save_button();
        return;
    }
    load_save_path(source);
    if (pilot_selected) {
        refresh_pilot_slots();
    }
    sprintf(message, "Backup restored and byte-verified.\r\n"
                     "The previous current save was preserved at:\r\n%s",
            current_backup);
    MessageBoxA(window, message, "Restore complete",
                MB_OK | MB_ICONINFORMATION);
    SetWindowTextA(status_control,
                   "Backup restored; previous current save preserved as UTC backup.");
    update_save_button();
}

static LRESULT CALLBACK editor_window_proc(HWND window, UINT message,
                                           WPARAM w_param, LPARAM l_param)
{
    (void)l_param;

    switch (message) {
        case WM_CREATE:
            return create_overview(window) ? 0 : -1;
        case WM_COMMAND:
            if (LOWORD(w_param) == DMS_BUTTON_OPEN) {
                choose_game_directory(window);
                return 0;
            }
            if (LOWORD(w_param) == DMS_BUTTON_PILOT_PAGE) {
                select_page(DMS_PAGE_PILOT);
                return 0;
            }
            if (LOWORD(w_param) == DMS_BUTTON_OPEN_FILE) {
                show_file_dialog(window);
                return 0;
            }
            if (LOWORD(w_param) == DMS_LIST_PILOTS &&
                (HIWORD(w_param) == LBN_SELCHANGE ||
                 HIWORD(w_param) == LBN_DBLCLK)) {
                choose_pilot_from_list();
                return 0;
            }
            if (LOWORD(w_param) == DMS_BUTTON_PILOT_SLOT_OPEN) {
                open_pilot_slot();
                return 0;
            }
            if (LOWORD(w_param) == DMS_LIST_PILOT_SLOTS &&
                HIWORD(w_param) == LBN_DBLCLK) {
                open_pilot_slot();
                return 0;
            }
            if (LOWORD(w_param) == DMS_LIST_PILOT_SLOTS &&
                HIWORD(w_param) == LBN_SELCHANGE) {
                LRESULT row = SendMessageA(pilot_slots_control,
                                          LB_GETCURSEL, 0, 0);
                EnableWindow(pilot_slot_open_button,
                    row >= 0 && row < (LRESULT)DMS_PILOT_MAX_SLOTS &&
                    pilot_slot_valid[(unsigned int)row]);
                return 0;
            }
            if (HIWORD(w_param) == BN_CLICKED) {
                switch (LOWORD(w_param)) {
                    case DMS_BUTTON_PRIMARY_GAME_MAX:
                        apply_ammo_preset(0, 0);
                        return 0;
                    case DMS_BUTTON_PRIMARY_TYPE_MAX:
                        apply_ammo_preset(0, 1);
                        return 0;
                    case DMS_BUTTON_SECONDARY_GAME_MAX:
                        apply_ammo_preset(1, 0);
                        return 0;
                    case DMS_BUTTON_SECONDARY_TYPE_MAX:
                        apply_ammo_preset(1, 1);
                        return 0;
                }
            }
            if (LOWORD(w_param) == DMS_BUTTON_SAVE_DIRECT) {
                save_direct(window);
                return 0;
            }
            if (LOWORD(w_param) == DMS_BUTTON_RESTORE_BACKUP) {
                restore_backup_dialog(window);
                return 0;
            }
            if (LOWORD(w_param) == DMS_BUTTON_INFO) {
                select_page(DMS_PAGE_INFO);
                return 0;
            }
            if (LOWORD(w_param) == DMS_BUTTON_WEAPONS) {
                select_page(DMS_PAGE_WEAPONS);
                return 0;
            }
            if (LOWORD(w_param) == DMS_COMBO_LASER_EDITION &&
                HIWORD(w_param) == CBN_SELCHANGE && has_displayed_fields) {
                refresh_laser_choices(&displayed_fields);
                return 0;
            }
            if (LOWORD(w_param) == DMS_COMBO_LASER_SELECTION &&
                HIWORD(w_param) == CBN_SELCHANGE && has_displayed_fields &&
                !refreshing_values) {
                unsigned int raw;

                if (parse_laser_raw(&raw) && raw == 7U &&
                    displayed_fields.format == DMS_FORMAT_DESCENT1_SAVE) {
                    SetWindowTextA(status_control,
                        "Warning: D1 laser value 7 (Screw up) caused a game crash in testing. Save only an expendable copy.");
                }
                update_save_button();
                return 0;
            }
            if ((LOWORD(w_param) == DMS_COMBO_TIMED_INVULNERABLE ||
                 LOWORD(w_param) == DMS_COMBO_TIMED_CLOAKED) &&
                HIWORD(w_param) == CBN_SELCHANGE) {
                update_save_button();
                return 0;
            }
            if ((LOWORD(w_param) == DMS_EDIT_LIVES ||
                 LOWORD(w_param) == DMS_EDIT_ENERGY ||
                 LOWORD(w_param) == DMS_EDIT_SHIELDS ||
                 LOWORD(w_param) == DMS_EDIT_VULCAN_AMMO ||
                 (LOWORD(w_param) >= DMS_EDIT_SECONDARY_AMMO_START &&
                  LOWORD(w_param) <
                      DMS_EDIT_SECONDARY_AMMO_START + DMS_MAX_WEAPONS)) &&
                HIWORD(w_param) == EN_CHANGE) {
                if (LOWORD(w_param) == DMS_EDIT_VULCAN_AMMO) {
                    update_vulcan_game_preview();
                } else if (LOWORD(w_param) >= DMS_EDIT_SECONDARY_AMMO_START &&
                           LOWORD(w_param) <
                               DMS_EDIT_SECONDARY_AMMO_START + DMS_MAX_WEAPONS) {
                    update_secondary_ammo_hints();
                }
                update_save_button();
                return 0;
            }
            if (HIWORD(w_param) == BN_CLICKED &&
                ((LOWORD(w_param) >= DMS_PRIMARY_CHECK_START &&
                  LOWORD(w_param) < DMS_PRIMARY_CHECK_START + DMS_MAX_WEAPONS) ||
                 (LOWORD(w_param) >= DMS_SECONDARY_CHECK_START &&
                  LOWORD(w_param) <
                      DMS_SECONDARY_CHECK_START + DMS_MAX_WEAPONS) ||
                 (LOWORD(w_param) >= DMS_INVENTORY_CHECK_START &&
                  LOWORD(w_param) <
                      DMS_INVENTORY_CHECK_START + DMS_INVENTORY_COUNT))) {
                /* Toggling the D2 Ammo Rack changes the normal maximum,
                   so refresh the warning before the user saves. */
                if (LOWORD(w_param) == DMS_INVENTORY_CHECK_START + 7) {
                    update_vulcan_game_preview();
                    update_secondary_ammo_hints();
                }
                update_save_button();
                return 0;
            }
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(window, message, w_param, l_param);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous_instance,
                   LPSTR command_line, int show_command)
{
    WNDCLASSA window_class;
    HWND window;
    MSG message;
    RECT client_rect;
    char window_title[128];
    DWORD window_style = WS_OVERLAPPED | WS_CAPTION |
                         WS_SYSMENU | WS_MINIMIZEBOX;

    (void)previous_instance;

    initialize_system_dpi();
    ui_font = CreateFontA(-MulDiv(9, system_dpi_y, 72),
                          0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                          CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                          FF_DONTCARE, "MS Shell Dlg");

    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = editor_window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = DMS_WINDOW_CLASS;
    window_class.hCursor = LoadCursor(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    if (!RegisterClassA(&window_class)) {
        if (ui_font != NULL) {
            DeleteObject(ui_font);
        }
        return 1;
    }

    client_rect.left = 0;
    client_rect.top = 0;
    client_rect.right = scale_x(DMS_CLIENT_WIDTH);
    client_rect.bottom = scale_y(DMS_CLIENT_HEIGHT);

    if (!AdjustWindowRect(&client_rect, window_style, FALSE)) {
        if (ui_font != NULL) {
            DeleteObject(ui_font);
        }
        return 1;
    }

    sprintf(window_title, "Descent Save Editor [%s] - %s",
            DMS_TARGET_LABEL, DMS_BUILD_LABEL);
    window = CreateWindowA(DMS_WINDOW_CLASS, window_title,
                           window_style, CW_USEDEFAULT, CW_USEDEFAULT,
                           client_rect.right - client_rect.left,
                           client_rect.bottom - client_rect.top,
                           NULL, NULL, instance, NULL);
    if (window == NULL) {
        if (ui_font != NULL) {
            DeleteObject(ui_font);
        }
        return 1;
    }

    /* Smoke test the REAL WM_CREATE/child-control path on build hosts.
       No file is opened or modified; the GUI is not shown. In particular,
       this catches silent CreateWindowA failures when a page runs out
       of registered controls. Supported on every legacy Win32 target. */
    {
        char smoke[8];
        DWORD smoke_size = GetEnvironmentVariableA(
            "DMS_GUI_SMOKE", smoke, sizeof(smoke));
        int requested = (command_line != NULL &&
                         strcmp(command_line, "--ui-smoke") == 0) ||
                        (smoke_size == 1U && smoke[0] == '1');

        /* The environment flag ensures compatibility with differences
           in GUI CRT command-line parsing on old and modern toolchains. */
        if (requested) {
            int labels_fit = inventory_labels_fit() &&
                             vulcan_layout_smoke() &&
                             laser_dropdown_smoke();

            DestroyWindow(window);
            if (ui_font != NULL) {
                DeleteObject(ui_font);
            }
            return labels_fit ? 0 : 1;
        }
    }

    ShowWindow(window, show_command);
    UpdateWindow(window);

    while (GetMessageA(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    if (ui_font != NULL) {
        DeleteObject(ui_font);
    }
    return (int)message.wParam;
}
