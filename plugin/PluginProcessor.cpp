// LNvox - AGPL-3.0-only
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
/*  A partir de la premiere version publiee : ne jamais renommer, retirer ou deplacer un reglage, ni changer ses bornes.
    Un nouveau reglage s'ajoute a la fin, avec un ParameterID de version superieure et un defaut qui ne change pas le son. */
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID ("amount", 1), "Amount", NormalisableRange<float> (0, 100, 1), 50.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + "%"; })
            .withValueFromStringFunction ([] (const String& t) { return t.replaceCharacter (',', '.').getFloatValue(); })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID ("bypass", 1), "Bypass", false));
    return layout;
}
} // namespace

LNvoxProcessor::LNvoxProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "LNvox", createLayout()),
      amount (state.getRawParameterValue ("amount")), bypass (state.getRawParameterValue ("bypass"))
{
}

bool LNvoxProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void LNvoxProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    reductionDb = 0;
    setLatencySamples (lnvox::Engine::latencySamples());
}

void LNvoxProcessor::run (juce::AudioBuffer<float>& buffer, bool bypassed) noexcept
{
    const juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (getTotalNumInputChannels(), buffer.getNumChannels(), lnvox::kMaxChannels);
    const int total = buffer.getNumSamples();
    for (int c = channels; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, total);
    if (channels == 0 || total == 0) return;

    // Contourne : reglage a zero, donc son identique. Le retour se fait sans claquement.
    engine.setAmount (bypassed ? 0.0f : 0.01f * amount->load());
    float* io[lnvox::kMaxChannels] {};
    for (int c = 0; c < channels; ++c) io[c] = buffer.getWritePointer (c);
    engine.process (io, channels, total);
    reductionDb.store (engine.reductionDb(), std::memory_order_relaxed);
    blocks.fetch_add (1, std::memory_order_relaxed);
}

void LNvoxProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run (b, bypass->load() > 0.5f); }
void LNvoxProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run (b, true); }

juce::AudioProcessorEditor* LNvoxProcessor::createEditor() { return new LNvoxEditor (*this); }

void LNvoxProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto saved = state.copyState();
    saved.setProperty ("version", JucePlugin_VersionString, nullptr);
    if (const auto xml = saved.createXml()) copyXmlToBinary (*xml, dest);
}

void LNvoxProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml != nullptr && xml->hasTagName (state.state.getType())) state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LNvoxProcessor(); }
