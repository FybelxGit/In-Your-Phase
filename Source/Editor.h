#pragma once
#include "Dust.h"
#include "Processor.h"
namespace ip
{
constexpr float kW = 1440, kH = 900;
class Editor : public juce::AudioProcessorEditor, public juce::TooltipClient, private juce::Timer
{
public:
    explicit Editor (Processor&); ~Editor() override; void paint (juce::Graphics&) override; void resized() override; void step (float dt); juce::String getTooltip() override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { over = kNone; } void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    enum Key { kNone, kAlign, kBelow, kFollow, kOffset, kKick, kSub }; juce::Rectangle<float> box (Key) const; bool running = true; const View& seen() const { return view; }
private:
    void timerCallback() override; void plates (float scale); juce::Font font (float px, bool medium = false) const; void words (juce::Graphics&, const juce::String&, juce::Rectangle<float>, float px, juce::Colour, juce::Justification = juce::Justification::centredLeft, bool medium = false) const; float wide (const juce::String&, float px) const;
    void waves (juce::Graphics&); void sky (juce::Graphics&); void dial (juce::Graphics&); void line (juce::Graphics&, Key); juce::RangedAudioParameter* param (Key) const; Key keyAt (juce::Point<float>) const; void nudge (Key, float byNormalised);
    Processor& proc; juce::Typeface::Ptr face[2]; Shot shot; View view; Settings used; bool fresh = true, everKick = false; float quiet = 0, hint = 0, clock = 0, pulse = 0, size = 0, match = 0, from = 0, to = 0, gain = 0, both = 0, alignShown = 0, alive = 0; std::array<float, kSpan> kick {}, was {}, now {}; float on[2] { 1, 1 }; bool wanted[2] { true, true };
    Dust dust; juce::Image field, plate, corona, bead, glow; float plateScale = 0; Key over = kNone, held = kNone; juce::Point<float> lastAt; Trace tr[4]; juce::uint32 lastTick = 0; std::unique_ptr<juce::TooltipWindow> tips;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
}
