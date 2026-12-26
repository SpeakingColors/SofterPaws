#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Params.h"
#include "kit/Kit.h"

class PawProcessor : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
    PawProcessor(); ~PawProcessor() override;
    void prepareToPlay(double, int) override; void releaseResources() override {} void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run(b, false); } void processBlockBypassed(juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run(b, true); }
    bool isBusesLayoutSupported(const BusesLayout&) const override; juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Softer Paws"; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return .1; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return "Default"; } void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override; juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter("bypass"); }

    juce::AudioProcessorValueTreeState apvts; kit::Presets presets; sp::Ring ring; std::atomic<float> peakIn[2] {}, peakOut[2] {}, keyPeak { 0 }; std::atomic<bool> keyThere { false }; std::atomic<double> rate { 48000 };
    static const juce::StringArray& keys(); sp::Params params() const; void applyResolution() { handleUpdateNowIfNeeded(); }
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout(); void run(juce::AudioBuffer<float>&, bool); void parameterChanged(const juce::String&, float) override { triggerAsyncUpdate(); } void handleAsyncUpdate() override; void build(const sp::Params&);
    std::unique_ptr<sp::Engine> engine; juce::SpinLock lock; std::vector<std::atomic<float>*> raw; std::vector<float> keyBuf, spare; int resNow = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PawProcessor)
};
