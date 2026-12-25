#include "Processor.h"
#include "Editor.h"
namespace ip
{
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout layout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto add = [&] (const String& i, const String& n, NormalisableRange<float> r, float d, std::function<String (float)> f) { p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { i, 1 }, n, r, d, AudioParameterFloatAttributes().withStringFromValueFunction ([f] (float v, int) { return f (v); }).withValueFromStringFunction ([] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); }))); };
    auto cent = [] (float v) { return String (roundToInt (v)) + " %"; };
    add (id::align, "Align", { 0, 100 }, 0, cent); NormalisableRange<float> hz (40, 300); hz.setSkewForCentre (115); add (id::below, "Below", hz, 120, [] (float v) { return String (roundToInt (v)) + " Hz"; });
    add (id::follow, "Follow", { 0, 100 }, 100, cent); add (id::offset, "Offset", { -180, 180 }, 0, [] (float v) { return String (roundToInt (v)) + String (CharPointer_UTF8 ("\xc2\xb0")); });
    return { p.begin(), p.end() };
}
Processor::Processor() : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true).withInput ("Kick", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "INYOURPHASE", layout())
{
    pAlign = apvts.getRawParameterValue (id::align); pBelow = apvts.getRawParameterValue (id::below); pFollow = apvts.getRawParameterValue (id::follow); pOffset = apvts.getRawParameterValue (id::offset); prepareToPlay (48000, 512);
}
Settings Processor::settings() const { return { *pAlign * .01f, *pBelow, *pFollow * .01f, degreesToRadians (pOffset->load()) }; }
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto m = l.getMainInputChannelSet(); if (m != l.getMainOutputChannelSet() || (m != AudioChannelSet::stereo() && m != AudioChannelSet::mono())) return false;
    const auto k = l.getChannelSet (true, 1); return k.isDisabled() || k == AudioChannelSet::mono() || k == AudioChannelSet::stereo();
}
void Processor::prepareToPlay (double r, int n) { engine.prepare (r, n); spare.assign ((size_t) jmax (n, 8192), 0); setLatencySamples (engine.latency()); }
void Processor::run (AudioBuffer<float>& b, bool bypass)
{
    ScopedNoDenormals nd; const int n = b.getNumSamples(); if (n == 0 || b.getNumChannels() == 0) return; auto in = getBusBuffer (b, true, 0); if (in.getNumChannels() == 0) return; const float *kl = nullptr, *kr = nullptr;
    if (getBusCount (true) > 1) { auto k = getBusBuffer (b, true, 1); if (k.getNumChannels() > 0) { kl = k.getReadPointer (0); kr = k.getReadPointer (k.getNumChannels() > 1 ? 1 : 0); } }
    const auto s = settings(); const int room = (int) spare.size();
    for (int i = 0; i < n; i += room) { const int k = jmin (room, n - i); float* l = in.getWritePointer (0, i); float* r = spare.data(); if (in.getNumChannels() > 1) r = in.getWritePointer (1, i); else std::copy (l, l + k, r); engine.process (l, r, kl ? kl + i : nullptr, kr ? kr + i : nullptr, k, s, bypass); }
}
void Processor::getStateInformation (MemoryBlock& m) { auto t = apvts.copyState(); t.setProperty ("size", width, nullptr); MemoryOutputStream o (m, false); t.writeToStream (o); }
void Processor::setStateInformation (const void* d, int n) { auto t = ValueTree::readFromData (d, (size_t) n); if (! t.isValid() || ! t.hasType ("INYOURPHASE")) return; width = jlimit (800, 2880, (int) t.getProperty ("size", 1200)); apvts.replaceState (t); }
AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ip::Processor(); }
