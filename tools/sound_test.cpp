// In-Your-Phase: checks of what is heard, against made-up kicks and subs with a known answer.   phase_sound_test [OUTDIR]
#include "../Source/Align.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace ip; using V = std::vector<float>;
static int bad = 0; static void check (bool ok, const char* w) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", w); if (! ok) ++bad; }
static float rnd() { static unsigned s = 7; s = s * 1664525u + 1013904223u; return (float) (s >> 8) / 8388608.0f - 1; }
/** A kick every beat: its pitch falls from `from` to `to`. */
static V kick (double sr, double sec, double beat, double from, double to, double fall = .035, double decay = .16) { V x ((size_t) (sr * sec)); double ph = 0; for (size_t i = 0; i < x.size(); ++i) { const double t = std::fmod ((double) i / sr, beat); if (t < 1 / sr) ph = 0; ph += (to + (from - to) * std::exp (-t / fall)) / sr; x[i] = (float) (.8 * std::sin (2 * kPi * ph) * std::exp (-t / decay) * std::min (1.0, t / .0008) + (t < .004 ? .15 * rnd() : 0)); } return x; }
/** A sub that starts anew every `len` seconds with this phase. */
static V sub (double sr, double sec, double len, double f, double start, double grit = .12) { V x ((size_t) (sr * sec)); for (size_t i = 0; i < x.size(); ++i) { const double t = std::fmod ((double) i / sr, len), a = 2 * kPi * (f * t) + start; x[i] = (float) (.55 * (std::sin (a) + grit * std::sin (3 * a) + grit * .5 * std::sin (7 * a)) * std::min (1.0, t / .003) * std::min (1.0, (len - t) / .01)); } return x; }
struct Out { V y; int lat; double ms; };
static Out run (double sr, const V& s, const V* k, Settings set, int block = 256, bool bypass = false) { Engine e; e.prepare (sr, block); V l = s, r = s; const size_t D = (size_t) e.latency(); l.resize (s.size() + D, 0); r = l; V kk = k ? *k : V(); if (k) kk.resize (l.size(), 0); for (size_t i = 0; i < l.size(); i += (size_t) block) { const int n = (int) std::min ((size_t) block, l.size() - i); e.process (l.data() + i, r.data() + i, k ? kk.data() + i : nullptr, k ? kk.data() + i : nullptr, n, set, bypass); } return { V (l.begin() + (long) D, l.end()), (int) D, 0 }; }
static V low (const V& x, double sr, double fc = 110) { V y = x; for (int p = 0; p < 2; ++p) { const double a = 1 - std::exp (-2 * kPi * fc / sr); double z = 0; for (auto& v : y) { z += a * (v - z); v = (float) z; } z = 0; for (size_t i = y.size(); i-- > 0;) { z += a * (y[i] - z); y[i] = (float) z; } } return y; }
/** Level of the summed low end in the first `part` seconds of every beat, in dB, and its quietest 20 ms against its own middle. */
static double level (const V& k, const V& s, double sr, double beat, double part = .2, double skip = 1) { V m (s.size()); for (size_t i = 0; i < m.size(); ++i) m[i] = k[i] + s[i]; m = low (m, sr); double e = 0; long n = 0; for (size_t i = (size_t) (skip * sr); i < m.size(); ++i) if (std::fmod ((double) i / sr, beat) < part) { e += (double) m[i] * m[i]; ++n; } return 10 * std::log10 (e / (double) n + 1e-12); }
static double peak (const V& x) { double p = 0; for (float v : x) p = std::max (p, (double) std::abs (v)); return p; }
static bool fine (const V& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static void wav (const std::string& f, const V& x, int sr) { FILE* o = std::fopen (f.c_str(), "wb"); if (! o) return; const unsigned n = (unsigned) x.size() * 2; unsigned h[11] { 0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x10001, (unsigned) sr, (unsigned) sr * 2, 0x100002, 0x61746164, n }; std::fwrite (h, 4, 11, o); for (float v : x) { const short q = (short) std::lround (std::max (-1.0f, std::min (1.0f, v)) * 32767); std::fwrite (&q, 2, 1, o); } std::fclose (o); }
int main (int argc, char** argv)
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        std::printf ("%.0f Hz\n", sr); const double beat = .5; const V k = kick (sr, 6, beat, 170, 49);
        { const V s = sub (sr, 6, 1, 49, 1.0); const Out o = run (sr, s, &k, { 0, 120, 1, 0 }); check (std::memcmp (o.y.data(), s.data(), s.size() * 4) == 0, "Align at 0: the sound comes out bit for bit"); std::printf ("      latency %d samples, %.1f ms\n", o.lat, o.lat * 1000 / sr); }
        double least = 99, most = -99;
        for (int q = 0; q < 8; ++q)
        {
            const double st = q * kPi / 4; const V s = sub (sr, 6, 1, 50, st); const Out o = run (sr, s, &k, { 1, 120, 1, 0 }); const double a = level (k, s, sr, beat), b = level (k, o.y, sr, beat); V both (s.size()); double ek = level (k, V (s.size(), 0), sr, beat), es = level (V (s.size(), 0), s, sr, beat);
            const double best = 20 * std::log10 (std::pow (10, ek / 20) + std::pow (10, es / 20)); least = std::min (least, b); most = std::max (most, b); std::printf ("      sub starts at %3.0f deg: low end %6.2f -> %6.2f dB (kick alone %.2f, at most %.2f), sub peak %.2f -> %.2f\n", st * 180 / kPi, a, b, ek, best, peak (s), peak (o.y)); check (fine (o.y) && b > best - 1.4, "turned on: nearly all of what is possible"); check (peak (o.y) < 1.35 * peak (s), "the sub grows no spikes");
            if (argc > 1 && sr == 48000 && q == 3) { V m1 (s.size()), m2 = m1; for (size_t i = 0; i < s.size(); ++i) { m1[i] = .6f * (k[i] + s[i]); m2[i] = .6f * (k[i] + o.y[i]); } const std::string d = argv[1]; wav (d + "/before.wav", m1, (int) sr); wav (d + "/after.wav", m2, (int) sr); wav (d + "/sub.wav", o.y, (int) sr); wav (d + "/subdry.wav", s, (int) sr); }
        }
        check (most - least < .6, "the same punch, wherever the sub starts");
        for (double f : { 36.7, 41.2, 55.0, 65.4 }) { const V s = sub (sr, 6, 1.5, f, 2.4); const Out o = run (sr, s, &k, { 1, 120, 1, 0 }), h = run (sr, s, &k, { 1, 120, 0, 0 }); std::printf ("      sub at %.1f Hz: %.2f -> follow %.2f, one angle %.2f\n", f, level (k, s, sr, beat), level (k, o.y, sr, beat), level (k, h.y, sr, beat)); check (level (k, o.y, sr, beat) > level (k, s, sr, beat) + .5, "another note than the kick: louder too"); }
        { const V s = sub (sr, 6, 1, 49, 3.6); const Out o = run (sr, s, &k, { 1, 120, 0, 0 }); std::printf ("      follow 0: %.2f -> %.2f\n", level (k, s, sr, beat), level (k, o.y, sr, beat)); check (level (k, o.y, sr, beat) > level (k, s, sr, beat) + .6, "Follow at 0: one angle helps as well"); }
        { const V s = sub (sr, 6, 1, 49, 1); const Out o = run (sr, s, &k, { 1, 120, 1, 0 }, 256, true); double d = 0; for (size_t i = (size_t) sr; i < s.size(); ++i) d = std::max (d, (double) std::abs (o.y[i] - s[i])); check (d == 0, "bypass: untouched and in time"); }
        { V s = sub (sr, 6, 1, 49, 1); const Out o = run (sr, s, nullptr, { 1, 120, 1, 0 }); check (std::memcmp (o.y.data(), s.data(), s.size() * 4) == 0, "no kick connected: untouched"); }
        { V s ((size_t) (sr * 2)); for (size_t i = 0; i < s.size(); ++i) s[i] = (float) std::sin (2 * kPi * 1000 * (double) i / sr); V k2 = kick (sr, 2, .5, 170, 49); const Out o = run (sr, s, &k2, { 1, 120, 1, 0 }); double d = 0; for (size_t i = (size_t) (sr * .1); i < (size_t) (sr * 1.9); ++i) d = std::max (d, (double) std::abs (o.y[i] - s[i])); std::printf ("      1 kHz changes by %.1f dB\n", 20 * std::log10 (d + 1e-9)); check (d < .003, "above the line nothing changes"); }
        { const V s = sub (sr, 2, 2, 50, 0, 0); const Out o = run (sr, s, nullptr, { 0, 120, 1, kPi / 2 }); double d = 0; for (size_t i = (size_t) (.5 * sr); i < (size_t) (1.5 * sr); ++i) d = std::max (d, std::abs (o.y[i] - .55 * std::cos (2 * kPi * 50 * (double) i / sr))); std::printf ("      a quarter turn by hand is off by %.4f\n", d); check (d < .02, "Offset turns by its angle"); }
        { V a = sub (sr, 4, 1, 49, 1), b = kick (sr, 4, .5, 170, 49); const Out x = run (sr, a, &b, { 1, 90, 1, 0 }, 64), y = run (sr, a, &b, { 1, 90, 1, 0 }, 1111); double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max (d, (double) std::abs (x.y[i] - y.y[i])); check (d < 1e-6, "any block size sounds the same"); }
        {   // the picture tells the truth
            const V s = sub (sr, 6, 1, 49, 3.3); Engine e; e.prepare (sr, 256); V l = s, r = s; for (size_t i = 0; i + 256 <= l.size(); i += 256) e.process (l.data() + i, r.data() + i, k.data() + i, k.data() + i, 256, { 0, 120, 1, 0 }, false); Shot t; check (e.shot (t, 0) && t.hit, "a kick is caught"); const View v0 = look (t, { 0, 120, 1, 0 }), v1 = look (t, { 1, 120, 1, 0 }); std::printf ("      picture: match %.2f -> %.2f, phase %.0f -> %.0f deg, %+.1f dB\n", v0.matchNow, v1.matchNow, v1.phaseWas * 180 / kPi, v1.phaseNow * 180 / kPi, v1.gain); check (v1.matchNow > .95 && v1.gain > 1 && std::abs (v1.phaseNow) < .2, "the picture shows the aligned sub"); check (! e.shot (t, t.id), "no new hit, no new picture");
        }
    }
    { Engine e; e.prepare (48000, 512); V a (512), b (512); for (int j = 0; j < 4000; ++j) { for (int i = 0; i < 512; ++i) { a[(size_t) i] = rnd(); b[(size_t) i] = j % 7 ? rnd() : 0; } V c = a; e.process (a.data(), c.data(), b.data(), b.data(), 512, { std::abs (rnd()), 40 + 260 * std::abs (rnd()), std::abs (rnd()), rnd() * 3 }, false); if (! fine (a) || peak (a) > 6) { check (false, "noise and wild knobs stay finite"); break; } } check (true, "noise and wild knobs"); }
    std::printf ("%s\n", bad ? "FAILED" : "ALL SOUND TESTS PASSED"); return bad ? 1 : 0;
}
