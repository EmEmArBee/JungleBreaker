/* SPDX-License-Identifier: MPL-2.0 */
/* Jungle Breaker: HAMMERHEAD, the granular glitch (MIX's first page). (Part of app.c's unity.) On a 16th, by GLITCH's
 * chance, the sound freezes into a grain repeated for that 16th (two at high CHAOS): CHAOS shortens the grain (a 32nd ..
 * 4 ms), and now and then plays one backwards, an octave off or from a little earlier. WET crossfades it in. */
#define HH_RING 8192u                    /* 186 ms */
static int16_t hh_ring[HH_RING];
static uint32_t hh_w, hh_rand = 0x2F6E2B1u;
static int32_t hh_left, hh_n, hh_g, hh_anchor, hh_live, hh_back;
static float hh_rate = 1.0f, hh_env;
static int hh_rev;
static volatile uint8_t hh_active;       /* (the page's flash) */

static float hh_rnd(void)
{
    hh_rand ^= hh_rand << 13;
    hh_rand ^= hh_rand >> 17;
    hh_rand ^= hh_rand << 5;
    return (float)(hh_rand >> 8) * (1.0f / 16777216.0f);
}
static void hh_process(float *l, float *r, uint32_t m, int new_step, int32_t step_n, float chaos, float chance,
                       float wet)
{
    uint32_t i;
    if (wet <= 0.0f) {
        hh_left = 0;
        hh_env = 0.0f;
    } else if (new_step && hh_rnd() < chance) {
        hh_left = step_n * (hh_rnd() < chaos * 0.4f ? 2 : 1);
        {                                /* half a 16th .. 4 ms (so the grain always repeats) */
            float g0 = 0.5f * (float)step_n;
            hh_g = (int32_t)(g0 * brk_exp2f(chaos * brk_log2f(0.004f * (float)BRK_SR / g0)));
            hh_g = hh_g < 32 ? 32 : hh_g > (int32_t)HH_RING / 2 ? (int32_t)HH_RING / 2 : hh_g;
        }
        hh_n = 0;
        hh_anchor = (int32_t)hh_w;       /* (the first grain: recorded as it plays) */
        hh_live = 1;
        hh_back = 0;
        hh_rev = 0;
        hh_rate = 1.0f;
    }
    hh_active = (uint8_t)(hh_left > 0);
    for (i = 0; i < m; i++) {
        float dry = 0.5f * (l[i] + r[i]), x, win;
        int32_t fade, pos, edge;
        if (hh_left <= 0 || hh_live) {   /* (the ring holds still while a grain repeats) */
            hh_ring[hh_w] = (int16_t)(brk_clampf(dry, -1.99f, 1.99f) * 16384.0f);
            hh_w = (hh_w + 1u) % HH_RING;
        }
        if (hh_left <= 0) {
            hh_env = 0.0f;
            continue;
        }
        pos = (int32_t)((float)hh_n * hh_rate);
        pos %= hh_g;
        if (hh_rev)
            pos = hh_g - 1 - pos;
        x = hh_live ? dry : (float)hh_ring[(uint32_t)(hh_anchor - hh_back + pos + (int32_t)HH_RING) % HH_RING]
                                * (1.0f / 16384.0f);
        fade = hh_g / 8 > 96 ? 96 : hh_g / 8;
        edge = hh_n < hh_g - 1 - hh_n ? hh_n : hh_g - 1 - hh_n;
        win = edge < fade ? (float)edge / (float)fade : 1.0f;
        x *= win * (1.0f + 0.35f * chaos);
        x = brk_clampf(x, -1.0f, 1.0f);
        hh_env += ((hh_left < 96 ? 0.0f : 1.0f) - hh_env) * 0.05f;
        l[i] += (x - l[i]) * wet * hh_env;
        r[i] += (x - r[i]) * wet * hh_env;
        hh_left--;
        if (++hh_n >= hh_g) {            /* the next grain */
            hh_n = 0;
            hh_live = 0;
            hh_rev = hh_rnd() < chaos * 0.35f;
            hh_rate = hh_rnd() < chaos * 0.25f ? 0.5f : 1.0f;
            hh_back = 0;
            if (hh_rnd() < chaos * 0.3f) {   /* (from a little earlier) */
                int32_t b = (int32_t)(1.0f + hh_rnd() * 3.0f) * hh_g;
                hh_back = b + hh_g < (int32_t)HH_RING - 1 ? b : 0;
            }
        }
    }
}
