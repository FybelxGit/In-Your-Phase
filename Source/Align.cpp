#include "Align.h"
#include <algorithm>
#include <cstring>
namespace ip
{
void Band::make (float b, float rate, int h)
{
    half = h; below = b; re.assign ((size_t) (2 * h + 1), 0); im = re; const float a = 2 * kPi * 12 / rate, c = 2 * kPi * b / rate;
    for (int n = -h; n <= h; ++n)
    {
        const float w = .5f + .5f * std::cos (kPi * (float) n / (float) (h + 1)), x = (float) n; const size_t i = (size_t) (n + h);      // 2 * integral of e^(i w n) from a to c, over 2 pi
        if (n == 0) { re[i] = (c - a) / kPi; continue; }
        re[i] = w * (std::sin (c * x) - std::sin (a * x)) / (kPi * x); im[i] = w * (std::cos (a * x) - std::cos (c * x)) / (kPi * x);
    }
}
C Band::at (const float* x) const
{
    // the kernel is even in its real and odd in its imaginary part: half the work
    float r = re[(size_t) half] * x[0], m = 0; for (int n = 1; n <= half; ++n) { r += re[(size_t) (half + n)] * (x[-n] + x[n]); m += im[(size_t) (half + n)] * (x[-n] - x[n]); } return { r, m };
}
static float ramp (float x, float a, float b) { x = std::clamp ((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
float Aligner::step (C k, C z, const Settings& s)
{
    const float dt = 1 / rate, pk = std::norm (k), ps = std::norm (z), fade = std::exp (-dt / 1.5f); kickTop = std::max (pk, kickTop * fade); subTop = std::max (ps, subTop * fade);
    // only while the kick is really there: from 30 dB under its peak, fully at 20 dB. After it the angle stands still, and a sub that is turned by a standing angle keeps its pitch
    gate = (pk > 1e-7f && ps > 1e-7f) ? ramp (10 * std::log10 (pk / kickTop), -30, -20) * ramp (10 * std::log10 (ps / subTop), -32, -20) : 0.0f; const bool was = heard;
    if (gate > 0)
    {
        // the angle between the two, averaged over this hit alone: the same 808 stands differently under every kick. Follow shortens the memory from 40 to 0.1 ms
        const C c = k * std::conj (z); const float tau = .04f * std::pow (.003f, s.follow); if (! open) u = 0; open = heard = true; u = u * std::exp (-dt / tau) + gate * c;
    }
    else open = false;
    // Align mixes the two directions on the circle, not the two numbers: then a half-turned sub glides past the opposite side instead of leaping
    const float n = std::abs (u); const float target = (heard && n > 0 ? std::arg ((1 - s.align) + s.align * (u / n)) : 0.0f) + s.offset;
    // the angle follows without delay; only what would be a jump (a new hit, a half turn) is spread over a few milliseconds
    const float jump = wrap (target - last); if (std::abs (jump) > std::max (.22f, 2 * kPi * s.below / rate) || was != heard) rest = wrap (rest - jump); last = target; rest *= std::exp (-dt / .004f); return theta = target + rest;
}
View look (const Shot& s, const Settings& set)
{
    View v; Band b; const int half = (int) std::lround (.04f * s.rate); if (half > kPad) return v; b.make (set.below, s.rate, half); Aligner a = s.before; std::array<C, kSpan> k, z, y; float ek = 0, ez = 0;
    for (int i = 0; i < kSpan; ++i) { const size_t j = (size_t) i; k[j] = b.at (s.kick.data() + kPad + i); z[j] = b.at (s.sub.data() + kPad + i); y[j] = z[j] * std::polar (1.0f, a.step (k[j], z[j], set)); v.kick[j] = k[j].real(); v.was[j] = z[j].real(); v.now[j] = y[j].real(); ek += std::norm (k[j]); ez += std::norm (z[j]); }
    v.any = ek > 1e-3f || ez > 1e-3f; v.both = ek > 1e-3f && ez > 1e-3f; if (! v.both) return v;
    C was = 0, now = 0; float all = 1e-12f, e0 = 0, e1 = 0; const float top = std::norm (*std::max_element (k.begin(), k.end(), [] (C p, C q) { return std::norm (p) < std::norm (q); }));
    for (size_t i = 0; i < k.size(); ++i) if (std::norm (k[i]) > top * .01f) { const C p = z[i] * std::conj (k[i]), q = y[i] * std::conj (k[i]); was += p; now += q; all += std::abs (p); e0 += std::norm (k[i] + z[i]); e1 += std::norm (k[i] + y[i]); }
    v.matchWas = was.real() / all; v.matchNow = now.real() / all; auto apart = [] (C c, float m) { return std::copysign (std::acos (std::clamp (m, -1.0f, 1.0f)), c.imag()); }; v.phaseWas = apart (was, v.matchWas); v.phaseNow = apart (now, v.matchNow);      // how far they are apart on the whole
    v.gain = 10 * std::log10 ((e1 + 1e-9f) / (e0 + 1e-9f)); return v;
}
void Engine::prepare (double rate, int block)
{
    R = std::max (4, (int) std::lround (rate / 3000)); lr = (float) (rate / R); half = (int) std::lround (.04 * lr); taps = 12 * R + 1; fir.assign ((size_t) taps, 0); double sum = 0;
    for (int i = 0; i < taps; ++i) { const double x = i - 6.0 * R, t = (double) i / (taps - 1), w = .42 - .5 * std::cos (2 * 3.14159265358979 * t) + .08 * std::cos (4 * 3.14159265358979 * t), h = w * (std::abs (x) < 1e-9 ? 1.0 : std::sin (3.14159265358979 * x / R) / (3.14159265358979 * x / R)); fir[(size_t) i] = (float) h; sum += h; }
    for (auto& f : fir) f = (float) (f / sum);
    for (auto& i : in) i.assign ((size_t) (2 * taps), 0); for (auto& d : dl) d.assign ((size_t) (latency() + 1), 0); at = dAt = phase = w = 0; count = 0; for (auto& r : ring) r.fill (0);
    for (int c = 0; c < 2; ++c) { up[c].fill (0); out[c].assign ((size_t) R, 0); } s = goal; band.make (s.below, lr, half); al.prepare (lr); for (auto& p : past) p = al; mark = {}; lastHit = -100000; lastShot = 0; open = false; amount = 1; (void) block;
}
void Engine::low()
{
    // one step at about 3 kHz: slide the settings, measure both, turn the sub
    const float k = 1 - std::exp (-1 / (.02f * lr)); s.align += k * (goal.align - s.align); s.follow = goal.follow; s.offset += k * (goal.offset - s.offset); if (std::abs (goal.align - s.align) < 1e-5f) s.align = goal.align; if (std::abs (goal.offset - s.offset) < 1e-5f) s.offset = goal.offset;
    if (s.below != goal.below && (count & 7) == 0) { s.below += .12f * (goal.below - s.below); if (std::abs (goal.below - s.below) < .05f) s.below = goal.below; band.make (s.below, lr, half); }
    // the ring is written twice, a window never has to wrap
    const int base = ((w - half) % kRing + kRing) % kRing, mid = base < half ? base + kRing : base;
    const C a = band.at (ring[0].data() + mid), b = band.at (ring[1].data() + mid), z = .5f * (a + b), kick = band.at (ring[2].data() + mid);
    past[(size_t) (count & 255)] = al; const float th = al.step (kick, z, s); turned.store (wrap (al.theta), std::memory_order_relaxed); const C turn = std::polar (1.0f, th) - 1.0f;
    for (int q = 0; q < 2; ++q) { auto& u = up[q]; std::memmove (u.data() + 1, u.data(), 12 * sizeof (float)); u[0] = ((q ? b : a) * turn).real(); const int n = 13; for (int p = 0; p < R; ++p) { float y = 0; for (int j = 0; j < n; ++j) { const int i = p + j * R; if (i < taps) y += fir[(size_t) i] * u[(size_t) j]; }
            out[q][(size_t) p] = y * (float) R; } }
    const long centre = count - half; const float pk = std::norm (kick); const bool loud = pk > 1e-6f && pk > al.kickTop * .03f; if (loud && ! open && centre - lastHit > (long) (.13f * lr) && mark.at < 0) { mark.at = std::max (0L, centre - (long) (.02f * lr)); mark.a = past[(size_t) ((mark.at + half) & 255)]; lastHit = centre; } open = pk > al.kickTop * .01f && (open || loud);
    if (mark.at >= 0 && count >= mark.at + kSpan + kPad) { publish ((int) mark.at, true); mark.at = -1; }
    else if (mark.at < 0 && count - lastShot > (long) (.6f * lr) && count > kSpan + 2 * kPad && centre - lastHit > (long) (4 * lr)) { mark.a = al; publish ((int) (count - kSpan - kPad), false); }
    w = (w + 1) % kRing; ++count;
}
void Engine::publish (int start, bool hit)
{
    lastShot = count; int i = 0; while (i == front.load() || i == reading.load()) ++i; auto& t = slot[i]; for (int j = 0; j < kShot; ++j) { const size_t q = (size_t) (((start - kPad + j) % kRing + kRing) % kRing); const bool there = start - kPad + j >= 0; t.kick[(size_t) j] = there ? ring[2][q] : 0; t.sub[(size_t) j] = there ? .5f * (ring[0][q] + ring[1][q]) : 0; }
    t.before = mark.a; t.rate = lr; t.hit = hit; t.wired = wired; t.id = ++ids; front.store (i);
}
bool Engine::shot (Shot& t, int newer) const { const int i = front.load(); if (i < 0) return false; reading.store (i); if (front.load() != i) { reading.store (-1); return false; } const bool y = slot[i].id != newer; if (y) t = slot[i]; reading.store (-1); return y; }
void Engine::process (float* l, float* r, const float* kl, const float* kr, int n, const Settings& g, bool bypass)
{
    goal = g; goal.below = std::clamp (goal.below, 40.0f, 300.0f); wired = kl != nullptr; float tk = 0, ts = 0; const int D = latency();
    for (int i = 0; i < n; ++i)
    {
        const float x[3] { l[i], r[i], kl ? .5f * (kl[i] + kr[i]) : 0.0f }; for (int q = 0; q < 3; ++q) { const float v = std::isfinite (x[q]) ? x[q] : 0.0f; in[q][(size_t) at] = in[q][(size_t) (at + taps)] = v; }
        tk = std::max (tk, std::abs (x[2])); ts = std::max (ts, std::max (std::abs (x[0]), std::abs (x[1]))); at = at + 1 == taps ? 0 : at + 1;
        if (phase == 0) { for (int q = 0; q < 3; ++q) { const float* p = in[q].data() + at; float y = 0; for (int j = 0; j < taps; ++j) y += p[j] * fir[(size_t) j]; ring[q][(size_t) w] = ring[q][(size_t) (w + kRing)] = y; } low(); }
        float* c[2] { l, r }; amount += (bypass ? -1.0f : 1.0f) * .0005f; amount = std::clamp (amount, 0.0f, 1.0f); const int o = dAt + 1 > D ? 0 : dAt + 1;
        for (int q = 0; q < 2; ++q) { dl[q][(size_t) dAt] = x[q]; c[q][i] = dl[q][(size_t) o] + amount * out[q][(size_t) phase]; } dAt = o; phase = phase + 1 == R ? 0 : phase + 1;
    }
    kickLevel.store (std::max (tk, kickLevel.load() * .9f)); subLevel.store (std::max (ts, subLevel.load() * .9f));
}
}
