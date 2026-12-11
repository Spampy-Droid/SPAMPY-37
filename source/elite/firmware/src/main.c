/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* FELUCCA boot and main loop. Boot order: WDT first, boot-loop guard, fatal
 * vectors, guards; then LCD, input (TIMER5 IRQ, 10 kHz), audio (ALNK0 IRQ). */
#ifndef UI_SMALL                 /* (2.7) compiled for size: not the audio path (gfx.c UI_SMALL); the host tests: nothing */
#define UI_SMALL
#endif
extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
extern uint32_t _pool_start[], _pool_end[], _rt_start[], _rt_end[], _rt_load[];
extern uint32_t _c1_start[], _c1_end[], _c1_load[];
extern uint32_t _lr_start[], _lr_end[];

/* .lowram (app.ld): the SRAM between the second core's loop and the boot status words at 0x01C07F00, which no
 * FM-1 firmware had used before (Felucca's map keeps it for RAM-run debug, which SLOOP has no build for). It holds
 * the reverb lines, the second core's stacks and the render split's scratch (fx.c), so the split costs the RAM
 * region nothing. Proved once at boot: every word takes and gives back a pattern, then the region is zeroed as
 * .pool is. Console: lowram (1 proved, 2 a word failed: the build must not rely on this SRAM). */
static uint8_t lowram_ok;
UI_SMALL static uint8_t lowram_test(void)
{
    uint32_t *d, bad = 0;
    for (d = _lr_start; d < _lr_end; d++)
        *d = ~(uint32_t)(uintptr_t)d;
    for (d = _lr_start; d < _lr_end; d++)
        bad |= *d != ~(uint32_t)(uintptr_t)d;
    for (d = _lr_start; d < _lr_end; d++)
        *d = 0;
    return bad ? 2u : 1u;
}
UI_SMALL static uint32_t lowram_state(void) { return lowram_ok; }   /* console.c */

/* core 0's two stacks (app.ld: 24 KB from _ustack_lo, 8 KB from _sstack_lo), never measured before: painted at boot
 * with a mark up to 512 B below whichever of sp / ssp / usp sits in each region (the live frames), so the console
 * can say how deep each has gone since (stack_free, sstack_free: bytes above the guard band never reached) and which
 * region the main loop runs on (sp). What they say decides whether _guard0 may move up and the pool grow. */
extern char _ustack_top[];
#define STACK_MARK 0x4B4D5453u                  /* "STMK" */
UI_SMALL static void stack_paint(char *lo, char *top)
{
    uint32_t a = (uint32_t)(uintptr_t)lo, lim = (uint32_t)(uintptr_t)top, p[3], i, *d;
    p[0] = fm1_sp();                            /* (fm1_guard.h) */
    p[1] = fm1_ssp();
    p[2] = fm1_usp();
    for (i = 0; i < 3u; i++)
        if (p[i] >= a + 512u && p[i] < lim + 512u && p[i] - 512u < lim)
            lim = p[i] - 512u;
    for (d = (uint32_t *)lo; (uint32_t)(uintptr_t)d < lim; d++)
        *d = STACK_MARK;
}
UI_SMALL static uint32_t stack_free(const char *lo, const char *top)   /* bytes of marks still in place, from the guard band up */
{
    const uint32_t *d = (const uint32_t *)lo;
    while ((const char *)d < top && *d == STACK_MARK)
        d++;
    return (uint32_t)((const char *)d - lo);
}
UI_SMALL static uint32_t stack_free_main(void) { return stack_free(_ustack_lo, _ustack_top); }   /* console.c */
UI_SMALL static uint32_t stack_free_sup(void) { return stack_free(_sstack_lo, _sstack_top); }
UI_SMALL static uint32_t stack_sp(void) { return fm1_sp(); }


/* TIMER5 outranks ALNK0 (timer5_start): the scan keeps its pace while a half buffer renders. Nested in
 * the render it only scans and counts ms; the USB and UART polls wait for the first tick after the
 * render, so usb_poll never runs nested. The USB audio stream cannot wait (one packet per 1 ms frame, a
 * render takes up to a few ms): uac_service also runs nested. It touches only EP4 (INDEX set on every
 * access) and the consumer side of the audio ring, and usb_poll never runs nested, so the two never
 * interleave. The time spent nested is handed to the audio ISR: its load figures stay render-only.
 * (After Felucca 1.0.) */
void fm1_timer5_irq(void)
{
    static uint32_t sub, owed;
    uint32_t t0 = fm1_ticks(), usb_due = sub % 5u == 0u;
    fm1_timer5_ack();
    felucca_dbg.timer_irqs++;
    fm1_input_tick();
    {   /* milliseconds from the 24 MHz TIMER4 (robust to a late tick) */
        static uint32_t last, acc;
        acc += t0 - last;
        last = t0;
        while (acc >= 1000u * FM1_TICKS_PER_US) {
            acc -= 1000u * FM1_TICKS_PER_US;
            fm1_ms++;
        }
    }
    if (usb_due)
        owed |= 1u;                             /* 2 kHz: all USB SIE traffic lives here */
#if FELUCCA_UART
    if (sub % 5u == 2u)
        owed |= 2u;                             /* 2 kHz: <= ~7 bytes per call at 31250 baud */
#endif
    if (++sub == 10u)
        sub = 0;
    if (felucca_dbg.in_audio) {
        felucca_dbg.nested++;
#if FELUCCA_UAC
        if (usb_due)
            uac_service();
#endif
        t5_nested_ticks += fm1_ticks() - t0;
        return;
    }
    if (owed & 1u)
        usb_poll();
#if FELUCCA_UART
    if (owed & 2u)
        uart_midi_poll();
#endif
    owed = 0;
}
extern void isr_timer5(void);

UI_SMALL static void timer5_start(void)                 /* OSC /4 = 6 MHz, PRD 600 -> 10 kHz */
{
    /* above ALNK0 (3): the tick may nest into the audio render (a few us; plain registers, the
     * MIDI rings are single-producer / single-consumer). Below it, a tick waited for the render
     * and the column it had lit stayed on longer: the LEDs shimmered, beating against the audio
     * blocks (1378 / s against the 909 / s scan) */
    fm1_timer5_start(isr_timer5, 4);
}

#if BOARD_SMK37
/* Pitch = conventional +/- two semitones; MOD = gentle vibrato.  Both wheels
 * calibrate themselves from the resting position and never edit a preset. */
static void smk_wheels(void)
{
    static smk_pw_t pw;
    static smk_mw_t mw;
    if (fm1_in.frames < 300u)
        return;
    perf_bend = smk_pw_bend(&pw, &wcal, fm1_in.wheel[0], fm1_ms, 2u, 2u);
    perf_modw = smk_mw_val(&mw, &wcal, fm1_in.wheel[1]);
}

/* Two programmable fader banks.  A fader only takes control after its
 * physical position reaches the value already stored in the target. */
static int16_t smk_fader_value(uint8_t target)
{
    switch (target) {
    case SMK_FD_TRK1: return trk[0].p[P_LEVEL];
    case SMK_FD_TRK2: return trk[1].p[P_LEVEL];
    case SMK_FD_TRK3: return trk[2].p[P_LEVEL];
    case SMK_FD_TRK4: return trk[3].p[P_LEVEL];
    case SMK_FD_DRUM: return song.g[G_DRLVL];
    case SMK_FD_SEL_LEVEL: return is_drum(TSEL) ? song.g[G_DRLVL] : TSEL->p[P_LEVEL];
    case SMK_FD_SEL_FILTER: return TSEL->p[P_TFLT] + 64;
    case SMK_FD_SEL_REVERB: return is_drum(TSEL) ? song.g[G_DRREV] : TSEL->p[P_REV];
    case SMK_FD_SEL_DELAY: return is_drum(TSEL) ? song.g[G_DRDLY] : TSEL->p[P_DLY];
    case SMK_FD_SEL_PAN: return TSEL->p[P_PAN] + 64;
    case SMK_FD_SEL_DIST: return TSEL->p[P_DIST];
    case SMK_FD_SEL_CHOR: return TSEL->p[P_CHOR];
    default: return -1;
    }
}

static void smk_fader_write(uint8_t target, uint8_t v)
{
    switch (target) {
    case SMK_FD_TRK1: trk[0].p[P_LEVEL] = (int16_t)v; break;
    case SMK_FD_TRK2: trk[1].p[P_LEVEL] = (int16_t)v; break;
    case SMK_FD_TRK3: trk[2].p[P_LEVEL] = (int16_t)v; break;
    case SMK_FD_TRK4: trk[3].p[P_LEVEL] = (int16_t)v; break;
    case SMK_FD_DRUM: song.g[G_DRLVL] = (int16_t)v; break;
    case SMK_FD_SEL_LEVEL: if (is_drum(TSEL)) song.g[G_DRLVL] = (int16_t)v; else TSEL->p[P_LEVEL] = (int16_t)v; break;
    case SMK_FD_SEL_FILTER: TSEL->p[P_TFLT] = (int16_t)v - 64; break;
    case SMK_FD_SEL_REVERB: if (is_drum(TSEL)) song.g[G_DRREV] = (int16_t)v; else TSEL->p[P_REV] = (int16_t)v; break;
    case SMK_FD_SEL_DELAY: if (is_drum(TSEL)) song.g[G_DRDLY] = (int16_t)v; else TSEL->p[P_DLY] = (int16_t)v; break;
    case SMK_FD_SEL_PAN: TSEL->p[P_PAN] = (int16_t)v - 64; break;
    case SMK_FD_SEL_DIST: TSEL->p[P_DIST] = (int16_t)v; break;
    case SMK_FD_SEL_CHOR: TSEL->p[P_CHOR] = (int16_t)v; break;
    default: break;
    }
}

/* Real pickup avoids jumps after a bank, target, track or sound change. */
static void smk_faders(void)
{
    static uint8_t last[4] = {0xFFu, 0xFFu, 0xFFu, 0xFFu};
    static uint8_t armed[4], expected[4];
    static uint8_t bank = 0xFFu, sel = 0xFFu;
    uint32_t i;
    if (bank != smk_fader_bank || sel != song.sel) {
        bank = smk_fader_bank;
        sel = song.sel;
        for (i = 0; i < 4u; i++) last[i] = 0xFFu, armed[i] = 0u, expected[i] = 0xFFu;
    }
    for (i = 0; i < 4u; i++) {
        uint32_t v = fm1_in.fader[i];
        uint8_t target = smk_fader_target[smk_fader_bank & 1u][i] % SMK_FD_N;
        int16_t live = smk_fader_value(target);
        uint8_t crossed;
        if (target == SMK_FD_OFF || live < 0) { last[i] = (uint8_t)v; armed[i] = 0u; expected[i] = 0xFFu; continue; }
        if (live > 127) live = 127;
        if (expected[i] == 0xFFu || (armed[i] && live != expected[i])) armed[i] = 0u;
        if (last[i] == 0xFFu || fm1_in.frames < 200u) { last[i] = (uint8_t)v; continue; }
        if (v == last[i]) continue;
        crossed = ((last[i] <= (uint8_t)live && v >= (uint8_t)live) ||
                   (last[i] >= (uint8_t)live && v <= (uint8_t)live) ||
                   (v + 2u >= (uint8_t)live && v <= (uint32_t)live + 2u));
        last[i] = (uint8_t)v;
        if (!armed[i] && !crossed) continue;
        armed[i] = 1u;
        smk_fader_write(target, (uint8_t)v);
        expected[i] = (uint8_t)v;
        /* A fader changes project state just like a knob.  Mark it as user
         * input so the idle autosave writes the new mix after the move ends;
         * otherwise levels could disappear after a power cycle. */
        ui_input_ms = fm1_ms;
        song_dirty = 1;
        ui.force = 1;
    }
}

static void smk_boot_color(uint8_t c, uint8_t *r, uint8_t *g, uint8_t *b)
{
    static const uint8_t rgb[PADCOL_N][3] = {{0,210,255},{255,0,175},{165,65,255},{0,70,255},{0,220,90},{255,185,0},{255,255,255}};
    *r = rgb[c % PADCOL_N][0]; *g = rgb[c % PADCOL_N][1]; *b = rgb[c % PADCOL_N][2];
}

/* Three-second opening wave for the Testarossa splash.  It uses only the
 * pad LEDs and ends with every pad off, before normal UI control starts. */
UI_SMALL static void smk_boot_hola(void)
{
    uint32_t start = fm1_ms, p;
    while ((uint32_t)(fm1_ms - start) < 3000u) {
        uint32_t q = ((fm1_ms - start) / 82u) % 30u;
        uint32_t head = q < 16u ? q : 30u - q;
        for (p = 0; p < SMK_NPAD; p++) {
            uint32_t d = p > head ? p - head : head - p;
            uint8_t r = 0, g = 0, b = 0;
            if (bootwave == BOOTWAVE_NEON) {
                if (!d) r = 230;
                else if (d == 1u) g = 150, b = 205;
                else if (d == 2u) g = 35, b = 55;
            } else if (bootwave == BOOTWAVE_RAINBOW && d < 3u) {
                smk_boot_color((uint8_t)((p + q) % PADCOL_N), &r, &g, &b);
                if (d == 1u) r = (uint8_t)(r * 3u / 5u), g = (uint8_t)(g * 3u / 5u), b = (uint8_t)(b * 3u / 5u);
                if (d == 2u) r = (uint8_t)(r / 4u), g = (uint8_t)(g / 4u), b = (uint8_t)(b / 4u);
            } else if (bootwave == BOOTWAVE_COLOR && d < 3u) {
                smk_boot_color(bootwave_color, &r, &g, &b);
                if (d == 1u) r = (uint8_t)(r * 3u / 5u), g = (uint8_t)(g * 3u / 5u), b = (uint8_t)(b * 3u / 5u);
                if (d == 2u) r = (uint8_t)(r / 4u), g = (uint8_t)(g / 4u), b = (uint8_t)(b / 4u);
            }
            if (bootwave == BOOTWAVE_OFF)
                padled_set(p, 0, 0, 0);
            else
                padled_set(p, r, g, b);
        }
        padled_flush();
        fm1_delay_ms(40);
    }
    for (p = 0; p < SMK_NPAD; p++)
        padled_set(p, 0, 0, 0);
    padled_flush();
}
#endif

UI_SMALL static void hexs(char *b, uint32_t v)
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        b[i] = "0123456789ABCDEF"[(v >> (28u - 4u * i)) & 15u];
    b[8] = 0;
}

UI_SMALL static void fm1_fault(const fm1_crash_t *c)
{
    char b[12];
    uint32_t t0;
    fm1_audio_stop();
    lcd_fill(0, 0, 240, 240, RGB(160, 0, 0));
    draw_text_box(0, 8, 240, &FONT_TINY, "SPAMPY CRASH", C_WHITE, 1);
    hexs(b, c->vec);
    draw_text_box(10, 40, 220, &FONT_TINY, b, C_WHITE, 0);
    hexs(b, c->pc);
    draw_text_box(10, 60, 220, &FONT_TINY, b, C_WHITE, 0);
    hexs(b, c->emu);
    draw_text_box(10, 84, 220, &FONT_TINY, b, C_WHITE, 0);
    hexs(b, c->dbg);
    draw_text_box(10, 102, 220, &FONT_TINY, b, C_WHITE, 0);
    hexs(b, c->rets);
    draw_text_box(10, 120, 220, &FONT_TINY, b, C_WHITE, 0);
    hexs(b, c->sp);                                     /* (2.7.1) more to read on a photo of it: the stack, */
    draw_text_box(10, 144, 220, &FONT_TINY, b, C_WHITE, 0);
    {                                                   /* the second core (state 3 = running, how many late jobs) */
        char t[28];
        str_cpy(t, "C1 ", sizeof t);
        fmt_int(t + str_len(t), (int32_t)cpu1_state);
        str_cpy(t + str_len(t), " LATE ", 7);
        fmt_int(t + str_len(t), (int32_t)(cpu1_timeouts > 99u ? 99u : cpu1_timeouts));
        draw_text_box(10, 162, 220, &FONT_TINY, t, C_WHITE, 0);
    }
    t0 = fm1_ticks();
    while ((uint32_t)(fm1_ticks() - t0) < 10000u * 1000u * FM1_TICKS_PER_US)   /* (2.7.1: 10 s, time for a photo) */
        ;
    fm1_reboot();
}

/* power-on: three parts with their default sounds (TRK_DEF), the drum track, empty patterns */
UI_SMALL static void felucca_init(void)
{
    uint32_t i;
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    fm6_init();                               /* every part's FM6 patch: the init voice */
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        track_defaults(t);
        if (i < NPART) {
            set_engine_of(t, TRK_DEF[i][0]);
            apply_preset_to(t, TRK_DEF[i][1]);   /* with its sends */
            t->engine = t->eng_req;
        }
        track_defaults_steps(t);              /* the sequencers start empty */
    }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;        /* the 808 kit */
    TDRUM->p[P_E1] = 1;                       /* KIT LOCK: new drum hits keep their source kit */
    song.sel = 0;
#if BOARD_SMK37
    /* The three-second splash plays before the main-loop K1 reader runs.
     * Start its audio at the restored Master level, never at the old 50%
     * provisional value. */
    song.master_q12 = (smk_master * smk_master) >> 8;
#else
    song.master_q12 = 2048;
#endif
    autosave_resume();                        /* the project as it was left (project.c) */
    song.g[G_SYNC] = (int16_t)lights_sync;    /* a setting of the FM-1 (panel.c) */
    song.g[G_MIDI] = (int16_t)lights_mout;
    song.g[G_ROUTE] = (int16_t)lights_min;
    song.g[G_CH1] = midi_set[0], song.g[G_CH2] = midi_set[1], song.g[G_CH3] = midi_set[2], song.g[G_CH4] = midi_set[10];
    song.g[G_DRCH] = midi_set[3], song.g[G_CHOTH] = midi_set[4], song.g[G_BEND] = midi_set[5];
    song.g[G_FXCH] = midi_set[6];
    song.g[G_DRMAP] = midi_set[7];                   /* (2.7) GLO > MIDI 3: DR MAP */
    song.g[G_CLKOUT] = midi_set[9];                  /* (2.7) GLO > MIDI 3: CLK OUT */
    song.g[G_RMCH] = midi_set[8];                    /* (2.7) GLO > MIDI 3: REMOTE */                    /* (2.7) GLO > MIDI 3: FX CH */   /* settings of the FM-1) */
    layers_init();                            /* the panel's layer buttons for the keys (ui_layers.c) */
    go_home();
    ui.force = 1;
}

UI_SMALL static void fm1_main(void)
{
    int32_t knob = 512 * 16;
    uint32_t healthy_since;
#if BOARD_SMK37
    uint16_t smk_master_seen = 0xFFFFu;
    uint32_t smk_master_save_due = 0;
#endif
    persist_boot();
#if BOARD_SMK37
    /* persist_boot may have restored the last K1 Master value.  Seed the
     * smoothing filter from that same value; otherwise its old 50% default
     * briefly overwrites the restored level at every power-on. */
    knob = smk_master * 16;
#endif
#if FELUCCA_OTA
    if (flash_ok)
        ota_boot_cleanup();                             /* staging area left by an update */
#endif
    settings_init();
    lcd_init();
    sloop_splash();                                     /* the SLOOP logo (splash.c) */
    if (felucca_dbg.magic != DBG_MAGIC) {
        memset(&felucca_dbg, 0, sizeof felucca_dbg);
        felucca_dbg.magic = DBG_MAGIC;
    }
    felucca_dbg.boots++;
    felucca_dbg.max_us = 0;
    felucca_dbg.in_audio = 0;                       /* .noinit: a reset inside the audio ISR left it set, and
                                                       TIMER5 would treat every tick as nested (no USB poll) */
    felucca_dbg.prev_stage = felucca_dbg.stage;     /* a WDT reset leaves the last breadcrumb here */
    felucca_dbg.prev_page = felucca_dbg.page;
    felucca_dbg.prev_home = felucca_dbg.home;
    felucca_dbg.prev_frames = felucca_dbg.ui_frames;
    felucca_dbg.prev_rst = fm1_boot.p3_rst;
    fm1_input_init();
    fm1_adc_init();
    panel_init();
    felucca_init();
    cpu1_boot();                                        /* the second core: at power-on, before the audio and the
                                                         * timers (X0X: started later it never reaches its entry);
                                                         * if it does not answer, SLOOP runs on one core (cpu1.c) */
    audio_init();
#if FELUCCA_CDC
    usb_cdc_on = usb_serial;                            /* menu USB SERIAL (persist_boot read it): before USB starts */
#endif
#if FELUCCA_UAC && FELUCCA_UAC_48K
    usb_rate_mode = usb_rate;                           /* menu USB RATE (2.7 beta), the same way */
#endif
    usb_start();
#if FELUCCA_UART
    uart_midi_init();
#endif
    timer5_start();
    fm1_guard_lock_top();
    fm1_irq_enable_all();
    fm1_delay_ms(30);
    if ((fm1_in.buttons & 3u) == 3u) {
        panel_setup();                        /* OCT- + OCT+ held at power-on */
        settings_save();
    }
#if BOARD_SMK37
    smk_boot_hola();                                     /* Testarossa artwork + ciano/fucsia pad wave, 3 s */
#else
    fm1_delay_ms(3000);                                 /* show the opening artwork for three seconds */
#endif
    lcd_fill(0, 0, 240, 240, C_BLACK);

    healthy_since = fm1_ms;
    for (;;) {
        uint32_t m = fm1_ms;
        fm1_wdt_feed();
        usb_retry(fm1_ms);
        if ((uint32_t)(m - healthy_since) >= 30000u && bootguard.pending) {
            bootguard_clear(&bootguard);     /* 30 s of this boot, even if TIMER4 survived reset */
        }
        {
            int32_t b = fm1_adc_read(FM1_ADC_BATT);     /* battery: slow IIR */
            if (b > 0)
                song.batt_raw = song.batt_raw ? song.batt_raw + (b - song.batt_raw) / 32 : b;
        }
        {
            int32_t a = fm1_adc_read(FM1_ADC_MASTER);
            if (a >= 0) {
                uint32_t k10;
                knob += (a * 16 - knob) / 8;
                k10 = (uint32_t)(knob / 16);
                if (ed_master) {                               /* (2.7) the LIVE page's level, until the knob turns */
                    if (ed_master_k == 0xFFFFu)
                        ed_master_k = (uint16_t)k10;
                    if (k10 + 48u < ed_master_k || k10 > ed_master_k + 48u)
                        ed_master = 0;
                    else
                        k10 = (ed_master - 1u) * 1023u / 126u;
                }
                song.master_q12 = (k10 * k10) >> 8;            /* 0 .. ~4096 */
#if BOARD_SMK37
                if (smk_master_seen == 0xFFFFu) {
                    /* First ADC read after boot establishes the saved position;
                     * it is not a user turn and must not open the volume screen. */
                    smk_master_seen = (uint16_t)smk_master;
                } else if (smk_master_seen != (uint16_t)smk_master) {
                    smk_master_seen = (uint16_t)smk_master;
                    ui_master_volume_notice((uint32_t)smk_master);
                    smk_master_save_due = m + 1200u;            /* save only after the turn stops */
                }
#endif
            }
        }
#if BOARD_SMK37
        if (smk_master_save_due && (int32_t)(m - smk_master_save_due) >= 0 && !song.playing && !transport_req) {
            smk_master_save_due = 0;
            loud_dirty = 1;                         /* side record carries the remembered Master */
            settings_save();
        }
        smk_wheels();
        smk_faders();
#endif
        {   /* OCT- + OCT+ held 5 s, stopped: enter UBOOT with RAM intact (debug / update); a countdown
             * shows from 2 s, letting go cancels it. Not while playing: on the drum track these are the
             * ghost / hard modifiers, held for a long time */
            static uint32_t t0, shown;
            uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
            if ((fm1_in.buttons & both) != both || song.playing) {
                if (shown)
                    ui_say("UPDATE MODE ", "CANCELLED");
                shown = 0;
                t0 = fm1_ms;
            } else if (fm1_ms - t0 > 2000u && fm1_ms - t0 <= 5000u) {
                uint32_t left = (5000u - (fm1_ms - t0) + 999u) / 1000u;
                if (left != shown) {
                    char d[4] = {(char)('0' + left), '.', '.', 0};
                    ui_say("UPDATE MODE IN ", d);
                    shown = left;
                }
            } else if (fm1_ms - t0 > 5000u) {
                fm1_audio_stop();
#if FELUCCA_ARRANGER
                persist_flush_now();                    /* (live sections, song, project: RAM-only so far) */
#endif
                lcd_fill(0, 0, 240, 240, C_BLACK);
                draw_text_box(0, 110, 240, &FONT_TINY, "UBOOT", RGB(80, 120, 255), 1);
                usb_detach();
                fm1_delay_ms(30);
                bootguard.pending = 0;                  /* intentional reset: not a failed boot */
                fm1_enter_uboot();
            }
        }
#if FELUCCA_OTA
        ed_service();                                   /* web editor SysEx */
        ota_service();                                  /* M-UPGRADE handshake */
        if (usb.ota_req) {                              /* M-UPGRADE upgrade command */
            usb.ota_req = 0;
            panic_req = (1u << NTRK) - 1u;               /* every track (bit per track) */
#if FELUCCA_ARRANGER
            persist_flush_now();                        /* an update ends in a reset: RAM-only work first */
#endif
            if (flash_ok)
                ota_session();                          /* returns only if nothing was committed */
            lcd_fill(0, 0, 240, 240, C_BLACK);
            ui.force = 1;
        }
#endif
        if (usb.uboot_req) {                            /* SysEx F0 22 24 35 7D F7 from the host */
            fm1_audio_stop();
#if FELUCCA_ARRANGER
            persist_flush_now();                    /* (live sections, song, project: RAM-only so far) */
#endif
            lcd_fill(0, 0, 240, 240, C_BLACK);
            draw_text_box(0, 110, 240, &FONT_TINY, "UBOOT (USB)", C_WHITE, 1);
            fm1_delay_ms(20);
            usb_detach();
            fm1_delay_ms(30);
            bootguard.pending = 0;
            fm1_enter_uboot();
        }
#if FELUCCA_CDC
        cdc_task();
#endif
        felucca_dbg.ui_frames++;
        felucca_dbg.page = ui.page;
        felucca_dbg.home = ui.home;
        felucca_dbg.stage = 1;
        ui_input();
        felucca_dbg.stage = 2;
        ui_leds();
#if BOARD_SMK37
        padled_flush();
#endif
        ui_draw();
        felucca_dbg.stage = 8;
        autosave_tick();                                /* the working project into flash, when quiet */
#if FELUCCA_ARRANGER
        sections_flush();                               /* live sections / the recorded song, when quiet */
#endif
        felucca_dbg.stage = 9;
        while (fm1_ms - m < 15u) {                               /* ~60 UI frames/s at most */
            ui_input();
#if FELUCCA_OTA
            ed_service();                       /* editor replies without waiting for the next frame */
#endif
        }
    }
}

UI_SMALL void fm1_cstart(void)
{
    uint32_t *s, *d, p3, src, wdt, boot_mode;
    fm1_time_init();
    fm1_supplies_stock();                       /* (2.7) VDC14 1.60 V, SYSVDD 1.38 V, as M-VAVE's firmware: both cores
                                                 * read the flash and SRAM right on every unit (fm1_sys.h) */
    fm1_reset_reason();
    p3 = fm1_boot.p3_rst;
    src = fm1_boot.rst_src;
    wdt = fm1_boot.wdt_con;
    fm1_wdt_arm(0x0D);
    if ((p3 & 1u) && !(p3 & (4u | 0x40u)))
        bootguard_clear(&bootguard);           /* a power-on (not a watchdog or soft reset): no failed boot to count */
    boot_mode = bootguard_begin(&bootguard);
    if (boot_mode == BOOT_ROM) {
        fm1_enter_uboot();
    }
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++)
        *d = 0;
    for (d = _pool_start; d < _pool_end; d++)
        *d = 0;
    lowram_ok = lowram_test();                  /* .lowram proved and zeroed (app.ld) */
    stack_paint(_ustack_lo, _ustack_top);       /* the stacks painted below their live frames (console: stack_free) */
    stack_paint(_sstack_lo, _sstack_top);
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++)
        *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++)
        *d = *s;                                /* flash driver code that must run from RAM */
    for (s = _c1_load, d = _c1_start; d < _c1_end; s++, d++)
        *d = *s;                                /* the second core's waiting loop (fm1_cpu1.h) */
    fm1_mailbox_clear();
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    fm1_boot.p3_rst = (uint8_t)p3;
    fm1_boot.rst_src = src;
    fm1_boot.wdt_con = (uint8_t)wdt;
#if FELUCCA_OTA
    if (boot_mode == BOOT_RECOVERY || recovery_key())
        recovery_main();
#else
    if (boot_mode == BOOT_RECOVERY) fm1_enter_uboot();
#endif
    fm1_main();
    for (;;)
        ;
}
