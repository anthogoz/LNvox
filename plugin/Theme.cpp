// LNvox - AGPL-3.0-only
#include "Theme.h"
#include "BinaryData.h"

namespace theme {
using namespace juce;

namespace {
struct Faces
{
    Typeface::Ptr medium = Typeface::createSystemTypefaceFor (BinaryData::InterMedium_ttf, BinaryData::InterMedium_ttfSize);
    Typeface::Ptr semibold = Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);
};
Faces& faces() { static SharedResourcePointer<Faces> shared; return *shared; }

TextLayout tooltipLayout (const String& t)
{
    AttributedString s;
    s.setLineSpacing (3);
    s.append (t, font (13), background);
    TextLayout l;
    l.createLayoutWithBalancedLineLengths (s, 236.0f);
    return l;
}
}

Font font (float size, Weight w)
{
    // Chiffres a chasse fixe : les valeurs ne tremblent pas quand elles changent.
    return Font (FontOptions (w == Weight::medium ? faces().medium : faces().semibold).withPointHeight (size).withFeatureEnabled ("tnum"));
}

LookAndFeel::LookAndFeel()
{
    setColour (ComboBox::textColourId, text);
    setColour (ComboBox::backgroundColourId, field);
    setColour (PopupMenu::backgroundColourId, field);
    setColour (TextEditor::backgroundColourId, field);
    setColour (TextEditor::textColourId, text);
    setColour (TextEditor::highlightColourId, off);
    setColour (TextEditor::highlightedTextColourId, text);
    setColour (TextEditor::outlineColourId, Colours::transparentBlack);
    setColour (TextEditor::focusedOutlineColourId, Colours::transparentBlack);
    setColour (CaretComponent::caretColourId, text);
}

Typeface::Ptr LookAndFeel::getTypefaceForFont (const Font&) { return faces().medium; }

void LookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const Rectangle<float> r (0, 0, (float) w, (float) h);
    g.setColour (field);
    g.fillRoundedRectangle (r, radius);
    g.setColour (dim);
    g.setFont (font (13));
    g.drawText (box.getTitle(), 12, 10, w - 40, 16, Justification::centredLeft, true);
    Path p;
    const float x = (float) w - 20, y = (float) h / 2;
    p.startNewSubPath (x - 4.5f, y - 2.0f); p.lineTo (x, y + 2.5f); p.lineTo (x + 4.5f, y - 2.0f);
    g.strokePath (p, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));
    if (box.hasKeyboardFocus (false)) { g.setColour (dim); g.drawRoundedRectangle (r.reduced (0.75f), radius, 1.5f); }
}

void LookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBorderSize ({ 0, 0, 0, 0 });
    label.setBounds (12, 26, box.getWidth() - 44, 20);
    label.setFont (getComboBoxFont (box));
}

PopupMenu::Options LookAndFeel::getOptionsForComboBoxPopupMenu (ComboBox& box, Label& label)
{
    // Dans la fenetre du plugin : la liste suit l'echelle, et aucun DAW ne la cache derriere lui.
    return LookAndFeel_V4::getOptionsForComboBoxPopupMenu (box, label).withParentComponent (box.getParentComponent());
}

void LookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (field);
    g.setColour (fill);
    g.drawRect (0, 0, w, h, 1);
}

void LookAndFeel::getIdealPopupMenuItemSize (const String& t, bool separator, int, int& w, int& h)
{
    h = separator ? 9 : 28;
    w = GlyphArrangement::getStringWidthInt (font (13), t) + 32;
}

void LookAndFeel::drawPopupMenuItem (Graphics& g, const Rectangle<int>& r, bool, bool active, bool highlighted, bool ticked, bool,
                                     const String& t, const String&, const Drawable*, const Colour*)
{
    if (highlighted && active) { g.setColour (fill); g.fillRect (r.reduced (4, 0)); }
    g.setColour (ticked || highlighted ? text : dim);
    g.setFont (font (13));
    g.drawText (t, r.withTrimmedLeft (12), Justification::centredLeft, true);
}

Rectangle<int> LookAndFeel::getTooltipBounds (const String& t, Point<int> pos, Rectangle<int> area)
{
    const auto l = tooltipLayout (t);
    const int w = (int) std::ceil (l.getWidth()) + 24, h = (int) std::ceil (l.getHeight()) + 18;
    const int y = pos.y - h - 12 >= area.getY() ? pos.y - h - 12 : pos.y + 24;
    return Rectangle<int> (pos.x - 12, y, w, h).constrainedWithin (area.reduced (8));
}

void LookAndFeel::drawTooltip (Graphics& g, const String& t, int w, int h)
{
    g.setColour (text);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, radius);
    tooltipLayout (t).draw (g, Rectangle<float> (12, 9, (float) w - 24, (float) h - 18));
}

void LookAndFeel::drawCornerResizer (Graphics& g, int w, int h, bool over, bool)
{
    g.setColour (over ? dim : fill);
    for (float d : { 5.0f, 9.0f }) g.drawLine ((float) w - 3 - d, (float) h - 3, (float) w - 3, (float) h - 3 - d, 1.0f);
}

} // namespace theme
