// LNvox - AGPL-3.0-only
#pragma once
#include "lnvox/Engine.h"
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

class LNvoxProcessor final : public juce::AudioProcessor
{
public:
    LNvoxProcessor();

    void prepareToPlay (double sampleRate, int maximumBlock) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "LNvox"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter ("bypass"); }

    juce::AudioProcessorValueTreeState state;

    // Affichage : le thread audio ecrit, l'interface lit, sans verrou.
    std::atomic<float> reductionDb { 0.0f };
    std::atomic<uint32_t> blocks { 0 };      // ne bouge plus quand l'hote arrete le son

private:
    void run (juce::AudioBuffer<float>&, bool bypassed) noexcept;

    lnvox::Engine engine;
    std::atomic<float>*amount, *bypass;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LNvoxProcessor)
};
