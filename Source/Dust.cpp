#include "Dust.h"
#include <algorithm>
#include <cmath>
namespace ip
{
static float hash (unsigned n) { n = (n ^ 61u) ^ (n >> 16); n *= 9u; n ^= n >> 4; n *= 0x27d4eb2du; n ^= n >> 15; return (float) (n & 0xffffff) / 16777215.0f; }
static float smooth (float x, unsigned seed) { const float f = std::floor (x); const unsigned i = (unsigned) (int) f; float t = x - f; t = t * t * (3 - 2 * t); return hash (i + seed) + t * (hash (i + 1 + seed) - hash (i + seed)); }
void Dust::grow (int w, int h)
{
    const size_t n = (size_t) w * (size_t) h * 3, q = (size_t) ((w + 1) / 2) * (size_t) ((h + 1) / 2); rgb.resize (n); for (auto& v : veil) v.resize (q); for (auto* v : { &hy, &hu, &hd, &hc }) v->resize ((size_t) (w + 1) / 2); if (nw != w) { nw = w; for (auto* v : { &a, &up, &dn, &cr, &th[0], &th[1], &th[2] }) v->assign ((size_t) w, 0); }
    if (noise.empty()) { noise.resize (1 << 16); unsigned s = 5; for (auto& v : noise) { s = s * 1664525u + 1013904223u; const float x = (float) (s >> 9) / 8388608.0f; v = .25f + 2.25f * x * x; } }
}
void Dust::draw (std::uint32_t* out, int stride, const std::uint32_t* plate, int plateStride, int w, int h, float S, const std::vector<const Trace*>& traces, float time)
{
    grow (w, h); std::fill (rgb.begin(), rgb.end(), 0.0f); for (auto& v : veil) std::fill (v.begin(), v.end(), 0.0f); const int hw = (w + 1) / 2, hh = (h + 1) / 2; const float edge = 120 * S; unsigned seed = 11;
    for (const auto* tp : traces)
    {
        const auto& t = *tp; seed += 977; if (t.light < .004f || (int) t.y.size() < w) continue; const float sigma = 1.15f * S * t.thick; float top = 1e9f, low = -1e9f;
        for (int x = 0; x < w; ++x)
        {
            const size_t i = (size_t) x; const float y0 = t.y[(size_t) std::max (0, x - 1)], y1 = t.y[(size_t) std::min (w - 1, x + 1)], sl = (y1 - y0) * .5f, len = std::sqrt (1 + sl * sl), v = std::clamp ((t.centre - t.y[i]) / t.reach, -1.0f, 1.0f), u = (float) x / S;
            const float fade = std::min (1.0f, std::min ((float) x, (float) (w - 1 - x)) / edge), f2 = fade * fade * (3 - 2 * fade), much = std::abs (v); a[i] = 1 / (sigma * len); cr[i] = f2;
            const float col = .35f + 1.3f * smooth (u * .11f, seed) * smooth (u * .6f + 40, seed + 5), side = std::clamp (v * 3, -1.0f, 1.0f) * .5f + .5f, far = S * t.veil * (10 + 74 * much * col), near = S * t.veil * (5 + 15 * much * col); up[i] = 1 / (near + side * (far - near)); dn[i] = 1 / (far + side * (near - far));
            for (int k = 0; k < 3; ++k) { const float q = (float) (k + 1); th[k][i] = t.y[i] + S * (2 + 17 * much) * (smooth (u * (.018f + .011f * q) + time * (.25f + .1f * q), seed + 50 * (unsigned) k) + .4f * smooth (u * .09f - time * .5f, seed + 90 + (unsigned) k) - .7f) * (k == 1 ? -1.3f : 1.0f); }
            top = std::min (top, t.y[i]); low = std::max (low, t.y[i]);
        }
        const float body = .30f * t.light * t.veil, crust = 1.55f * t.light, thread = .42f * t.light * t.veil, col[3] { t.r, t.g, t.b };
        // the wide light at half the size, the grain hides it; the crust and its threads only where they are
        if (body > 0)
        {
            for (int x = 0; x < hw; ++x) { const size_t i = (size_t) x, j = (size_t) std::min (w - 1, 2 * x + 1); hy[i] = t.y[j]; hu[i] = up[j]; hd[i] = dn[j]; hc[i] = cr[j] * body; }
            const int yA = std::max (0, (int) (top - 210 * S) / 2), yB = std::min (hh, (int) (low + 210 * S) / 2); const float *ya = hy.data(), *pu = hu.data(), *pd = hd.data(), *pc = hc.data(); const float cR = t.r, cG = t.g, cB = t.b;
            for (int y = yA; y < yB; ++y)
            {
                const size_t o = (size_t) y * (size_t) hw; float *r = veil[0].data() + o, *g = veil[1].data() + o, *b = veil[2].data() + o; const float fy = 2 * (float) y + 1;
                for (int x = 0; x < hw; ++x) { const float d = fy - ya[x], f = std::max (-d * pu[x], d * pd[x]), l = pc[x] / (1 + f * (1 + f * (.7f + .35f * f))); r[x] += cR * l; g[x] += cG * l; b[x] += cB * l; }
            }
        }
        auto stroke = [&] (const float* at, float fat, float power) { for (int x = 0; x < w; ++x) { const float k = a[(size_t) x] * fat, span = 3.4f / k, l0 = cr[(size_t) x] * power; if (l0 < .003f) continue; const int y0 = std::max (0, (int) (at[x] - span)), y1 = std::min (h - 1, (int) (at[x] + span) + 1); for (int y = y0; y <= y1; ++y) { const float e = ((float) y - at[x]) * k, q = e * e, l = l0 * std::max (0.0f, 1 / (1 + q * q) - .0074f); float* p = &rgb[((size_t) y * (size_t) w + (size_t) x) * 3]; p[0] += col[0] * l; p[1] += col[1] * l; p[2] += col[2] * l; } } };
        stroke (t.y.data(), 1, crust); if (thread > .004f) { stroke (th[0].data(), .8f, thread); stroke (th[1].data(), .8f, thread * .7f); stroke (th[2].data(), .8f, thread * .5f); }
    }
    // grain, a film curve, and the plate below it
    unsigned roll = (unsigned) (time * 24) * 7919u;
    for (int y = 0; y < h; ++y)
    {
        const float* c = rgb.data() + (size_t) y * (size_t) w * 3; const size_t m0 = (size_t) (y / 2) * (size_t) hw; const float *vr = veil[0].data() + m0, *vg = veil[1].data() + m0, *vb = veil[2].data() + m0; auto* o = out + (size_t) y * (size_t) stride; const auto* under = plate + (size_t) y * (size_t) plateStride; float in = std::min (1.0f, std::min ((float) y / (46 * S), (float) (h - 1 - y) / (74 * S))); in = in * in * (3 - 2 * in); unsigned n = roll + (unsigned) y * 40503u; n ^= n >> 7;
        for (int x = 0; x < w; ++x)
        {
            const float q = noise[(n + (unsigned) x) & 0xffff], r = c[3 * x] + vr[x / 2], g = c[3 * x + 1] + vg[x / 2], b = c[3 * x + 2] + vb[x / 2], m = r + g + b, k = in * (m > 2.4f ? 1.0f : q + (1 - q) * m * .41667f); const auto p = under[x]; auto curve = [] (float v) { return v / (1 + .62f * v) * 1.28f; };      // bright parts stay clean, dim ones break into grains
            const int R8 = std::min (255, (int) ((float) (p >> 16 & 255) + 255 * curve (r * k))), G8 = std::min (255, (int) ((float) (p >> 8 & 255) + 255 * curve (g * k))), B8 = std::min (255, (int) ((float) (p & 255) + 255 * curve (b * k))); o[x] = 0xff000000u | (unsigned) R8 << 16 | (unsigned) G8 << 8 | (unsigned) B8;
        }
    }
}
}
