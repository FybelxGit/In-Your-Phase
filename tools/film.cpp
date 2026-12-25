// Pictures, a mouse test and the film of the real plug-in. Needs a screen (xvfb-run works).
//   phase_film test | shots DIR | film OUT.wav (raw rgb24 pictures, WIDTH x 5/8, to standard output; STILL=n,m DIR=d; PART=from-to)
#include "Editor.h"
#if JUCE_LINUX
 #include <dlfcn.h>
static int calm (void*, void*) { return 0; }      // a bare Xvfb has no window manager, and with it none of its hints
static void quietScreen() { if (auto* l = dlopen ("libX11.so.6", RTLD_NOW)) if (auto* f = (void* (*) (int (*) (void*, void*))) dlsym (l, "XSetErrorHandler")) f (calm); }
#else
static void quietScreen() {}
#endif
using namespace ip; using namespace juce; using P2 = juce::Point<float>; using Buf = AudioBuffer<float>;
static void save (const Image& i, const File& f, float q = .93f) { f.getParentDirectory().createDirectory(); f.deleteFile(); FileOutputStream o (f); JPEGImageFormat j; j.setQuality (q); j.writeImageToStream (i.convertedToFormat (Image::RGB), o); }
static void writeWav (const Buf& b, double sr, const File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); WavAudioFormat w; std::unique_ptr<AudioFormatWriter> x (w.createWriterFor (f.createOutputStream().release(), sr, 2, 24, {}, 0)); x->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
constexpr double kSr = 48000, kBeat = 60.0 / 70 / 2;      // half-time, 140 BPM: one step is an eighth
/** kick on 0/1, sub on 2/3, hats and clap on 4/5. */
static Buf song (double sec, bool drums = true)
{
    const int n = (int) (sec * kSr); Buf b (6, n); b.clear(); Random r (4); const int bar = 8, kicks[2][8] { { 1, 0, 0, 1, 0, 0, 1, 0 }, { 1, 0, 0, 0, 0, 1, 0, 0 } }; const double notes[4] { 43.65, 43.65, 51.91, 38.89 }; double kp = 0, sp = 0, hp = 0; float* c[6]; for (int i = 0; i < 6; ++i) c[i] = b.getWritePointer (i);
    double tk = 9, ts = 9, th = 9, tc = 9, f = 43.65; for (int i = 0; i < n; ++i)
    {
        const double t = i / kSr; const int st = (int) (t / kBeat), was = i ? (int) ((i - 1) / kSr / kBeat) : -1, s16 = (int) (t / kBeat * 2), w16 = i ? (int) ((i - 1) / kSr / kBeat * 2) : -1; if (st != was) { if (kicks[(st / bar) % 2][st % bar]) { tk = 0; kp = 0; } if (st % bar == 0 || st % bar == 6) { ts = 0; f = notes[(st / bar) % 4] * (st % bar == 6 ? 1.0 : 1.0); sp = .53 + .17 * ((st / bar) % 4); } if (st % bar == 4) tc = 0; } if (s16 != w16) th = 0;
        kp += (47 + 135 * std::exp (-tk / .03)) / kSr; const double k = .85 * std::sin (2 * kPi * kp) * std::exp (-tk / .17) * jmin (1.0, tk / .0006) + (tk < .003 ? .2 * (r.nextDouble() - .5) : 0); sp += f / kSr; const double a = std::sin (2 * kPi * sp), s = std::tanh (1.7 * a) * .56 * std::exp (-ts / 1.6) * jmin (1.0, ts / .004);
        const double x = r.nextDouble() - .5, hi = x - hp; hp = x; const double h = drums ? .10 * hi * std::exp (-th / .02) + .22 * (hi * .6 + x * .4) * std::exp (-tc / .09) : 0; c[0][i] = c[1][i] = (float) k; c[2][i] = c[3][i] = (float) s; c[4][i] = (float) h; c[5][i] = (float) (h * .9); tk += 1 / kSr; ts += 1 / kSr; th += 1 / kSr; tc += 1 / kSr;
    }
    return b;
}
struct Rig
{
    Processor p; std::unique_ptr<Editor> ed; MidiBuffer m;
    Rig() { p.setRateAndBufferSizeDetails (kSr, 256); p.prepareToPlay (kSr, 256); ed.reset (dynamic_cast<Editor*> (p.createEditor())); ed->setSize (1440, 900); static_cast<Component&> (*ed).setVisible (true); }
    void set (const String& i, float v) { auto* q = p.apvts.getParameter (i); q->setValueNotifyingHost (q->convertTo0to1 (v)); } float get (const String& i) { return p.apvts.getRawParameterValue (i)->load(); }
    /** Plays kick and sub through the plug-in; `mix`, if given, gets what a listener hears. */
    void play (const Buf& s, int at, int n, Buf* mix = nullptr, bool kick = true) { const int D = p.getLatencySamples(); for (int i = 0; i < n;) { const int k = jmin (256, n - i); Buf b (4, k); b.clear(); if (at + i + k <= s.getNumSamples()) for (int c = 0; c < 2; ++c) { b.copyFrom (c, 0, s, 2 + c, at + i, k); if (kick) b.copyFrom (2 + c, 0, s, c, at + i, k); } p.processBlock (b, m); if (mix) for (int c = 0; c < 2; ++c) for (int j = 0; j < k; ++j) { const int o = at + i + j, q = o - D; mix->setSample (c, o, .62f * (b.getSample (c, j) + (q >= 0 ? s.getSample (c, q) + s.getSample (4 + c, q) : 0))); } i += k; } }
    void settle (int n = 60) { for (int i = 0; i < n; ++i) ed->step (.04f); } Image view (float scale) { return ed->createComponentSnapshot (ed->getLocalBounds(), true, scale); }
    void mouse (std::vector<P2> way, int clicks = 1) { auto src = Desktop::getInstance().getMainMouseSource(); const auto t = Time::getCurrentTime(); auto ev = [&] (P2 q, ModifierKeys k) { return MouseEvent (src, q, k, 0, 0, 0, 0, 0, ed.get(), ed.get(), t, way[0], t, clicks, way.size() > 1); }; const ModifierKeys L (ModifierKeys::leftButtonModifier); ed->mouseMove (ev (way[0], {})); ed->mouseDown (ev (way[0], L)); for (size_t i = 1; i < way.size(); ++i) for (int j = 1; j <= 8; ++j) ed->mouseDrag (ev (way[i - 1] + (way[i] - way[i - 1]) * (j / 8.0f), L)); ed->mouseUp (ev (way.back(), L)); if (clicks == 2) ed->mouseDoubleClick (ev (way[0], L)); ed->mouseExit (ev (way[0], {})); }
};
static int bad = 0; static void check (bool ok, const String& w) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", w.toRawUTF8()); std::fflush (stdout); if (! ok) ++bad; }
static double light (const Image& im, juce::Rectangle<int> r) { double s = 0; int n = 0; for (int y = r.getY(); y < r.getBottom(); y += 2) for (int x = r.getX(); x < r.getRight(); x += 2) { s += im.getPixelAt (x, y).getBrightness(); ++n; } return s / jmax (1, n); }
static int test()
{
    Rig s; auto& e = *s.ed; const auto b = song (8); s.settle(); check (light (s.view (1), { 300, 280, 840, 90 }) > .02, "without sound there is a hint"); s.play (b, 0, 48000 * 3); s.settle(); const auto a = s.view (1); check (e.seen().both && light (a, { 150, 140, 1100, 140 }) > .1, "kick and sub are drawn"); const auto v0 = e.seen();
    const auto mid = [&] (Editor::Key k) { return e.box (k).getCentre(); }; const P2 dial { 720, 656 }; s.mouse ({ dial, dial + P2 (0, -140) }); std::printf ("      align %.1f\n", s.get (id::align)); check (std::abs (s.get (id::align) - 53.8f) < 2, "dragging the moon turns Align up"); s.mouse ({ dial }, 2); check (s.get (id::align) < .1f, "double-click: nothing"); s.mouse ({ dial }, 2); check (s.get (id::align) > 99.9f, "double-click: all");
    s.settle(); const auto v1 = e.seen(); std::printf ("      match %.2f -> %.2f, %+.1f dB, phase %.0f -> %.0f\n", v0.matchNow, v1.matchNow, v1.gain, v1.phaseWas * 57.3, v1.phaseNow * 57.3); check (v1.matchNow > .95f && v1.gain > 0, "the picture answers although nothing plays"); s.play (b, 48000 * 3, 48000 * 2); s.settle(); std::printf ("      match %.2f, was %.2f\n", e.seen().matchNow, e.seen().matchWas); check (e.seen().matchNow > .95f, "and stays right while it plays");
    s.mouse ({ { e.box (Editor::kBelow).getX() + 4 + 166, 838 } }); check (std::abs (s.get (id::below) - 115) < 4, "Below, by a click on the line"); s.mouse ({ mid (Editor::kBelow) }, 2); check (std::abs (s.get (id::below) - 120) < .1f, "double-click: its usual place"); s.mouse ({ { e.box (Editor::kFollow).getRight() - 4, 838 }, { e.box (Editor::kFollow).getX() + 87, 838 } }); check (std::abs (s.get (id::follow) - 25) < 2, "Follow"); s.mouse ({ { mid (Editor::kOffset).x, 838 }, { mid (Editor::kOffset).x + 83, 838 } }); check (std::abs (s.get (id::offset) - 90) < 3, "Offset"); s.settle(); check (std::abs (e.seen().phaseNow) > .5f, "the offset is seen");
    s.mouse ({ mid (Editor::kOffset) }, 2); s.mouse ({ mid (Editor::kFollow) }, 2); s.settle(); const auto both = s.view (1); s.mouse ({ mid (Editor::kKick) }); s.settle(); auto red = [] (const Image& i) { double r = 0; for (int x = 200; x < 700; x += 3) for (int y = 110; y < 300; y += 3) { const auto c = i.getPixelAt (x, y); r += jmax (0, c.getRed() - c.getBlue()); } return r; }; check (red (s.view (1)) < .2 * red (both), "Kick can be hidden"); s.mouse ({ mid (Editor::kKick) }); s.settle(); check (red (s.view (1)) > .7 * red (both), "and shown again");
    { MemoryBlock mb; s.set (id::below, 87); s.p.getStateInformation (mb); Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); check (std::abs (q.apvts.getRawParameterValue (id::below)->load() - 87) < .01f && q.width == 1440, "a project finds its settings"); }
    { Rig q; q.play (b, 0, 48000 * 4, nullptr, false); q.settle(); check (light (q.view (1), { 300, 280, 840, 90 }) > .02 && ! q.ed->seen().both, "sub alone: asks for the kick"); }
    { const double t0 = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 10; ++i) { e.step (.025f); auto im = s.view (1); } const double one = (Time::getMillisecondCounterHiRes() - t0) / 10; for (int i = 0; i < 10; ++i) { e.step (.025f); auto im = s.view (2); } const double two = (Time::getMillisecondCounterHiRes() - t0) / 10 - one; std::printf ("      a picture takes %.1f ms, at double size %.1f ms\n", one, two); check (one < 400, "drawing is quick enough"); }
    e.setSize (800, 500); s.settle (3); check (s.view (1).getWidth() == 800, "small"); e.setSize (2880, 1800); s.settle (3); check (s.view (1).getWidth() == 2880, "large"); for (int i = 0; i < 5; ++i) { std::unique_ptr<AudioProcessorEditor> y (s.p.createEditor()); y->addToDesktop (0); y->setVisible (true); MessageManager::getInstance()->runDispatchLoopUntil (80); } check (true, "opening and closing the window again and again"); std::printf ("%s\n", bad ? "FAILED" : "ALL WINDOW TESTS PASSED"); return bad ? 1 : 0;
}
// ---- the preview: one hand on the real window, the real sound
static int film (int argc, char** argv)
{
    if (argc < 3) return 1; const int fps = 30, W = SystemStats::getEnvironmentVariable ("WIDTH", "1440").getIntValue(), per = (int) (kSr / fps); const double bar = kBeat * 8, end = bar * 11; const int frames = (int) (end * fps); auto b = song (end + 1), mix = Buf (2, b.getNumSamples()); mix.clear(); Rig s; auto& e = *s.ed; StringArray still, part; still.addTokens (SystemStats::getEnvironmentVariable ("STILL", ""), ",", ""); part.addTokens (SystemStats::getEnvironmentVariable ("PART", ""), "-", ""); const bool all = still.size() == 0; const File dir (SystemStats::getEnvironmentVariable ("DIR", "/tmp"));
    const auto line = [&] (Editor::Key k, float v) { const auto r = e.box (k); return P2 (r.getX() + 4 + v * (r.getWidth() - 8), 838); }; auto val = [&] (const String& i) { return s.p.apvts.getParameter (i)->getValue(); }; const P2 dial { 726, 664 };
    // what the hand does: at `t` it is there and presses, by `u` it has dragged to `b`; twice = a double-click
    struct Do { double t, u; P2 a, b; bool twice; }; std::vector<Do> go { { bar * 2.0 + .4, bar * 3.0 - .2, dial, dial + P2 (0, -262), false }, { bar * 5, bar * 5 + .25, dial, dial, true }, { bar * 6, bar * 6 + .25, dial, dial, true }, { bar * 7, bar * 8 - .5, line (Editor::kBelow, val (id::below)), line (Editor::kBelow, .72f), false }, { bar * 8 + .4, bar * 9 - .6, line (Editor::kOffset, .5f), line (Editor::kOffset, .78f), false }, { bar * 9 + .3, bar * 9 + .55, line (Editor::kOffset, .78f), line (Editor::kOffset, .78f), true } };
    P2 at { 980, 560 }, from = at; size_t n = 0; bool down = false; double t0 = 0; float press = 0; auto src = Desktop::getInstance().getMainMouseSource(); const auto tm = Time::getCurrentTime(); auto ev = [&] (P2 q, bool d, int c = 1) { return MouseEvent (src, q, d ? ModifierKeys (ModifierKeys::leftButtonModifier) : ModifierKeys(), 0, 0, 0, 0, 0, &e, &e, tm, q, tm, c, d); }; auto ease = [] (double x) { x = jlimit (0.0, 1.0, x); return (float) (x * x * (3 - 2 * x)); };
    for (int i = 0; i < frames; ++i)
    {
        const double t = (double) i / fps; if (n < go.size()) { const auto& g = go[n]; if (! down) { const double a0 = jmax (t0, g.t - 1.0); at = from + (g.a - from) * ease ((t - a0) / jmax (.05, g.t - a0)); e.mouseMove (ev (at, false)); if (t >= g.t) { at = g.a; down = true; if (! g.twice) e.mouseDown (ev (at, true)); else e.mouseDoubleClick (ev (at, true, 2)); } } else { at = g.a + (g.b - g.a) * ease ((t - g.t) / (g.u - g.t)); if (! g.twice) e.mouseDrag (ev (at, true)); if (t >= g.u) { if (! g.twice) e.mouseUp (ev (at, false)); down = false; from = at; t0 = t; ++n; } } }
        else { at = from + (P2 (1010, 600) - from) * ease ((t - t0) / 1.4); e.mouseMove (ev (at, false)); }
        press += ((down ? 1.0f : 0.0f) - press) * .4f; s.play (b, i * per, per, &mix); e.step (1.0f / fps); if ((! all && ! still.contains (String (i))) || (part.size() == 2 && (i < part[0].getIntValue() || i >= part[1].getIntValue()))) continue;
        auto im = s.view ((float) W / 1440).convertedToFormat (Image::RGB); { Graphics g (im); g.addTransform (AffineTransform::scale ((float) W / 1440)); const float q = 30 - 6 * press; g.setColour (Colours::white.withAlpha (.16f + .2f * press)); g.fillEllipse (Rectangle<float> (q, q).withCentre (at)); g.setColour (Colours::white.withAlpha (.9f)); g.drawEllipse (Rectangle<float> (q, q).withCentre (at), 1.6f); const float dark = jmax (1 - (float) (t / .6), (float) ((t - (end - .7)) / .7)); if (dark > 0) g.fillAll (Colours::black.withAlpha (jmin (1.0f, dark))); }
        if (! all) { save (im, dir.getChildFile ("film_" + String (i) + ".jpg")); std::fprintf (stderr, "%.1f s: match %.2f, %+.1f dB\n", t, e.seen().matchNow, e.seen().gain); continue; } Image::BitmapData d (im, Image::BitmapData::readOnly); std::vector<char> row ((size_t) W * 3); for (int y = 0; y < im.getHeight(); ++y) { const auto* q = d.getLinePointer (y); for (int x = 0; x < W; ++x) { const auto c = ((const PixelRGB*) (q + x * d.pixelStride)); row[(size_t) x * 3] = (char) c->getRed(); row[(size_t) x * 3 + 1] = (char) c->getGreen(); row[(size_t) x * 3 + 2] = (char) c->getBlue(); } std::fwrite (row.data(), 1, row.size(), stdout); }
    }
    mix.setSize (2, frames * per, true); const int fade = (int) (kSr * .6); for (int c = 0; c < 2; ++c) mix.applyGainRamp (c, mix.getNumSamples() - fade, fade, 1, 0); writeWav (mix, kSr, File (argv[2])); return 0;
}
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init; quietScreen(); const String what = argc > 1 ? argv[1] : "";
    if (what == "shots" && argc > 2) { const File d (argv[2]); Rig s; const auto b = song (9); s.settle(); save (s.view (1), d.getChildFile ("start.jpg")); s.play (b, 0, 48000 * 4); s.settle (120); s.play (b, 48000 * 4, (int) (.2 * kSr)); s.settle (4); int i = 0; for (float a : { 0.f, 55.f, 90.f, 100.f }) { s.set (id::align, a); s.settle (90); save (s.view (1), d.getChildFile ("align" + String (i++) + ".jpg")); } save (s.view (2), d.getChildFile ("big.jpg"), .95f); return 0; }
    if (what == "film") return film (argc, argv); if (what == "test") return test(); return 1;
}
