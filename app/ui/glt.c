/* Jungle Breaker: GLITCH's pattern editor, SEL + the GLITCH key (again, or HOME, out). 16 cells, a 16th each, on the
 * 16 white keys: a press, the next treatment. K1 PATTERN, K2 GRID, K3 AMOUNT (a factory pattern's; an edited one plays
 * as drawn), K4 three detents right: the factory one back. GLITCH sounds while it is open. */
#define GLT_TAG 0x67u
#define GLT_RESET_N 3u
static uint8_t glt_ed;                   /* open */
static uint8_t glt_rst_n;
static uint32_t glt_rst_t;
static const char *const GLT_CELL[BRK_GK] = {"-", "ST32", "ST64", "CRSH", "DOWN", "UP", "REV"};
static const char *const GLT_LONG[BRK_GK] = {"CLEAN", "STUTTER 1/32", "STUTTER 1/64", "CRUSH", "BEND DOWN", "BEND UP",
                                             "REVERSE"};
static uint32_t glt_word(void) { return brk_glt_word(set.pads.frz_pitch); }
static uint32_t glt_mask(void) { return kx2.glt_tag == GLT_TAG ? kx2.glt_mask : 0u; }
static void glt_push(void)               /* the edited patterns to the engine */
{
    uint32_t v;
    for (v = 0; v < 8u; v++)
        brk_glitch_user(v, glt_mask() >> v & 1u ? kx2.glt[v] : 0);
}
static void glt_clear_all(void)          /* RESET ALL */
{
    kx2.glt_tag = GLT_TAG;
    kx2.glt_mask = 0u;
    memset(kx2.glt, 0, sizeof kx2.glt);
}
static uint32_t glt_cells(void) { return 16u >> BRK_GLTW_GRID(glt_word()); }
static uint32_t glt_cell(uint32_t i)     /* cell i of the grid shown: its treatment */
{
    uint32_t w = glt_word(), var = BRK_GLTW_VAR(w), c = (i << BRK_GLTW_GRID(w)) & 15u;
    if (glt_mask() >> var & 1u)
        return ((uint32_t)kx2.glt[var][c >> 1] >> (c & 1u) * 4u & 15u) % BRK_GK;
    return brk_glitch_kind(w, i);
}
static void glt_put(uint32_t var, uint32_t c, uint32_t kind)
{
    uint32_t sh = (c & 1u) * 4u;
    kx2.glt[var][c >> 1] = (uint8_t)((kx2.glt[var][c >> 1] & ~(15u << sh)) | kind << sh);
}
static void glt_own(void)                /* the pattern shown becomes the player's: the factory one, to start from */
{
    uint32_t w = glt_word(), var = BRK_GLTW_VAR(w), c;
    if (kx2.glt_tag != GLT_TAG)
        glt_clear_all();
    if (kx2.glt_mask >> var & 1u)
        return;
    for (c = 0; c < 16u; c++)
        glt_put(var, c, brk_glitch_kind(w, c >> BRK_GLTW_GRID(w)));
    kx2.glt_mask |= (uint8_t)(1u << var);
}
static void glt_redraw(void)
{
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void glt_tap(uint32_t i)          /* white key i: its cell's next treatment */
{
    uint32_t w = glt_word(), var = BRK_GLTW_VAR(w), g = BRK_GLTW_GRID(w), kind, c;
    char t[12];
    if (i >= glt_cells())
        return;
    kind = (glt_cell(i) + 1u) % BRK_GK;
    glt_own();
    for (c = 0; c < 1u << g; c++)
        glt_put(var, (i << g) + c, kind);
    glt_push();
    changed();
    t[0] = 0;
    text_cat(t, "STEP ");
    int_text((int32_t)i + 1, t + 5);
    app_say(t, GLT_LONG[kind]);
    glt_redraw();
}
static void glt_knob(int k, int32_t d)
{
    uint32_t var = BRK_GLTW_VAR(glt_word()), now = plat_ms();
    if (k == 0)
        glt_turn(3, d);
    else if (k == 1)
        glt_turn(1, d);
    else if (k == 2) {
        if (glt_mask() >> var & 1u)
            return;
        glt_turn(2, d);
    } else {
        if (d < 0 || now - glt_rst_t > 1500u)
            glt_rst_n = 0u;
        glt_rst_t = now;
        if (d < 0 || !(glt_mask() >> var & 1u))
            return;
        if (++glt_rst_n < GLT_RESET_N) {
            app_say("FACTORY", "TURN ON TO RESET");
            return;
        }
        glt_rst_n = 0u;
        kx2.glt_mask &= (uint8_t)~(1u << var);
        glt_push();
        app_say("PATTERN", "FACTORY AGAIN");
    }
    changed();
    glt_redraw();
}
static void glt_open(void)
{
    uint32_t i, w = glt_word();
    glt_ed = 1u;
    glt_rst_n = 0u;
    if (w & BRK_GLTW_CHROMA)             /* (the editor is GLITCH's, not CHROMA's) */
        set.pads.frz_pitch = (float)(w & ~BRK_GLTW_CHROMA);
    for (i = 0; i < 16u; i++)
        brk_key((int)i, 0);
    ui.page = PG_HOME;
    ui.hkick = 0u;
    ui.pad_focus = -1;
    ui.redraw = RG_ALL;
    changed();
    app_say("GLITCH EDIT", "HOME TO EXIT");
}
static void glt_close(void)
{
    glt_ed = 0u;
    brk_pad(PAD_FREEZE, 0);
    lcd_fill(0, 86, 240, 154, C_BLACK);
    ui.redraw = RG_ALL;
}
static void glt_frame(const brk_status_t *st)   /* each frame while open: GLITCH held, the playing cell followed */
{
    static int last = -2;
    int p = st->playing ? brk_glitch_part() : -1;
    brk_pad(PAD_FREEZE, 1);
    ui.pad_focus = -1;
    if (p != last) {
        last = p;
        ui.redraw |= RG_BLOCKS;
    }
}
static void glt_draw(void)               /* two rows of eight */
{
    uint32_t band, i, n = glt_cells(), var = BRK_GLTW_VAR(glt_word());
    int now = brk_glitch_part();
    char t[24];
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 52, C_BLACK);
        if (!band) {
            t[0] = 0;
            text_cat(t, "PATTERN ");
            int_text((int32_t)var + 1, t + 8);
            cv_text(3, 2, &FONT_XS, t, C_HI);
            cv_text(100, 2, &FONT_T, glt_mask() >> var & 1u ? "EDITED" : "FACTORY", C_GRAY);
            cv_text(237 - text_w(&FONT_T, "HOME: EXIT"), 2, &FONT_T, "HOME: EXIT", C_DIM);
        }
        for (i = band * 8u; i < band * 8u + 8u; i++) {
            int32_t x = (int32_t)(i % 8u) * 30, y = band ? 4 : 18, h = 32;
            uint32_t kind;
            int on;
            if (i >= n)
                continue;
            kind = glt_cell(i);
            on = (int)i == now;
            cv_rect(x + 1, y, 28, h, on ? C_WHITE : kind ? C_HI : C_BLOCK);
            int_text((int32_t)i + 1, t);
            cv_text(x + 4, y + 2, &FONT_T, t, on || kind ? C_BLACK : C_DIM);
            cv_text(x + 15 - text_w(&FONT_T, GLT_CELL[kind]) / 2, y + 17, &FONT_T, GLT_CELL[kind],
                    on || kind ? C_BLACK : C_GRAY);
        }
        cv_blit(0, 88u + band * 52u);
    }
}
static void glt_foot(void)
{
    static const char *const N[4] = {"PATTERN", "GRID", "AMOUNT", "RESET"};
    uint32_t i, var = BRK_GLTW_VAR(glt_word());
    char t[16];
    cv_begin(240, 48u, C_BLACK);
    for (i = 0; i < 4u; i++) {
        int32_t x = (int32_t)i * 60;
        t[0] = 0;
        if (i == 0u)
            int_text((int32_t)var + 1, t);
        else if (i == 1u)
            glt_value(1, t);
        else if (i == 2u) {
            if (glt_mask() >> var & 1u) text_cat(t, "-");
            else glt_value(2, t);
        } else
            text_cat(t, glt_mask() >> var & 1u ? "3 >>" : "-");
        cv_rect(x + 2, 6, 56, 40, C_BLOCK);
        cv_text(x + 30 - text_w(&FONT_T, N[i]) / 2, 9, &FONT_T, N[i], C_GRAY);
        cv_text(x + 30 - text_w(&FONT_XS, t) / 2, 27, &FONT_XS, t, C_WHITE);
    }
    cv_blit(0, 192u);
}
