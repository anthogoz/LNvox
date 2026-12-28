// LNvox - AGPL-3.0-only
#include "AudioSettings.h"

using namespace juce;

AudioSettings::AudioSettings (AudioHost& h) : host (h), panel ("Open driver panel", FlatButton::Style::link, {})
{
    setLookAndFeel (&look);
    const std::initializer_list<std::tuple<ComboBox*, const char*, const char*>> boxes {
        { &driver, "Driver", "ASIO gives the lowest delay if your audio interface has it." },
        { &input, "Input", "The microphone or audio interface you record with." },
        { &channel, "Input channel", "The socket your microphone is plugged into." },
        { &output, "Output", "Where you hear the result. Use headphones while singing." },
        { &buffer, "Buffer", "Smaller means less delay. Raise it if you hear clicks." },
        { &rate, "Sample rate", "Leave it as it is unless you need a specific one." } };
    for (const auto& [box, title, tip] : boxes)
    {
        box->setTitle (title);
        box->setTooltip (tip);
        box->setMouseClickGrabsKeyboardFocus (false);
        box->setTextWhenNothingSelected ("None");
        box->setTextWhenNoChoicesAvailable ("None");
        addAndMakeVisible (box);
    }
    addChildComponent (panel);

    driver.onChange = [this]
    {
        host.devices.setCurrentAudioDeviceType (driver.getText(), true);
        auto s = host.devices.getAudioDeviceSetup();
        apply (s);
    };
    auto deviceChanged = [this]
    {
        auto s = host.devices.getAudioDeviceSetup();
        auto* type = host.devices.getCurrentDeviceTypeObject();
        s.outputDeviceName = output.getText();
        s.inputDeviceName = type != nullptr && ! type->hasSeparateInputsAndOutputs() ? s.outputDeviceName : input.getText();
        s.sampleRate = 0;       // valeurs conseillees par le nouveau peripherique
        s.bufferSize = 0;
        s.useDefaultInputChannels = s.useDefaultOutputChannels = true;
        host.inputChannel = 0;
        apply (s);
    };
    input.onChange = deviceChanged;
    output.onChange = deviceChanged;
    channel.onChange = [this] { host.inputChannel = jmax (0, channel.getSelectedItemIndex()); };
    buffer.onChange = [this] { auto s = host.devices.getAudioDeviceSetup(); s.bufferSize = sizes[buffer.getSelectedItemIndex()]; apply (s); };
    rate.onChange = [this] { auto s = host.devices.getAudioDeviceSetup(); s.sampleRate = rates[rate.getSelectedItemIndex()]; apply (s); };
    panel.onClick = [this]
    {
        if (auto* d = host.devices.getCurrentAudioDevice(); d != nullptr && d->showControlPanel())
        {
            host.devices.closeAudioDevice();        // le pilote a pu changer de reglages : on le rouvre
            host.devices.restartLastAudioDevice();
        }
    };

    for (auto* t : host.devices.getAvailableDeviceTypes()) t->scanForDevices();
    host.devices.addChangeListener (this);
    setSize (420, 392);
    refill();
}

AudioSettings::~AudioSettings()
{
    host.devices.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void AudioSettings::apply (const AudioDeviceManager::AudioDeviceSetup& s)
{
    host.error = host.devices.setAudioDeviceSetup (s, true);
    refill();
}

void AudioSettings::refill()
{
    auto fill = [] (ComboBox& box, const StringArray& items, int selected)
    {
        box.clear (dontSendNotification);
        for (int i = 0; i < items.size(); ++i) box.addItem (items[i].isEmpty() ? "-" : items[i], i + 1);
        box.setSelectedItemIndex (selected, dontSendNotification);
        box.setEnabled (! items.isEmpty());
    };
    StringArray drivers;
    for (auto* t : host.devices.getAvailableDeviceTypes()) drivers.add (t->getTypeName());
    fill (driver, drivers, drivers.indexOf (host.devices.getCurrentAudioDeviceType()));

    const auto setup = host.devices.getAudioDeviceSetup();
    auto* type = host.devices.getCurrentDeviceTypeObject();
    const bool separate = type != nullptr && type->hasSeparateInputsAndOutputs();
    const auto outs = type != nullptr ? type->getDeviceNames (false) : StringArray(), ins = separate ? type->getDeviceNames (true) : StringArray();
    fill (output, outs, outs.indexOf (setup.outputDeviceName));
    fill (input, ins, ins.indexOf (setup.inputDeviceName));
    if (! separate) input.setTextWhenNoChoicesAvailable ("Same as output");

    auto* device = host.devices.getCurrentAudioDevice();
    StringArray channels, sizeNames, rateNames;
    sizes.clear(); rates.clear();
    if (device != nullptr)
    {
        const auto names = device->getInputChannelNames();
        const auto active = device->getActiveInputChannels();
        for (int i = 0; i < names.size(); ++i) if (active[i]) channels.add (names[i]);
        rates = device->getAvailableSampleRates();
        sizes = device->getAvailableBufferSizes();
        const double fs = device->getCurrentSampleRate();
        for (double r : rates) rateNames.add (String (roundToInt (r)) + " Hz");
        for (int s : sizes) sizeNames.add (String (s) + (fs > 0 ? " (" + String (1000.0 * s / fs, 1) + " ms)" : String()));
    }
    fill (channel, channels, jlimit (0, jmax (0, channels.size() - 1), host.inputChannel.load()));
    fill (buffer, sizeNames, device != nullptr ? sizes.indexOf (device->getCurrentBufferSizeSamples()) : -1);
    fill (rate, rateNames, device != nullptr ? rates.indexOf (device->getCurrentSampleRate()) : -1);
    panel.setVisible (device != nullptr && device->hasControlPanel());
    repaint();
}

void AudioSettings::paint (Graphics& g)
{
    g.fillAll (theme::background);
    if (host.error.isEmpty()) return;
    g.setColour (theme::text);
    g.setFont (theme::font (13));
    g.drawFittedText (host.error, 20, 344, panel.isVisible() ? 240 : 380, 34, Justification::centredLeft, 2, 1.0f);
}

void AudioSettings::resized()
{
    int y = 20;
    for (auto* box : { &driver, &input, &channel, &output }) { box->setBounds (20, y, 380, 56); y += 64; }
    buffer.setBounds (20, y, 186, 56);
    rate.setBounds (214, y, 186, 56);
    const int w = GlyphArrangement::getStringWidthInt (theme::font (13), panel.getButtonText()) + 2;
    panel.setBounds (400 - w, 348, w, 24);
}
