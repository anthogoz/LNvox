// LNvox - AGPL-3.0-only
#pragma once
#include "PluginProcessor.h"
#include "Theme.h"

/** Lien texte, pour la version autonome. */
class FlatButton final : public juce::Button
{
public:
    enum class Style { link };
    FlatButton (const juce::String& text, Style, const juce::String& tip);
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

/** Tout l'ecran : la colonne qu'on monte ou descend, la compression en orange sous la ligne blanche, et les deux valeurs.
    On glisse n'importe ou, double-clic pour saisir une valeur, Alt+clic pour revenir au defaut.
    La colonne entiere vaut 24 dB : a 0 dB en entree, l'orange touche exactement le bas, quel que soit le reglage. */
class Column final : public juce::Slider
{
public:
    static constexpr int columnHeight = 308;
    static constexpr float fullScaleDb = (float) lnvox::Engine::kMaxDb;

    explicit Column (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String getTextFromValue (double) override;

    void setReduction (float orangeDb, float numberDb);
    void setNote (const juce::String&);
    const juce::String& reductionText() const { return number; }
    const juce::String& noteText() const { return note; }

private:
    void finishTyping (bool keep);
    juce::RangedAudioParameter& param;
    std::unique_ptr<juce::TextEditor> typing;
    bool ignoreDrag = false;
    float orange = 0;
    juce::String number { "0.0" }, note;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class LNvoxEditor final : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    static constexpr int baseWidth = 240, baseHeight = 460, standaloneHeight = 496, minWidth = 192, maxWidth = 480;

    explicit LNvoxEditor (LNvoxProcessor&);
    ~LNvoxEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (theme::background); }
    void resized() override;
    /** Appele 30 fois par seconde ; public pour les tests. */
    void refresh();

    /** Version autonome seulement : ajoute en bas la coupure de l'entree et l'acces a la carte son. */
    struct Standalone
    {
        std::function<bool()> inputOn;
        std::function<void (bool)> setInput;
        std::function<bool()> deviceReady;
        std::function<void()> openSettings;
    };
    void setStandalone (Standalone);

    Column column;

private:
    /** Dessine a taille fixe, puis mis a l'echelle : tout reste proportionnel au redimensionnement. */
    struct Content final : public juce::Component { void paint (juce::Graphics&) override; };

    void timerCallback() override { refresh(); }
    void updateStandalone();
    void applySize (int width);
    int contentHeight() const { return standalone.inputOn ? standaloneHeight : baseHeight; }

    LNvoxProcessor& processor;
    theme::LookAndFeel look;
    Content content;
    FlatButton inputSwitch, audioSettings;
    Standalone standalone;
    juce::TooltipWindow tooltips { &content, 600 };
    uint32_t lastBlocks = 0;
    int idle = 0, tick = 0;
    float shown = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LNvoxEditor)
};
