// LNvox - AGPL-3.0-only
// Version autonome : meme interface que le plugin, avec le choix de la carte son en plus. Aucun acces au reseau.
#include "AudioSettings.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace {
using namespace juce;

/** Fenetre du systeme, qui suit la taille de son contenu. */
class Window final : public DocumentWindow
{
public:
    Window (const String& title, int buttons, std::function<void()> closed) : DocumentWindow (title, theme::background, buttons), onClose (std::move (closed))
    {
        setUsingNativeTitleBar (true);
    }
    void closeButtonPressed() override { NullCheckedInvocation::invoke (onClose); }
private:
    std::function<void()> onClose;
};

class App final : public JUCEApplication
{
public:
    const String getApplicationName() override { return "LNvox"; }
    const String getApplicationVersion() override { return ProjectInfoVersion; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const String&) override
    {
        PropertiesFile::Options o;
        o.applicationName = "LNvox";
        o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        o.folderName = "~/.config";
       #else
        o.folderName = "LNvox";
       #endif
        properties.setStorageParameters (o);
        auto& saved = *properties.getUserSettings();

        processor.reset (createPluginFilter());
        MemoryBlock state;
        if (state.fromBase64Encoding (saved.getValue ("state")) && state.getSize() > 0) processor->setStateInformation (state.getData(), (int) state.getSize());

        host = std::make_unique<AudioHost> (*processor);
        host->inputOn = saved.getBoolValue ("inputOn", false);
        host->inputChannel = saved.getIntValue ("inputChannel", 0);

        auto* editor = static_cast<LNvoxEditor*> (processor->createEditorAndMakeActive());
        editor->setStandalone ({ [this] { return host->inputOn.load(); },
                                 [this] (bool on) { host->inputOn = on; },
                                 [this] { return host->devices.getCurrentAudioDevice() != nullptr; },
                                 [this] { showSettings(); } });
        window = std::make_unique<Window> ("LNvox", DocumentWindow::minimiseButton | DocumentWindow::closeButton, [this] { systemRequestedQuit(); });
        window->setContentOwned (editor, true);
        window->setResizable (true, false);
        window->setConstrainer (editor->getConstrainer());
        window->centreWithSize (window->getWidth(), window->getHeight());
        window->setVisible (true);

        // macOS demande l'accord de l'utilisateur ; ailleurs la reponse est immediate.
        RuntimePermissions::request (RuntimePermissions::recordAudio, [this] (bool)
        {
            if (host != nullptr) host->open (properties.getUserSettings()->getXmlValue ("audio").get());
        });
    }

    void shutdown() override
    {
        settings = nullptr;
        if (host != nullptr)
        {
            auto& saved = *properties.getUserSettings();
            MemoryBlock state;
            processor->getStateInformation (state);
            saved.setValue ("state", state.toBase64Encoding());
            saved.setValue ("inputOn", host->inputOn.load());
            saved.setValue ("inputChannel", host->inputChannel.load());
            if (const auto xml = host->devices.createStateXml()) saved.setValue ("audio", xml.get());
            properties.saveIfNeeded();
        }
        host = nullptr;             // plus aucun son avant de detruire le reste
        window = nullptr;
        processor = nullptr;
    }

    void systemRequestedQuit() override { quit(); }

private:
    void showSettings()
    {
        if (settings == nullptr)
        {
            settings = std::make_unique<Window> ("Audio settings", DocumentWindow::closeButton, [this] { MessageManager::callAsync ([this] { settings = nullptr; }); });
            settings->setContentOwned (new AudioSettings (*host), true);
            settings->setAlwaysOnTop (true);
            settings->centreAroundComponent (window.get(), settings->getWidth(), settings->getHeight());
            settings->setVisible (true);
        }
        settings->toFront (true);
    }

    static constexpr const char* ProjectInfoVersion = JucePlugin_VersionString;
    ApplicationProperties properties;
    std::unique_ptr<AudioProcessor> processor;
    std::unique_ptr<AudioHost> host;
    std::unique_ptr<Window> window, settings;
};
} // namespace

JUCE_CREATE_APPLICATION_DEFINE (App)
