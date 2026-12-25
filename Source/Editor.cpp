#include "Editor.h"
#include "PhaseData.h"
namespace ip
{
using namespace juce; using P2 = Point<float>; using R4 = Rectangle<float>;
static const Colour kInk { 0xffe9edf2 }, kDim { 0xff8a919b }, kFaint { 0xff4a5059 }, kKickC { 0xffff7a52 }, kSubC { 0xff6fb0ff };
constexpr float kFieldY = 74, kFieldH = 478, kUp = 208, kLow = 432, kSkyY = 656, kSkyX = 720, kSpanX = 510, kDisc = 62, kLineY = 838;
static String deg (float a) { const int n = roundToInt (a); return String (n < 0 ? CharPointer_UTF8 ("\xe2\x88\x92") : CharPointer_UTF8 ("")) + String (std::abs (n)) + String (CharPointer_UTF8 ("\xc2\xb0")); }
Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    face[0] = Typeface::createSystemTypefaceFor (PhaseData::PhaseSans400_ttf, PhaseData::PhaseSans400_ttfSize); face[1] = Typeface::createSystemTypefaceFor (PhaseData::PhaseSans500_ttf, PhaseData::PhaseSans500_ttfSize); setOpaque (true); tips = std::make_unique<TooltipWindow> (this, 700);
    setResizable (true, true); if (auto* c = getConstrainer()) { c->setFixedAspectRatio (kW / kH); c->setSizeLimits (800, 500, 2880, 1800); } setSize (proc.width, roundToInt ((float) proc.width * kH / kW)); startTimerHz (33);
}
Editor::~Editor() { stopTimer(); }
void Editor::resized() { proc.width = getWidth(); repaint(); }
Font Editor::font (float px, bool m) const { return Font (FontOptions (face[m ? 1 : 0])).withPointHeight (px * .8f); }
void Editor::words (Graphics& g, const String& t, R4 r, float px, Colour c, Justification j, bool m) const { g.setFont (font (px, m)); g.setColour (c); g.drawText (t, r, j, false); }
float Editor::wide (const String& t, float px) const { return GlyphArrangement::getStringWidth (font (px), t); }
RangedAudioParameter* Editor::param (Key k) const { return k == kAlign ? proc.apvts.getParameter (id::align) : k == kBelow ? proc.apvts.getParameter (id::below) : k == kFollow ? proc.apvts.getParameter (id::follow) : k == kOffset ? proc.apvts.getParameter (id::offset) : nullptr; }
R4 Editor::box (Key k) const
{
    if (k == kAlign) return R4 (0, 0, 176, 214).withCentre ({ kSkyX, kSkyY + 24 }); const float w = 340; if (k == kBelow) return { 60, kLineY - 42, w, 70 }; if (k == kFollow) return { kSkyX - w / 2, kLineY - 42, w, 70 }; if (k == kOffset) return { kW - 60 - w, kLineY - 42, w, 70 };
    if (k == kKick) return { 54, 82, 84, 32 }; if (k == kSub) return { 146, 82, 80, 32 }; return {};
}
Editor::Key Editor::keyAt (P2 p) const { for (auto k : { kKick, kSub, kBelow, kFollow, kOffset, kAlign }) if (box (k).contains (p)) return k; return kNone; }
String Editor::getTooltip()
{
    if (over == kAlign) return "How far the low end of the sub is turned into the phase of the kick. Double-click: all or nothing"; if (over == kBelow) return "Only what lies below this frequency is turned";
    if (over == kFollow) return "100 %: the sub follows every swing of the kick. 0 %: it turns gently, by one slow angle per hit"; if (over == kOffset) return "Turns the sub further by hand"; if (over == kKick || over == kSub) return "Show or hide this track"; return {};
}
// ---- what does not move: the plate with its fine lines, the corona, the little eclipses
static void moon (Graphics& g, P2 c, float r, float shift, float bright)      // a sun with the moon `shift` radii beside it; below .12 only a bead is left
{
    Path sun; sun.addEllipse (R4 (2 * r, 2 * r).withCentre (c)); const float s = std::abs (shift); Path dark; dark.addEllipse (R4 (2.02f * r, 2.02f * r).withCentre ({ c.x + shift * r, c.y - s * r * .45f }));
    Graphics::ScopedSaveState ss (g); g.setGradientFill (ColourGradient (Colour::greyLevel (.80f * bright), c.x - r * .3f, c.y - r * .4f, Colour::greyLevel (.62f * bright), c.x + r * .6f, c.y + r * .9f, true)); g.fillPath (sun); g.reduceClipRegion (sun); g.setColour (Colour (0xff08090c)); g.fillPath (dark);
}
void Editor::plates (float S)
{
    plateScale = S; const int W = roundToInt (kW * S), H = roundToInt (kH * S); plate = Image (Image::ARGB, W, H, false); Random rn (3);
    {
        Graphics g (plate); g.fillAll (Colour (0xff08090c)); g.addTransform (AffineTransform::scale (S)); g.setGradientFill (ColourGradient (Colour (0xff15171b), kSkyX, kSkyY + 40, Colour (0x0015171b), kSkyX, kSkyY + 700, true)); g.fillRect (0.f, 0.f, kW, kH);
        const auto hair = [&] (float a) { g.setColour (Colours::white.withAlpha (a)); }; hair (.085f); for (float r : { 300.f, 510.f }) { Path a; a.addCentredArc (kSkyX, kSkyY, r, r * (r > 400 ? .30f : .34f), r > 200 ? -.05f : 0, 0, MathConstants<float>::twoPi, true); if (r > 200) g.strokePath (a, PathStrokeType (.9f)); }
        { Path a; a.addCentredArc (kSkyX, kSkyY, 118, 118, 0, -2.45f, 2.45f, true); hair (.16f); g.strokePath (a, PathStrokeType (1)); hair (.085f); } for (float x : { -40.f, kW + 40 }) g.drawEllipse (R4 (260, 260).withCentre ({ x, kSkyY }), .9f);      // the drawing of orbits
        g.setGradientFill (ColourGradient (Colour (0x00ffffff), 60, 0, Colour (0x00ffffff), kW - 60, 0, false)); hair (.16f); g.fillRect (R4 (kSkyX - kSpanX - 60, kSkyY - .5f, 2 * kSpanX + 120, 1)); hair (.07f); g.fillRect (R4 (60, 786, kW - 120, 1));
        for (int i = -3; i <= 3; ++i) if (i) { const float x = kSkyX + (float) i * kSpanX / 3; g.setColour (Colour (0xff0b0c0f)); g.fillEllipse (R4 (74, 74).withCentre ({ x, kSkyY })); moon (g, { x, kSkyY }, 25, (i < 0 ? 1.0f : -1.0f) * (std::abs (i) == 3 ? 1.62f : std::abs (i) == 2 ? .92f : .24f), 1); if (std::abs (i) == 1) { g.setColour (Colours::white.withAlpha (.75f)); g.drawEllipse (R4 (50, 50).withCentre ({ x, kSkyY }), .9f); } }
    }
    { Image::BitmapData d (plate, Image::BitmapData::readWrite); for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { auto* q = d.getPixelPointer (x, y); const int n = rn.nextInt (9) - 3; for (int c = 0; c < 3; ++c) q[c] = (uint8) jlimit (0, 255, (int) q[c] + n); } }
    // the corona: petals of light, longer to the upper right and the lower left, as on the photographs
    const int N = roundToInt (420 * S); corona = Image (Image::ARGB, N, N, true); glow = Image (Image::ARGB, N, N, true); const float R = kDisc * S, mid = (float) N / 2; std::vector<float> len (2048), lit (2048); auto layer = [&] (int bumps, float sharp) { std::vector<float> v ((size_t) bumps); for (auto& a : v) a = std::pow (rn.nextFloat(), sharp); return v; };
    const auto l1 = layer (13, 1.2f), l2 = layer (47, 1.6f), l3 = layer (190, 1.4f); auto at = [] (const std::vector<float>& v, float u) { const float q = u * (float) v.size(); const int i = (int) q; float t = q - (float) i; t = t * t * (3 - 2 * t); return v[(size_t) i % v.size()] * (1 - t) + v[(size_t) (i + 1) % v.size()] * t; };
    for (int i = 0; i < 2048; ++i) { const float u = (float) i / 2048, an = u * MathConstants<float>::twoPi; len[(size_t) i] = 6 + 16 * at (l1, u) + 13 * at (l2, u) * at (l1, u) + 8 * std::pow (std::abs (std::cos (an + .5f)), 3.0f); lit[(size_t) i] = .45f + .5f * at (l2, u) + .55f * at (l3, u) * at (l2, u); }
    Image::BitmapData c (corona, Image::BitmapData::writeOnly), h (glow, Image::BitmapData::writeOnly);
    for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x)
    {
        const float dx = (float) x + .5f - mid, dy = (float) y + .5f - mid, r = std::sqrt (dx * dx + dy * dy), an = std::atan2 (dy, dx) + (r - R) * .0016f / S, u = an / MathConstants<float>::twoPi + 1; const size_t i = (size_t) ((u - std::floor (u)) * 2048) & 2047; const float o = jmax (0.0f, r - R) / S, rim = jlimit (0.0f, 1.0f, (r - R + 1.2f * S) / (1.4f * S)), out = jlimit (0.0f, 1.0f, (mid - r) / (40 * S));
        const float v = rim * out * jmin (1.0f, lit[i] * std::exp (-o / len[i]) * .95f + 1.1f * std::exp (-o / 2.2f)), w = rim * out * .5f * std::exp (-o / 30); c.setPixelColour (x, y, Colours::white.withAlpha (v)); h.setPixelColour (x, y, Colour (0xffdfe8f5).withAlpha (w));
    }
    const int M = roundToInt (150 * S); bead = Image (Image::ARGB, M, M, true); Image::BitmapData b (bead, Image::BitmapData::writeOnly); for (int y = 0; y < M; ++y) for (int x = 0; x < M; ++x) { const float dx = ((float) x + .5f - (float) M / 2) / S, dy = ((float) y + .5f - (float) M / 2) / S, r = std::sqrt (dx * dx + dy * dy), ray = std::exp (-std::abs (dx * .5f + dy) / 1.1f - r / 17) + std::exp (-std::abs (dx - dy * .4f) / .9f - r / 14); b.setPixelColour (x, y, Colours::white.withAlpha (jlimit (0.0f, 1.0f, (std::exp (-r * r / 34) * 1.5f + .42f * std::exp (-r / 11) + .5f * ray) * jlimit (0.0f, 1.0f, (72 - r) / 20)))); }
}
// ---- the two bands of light
void Editor::waves (Graphics& g)
{
    const float S = plateScale; const int W = roundToInt (kW * S), H = roundToInt (kFieldH * S); if (field.getWidth() != W || field.getHeight() != H) field = Image (Image::ARGB, W, H, false);
    const float A = 92 * S, k = size > 1e-6f ? A / size : 0; auto put = [&] (Trace& t, float centre, float light, float thick, float veil, Colour c, std::function<float (size_t)> f)
    {
        t.y.resize ((size_t) W); t.centre = (centre - kFieldY) * S; t.reach = A; t.light = light; t.thick = thick; t.veil = veil; t.r = c.getFloatRed(); t.g = c.getFloatGreen(); t.b = c.getFloatBlue();
        for (int x = 0; x < W; ++x) { const float u = jlimit (0.0f, (float) kSpan - 1.001f, (float) x / (float) W * (float) (kSpan - 1)); const size_t i = (size_t) u; const float q = u - (float) i, e = f (i) + q * (f (i + 1) - f (i)); t.y[(size_t) x] = t.centre - k * e; }
    };
    const float beat = .82f + .4f * pulse, still = .25f + .75f * alive; put (tr[0], kUp, 1.05f * beat * on[0] * still, 1.15f, 1, Colour (0xffff5a2c), [&] (size_t i) { return kick[i]; }); put (tr[1], kUp, 1.05f * beat * on[1] * still, 1.15f, 1, Colour (0xff3f92ff), [&] (size_t i) { return now[i]; });
    put (tr[2], kUp, .17f * on[1] * still * jmin (1.0f, jmax (alignShown, std::abs (used.offset)) * 4), .75f, .0f, Colour (0xff6fb0ff), [&] (size_t i) { return was[i]; }); put (tr[3], kLow, .95f * beat * still, 1.3f, 1.15f, Colour (0xffdbe6f5), [&] (size_t i) { return .62f * (kick[i] + now[i]); });
    { Image::BitmapData d (field, Image::BitmapData::writeOnly); const Image::BitmapData u (plate, Image::BitmapData::readOnly); dust.draw ((std::uint32_t*) d.data, d.lineStride / 4, (const std::uint32_t*) (u.data + (size_t) roundToInt (kFieldY * S) * (size_t) u.lineStride), u.lineStride / 4, W, H, S, { &tr[0], &tr[1], &tr[2], &tr[3] }, clock); }
    { Graphics::ScopedSaveState ss (g); g.addTransform (AffineTransform::scale (1 / S)); g.drawImageAt (field, 0, roundToInt (kFieldY * S)); }
    // cross hairs: the moment of the hit, and the two lines of rest
    const float x0 = .1f * kW; { auto gr = ColourGradient (Colours::transparentWhite, x0, 122, Colours::transparentWhite, x0, kFieldY + kFieldH - 8, false); gr.addColour (.16, Colours::white.withAlpha (.5f)); gr.addColour (.5, Colours::white.withAlpha (.08f)); gr.addColour (.84, Colours::white.withAlpha (.4f)); g.setGradientFill (gr); g.fillRect (R4 (x0 - .5f, 122, 1, kFieldY + kFieldH - 130)); }
    for (float x : { x0, kSkyX, kW - x0 }) { g.setGradientFill (ColourGradient (Colours::white.withAlpha (.0f), x - 90, 0, Colours::white.withAlpha (.0f), x + 90, 0, false)); auto gr = ColourGradient (Colours::transparentWhite, x - 90, 0, Colours::transparentWhite, x + 90, 0, false); gr.addColour (.5, Colours::white.withAlpha (.42f)); g.setGradientFill (gr); g.fillRect (R4 (x - 90, (kUp + kLow) / 2 + 2, 180, 1)); }
}
void Editor::sky (Graphics& g)
{
    // where the sub stands against the kick: a hollow ring as it comes in, a lit one as it leaves
    const auto x = [] (float a) { return kSkyX + a / MathConstants<float>::pi * kSpanX; }; if (both < .02f) return; const float y = kSkyY + 58; g.setColour (Colours::white.withAlpha (.14f * both)); g.fillRect (R4 (kSkyX - kSpanX, y - .5f, 2 * kSpanX, 1)); const float a = x (from), b = x (to);
    g.setColour (kSubC.withAlpha (.75f * both)); if (std::abs (a - b) > 6) g.fillRect (R4 (jmin (a, b), y - .75f, std::abs (a - b), 1.5f)); g.setColour (Colour (0xff101216)); g.fillEllipse (R4 (11, 11).withCentre ({ a, y })); g.setColour (kSubC.withAlpha (both)); g.drawEllipse (R4 (11, 11).withCentre ({ a, y }), 1.4f);
    g.setOpacity (.5f * both); g.drawImage (bead, R4 (74, 74).withCentre ({ b, y })); g.setColour (Colours::white.withAlpha (both)); g.fillEllipse (R4 (11, 11).withCentre ({ b, y }));
}
void Editor::dial (Graphics& g)
{
    const P2 c { kSkyX, kSkyY }; const float a = alignShown, total = jlimit (0.0f, 1.0f, (a - .72f) / .28f), hot = over == kAlign || held == kAlign ? 1.0f : .0f, m = .35f + .65f * jlimit (0.0f, 1.0f, both > .5f ? match : .55f), sway = 1 + .05f * pulse; g.setColour (Colour (0xff0a0b0e)); g.fillEllipse (R4 (236, 236).withCentre (c));
    g.setOpacity (jmin (1.0f, .30f + .1f * hot + .5f * total)); g.drawImage (glow, R4 (420, 420).withCentre (c)); if (total > 0) { g.setOpacity (jmin (1.0f, total * total * m * (.95f + .25f * pulse))); g.drawImage (corona, R4 (420 * sway, 420 * sway).withCentre (c)); }
    Path sun; sun.addEllipse (R4 (2 * kDisc, 2 * kDisc).withCentre (c)); const float s = 1.55f * std::pow (1 - a, .9f), dx = -s * kDisc * .93f, dy = -s * kDisc * .38f; { Graphics::ScopedSaveState ss (g); g.setGradientFill (ColourGradient (Colour (0xffe6e8ec), c.x + 14, c.y + 10, Colour (0xffa9adb4), c.x + 40, c.y + 78, true)); g.fillPath (sun); g.reduceClipRegion (sun); g.setColour (Colour (0xff060709)); g.fillEllipse (R4 (2.02f * kDisc, 2.02f * kDisc).withCentre ({ c.x + dx, c.y + dy })); }
    g.setColour (Colours::white.withAlpha (.16f + .5f * total)); g.drawEllipse (R4 (2 * kDisc, 2 * kDisc).withCentre (c), 1.1f); if (a > .78f && a < .995f) { const float v = std::sin ((a - .78f) / .215f * MathConstants<float>::pi); g.setOpacity (jlimit (0.0f, 1.0f, v)); g.drawImage (bead, R4 (150, 150).withCentre ({ c.x + kDisc * .925f, c.y + kDisc * .38f })); }
    // the ring around it is the scale, the dot on it the value
    const float th = -2.45f + 4.9f * a; Path arc; arc.addCentredArc (c.x, c.y, 118, 118, 0, -2.45f, th, true); g.setColour (Colours::white.withAlpha (.45f + .4f * hot)); if (a > .002f) g.strokePath (arc, PathStrokeType (1.4f)); const P2 d (c.x + 118 * std::sin (th), c.y - 118 * std::cos (th)); g.setColour (kInk); const float q = 9 + 3 * hot; g.fillEllipse (R4 (q, q).withCentre (d));
    { const auto t = param (kAlign)->getCurrentValueAsText(); const float w1 = wide ("Align", 19), w2 = wide (t, 19), x = c.x - (w1 + 10 + w2) / 2; words (g, "Align", { x, c.y + 95, 80, 26 }, 19, kInk, Justification::centredLeft, true); words (g, t, { x + w1 + 10, c.y + 95, 90, 26 }, 19, kDim); }
}
void Editor::line (Graphics& g, Key k)
{
    auto* p = param (k); const auto r = box (k); const float x0 = r.getX() + 4, w = r.getWidth() - 8, v = p->getValue(), y = kLineY, hot = over == k || held == k ? 1.0f : 0.0f, z = p->getDefaultValue(), o = k == kOffset ? .5f : 0; words (g, p->getName (20), { x0, y - 38, 150, 24 }, 17, kInk, Justification::centredLeft, true); words (g, p->getCurrentValueAsText(), { x0, y - 38, w, 24 }, 17, hot > 0 ? kInk : kDim, Justification::centredRight);
    g.setColour (Colours::white.withAlpha (.2f)); g.fillRect (R4 (x0, y - .5f, w, 1)); for (float t : { 0.0f, 1.0f, z }) g.fillEllipse (R4 (4, 4).withCentre ({ x0 + t * w, y })); g.setColour (Colours::white.withAlpha (.75f + .25f * hot)); g.fillRect (R4 (x0 + jmin (o, v) * w, y - .9f, std::abs (v - o) * w, 1.8f)); const float q = 11 + 3 * hot; g.setColour (kInk); g.fillEllipse (R4 (q, q).withCentre ({ x0 + v * w, y }));
}
void Editor::paint (Graphics& g)
{
    const float fit = (float) getWidth() / kW, S = jlimit (.5f, 2.0f, fit * g.getInternalContext().getPhysicalPixelScaleFactor()); if (std::abs (S - plateScale) > .001f) plates (S); g.addTransform (AffineTransform::scale (fit)); g.setImageResamplingQuality (Graphics::mediumResamplingQuality);
    { Graphics::ScopedSaveState ss (g); g.addTransform (AffineTransform::scale (1 / S)); g.setOpacity (1); g.drawImageAt (plate, 0, 0); } waves (g);
    words (g, "In-Your-Phase", { 60, 24, 300, 34 }, 26, kInk, Justification::centredLeft, true); if (both > .02f) { const String t = view.matchNow > .975f ? String ("In phase") : deg (std::abs (radiansToDegrees (view.phaseNow))) + " apart"; words (g, t, { kW - 460, 24, 400, 34 }, 26, kInk.withAlpha (both), Justification::centredRight); }
    for (auto k : { kKick, kSub }) { const int i = k == kKick ? 0 : 1; const auto b = box (k); const auto c = i ? kSubC : kKickC; g.setColour (c.withAlpha (.35f + .65f * on[i])); if (wanted[i]) g.fillEllipse (R4 (10, 10).withCentre ({ b.getX() + 11, b.getCentreY() })); else g.drawEllipse (R4 (9, 9).withCentre ({ b.getX() + 11, b.getCentreY() }), 1.3f); words (g, i ? "Sub" : "Kick", b.withTrimmedLeft (25), 18, over == k ? kInk : wanted[i] ? kInk.withAlpha (.85f) : kFaint); }
    words (g, "Together", { 60, 318, 200, 26 }, 18, kInk.withAlpha (.85f)); if (both > .02f) { const float d = view.gain; const String t = std::abs (d) < .05f ? String ("0.0 dB") : (d > 0 ? "+" : String (CharPointer_UTF8 ("\xe2\x88\x92"))) + String (std::abs (d), 1) + " dB"; words (g, t, { kW - 360, 318, 300, 26 }, 18, (d > .05f ? kInk : kDim).withAlpha (both), Justification::centredRight); }
    sky (g); dial (g); for (int i = -3; i <= 3; ++i) if (i) words (g, deg ((float) i * 60), R4 (80, 22).withCentre ({ kSkyX + (float) i * kSpanX / 3, kSkyY + 84 }), 15, kDim, Justification::centred); for (auto k : { kBelow, kFollow, kOffset }) line (g, k);
    if (hint > .01f) { const bool play = quiet > 2; const R4 b (0, 0, 760, 92); const auto r = b.withCentre ({ kSkyX, (kUp + kLow) / 2 }); g.setGradientFill (ColourGradient (Colour (0xf0090a0d).withMultipliedAlpha (hint), kSkyX, r.getCentreY(), Colour (0x00090a0d), kSkyX + 420, r.getCentreY(), true)); g.fillRect (r.expanded (60, 40)); words (g, play ? "Play your song" : "Send your kick into the sidechain", r.withHeight (46), 30, kInk.withAlpha (hint), Justification::centred, true); words (g, play ? "This plug-in sits on the sub, the kick comes in through its sidechain." : "The sub is here. Now choose the kick as this plug-in's sidechain input.", r.withTrimmedTop (48), 18, kDim.withAlpha (hint), Justification::centred); }
}
// ---- time
void Editor::timerCallback() { const auto t = Time::getMillisecondCounter(); const float dt = lastTick ? jlimit (.005f, .1f, (float) (t - lastTick) * .001f) : .025f; lastTick = t; step (dt); }
void Editor::step (float dt)
{
    const auto s = proc.settings(); const bool same = s.align == used.align && s.below == used.below && s.follow == used.follow && s.offset == used.offset, hit = proc.engine.shot (shot, shot.id); if (hit && shot.hit) { pulse = 1; everKick = true; } const float sub = proc.engine.subLevel.load(), kk = proc.engine.kickLevel.load();
    proc.engine.subLevel.store (sub * std::exp (-dt * 6)); proc.engine.kickLevel.store (kk * std::exp (-dt * 6)); quiet = sub > .0008f || kk > .0008f ? 0 : jmin (10.0f, quiet + dt); const bool any = shot.id > 0;
    if (hit || (! same && any) || fresh) { used = s; if (any) view = look (shot, s); fresh = false; }
    auto go = [&] (float& v, float goal, float rate) { const float was0 = v; v += (goal - v) * (1 - std::exp (-dt * rate)); if (std::abs (v - goal) < .0005f) v = goal; return v != was0; }; bool moved = hit || ! same; for (size_t i = 0; i < (size_t) kSpan; ++i) { const float r = 1 - std::exp (-dt * 22); kick[i] += r * (view.kick[i] - kick[i]); was[i] += r * (view.was[i] - was[i]); now[i] += r * (view.now[i] - now[i]); }
    float top = 0; for (size_t i = 0; i < (size_t) kSpan; ++i) top = jmax (top, std::abs (view.kick[i]), std::abs (view.was[i])); if (top > .003f) size = size <= 0 ? top : size + (top - size) * (1 - std::exp (-dt * 7));
    moved |= go (alignShown, s.align, 18); moved |= go (both, view.both ? 1.0f : 0.0f, 8); moved |= go (match, view.matchNow, 12); moved |= go (from, view.phaseWas, 12); moved |= go (to, view.phaseNow, 14); moved |= go (pulse, 0, 7); moved |= go (alive, quiet < 1.5f || view.both ? 1.0f : 0.25f, 5); for (int i = 0; i < 2; ++i) moved |= go (on[i], wanted[i] ? 1.0f : 0.0f, 14);
    const bool lost = quiet > 2 ? ! any || ! view.any : (sub > .0008f && ! everKick && any && ! shot.hit); moved |= go (hint, lost ? 1.0f : 0.0f, 7); const bool live = quiet < 1; if (live) clock += dt; if (moved || live || over != kNone || held != kNone) repaint();
}
// ---- the mouse
void Editor::nudge (Key k, float by) { if (auto* p = param (k)) p->setValueNotifyingHost (jlimit (0.0f, 1.0f, p->getValue() + by)); }
void Editor::mouseMove (const MouseEvent& e) { const auto k = keyAt (e.position * (kW / (float) getWidth())); if (k != over) { over = k; setMouseCursor (k == kNone ? MouseCursor::NormalCursor : k == kAlign || k == kKick || k == kSub ? MouseCursor::PointingHandCursor : MouseCursor::LeftRightResizeCursor); repaint(); } }
void Editor::mouseDown (const MouseEvent& e)
{
    const auto at = e.position * (kW / (float) getWidth()), q = at; const auto k = keyAt (q); if (k == kKick || k == kSub) { wanted[k == kKick ? 0 : 1] ^= true; repaint(); return; } auto* p = param (k); if (! p || e.getNumberOfClicks() > 1) return; held = k; lastAt = at; p->beginChangeGesture();
    if (k != kAlign && std::abs (q.y - kLineY) < 16 && ! e.mods.isShiftDown()) { const auto r = box (k); p->setValueNotifyingHost (jlimit (0.0f, 1.0f, (q.x - r.getX() - 4) / (r.getWidth() - 8))); }
}
void Editor::mouseDrag (const MouseEvent& e) { if (held == kNone) return; const auto at = e.position * (kW / (float) getWidth()), d = at - lastAt; lastAt = at; nudge (held, (held == kAlign ? (d.x - d.y) / 260 : d.x / (box (held).getWidth() - 8)) * (e.mods.isShiftDown() ? .15f : 1.0f)); }
void Editor::mouseUp (const MouseEvent&) { if (held != kNone) param (held)->endChangeGesture(); held = kNone; }
void Editor::mouseDoubleClick (const MouseEvent& e) { const auto k = keyAt (e.position * (kW / (float) getWidth())); if (auto* p = param (k)) { p->beginChangeGesture(); p->setValueNotifyingHost (k == kAlign ? (p->getValue() > .5f ? 0.0f : 1.0f) : p->getDefaultValue()); p->endChangeGesture(); } }
void Editor::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) { const auto k = keyAt (e.position * (kW / (float) getWidth())); if (auto* p = param (k)) { p->beginChangeGesture(); nudge (k, (w.isReversed ? -1.0f : 1.0f) * (std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY) * (e.mods.isShiftDown() ? .04f : .2f)); p->endChangeGesture(); } }
}
