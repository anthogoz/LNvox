// LNvox - AGPL-3.0-only
#include "AudioHost.h"

void AudioHost::open (const juce::XmlElement* saved)
{
    error = devices.initialise (64, 2, saved, true);
    devices.addAudioCallback (this);
}

void AudioHost::close()
{
    devices.removeAudioCallback (this);
    devices.closeAudioDevice();
}

void AudioHost::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    const double rate = device->getCurrentSampleRate();
    const int block = juce::jmax (64, device->getCurrentBufferSizeSamples());
    buffer.setSize (2, block);
    processor.setPlayConfigDetails (2, 2, rate, block);
    processor.prepareToPlay (rate, block);
}

void AudioHost::audioDeviceStopped() { processor.releaseResources(); }

void AudioHost::audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int numSamples,
                                                  const juce::AudioIODeviceCallbackContext&)
{
    const int wanted = inputChannel.load (std::memory_order_relaxed);
    const float* source = inputOn.load (std::memory_order_relaxed) && numIn > 0 ? in[juce::jlimit (0, numIn - 1, wanted)] : nullptr;

    // Certains pilotes depassent la taille annoncee : on decoupe, sans jamais allouer ici.
    for (int done = 0; done < numSamples && buffer.getNumSamples() > 0;)
    {
        const int n = juce::jmin (buffer.getNumSamples(), numSamples - done);
        for (int c = 0; c < 2; ++c)
        {
            if (source != nullptr) buffer.copyFrom (c, 0, source + done, n);
            else buffer.clear (c, 0, n);
        }
        juce::AudioBuffer<float> part (buffer.getArrayOfWritePointers(), 2, n);
        processor.processBlock (part, noMidi);
        for (int c = 0; c < numOut; ++c)
        {
            if (out[c] == nullptr) continue;
            if (c < 2) juce::FloatVectorOperations::copy (out[c] + done, part.getReadPointer (c), n);
            else juce::FloatVectorOperations::clear (out[c] + done, n);
        }
        done += n;
    }
}
