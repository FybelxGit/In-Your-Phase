#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <vector>
namespace ip
{
using C = std::complex<float>; constexpr float kPi = 3.14159265f;
inline float wrap (float a) { a = std::remainder (a, 2 * kPi); return a; }
struct Settings { float align = 0, below = 120, follow = 1, offset = 0; };      // align and follow 0..1, below in Hz, offset in radians

/** Turns a real low-rate signal into its rotating low band: |z| is the level, arg z the phase. Linear phase, a Hann window of 80 ms. */
struct Band
{
    void make (float below, float rate, int half); C at (const float* centre) const;      // reads centre[-half .. half]
    std::vector<float> re, im; int half = 0; float below = 0;
};

/** The heart: by which angle the low end of the sub has to turn so that it swings with the kick. One step per low-rate sample. */
struct Aligner
{
    void prepare (float r) { rate = r; reset(); } void reset() { u = 0; kickTop = subTop = 0; last = rest = theta = 0; heard = open = false; }
    float step (C kick, C sub, const Settings&);
    float rate = 3000; C u = 0; float kickTop = 0, subTop = 0, last = 0, rest = 0, theta = 0, gate = 0; bool heard = false, open = false;
};

/** One hit of the kick as the picture needs it: the raw low-rate signals around it, and what the aligner knew when it began. */
constexpr int kSpan = 600, kPad = 128, kShot = kSpan + 2 * kPad;
struct Shot { std::array<float, kShot> kick {}, sub {}; Aligner before; float rate = 3000; int id = 0; bool hit = false, wired = false; };
struct View { std::array<float, kSpan> kick {}, was {}, now {}; float phaseWas = 0, phaseNow = 0, matchWas = 0, matchNow = 0, gain = 0; bool both = false, any = false; };
/** What a shot looks like with these settings. Cheap enough for every picture, so the drawing answers at once, even when the song stands still. */
View look (const Shot&, const Settings&);

class Engine
{
public:
    void prepare (double rate, int block); int latency() const { return R * (12 + half); }
    void process (float* l, float* r, const float* kl, const float* kr, int n, const Settings&, bool bypass);      // kl: the kick, may be null
    bool shot (Shot&, int newerThan) const; std::atomic<float> kickLevel { 0 }, subLevel { 0 }, turned { 0 };
private:
    void low(); void publish (int start, bool hit);
    static constexpr int kRing = 4096; int R = 16, half = 120, taps = 0; float lr = 3000; std::vector<float> fir, dl[2], dk, in[3]; int at = 0, dAt = 0, phase = 0; std::array<float, 2 * kRing> ring[3]; int w = 0; long count = 0;
    std::array<float, 16> up[2]; std::vector<float> out[2]; Band band; Aligner al; Settings goal, s; float amount = 1; bool wired = false;
    struct Mark { long at = -1; Aligner a; } mark; long lastHit = -100000, lastShot = 0; bool open = false; std::array<Aligner, 256> past;
    Shot slot[3]; std::atomic<int> front { -1 }; int ids = 0; mutable std::atomic<int> reading { -1 };
};
}
