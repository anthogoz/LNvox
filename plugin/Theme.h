// LNvox - AGPL-3.0-only
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

/** Couleurs, police et dessin des controles. Aplats seulement : ni degrade, ni ombre, ni animation. */
namespace theme {

inline const juce::Colour background { 0xff131415 }, field { 0xff1f2123 }, fill { 0xff383d40 }, line { 0xff26292b },
                          dim { 0xffa0a7ab }, off { 0xff7a8185 }, text { 0xfff2f3f3 }, sung { 0xff7b8286 },
                          accent { 0xffffb266 };     // reserve a la compression en cours
constexpr float radius = 6.0f;

enum class Weight { medium, semibold };
juce::Font font (float size, Weight = Weight::medium);

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (15); }
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox&, juce::Label&) override;

    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&,
                            const juce::String&, const juce::Drawable*, const juce::Colour*) override;
    void getIdealPopupMenuItemSize (const juce::String&, bool, int, int&, int&) override;
    juce::Font getPopupMenuFont() override { return font (13); }
    int getPopupMenuBorderSize() override { return 4; }

    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override;
};

} // namespace theme
