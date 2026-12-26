/* SPDX-License-Identifier: MPL-2.0 */
/* Jungle Breaker: PG_SEQ. SEQ: the sequencer of the break's slices (2 bars of 16 steps on the white keys). EDIT: the
 * randomizer. A step is pats.p[].st[k]: [0] 0 HOLD (the step before rings on), 1 LOOP, 2 + a slice, JS_STOP; [2]
 * reverse, flam, velocity and filter (app.c sf_*) */
#define JS_STOP 255u
#define JS_N 32u                         /* 2 bars of 16ths */
static uint8_t js_rnd;                   /* the randomizer shown */
static uint8_t js_bar, js_sel;           /* the bar shown, the step selected (0..15 of it) */
static uint8_t js_aud[16];               /* a white key auditioning slice + 1 */
static uint8_t js_amt[4] = {40u, 20u, 10u, 20u};   /* CHAOS, REV/STOP, FLAM, VEL/FILTER, % */
static uint8_t js_groove = 1u;
static uint8_t js_has_undo;
static struct { uint8_t st[JS_N][4]; int8_t filt[JS_N]; uint8_t pi; } js_undo;
static uint32_t js_seed;
static int8_t js_head = -1;

static uint32_t js_rand(uint32_t n)
{
    if (!js_seed)
        js_seed = plat_ms() * 2654435761u | 1u;
    js_seed ^= js_seed << 13;
    js_seed ^= js_seed >> 17;
    js_seed ^= js_seed << 5;
    return n ? js_seed % n : 0u;
}
static uint32_t js_step(void) { return js_bar * 16u + js_sel; }
static uint32_t js_natural(uint32_t k) { uint32_t n = n_slices(); return n ? k * n / JS_N : 0u; }
static void js_done(void)
{
    set_dirty = 1u;
    foot_dirty = 1u;
    ui.redraw |= RG_WAVE | RG_FOOT | RG_BLOCKS | RG_HEAD;
}
static void js_put(uint32_t k, uint32_t v, uint32_t rev, uint32_t vel, uint32_t flam, int32_t filt)
{
    uint8_t *b = pat_now()->st[k];
    b[0] = (uint8_t)v;
    b[1] = 0u;
    b[2] = (uint8_t)(rev & 1u);          /* (ratchet 1) */
    sf_set(set.pattern, k, vel, flam, filt);
    pat_step_out(k);
}
static void js_open(uint32_t rnd)
{
    ui.page = PG_SEQ;
    ui.seqv = SV_BAR;
    ui.seq_lane = SL_BREAK1;
    ui.seq_brk = 1u;
    js_rnd = (uint8_t)rnd;
    lcd_fill(0, 44, 240, SQ_H, C_BLACK);
    app_say(rnd ? "RANDOMIZER" : "SEQUENCER", rnd ? "EDIT: NEW ONE" : js_bar ? "BAR 2" : "BAR 1");
    js_done();
}
static void js_bar_set(uint32_t b)
{
    js_bar = (uint8_t)(b & 1u);
    app_say("SEQUENCER", js_bar ? "BAR 2" : "BAR 1");
    ui.redraw |= RG_WAVE | RG_FOOT | RG_BLOCKS | RG_HEAD;
}
static void js_seq_button(void)          /* SEQ: in; on the sequencer, the other bar */
{
    if (ui.page == PG_SEQ && !js_rnd)
        js_bar_set(js_bar ^ 1u);
    else
        js_open(0u);
}
static void js_save_undo(void)
{
    uint32_t k;
    memcpy(js_undo.st, pat_now()->st, sizeof js_undo.st);
    for (k = 0; k < JS_N; k++)
        js_undo.filt[k] = (int8_t)sf_filt(set.pattern, k);
    js_undo.pi = (uint8_t)(set.pattern % NPAT);
    js_has_undo = 1u;
}
static void js_do_undo(void)             /* back, and again: forth */
{
    uint32_t k;
    uint8_t st[JS_N][4];
    int8_t filt[JS_N];
    if (!js_has_undo || js_undo.pi != set.pattern % NPAT) {
        app_say("UNDO", "NOTHING");
        return;
    }
    memcpy(st, js_undo.st, sizeof st);
    memcpy(filt, js_undo.filt, sizeof filt);
    js_save_undo();
    for (k = 0; k < JS_N; k++) {
        memcpy(pat_now()->st[k], st[k], 4u);
        sf_set(set.pattern, k, st[k][2] >> 4 & 3u, st[k][2] >> 3 & 1u, filt[k]);
        pat_step_out(k);
    }
    app_say("UNDO", "");
    js_done();
}
static uint32_t js_role(uint32_t role, uint32_t fallback)   /* a slice of that role, any one */
{
    const brk_break_t *b = brk_get_break();
    uint8_t c[32];
    uint32_t i, m = 0u;
    if (b)
        for (i = 0; i < b->nslices && i < 32u; i++)
            if (b->roles[i] >> role & 1u)
                c[m++] = (uint8_t)i;
    return m ? c[js_rand(m)] : fallback;
}
static void js_roll(void)                /* a new pattern of the slices */
{
    uint32_t k, n = n_slices();
    if (!n)
        return;
    js_save_undo();
    for (k = 0; k < JS_N; k++) {
        uint32_t v = 1u, rev = 0u, vel = 0u, flam = 0u, half = k % 16u;
        int32_t filt = 0;
        uint32_t main_hit = js_groove && (half == 0u || half == 4u || half == 12u);
        if (main_hit)
            v = 2u + js_role(half ? BRK_ROLE_SNARE : BRK_ROLE_KICK, js_natural(k));
        else {
            if (js_rand(100u) < (k & 1u ? js_amt[0] / 3u : js_amt[0]))
                v = 2u + js_rand(n);
            if (js_rand(100u) < js_amt[1]) {
                if (k && !js_rand(4u))
                    v = JS_STOP;
                else
                    rev = 1u;
            }
        }
        if (v != JS_STOP) {
            if (js_rand(100u) < js_amt[2] / (main_hit ? 3u : 1u))
                flam = 1u;
            if (js_rand(100u) < js_amt[3]) {
                if (!main_hit && js_rand(2u))
                    vel = 1u + js_rand(3u);
                else {
                    filt = (int32_t)(2u + js_rand(4u));
                    if (js_rand(2u))
                        filt = -filt;
                }
            }
            if ((rev || flam || vel || filt) && v == 1u)   /* (an effect wants a slice of its own on the step) */
                v = 2u + js_natural(k);
        }
        js_put(k, v, rev, vel, flam, filt);
    }
    app_say("RANDOM", "NEW PATTERN");
    js_done();
}
static void js_clear(void)
{
    uint32_t k;
    js_save_undo();
    for (k = 0; k < JS_N; k++)
        js_put(k, 1u, 0u, 0u, 0u, 0);
    app_say("PATTERN", "BACK TO THE LOOP");
    js_done();
}
static void js_key(uint32_t i, int down) /* a white key */
{
    if (i >= 16u)
        return;
    if (!down) {
        if (js_aud[i])
            brk_key((int)js_aud[i] - 1, 0);
        js_aud[i] = 0u;
        return;
    }
    if (js_rnd) {
        if (i == 0u)
            js_roll();
        else if (i == 1u)
            js_do_undo();
        else if (i == 2u) {
            js_groove ^= 1u;
            app_say("KEEP THE GROOVE", js_groove ? "ON" : "OFF");
            ui.redraw |= RG_WAVE;
        } else if (i == 3u)
            js_clear();
        return;
    }
    js_sel = (uint8_t)i;
    if (!playing_now()) {                /* stopped: hear it */
        uint32_t v = pat_now()->st[js_step()][0];
        uint32_t s = v >= 2u && v != JS_STOP ? v - 2u : js_natural(js_step());
        if (v != JS_STOP && v != 0u && s < n_slices()) {
            js_aud[i] = (uint8_t)(s + 1u);
            brk_key((int)s, 1);
        }
    }
    ui.redraw |= RG_WAVE | RG_FOOT;
}
/* CHROMATIC: the slice last played (or the one sounding) on the white keys, key 8 its own pitch, up and down the
 * scale */
static int8_t js_chr_key = -1, js_chr_slice;
static int js_chroma_keys(void)
{
    uint32_t w = brk_glt_word(set.pads.frz_pitch);
    return (w & BRK_GLTW_CHROMA) && (plat_keys() & PAD_BIT(PAD_FREEZE)) != 0u;
}
static void js_chroma(uint32_t i, int down)
{
    if (!down) {
        if (js_chr_key == (int8_t)i) {
            brk_chroma(-1, 0);
            js_chr_key = -1;
        }
        return;
    }
    if (js_chr_key < 0) {
        brk_status_t st;
        brk_status(&st);
        js_chr_slice = (int8_t)(ui.key_focus >= 0 ? ui.key_focus : st.slice >= 0 ? st.slice : 0);
    }
    js_chr_key = (int8_t)i;
    brk_chroma(js_chr_slice, chroma_pitch((int32_t)i - 7));
}
static void js_turn(int k, int32_t d)
{
    uint32_t st = js_step(), n = n_slices();
    uint8_t *b = pat_now()->st[st];
    uint32_t v = b[0], rev = b[2] & 1u, vel = sf_vel(set.pattern, st), flam = sf_flam(set.pattern, st);
    int32_t filt = sf_filt(set.pattern, st);
    if (k < 0 || k > 3)
        return;
    if (js_rnd) {
        js_amt[k] = (uint8_t)clamp((int32_t)js_amt[k] + d * 5, 0, 100);
        foot_dirty = 1u;
        ui.redraw |= RG_WAVE | RG_FOOT;
        return;
    }
    if (k == 0) {                        /* HOLD, LOOP, 1..n, STOP */
        int32_t x = v == JS_STOP ? (int32_t)n + 2 : (int32_t)v;
        x = clamp(x + (d > 0 ? 1 : -1), 0, (int32_t)n + 2);
        v = x == (int32_t)n + 2 ? JS_STOP : (uint32_t)x;
    } else if (k == 1) {
        uint32_t x = (uint32_t)clamp((int32_t)(rev | flam << 1) + (d > 0 ? 1 : -1), 0, 3);
        rev = x & 1u;
        flam = x >> 1;
    } else if (k == 2)
        vel = (uint32_t)clamp((int32_t)vel - (d > 0 ? 1 : -1), 0, 3);
    else
        filt = clamp(filt + (d > 0 ? 1 : -1), -8, 7);
    if (v == 1u && (rev || flam || vel || filt))   /* (LOOP with an effect: the loop's own slice written) */
        v = 2u + js_natural(st);
    js_put(st, v, rev, vel, flam, filt);
    js_done();
}
static const char *js_name(uint32_t i)
{
    static const char *const S[4] = {"SLICE", "REV/FLAM", "VELOCITY", "FILTER"};
    static const char *const R[4] = {"CHAOS", "REV/STOP", "FLAM", "VEL/FILT"};
    return js_rnd ? R[i & 3u] : S[i & 3u];
}
static void js_value(uint32_t i, char *t)
{
    static const char *const VN[4] = {"100%", "70%", "50%", "30%"}, *const FX[4] = {"OFF", "REV", "FLAM", "BOTH"};
    uint32_t st = js_step(), v = pat_now()->st[st][0];
    t[0] = 0;
    if (js_rnd) {
        int_text(js_amt[i & 3u], t);
        text_cat(t, "%");
    } else if (i == 0) {
        if (v == JS_STOP) text_cat(t, "STOP");
        else if (v == 0u) text_cat(t, "HOLD");
        else if (v == 1u) text_cat(t, "LOOP");
        else int_text((int32_t)v - 1, t);
    } else if (i == 1)
        text_cat(t, FX[(pat_now()->st[st][2] & 1u) | sf_flam(set.pattern, st) << 1]);
    else if (i == 2)
        text_cat(t, VN[sf_vel(set.pattern, st)]);
    else {
        int32_t f = sf_filt(set.pattern, st);
        if (!f) text_cat(t, "OFF");
        else {
            text_cat(t, f < 0 ? "LP " : "HP ");
            int_text(f < 0 ? -f : f, t + 3);
        }
    }
}
static float js_norm(uint32_t i)
{
    uint32_t st = js_step(), v = pat_now()->st[st][0], n = n_slices();
    if (js_rnd)
        return (float)js_amt[i & 3u] * 0.01f;
    if (i == 0)
        return v == JS_STOP ? 1.0f : (float)v / (float)(n + 2u);
    if (i == 1)
        return (float)((pat_now()->st[st][2] & 1u) | sf_flam(set.pattern, st) << 1) / 3.0f;
    if (i == 2)
        return (float)(3u - sf_vel(set.pattern, st)) / 3.0f;
    return (float)(sf_filt(set.pattern, st) + 8) / 15.0f;
}
static void js_picture_steps(uint32_t bar, int32_t y, int32_t h, int full)   /* a bar's 16 steps */
{
    uint32_t i;
    char t[8];
    for (i = 0; i < 16u; i++) {
        uint32_t k = bar * 16u + i, v = pat_now()->st[k][0], vel = sf_vel(set.pattern, k);
        int32_t x = (int32_t)(i * 15u), hh = h * (int32_t)(10u - (vel == 1u ? 3u : vel == 2u ? 5u : vel == 3u ? 7u : 0u)) / 10;
        int head = js_head == (int8_t)k;
        cv_rect(x + 1, y, 13, h, C_BLOCK);
        if (v == JS_STOP) {
            cv_rect(x + 4, y + h / 2 - 3, 7, 7, head ? C_WHITE : C_AMB);
        } else if (v == 0u)
            cv_rect(x, y + h - 4, 15, 3, head ? C_WHITE : C_GRAY);
        else
            cv_rect(x + 1, y + h - hh, 13, hh, head ? C_WHITE : v == 1u ? C_LINE : C_HI);
        if (i % 4u == 0u)
            cv_rect(x + 1, y + h + 1, 13, 1, C_GRAY);
        if (!full)
            continue;
        if (!js_rnd && i == js_sel) {
            cv_rect(x, y - 3, 15, 2, C_WHITE);
            cv_rect(x, y + h + 3, 15, 2, C_WHITE);
        }
        t[0] = 0;
        if (v == JS_STOP) text_cat(t, "X");
        else if (v == 0u) text_cat(t, "-");
        else int_text((int32_t)(v == 1u ? js_natural(k) : v - 2u) + 1, t);
        cv_text(x + (15 - text_w(&FONT_XS, t)) / 2, y + h + 7, &FONT_XS, t, v >= 2u ? C_WHITE : C_DIM);
        if (pat_now()->st[k][2] & 1u)
            cv_text(x + 4, y + h + 20, &FONT_XS, "R", C_ICE);
        if (sf_flam(set.pattern, k))
            cv_text(x + 4, y + h + 31, &FONT_XS, "F", C_AMB);
        if (sf_filt(set.pattern, k))
            cv_text(x + 4, y + h + 42, &FONT_XS, sf_filt(set.pattern, k) < 0 ? "L" : "H", C_GRAY);
    }
}
static void js_picture(int32_t top)
{
    char t[24] = "BAR ";
    cv_oy = -top;
    if (js_rnd) {
        cv_text(4, 2, &FONT_B, "RANDOMIZER", C_HI);
        text_cat(t, "1");
        cv_text(4, 22, &FONT_XS, "BAR 1", C_DIM);
        js_picture_steps(0u, 34, 30, 0);
        cv_text(4, 72, &FONT_XS, "BAR 2", C_DIM);
        js_picture_steps(1u, 84, 30, 0);
        cv_text(4, 124, &FONT_XS, "KEY 1 NEW    KEY 2 UNDO", C_WHITE);
        cv_text(4, 137, &FONT_XS, js_groove ? "KEY 3 GROOVE: ON" : "KEY 3 GROOVE: OFF", js_groove ? C_HI : C_GRAY);
        cv_text(4, 150, &FONT_XS, "KEY 4 BACK TO THE LOOP", C_WHITE);
    } else {
        cv_text(4, 2, &FONT_B, js_bar ? "BAR 2 / 2" : "BAR 1 / 2", C_HI);
        t[0] = 0;
        text_cat(t, "STEP ");
        int_text((int32_t)js_sel + 1, t + 5);
        cv_text(236 - text_w(&FONT_B, t), 2, &FONT_B, t, C_WHITE);
        js_picture_steps(js_bar, 28, 70, 1);
        if (js_head >= 0)                /* (the other bar playing: told at the bottom) */
            cv_text(4, 152, &FONT_XS, (uint32_t)js_head / 16u == js_bar ? "PLAYING" : js_bar ? "PLAYING BAR 1" : "PLAYING BAR 2",
                    C_DIM);
    }
}
static void js_draw(const brk_status_t *st)
{
    int32_t top;
    js_head = (int8_t)(st->playing && st->step >= 0 ? st->step % (int32_t)JS_N : -1);
    for (top = 0; top < SQ_H; top += 60) {
        int32_t h = SQ_H - top < 60 ? SQ_H - top : 60;
        cv_begin(240, (uint32_t)h, C_BLACK);
        js_picture(top);
        cv_blit(0, (uint32_t)(44 + top));
    }
}
static uint32_t js_lit(void)             /* the white keys' lights */
{
    uint32_t i, m = 0u;
    if (js_rnd)
        return 0x0001u | (js_has_undo ? 2u : 0u) | (js_groove ? 4u : 0u) | 8u;
    for (i = 0; i < 16u; i++)
        if (pat_now()->st[js_bar * 16u + i][0] >= 2u)
            m |= 1u << i;
    if (js_head >= 0 && (uint32_t)js_head / 16u == js_bar)
        lit_head = (int8_t)(js_head % 16);
    return m;
}
