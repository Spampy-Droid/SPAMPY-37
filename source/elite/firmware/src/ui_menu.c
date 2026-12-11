/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* SLOOP menu (HOME held), in sections as the pages are (2.4): SCREEN (COLOR, ZOOM, KNOB ACCEL (2.7)), LIGHTS (LIGHTS, KEYS, NOTES),
 * AUDIO (LOWCUT, USB AUDIO, USB SERIAL (FELUCCA_CDC builds only), USB RATE (2.7 beta)), TOUCH (separate key/pad velocity), SYSTEM (2ND CORE (dualcore), HARDWARE CALIBRATION, LEARN CLEAR (2.6), ABOUT).
 * SELECT goes to the section before / after (stopping at the ends), KNOB 1..4 set the section's settings in order (the knob's colour marks
 * its row), PRESETS moves the cursor; OCT+ steps the cursor's setting round or opens it (CALIBRATION, ABOUT),
 * OCT- closes (from ABOUT: back to the section). */
/* ------------------------------------------------------------ menu --- */
/* (2.7: USB SERIAL only in a build with the serial console, FELUCCA_CDC=1: the FM-1's build has none) */
enum { MI_ZOOM, MI_ACCEL, MI_LIGHTS, MI_KEYS, MI_NOTES, MI_LOWCUT, MI_USB,
#if FELUCCA_CDC
       MI_SERIAL,
#endif
       MI_RATE, MI_KEYVEL, MI_PADVEL,
#if BOARD_SMK37
       MI_PADLIGHT, MI_PADCOL, MI_PADBRIGHT, MI_PADFLASH, MI_BOOTWAVE, MI_BOOTCOL,
#endif
       MI_CPU1, MI_PANEL, MI_LCLEAR, MI_ABOUT,
       MI_NEON, MI_RUSH, MI_BLOCKS, MI_COUNT };
static const char *const MI_NAME[MI_COUNT] = {"ZOOM", "KNOB ACCEL", "LIGHTS", "KEYS", "NOTES", "SPEAKER LOWCUT", "USB AUDIO",
#if FELUCCA_CDC
                                              "USB SERIAL",
#endif
                                              "USB RATE", "KEY VELOCITY", "PAD VELOCITY",
#if BOARD_SMK37
                                              "PAD LIGHT", "PAD COLOR", "PAD BRIGHT", "PAD FLASH", "BOOT WAVE", "BOOT COLOR",
#endif
                                              "2ND CORE", "HARDWARE CALIBRATION", "MIDI LEARN CLEAR", "ABOUT",
                                              "NEON ORBIT", "NEON BREAKER", "NEON BLOCKS"};
enum { MS_SCREEN, MS_LIGHTS, MS_AUDIO, MS_TOUCH,
#if BOARD_SMK37
       MS_PADLIGHT,
#endif
       MS_SYSTEM,
       MS_COUNT };
static const char *const MS_NAME[MS_COUNT] = {"SCREEN", "LIGHTS", "AUDIO", "TOUCH",
#if BOARD_SMK37
                                               "PAD",
#endif
                                               "SYSTEM",
};
/* The five arcade entries are launched only by their HOME shortcuts.  They
 * must not extend SYSTEM after ABOUT: they have no visible menu rows, yet
 * PRESET could previously select them off-screen and OCT+ would launch one. */
static const uint8_t MS_FIRST[MS_COUNT + 1] = {MI_ZOOM, MI_LIGHTS, MI_LOWCUT, MI_KEYVEL,
#if BOARD_SMK37
                                                MI_PADLIGHT, MI_CPU1,
#else
                                                MI_CPU1,
#endif
                                                MI_ABOUT + 1u};

UI_SMALL static int mi_cpu1_have(void)                      /* the second core is running (cpu1.c; the host tests have no cpu1.c) */
{
#if FELUCCA_CPU1
    return cpu1_state == CPU1_OK;
#else
    return 0;
#endif
}
static const char *const LIGHTS_NAME[LIGHTS_N] = {"OFF", "LOW", "MID", "HIGH"};   /* every button lit, the labels readable */
static const char *const KEYS_NAME[KEYS_N] = {"OFF", "C KEYS", "WHITE KEYS", "ALL KEYS"};      /* keys lit too, at the LIGHTS level */
#define MI_Y0 26                                   /* the first row, under the section tabs */
#define MI_DY 50                                   /* a row: the label, the value in large type */

UI_SMALL static uint32_t mi_sec(uint32_t i)                 /* the section of item i */
{
    uint32_t k = 0;
    while (k + 1u < MS_COUNT && i >= MS_FIRST[k + 1u])
        k++;
    return k;
}
UI_SMALL static uint32_t mi_row(uint32_t i) { return i - MS_FIRST[mi_sec(i)]; }   /* its row: KNOB 1 + row sets it */

/* item i's value as shown, and its colour */
UI_SMALL static const char *mi_value(uint32_t i, uint16_t *c)
{
    *c = C_HI;
    switch (i) {
    case MI_ZOOM: return settings.zoom ? "ON" : "OFF";
    case MI_ACCEL: return knob_accel_off ? "OFF" : "ON";   /* (2.7) the knobs speed up with a fast turn */
    case MI_LIGHTS: return LIGHTS_NAME[lights_lvl % LIGHTS_N];
    case MI_KEYS:
        *c = lights_lvl ? C_HI : C_DIM;               /* (needs LIGHTS) */
        return KEYS_NAME[lights_keys % KEYS_N];
    case MI_NOTES: return lights_notes ? "ON" : "OFF";
#if BOARD_SMK37
    case MI_PADLIGHT: return padlight_on ? "ON" : "OFF";
    case MI_PADCOL: { static const char *const n[PADCOL_N] = {"CYAN", "FUCHSIA", "PURPLE", "BLUE", "GREEN", "YELLOW", "WHITE"}; return n[padlight_color % PADCOL_N]; }
    case MI_PADBRIGHT: { static const char *const n[PADBRIGHT_N] = {"LOW", "MID", "HIGH"}; return n[padlight_bright % PADBRIGHT_N]; }
    case MI_PADFLASH: { static const char *const n[PADFLASH_N] = {"SHORT", "MEDIUM", "LONG", "HOLD"}; return n[padlight_flash % PADFLASH_N]; }
    case MI_BOOTWAVE: { static const char *const n[BOOTWAVE_N] = {"OFF", "NEON WAVE", "RAINBOW WAVE", "COLOR WAVE"}; return n[bootwave % BOOTWAVE_N]; }
    case MI_BOOTCOL: { static const char *const n[PADCOL_N] = {"CYAN", "FUCHSIA", "PURPLE", "BLUE", "GREEN", "YELLOW", "WHITE"}; return n[bootwave_color % PADCOL_N]; }
#endif
    case MI_LOWCUT: return settings.lowcut ? "ON" : "OFF";
    case MI_USB: return usb_full ? "FULL" : "MASTER";
#if FELUCCA_CDC
    case MI_SERIAL: return usb_serial ? "ON" : "OFF";
#endif
    case MI_RATE: {                                   /* (2.7 beta) the rates the USB audio input offers (usb.c) */
        static const char *const R[3] = {"AUTO", "44.1 KHZ", "48 KHZ"};
        return R[usb_rate % 3u];
    }
    case MI_KEYVEL: return VEL_NAME[vel_mode % VEL_N];
    case MI_PADVEL: return VEL_NAME[pad_vel_mode % VEL_N];
    case MI_CPU1:                                     /* the render on both cores (fx.c); live, the sound is the same */
        *c = mi_cpu1_have() ? C_HI : C_DIM;
        return cpu1_off ? "OFF" : "ON";
    case MI_LCLEAR: {                                 /* (2.6) the CCs MIDI LEARN holds; OCT+ clears them */
        static char b[8];
        uint32_t n = ml_count();
        if (!n) {
            *c = C_DIM;
            return "NONE";
        }
        fmt_int(b, (int32_t)n);
        str_cpy(b + str_len(b), " CC", 4);
        return b;
    }
    default:
        *c = C_DIM;
        return "";                                    /* (an action: OCT+ opens it) */
    }
}

UI_SMALL static void draw_menu(void)
{
    uint32_t i, pass, sec = mi_sec(ui.menu_sel % MI_COUNT);
    uint32_t sig = ui.menu * 7u + ui.menu_sel * 131u + settings.lowcut * 7919u +
                   settings.zoom * 104729u + lights_lvl * 1299709u + lights_keys * 15485863u + ml_count() * 2654435u +
                   lights_notes * 32452843u + usb_full * 49979687u + usb_serial * 86028121u + usb_rate * 15486719u + cpu1_off * 122949829u +
                   knob_accel_off * 179424673u + vel_mode * 1073676287u + pad_vel_mode * 805306457u
#if BOARD_SMK37
                   + padlight_on * 97531u + padlight_color * 186583u + padlight_bright * 217831u + padlight_flash * 262139u + bootwave * 281377u + bootwave_color * 314159u
#endif
                   ;
    if (!ui.force && sig == ui.menu_sig)
        return;
    ui.menu_sig = sig;
    if (ui.force)                                   /* head + rule + two bands cover rows 0..229 */
        lcd_fill(0, H_HEAD + 1 + 124 + 95, 240, 240 - (H_HEAD + 1 + 124 + 95), C_BLACK);
    cv_begin(240, H_HEAD, C_BLACK);
    cv_text(4, 1, &FONT_TINY, ui.menu == 2 ? "ABOUT" : "MENU", C_HI);
    if (ui.menu != 2) {                             /* the section and its number, as a page's "ENV DEST 2/2" */
        char t[16];
        str_cpy(t, MS_NAME[sec], sizeof t);
        str_cpy(t + str_len(t), " ", 2);
        fmt_int(t + str_len(t), (int32_t)sec + 1);
        str_cpy(t + str_len(t), "/", 2);
        fmt_int(t + str_len(t), MS_COUNT);
        cv_text(236 - text_w(&FONT_TINY, t), 1, &FONT_TINY, t, C_GRAY);
    }
    cv_blit(0, Y_HEAD);
    lcd_fill(0, H_HEAD, 240, 1, C_LINE);
    for (pass = 0; pass < 2u; pass++) {             /* the canvas holds 124 rows: draw in two bands */
        cv_begin(240, pass ? 95u : 124u, C_BLACK);
        cv_oy = pass ? -124 : 0;
        if (ui.menu == 2) {
            int32_t x;
            x = cv_text(4, 4, &FONT_L, "SPAMPY", RGB(0, 255, 255));
            cv_text(x + 11, 4, &FONT_L, "37", RGB(255, 0, 190));
            cv_text(4, 38, &FONT_TINY, "CUSTOM FIRMWARE", RGB(255, 0, 190));
            cv_text(4, 57, &FONT_TINY, "SMK-37 ELITE", RGB(0, 255, 255));
            cv_text(4, 86, &FONT_TINY, "VERSION 10.9", C_WHITE);
            cv_text(4, 116, &FONT_TINY, "SPAMPY 37 EDITION", C_HI);
        } else {
            uint32_t first = sec < 3u ? 0u : 3u, last = sec < 3u ? 3u : MS_COUNT;
            uint32_t rows = MS_FIRST[sec + 1u] - MS_FIRST[sec];
            uint32_t row0 = ((ui.menu_sel - MS_FIRST[sec]) / 4u) * 4u;
            int32_t x = 4;
            /* Two tab groups: SCREEN/LIGHTS/AUDIO, then TOUCH/SYSTEM. */
            for (i = first; i < last; i++) {
                int32_t w = text_w(&FONT_TINY, MS_NAME[i]);
                if (i == sec)
                    cv_rect(x - 2, 3, w + 4, 18, C_LINE);
                cv_text(x, 4, &FONT_TINY, MS_NAME[i], i == sec ? C_WHITE : C_DIM);
                x += w + 14;
            }
            for (i = MS_FIRST[sec] + row0; i < MS_FIRST[sec + 1u] && i < MS_FIRST[sec] + row0 + 4u; i++) {
                uint32_t r = i - MS_FIRST[sec] - row0;
                int32_t y = MI_Y0 + (int32_t)r * MI_DY, xv;
                int cur = i == ui.menu_sel;
                uint16_t vc;
                const char *v = mi_value(i, &vc);
                char k[4] = {'K', (char)('1' + r), 0, 0};
                cv_rect(4, y + 2, 4, MI_DY - 8, cur ? C_WHITE : TE_COL[r & 3u]);   /* the knob's colour */
                xv = cv_text(14, y, &FONT_S, k, TE_COL[r & 3u]);
                cv_text(xv + 6, y, &FONT_S, MI_NAME[i], cur ? C_WHITE : C_GRAY);
                if (v[0] && text_w(&FONT_M, v) <= 222) {
                    xv = cv_text(14, y + 24, &FONT_M, v, cur && vc == C_HI ? C_WHITE : vc);
                } else if (v[0]) {                      /* (too wide for the large type: WHITE KEYS) */
                    xv = cv_text(14, y + 24, &FONT_S, v, cur && vc == C_HI ? C_WHITE : vc);
                } else {
                    xv = cv_text(14, y + 24, &FONT_S, "OCT+ OPENS", cur ? C_WHITE : C_DIM);
                }
                if (i == MI_RATE && usb_rate != usb_rate_now())
                    cv_text(xv + 8, y + 24, &FONT_M, "RESTART", C_AMB);   /* (usb.c: at the next start) */
#if FELUCCA_CDC
                if (i == MI_SERIAL && usb_serial != usb_cdc_now())
                    cv_text(xv + 8, y + 30, &FONT_S, "RESTART", C_AMB);   /* (usb.c: at the next start) */
#endif
                if (i == MI_CPU1 && !mi_cpu1_have())
                    cv_text(xv + 8, y + 30, &FONT_S, "NOT RUNNING", C_AMB);   /* (cpu1.c: ABOUT says 1 CORE) */
            }
            /* Four settings already occupy the complete screen: the help
             * footer is only safe on three-row pages. */
            if (rows <= 3u) {
                if (sec != MS_SYSTEM) cv_text(4, MI_Y0 + 3 * MI_DY + 10, &FONT_TINY, "SELECT SECTION  KNOB SETS", C_DIM);
                if (sec != MS_SYSTEM) cv_text(4, MI_Y0 + 3 * MI_DY + 22, &FONT_TINY, "OCT+ OK   OCT- CLOSE", C_DIM);   /* (rows .. 218) */
            }
        }
        cv_oy = 0;
        cv_blit(0, H_HEAD + 1 + pass * 124u);
    }
}

UI_SMALL static void enc_drop(void)                             /* knob turns nobody takes */
{
    uint32_t k;
    for (k = 0; k < NE; k++)
        panel_enc(k);
}

UI_SMALL static void menu_close(void)
{
    if (song.playing || transport_req)
        settings_later = 1;                            /* (a flash write stops the audio: once stopped) */
    else
        settings_save();                               /* palette / panel table, if changed */
    ui.menu = 0;
    ui.force = 1;
    go_home();
}

/* item i: a knob turned s (> 0 right, < 0 left), or 0: OCT+ (steps round, toggles, or opens) */
UI_SMALL static void mi_set(uint32_t i, int32_t s)
{
    switch (i) {
    case MI_ACCEL:                                     /* (2.7) right ON, left OFF; OCT+ toggles (ui_input.c accel) */
        knob_accel_off = (uint8_t)(s > 0 ? 0u : s < 0 ? 1u : !knob_accel_off);
        break;
    case MI_ZOOM:
    case MI_LOWCUT: {                                  /* right ON, left OFF; OCT+ toggles */
        uint32_t *v = i == MI_LOWCUT ? &settings.lowcut : &settings.zoom;
        *v = s > 0 ? 1u : s < 0 ? 0u : !*v;
        fx_lowcut = (uint8_t)(settings.lowcut != 0);
        break;
    }
    case MI_USB:                                       /* right FULL, left MASTER */
        usb_full = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !usb_full);
        break;
#if FELUCCA_CDC
    case MI_SERIAL:
        usb_serial = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !usb_serial);
        break;
#endif
    case MI_RATE:                                      /* (2.7 beta) AUTO 44.1 48: the knob steps (stops at the ends),
                                                        * OCT+ round; at the next start (usb.c usb_rate_mode) */
        if (s > 0 && usb_rate < 2u)
            usb_rate++;
        else if (s < 0 && usb_rate > 0u)
            usb_rate--;
        else if (!s)
            usb_rate = (uint8_t)((usb_rate + 1u) % 3u);
        break;
    case MI_KEYVEL:
    case MI_PADVEL: {
        uint8_t *v = i == MI_KEYVEL ? &vel_mode : &pad_vel_mode;
        if (s > 0 && *v + 1u < VEL_N) (*v)++;
        else if (s < 0 && *v > 0u) (*v)--;
        else if (!s) *v = (uint8_t)((*v + 1u) % VEL_N);
        loud_dirty = 1;                               /* written in the compact Elite settings record */
        ui.force = 1;
        break;
    }
    case MI_CPU1:                                      /* right ON, left OFF; at once (the next block renders so) */
        cpu1_off = (uint8_t)(s > 0 ? 0u : s < 0 ? 1u : !cpu1_off);
        cpu1_units = cpu1_off ? 0 : -1;
        if (!cpu1_off && !cpu1_on())                   /* 2.7: core 1 starts only at power-on */
            ui_message("ON AT NEXT POWER-ON");
        break;
    case MI_NOTES:
        lights_notes = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !lights_notes);
        break;
#if BOARD_SMK37
    case MI_PADLIGHT:
        padlight_on = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !padlight_on);
        ui.force = 1;
        break;
    case MI_PADCOL:
    case MI_PADBRIGHT:
    case MI_PADFLASH:
    case MI_BOOTWAVE:
    case MI_BOOTCOL: {
        uint8_t *v = i == MI_PADCOL ? &padlight_color : i == MI_PADBRIGHT ? &padlight_bright : i == MI_PADFLASH ? &padlight_flash : i == MI_BOOTWAVE ? &bootwave : &bootwave_color;
        uint32_t n = i == MI_PADCOL || i == MI_BOOTCOL ? PADCOL_N : i == MI_PADBRIGHT ? PADBRIGHT_N : i == MI_PADFLASH ? PADFLASH_N : BOOTWAVE_N;
        if (s > 0 && *v + 1u < n) (*v)++;
        else if (s < 0 && *v > 0u) (*v)--;
        else if (!s) *v = (uint8_t)((*v + 1u) % n);
        if (i == MI_PADCOL || i == MI_PADBRIGHT || i == MI_PADFLASH)
            padlight_on = PADLIGHT_ON;             /* choosing a pad setting activates the lamp */
        ui.force = 1;
        break;
    }
#endif
    case MI_LIGHTS:
    case MI_KEYS: {                                    /* brighter / dimmer (stops at the ends); OCT+ steps round */
        uint8_t *v = i == MI_LIGHTS ? &lights_lvl : &lights_keys;
        uint32_t n = i == MI_LIGHTS ? LIGHTS_N : KEYS_N;
        if (s > 0 && *v + 1u < n)
            (*v)++;
        else if (s < 0 && *v > 0u)
            (*v)--;
        else if (!s)
            *v = (uint8_t)((*v + 1u) % n);
        if (i == MI_KEYS && lights_keys && !lights_lvl)
            lights_lvl = LIGHTS_LOW;                   /* keys lit need a level: the lowest */
        break;
    }
    case MI_LCLEAR:                                    /* (2.6) every learned CC: OCT+ */
        if (!s)
            ui_message(ml_clear_all() ? "LEARN CLEARED" : "NOTHING LEARNED");
        break;
    case MI_PANEL:                                     /* actions: OCT+ only */
        if (!s) {
            panel_setup();
            ui.force = 1;
        }
        break;
    case MI_ABOUT:
        if (!s) {
            ui.menu = 2;
            ui.force = 1;
        }
        break;
    case MI_NEON:
        if (!s) neon_game_start();
        break;
    case MI_RUSH:
        if (!s) rush_start();
        break;
    case MI_BLOCKS:
        if (!s) blocks_start();
        break;
    default:
        break;
    }
}

/* menu: SELECT the section, KNOB 1..3 its settings, PRESETS the cursor, OCT+ ok, OCT- close (ABOUT -> the section) */
UI_SMALL static void menu_input(uint32_t pressed)
{
    int32_t s;
    uint32_t k, ok = (pressed >> panel.btn[B_OCTUP]) & 1u, back = (pressed >> panel.btn[B_OCTDN]) & 1u;
    uint32_t sel = ui.menu_sel % MI_COUNT, sec = mi_sec(sel), n = MS_FIRST[sec + 1u] - MS_FIRST[sec];
    if (back) {
        if (ui.menu == 2)
            ui.menu = 1, ui.force = 1;
        else
            menu_close();
        return;
    }
    if (ui.menu != 1) {
        enc_drop();
        return;
    }
    if ((s = panel_enc(EN_SELECT)) != 0) {             /* the section before / after (stops at the ends) */
        int32_t to = clamp((int32_t)sec + (s > 0 ? 1 : -1), 0, MS_COUNT - 1);
        if ((uint32_t)to != sec) {
            ui.menu_sel = MS_FIRST[to];
            ui.force = 1;
        }
        enc_drop();
        return;
    }
    if ((s = panel_enc(EN_PRESET)) != 0)               /* the cursor, round the section's rows */
        ui.menu_sel = (uint8_t)(MS_FIRST[sec] + (sel - MS_FIRST[sec] + (s > 0 ? 1u : n - 1u)) % n);
    { uint32_t row0 = ((sel - MS_FIRST[sec]) / 4u) * 4u;
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0 && row0 + k < n) {
            ui.menu_sel = (uint8_t)(MS_FIRST[sec] + row0 + k);   /* cursor follows the knob turned */
            mi_set(MS_FIRST[sec] + row0 + k, s);
        }
    }
    if (ok)
        mi_set(ui.menu_sel % MI_COUNT, 0);
    enc_drop();                                        /* swallow the rest while the menu is up */
}
