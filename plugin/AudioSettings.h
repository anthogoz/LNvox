// LNvox - AGPL-3.0-only
#pragma once
#include "AudioHost.h"
#include "PluginEditor.h"

/** Choix de la carte son de la version autonome, avec les memes blocs que l'ecran principal. */
class AudioSettings final : public juce::Component,
                            private juce::ChangeListener
{
public:
    explicit AudioSettings (AudioHost&);
    ~AudioSettings() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refill(); }
    void refill();
    void apply (const juce::AudioDeviceManager::AudioDeviceSetup&);

    AudioHost& host;
    theme::LookAndFeel look;
    juce::ComboBox driver, input, channel, output, buffer, rate;
    FlatButton panel;
    juce::Array<int> sizes;
    juce::Array<double> rates;
    juce::TooltipWindow tooltips { this, 600 };
};
