#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Align.h"
namespace ip
{
namespace id { inline const juce::String align { "align" }, below { "below" }, follow { "follow" }, offset { "offset" }; }
class Processor : public juce::AudioProcessor
{
public:
    Processor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run (b, false); }
    void processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run (b, true); }
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "In-Your-Phase"; } bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return .05; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "In-Your-Phase"; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    Settings settings() const; juce::AudioProcessorValueTreeState apvts; Engine engine; int width = 1200;
private:
    void run (juce::AudioBuffer<float>&, bool bypass); std::atomic<float>*pAlign, *pBelow, *pFollow, *pOffset; std::vector<float> spare;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
}
