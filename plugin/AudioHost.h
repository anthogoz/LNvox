// LNvox - AGPL-3.0-only
#pragma once
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>

/** Version autonome : fait passer une entree de la carte son dans le processeur, puis vers les deux sorties.
    Un micro occupe une seule entree : on choisit laquelle, et la voix sort a gauche comme a droite. */
class AudioHost final : public juce::AudioIODeviceCallback
{
public:
    explicit AudioHost (juce::AudioProcessor& p) : processor (p) {}
    ~AudioHost() override { close(); }

    /** Rouvre les peripheriques enregistres, ou ceux du systeme. */
    void open (const juce::XmlElement* saved);
    void close();

    // L'entree reste coupee tant que l'utilisateur ne l'a pas ouverte : pas de larsen au premier lancement.
    std::atomic<bool> inputOn { false };
    std::atomic<int> inputChannel { 0 };
    juce::AudioDeviceManager devices;
    juce::String error;

    void audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int numSamples,
                                           const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override;

private:
    juce::AudioProcessor& processor;
    juce::AudioBuffer<float> buffer;
    juce::MidiBuffer noMidi;
};
