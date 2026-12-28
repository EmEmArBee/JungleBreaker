/* Jungle Breaker: the break's POINTS and the SAMPLER.
 * SEL + PLAY: SAMPLER in and out: a white key plays the break from its point to the end, in time, then the loop again.
 * SEL + EDIT: the editor of the points of the mode on (SLICES, or SAMPLER's STARTs): white key picks a point and plays
 * it, K1 moves it, K2 finely, K3 to the hit before or after, K4 (SAMPLER's) the release, SEL + K4 the 16th, OCT- that
 * point as it was, OCT+ twice all. HOME, a page button or SEL + EDIT: out. Kept per break in kx2 (with SAVE). */
#define PT_TAG 0x50u
#define PT_F_GATE 1u                     /* released: the sound stops */
#define PT_F_FREE 2u                     /* started at once, not on a 16th */
#define PT_GAP 256u                      /* two slices' least distance, samples */
static uint8_t smp_on, pt_ed;
static uint8_t pt_sel, pt_key = 255u;    /* the point edited; the key sounding */
static uint32_t pt_all_t;                /* OCT+'s first press */
static struct {                          /* a break in RAM as it was loaded, and as last written to */
    const brk_break_t *b;
    uint32_t id, orig[BRK_MAX_SLICES + 1], put[BRK_MAX_SLICES + 1];
} pt_c[3];
static uint32_t pt_next_c;
static uint32_t pt_flags(void) { return kx2.pt_tag == PT_TAG ? kx2.pt_flags : 0u; }
static void pt_clear_all(void)           /* RESET ALL */
{
    kx2.pt_tag = PT_TAG;
    kx2.pt_flags = 0u;
    kx2.pt_next = 0u;
    memset(kx2.pts, 0, sizeof kx2.pts);
}
static uint32_t pt_id(const brk_break_t *b)
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < sizeof b->name && b->name[i]; i++)
        h = (h ^ (uint8_t)b->name[i]) * 16777619u;
    h = (h ^ b->len) * 16777619u;
    return h ? h : 1u;
}
static pt_brk_t *pt_find(uint32_t id, int make)
{
    uint32_t i;
    if (kx2.pt_tag != PT_TAG) {
        if (!make)
            return 0;
        pt_clear_all();
    }
    for (i = 0; i < PT_BREAKS; i++)
        if (kx2.pts[i].id == id)
            return &kx2.pts[i];
    if (!make)
        return 0;
    for (i = 0; i < PT_BREAKS && kx2.pts[i].id; i++)
        ;
    if (i == PT_BREAKS)                  /* (full: the oldest taken) */
        i = kx2.pt_next++ % PT_BREAKS;
    memset(&kx2.pts[i], 0, sizeof kx2.pts[i]);
    kx2.pts[i].id = id;
    return &kx2.pts[i];
}
static uint32_t pt_n(const brk_break_t *b) { return b->nslices < 16u ? b->nslices : 16u; }   /* (slices edited) */
static uint32_t pt_at(uint32_t len, uint32_t v) { return (uint32_t)(((uint64_t)v * len) >> 16); }
static uint16_t pt_frac(uint32_t len, uint32_t s)
{
    uint32_t v = (uint32_t)((((uint64_t)s << 16) + len - 1u) / (len ? len : 1u));
    return (uint16_t)(v > 65535u ? 65535u : v);
}
/* the break's slices as the player put them (each frame: a break loaded again is its own again until written) */
static uint32_t *pt_orig(const brk_break_t *b)
{
    uint32_t i, id = pt_id(b), n = b->nslices + 1u;
    for (i = 0; i < 3u; i++)
        if (pt_c[i].b == b && pt_c[i].id == id && !memcmp(pt_c[i].put, b->slice, n * 4u))
            return pt_c[i].orig;
    for (i = 0; i < 3u && pt_c[i].b != b; i++)
        ;
    if (i == 3u)
        i = pt_next_c++ % 3u;
    pt_c[i].b = b;
    pt_c[i].id = id;
    memcpy(pt_c[i].orig, b->slice, n * 4u);
    memcpy(pt_c[i].put, b->slice, n * 4u);
    return pt_c[i].orig;
}
static void pt_apply(void)
{
    brk_break_t *b = (brk_break_t *)brk_get_break();
    const pt_brk_t *e;
    uint32_t *o, i, k, n, id;
    if (!b || !b->len || !b->nslices || b->nslices > BRK_MAX_SLICES || b->wr)
        return;
    o = pt_orig(b);
    id = pt_id(b);
    e = pt_find(id, 0);
    n = pt_n(b);
    for (i = 0; i < n; i++) {
        uint32_t s = e && e->has & 1u ? pt_at(b->len, e->sl[i]) : o[i];
        if (s > b->slice[i + 1u] && i + 1u >= n)
            s = b->slice[i + 1u];
        b->slice[i] = s;
    }
    for (k = 0; k < 3u; k++)
        if (pt_c[k].b == b)
            memcpy(pt_c[k].put, b->slice, (b->nslices + 1u) * 4u);
}
/* SAMPLER's point i: the player's, else the break's slice i */
static uint32_t pt_start(const brk_break_t *b, uint32_t i)
{
    const pt_brk_t *e = pt_find(pt_id(b), 0);
    if (e && e->has & 2u)
        return pt_at(b->len, e->pt[i & 15u]);
    return b->slice[i % b->nslices];
}
static uint32_t pt_count(const brk_break_t *b) { return smp_on ? 16u : pt_n(b); }
static uint32_t pt_get(const brk_break_t *b, uint32_t i) { return smp_on ? pt_start(b, i) : b->slice[i]; }
static void pt_put(const brk_break_t *b, uint32_t i, int32_t s)
{
    pt_brk_t *e = pt_find(pt_id(b), 1);
    uint32_t j;
    int32_t lo = 0, hi = (int32_t)b->len - (int32_t)PT_GAP;
    if (smp_on) {
        if (!(e->has & 2u)) {
            for (j = 0; j < 16u; j++)
                e->pt[j] = pt_frac(b->len, b->slice[j % b->nslices]);
            e->has |= 2u;
        }
        e->pt[i] = pt_frac(b->len, (uint32_t)clamp(s, lo, hi));
    } else {
        if (i)
            lo = (int32_t)(b->slice[i - 1u] + PT_GAP);
        hi = (int32_t)b->slice[i + 1u] - (int32_t)PT_GAP;
        if (hi < lo)
            return;
        if (!(e->has & 1u)) {
            for (j = 0; j < pt_n(b); j++)
                e->sl[j] = pt_frac(b->len, b->slice[j]);
            e->has |= 1u;
        }
        e->sl[i] = pt_frac(b->len, (uint32_t)clamp(s, lo, hi));
    }
    pt_apply();
}
static int32_t pt_level(const brk_break_t *b, uint32_t at)   /* a 256-sample window's mean level */
{
    uint32_t i, s = 0u;
    if (at + 256u > b->len)
        return 0;
    for (i = 0; i < 256u; i += 2u)
        s += (uint32_t)(b->pcm[at + i] < 0 ? -b->pcm[at + i] : b->pcm[at + i]);
    return (int32_t)(s / 128u);
}
static int pt_hit_at(const brk_break_t *b, uint32_t at)   /* a hit begins at window `at` */
{
    int32_t now = pt_level(b, at), was = at >= 512u ? (pt_level(b, at - 512u) + pt_level(b, at - 256u)) / 2 : 0;
    return now > 900 && now > was * 2;
}
static int32_t pt_hit(const brk_break_t *b, uint32_t from, int32_t dir)   /* the next hit that way, -1 none */
{
    int32_t at = (int32_t)(from / 128u) * 128 + dir * 1024;
    for (; at >= 0 && at + 256 <= (int32_t)b->len; at += dir * 128)
        if (pt_hit_at(b, (uint32_t)at)) {
            while (at >= 128 && pt_hit_at(b, (uint32_t)at - 128u))
                at -= 128;               /* (back to its start) */
            return at;
        }
    return -1;
}
static void pt_redraw(void) { ui.redraw |= RG_BLOCKS | RG_FOOT; }
static void pt_play(uint32_t i)          /* key / point i sounds */
{
    const brk_break_t *b = brk_get_break();
    if (!b || !b->len)
        return;
    brk_sample((int32_t)pt_get(b, i), !(pt_flags() & PT_F_FREE) && !pt_ed);
    pt_key = (uint8_t)i;
}
static void pt_release(uint32_t i)
{
    if (pt_key == i && (pt_ed || pt_flags() & PT_F_GATE)) {
        brk_sample(-1, 0);
        pt_key = 255u;
    }
}
static void pt_leave(void)               /* the editor closed */
{
    pt_ed = 0u;
    lcd_fill(0, 86, 240, 154, C_BLACK);
    ui.redraw = RG_ALL;
}
static void pt_open(void)
{
    uint32_t i;
    pt_ed = 1u;
    pt_sel = 0u;
    for (i = 0; i < 16u; i++)
        brk_key((int)i, 0);
    ui.page = PG_HOME;
    ui.hkick = 0u;
    ui.pad_focus = -1;
    ui.redraw = RG_ALL;
    app_say(smp_on ? "SAMPLER STARTS" : "SLICES", "HOME TO EXIT");
}
static void pt_mode(void)                /* SEL + PLAY */
{
    uint32_t i;
    smp_on ^= 1u;
    pt_key = 255u;
    for (i = 0; i < 16u; i++)
        brk_key((int)i, 0);
    brk_sample(-1, 0);
    lcd_fill(0, 86, 240, 106, C_BLACK);
    ui.redraw = RG_ALL;
    app_say("SAMPLER", smp_on ? "ON" : "OFF");
}
static void pt_reset(int all)
{
    const brk_break_t *b = brk_get_break();
    pt_brk_t *e;
    uint32_t *o, i = pt_sel;
    if (!b || !(e = pt_find(pt_id(b), 0)) || !(e->has & (smp_on ? 2u : 1u)))
        return;
    if (all) {
        e->has &= (uint8_t)~(smp_on ? 2u : 1u);
        if (!e->has)
            e->id = 0u;
        pt_apply();
        app_say("ALL POINTS", "AS THEY WERE");
    } else {
        o = pt_orig(b);
        if (smp_on)
            e->pt[i] = pt_frac(b->len, b->slice[i % b->nslices]);
        else
            pt_put(b, i, (int32_t)o[i]);
        app_say("THIS POINT", "AS IT WAS");
    }
    changed();
    pt_redraw();
}
static void pt_knob(int k, int32_t d, int sel)
{
    const brk_break_t *b = brk_get_break();
    int32_t s;
    if (!b || !b->len)
        return;
    if (k == 3) {
        uint32_t f = pt_flags(), bit = sel ? PT_F_FREE : PT_F_GATE;
        if (kx2.pt_tag != PT_TAG)
            pt_clear_all();
        if (!smp_on)
            return;
        /* right: STOP / FREE, left: PLAY ON / 1/16 */
        kx2.pt_flags = (uint8_t)(d > 0 ? f | bit : f & ~bit);
        app_say(sel ? "KEY START" : "ON RELEASE",
                sel ? d > 0 ? "AT ONCE" : "ON THE 16TH" : d > 0 ? "STOPS" : "PLAYS ON");
    } else {
        s = (int32_t)pt_get(b, pt_sel);
        if (k == 2) {
            s = pt_hit(b, (uint32_t)s, d > 0 ? 1 : -1);
            if (s < 0)
                return;
        } else
            s += d * (k == 0 ? (int32_t)(b->len / 256u) : 48);
        pt_put(b, pt_sel, s);
    }
    changed();
    pt_redraw();
}
static uint32_t pt_x(const brk_break_t *b, uint32_t s, uint32_t lo, uint32_t span)
{
    return s <= lo ? 0u : (uint32_t)((uint64_t)(s - lo) * 239u / (span ? span : 1u));
}
/* two bands of 52 rows: the whole break with its points, then (the editor) the point's neighbourhood */
static void pt_wave(const brk_break_t *b, uint32_t y, uint32_t lo, uint32_t span, int zoom)
{
    uint32_t x, i, n = pt_count(b);
    int32_t pos = brk_sample_pos();
    char t[8];
    cv_begin(240, 52, C_BLACK);
    for (x = 0; x < 240u; x++) {
        uint32_t a = lo + (uint32_t)((uint64_t)x * span / 240u), z = lo + (uint32_t)((uint64_t)(x + 1u) * span / 240u),
                 step_ = z > a + 24u ? (z - a) / 24u : 1u, j;
        int32_t pk = 0, h;
        for (j = a; j < z && j < b->len; j += step_) {
            int32_t v = b->pcm[j] < 0 ? -b->pcm[j] : b->pcm[j];
            if (v > pk)
                pk = v;
        }
        h = pk * 22 / 32768 + 1;
        cv_rect((int32_t)x, 29 - h, 1, 2 * h, C_GRAY);
    }
    for (i = 0; i < n; i++) {
        uint32_t s = pt_get(b, i);
        int on = pt_ed ? i == pt_sel : i == pt_key && pos >= 0;
        int32_t px;
        if (s < lo || s >= lo + span)
            continue;
        px = (int32_t)pt_x(b, s, lo, span);
        cv_rect(px, 8, on ? 2 : 1, 44, on ? C_WHITE : C_HI);
        int_text((int32_t)i + 1, t);
        if (on || zoom)
            cv_text(px > 222 ? 222 : px + 2, 0, &FONT_T, t, on ? C_WHITE : C_HI);
        else if (!(i & 1u))
            cv_text(px > 226 ? 226 : px, 0, &FONT_T, t, C_DIM);
    }
    if (pos >= 0 && (uint32_t)pos >= lo && (uint32_t)pos < lo + span)
        cv_rect((int32_t)pt_x(b, (uint32_t)pos, lo, span), 8, 1, 44, C_AMB);
    cv_blit(0, y);
}
static void pt_draw(void)
{
    const brk_break_t *b = brk_get_break();
    uint32_t s, span, lo;
    if (!b || !b->len)
        return;
    pt_wave(b, 88u, 0u, b->len, 0);
    if (!pt_ed) {                        /* SAMPLER's screen: what it is */
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 8, &FONT_XS, "SAMPLER", C_HI);
        cv_text(6, 28, &FONT_T, pt_flags() & PT_F_GATE ? "KEY UP: STOPS" : "KEY UP: PLAYS ON", C_GRAY);
        cv_text(234 - text_w(&FONT_T, "SEL+EDIT: STARTS"), 28, &FONT_T, "SEL+EDIT: STARTS", C_DIM);
        cv_blit(0, 140u);
        return;
    }
    s = pt_get(b, pt_sel);
    span = b->len / 8u;
    lo = s > span / 4u ? s - span / 4u : 0u;
    pt_wave(b, 140u, lo, span, 1);
}
static void pt_foot(void)
{
    const brk_break_t *b = brk_get_break();
    static const char *const N[4] = {"MOVE", "FINE", "TO HIT", "RELEASE"};
    uint32_t i;
    char t[16];
    cv_begin(240, 48u, C_BLACK);
    for (i = 0; i < 4u; i++) {
        int32_t x = (int32_t)i * 60;
        t[0] = 0;
        if (i == 0u) {
            text_cat(t, smp_on ? "KEY " : "SL ");
            int_text((int32_t)pt_sel + 1, t + (smp_on ? 4 : 3));
        } else if (i == 1u && b && b->len) {
            uint32_t m = (uint32_t)((uint64_t)pt_get(b, pt_sel) * 1000u / b->len), l;
            int_text((int32_t)(m / 10u), t);
            text_cat(t, ".");
            for (l = 0; t[l]; l++)
                ;
            int_text((int32_t)(m % 10u), t + l);
            text_cat(t, "%");
        } else if (i == 2u)
            text_cat(t, "< >");
        else
            text_cat(t, !smp_on ? "-" : pt_flags() & PT_F_GATE ? "STOP" : "PLAY ON");
        cv_rect(x + 2, 6, 56, 40, C_BLOCK);
        cv_text(x + 30 - text_w(&FONT_T, N[i]) / 2, 9, &FONT_T, N[i], C_GRAY);
        cv_text(x + 30 - text_w(&FONT_XS, t) / 2, 27, &FONT_XS, t, C_WHITE);
    }
    cv_blit(0, 192u);
}
static void pt_frame(const brk_status_t *st)
{
    static int32_t last = -1;
    static const brk_break_t *lb;
    int32_t p = brk_sample_pos() < 0 ? -1 : brk_sample_pos() >> 9;
    (void)st;
    pt_apply();
    if ((pt_ed || (smp_on && ui.page == PG_HOME)) && (p != last || lb != brk_get_break())) {
        last = p;
        lb = brk_get_break();
        ui.redraw |= RG_BLOCKS;
    }
    if (pt_ed)
        ui.pad_focus = -1;
}
