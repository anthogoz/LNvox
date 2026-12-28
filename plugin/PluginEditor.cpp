// LNvox - AGPL-3.0-only
#include "PluginEditor.h"

using namespace juce;
using State = AudioProcessorValueTreeState;

namespace {
void focusRing (Graphics& g, const Component& c, Rectangle<float> area)
{
    if (! c.hasKeyboardFocus (false)) return;
    g.setColour (theme::dim);
    g.drawRoundedRectangle (area.reduced (0.75f), theme::radius, 1.5f);
}
} // namespace

//==============================================================================
Column::Column (State& s) : param (*s.getParameter ("amount"))
{
    setSliderStyle (LinearBarVertical);
    setTextBoxStyle (NoTextBox, false, 0, 0);
    setSliderSnapsToMousePosition (false);
    setMouseDragSensitivity (columnHeight);      // la ligne blanche suit la souris au pixel pres
    setMouseClickGrabsKeyboardFocus (false);
    setWantsKeyboardFocus (true);
    setTitle ("Amount");
    setTooltip ("How much your voice is evened out. Raise it until every word stays in front.");
    attachment = std::make_unique<State::SliderAttachment> (s, "amount", *this);
}

String Column::getTextFromValue (double v) { return param.getText (param.convertTo0to1 ((float) v), 0); }

void Column::setReduction (float orangeDb, float numberDb)
{
    const float o = jlimit (0.0f, 1.0f, -orangeDb / fullScaleDb);
    auto n = String (numberDb, 1);
    if (n == "-0.0") n = "0.0";
    if (std::abs (o - orange) < 0.001f && n == number) return;
    orange = o; number = n;
    repaint();
}

void Column::setNote (const String& t) { if (t != note) { note = t; repaint(); } }

void Column::paint (Graphics& g)
{
    const Rectangle<float> column (0, 0, (float) getWidth(), (float) columnHeight);
    const float fill = (float) valueToProportionOfLength (getValue()) * columnHeight, line = columnHeight - fill;
    {
        const Graphics::ScopedSaveState saved (g);
        Path shape;
        shape.addRoundedRectangle (column, theme::radius);
        g.reduceClipRegion (shape);
        g.setColour (theme::field);
        g.fillRect (column);
        g.setColour (theme::fill);
        g.fillRect (column.withTop (line));
        g.setColour (theme::accent);
        g.fillRect (column.withTop (line).withHeight (jmin (fill, orange * columnHeight)));
        g.setColour (theme::text);
        g.fillRect (column.withTop (jmin (line, columnHeight - 2.0f)).withHeight (2));
    }
    if (note.isNotEmpty())
    {
        // Sous la ligne quand le reglage est si haut qu'elle traverserait le texte.
        const int top = line < 52 ? roundToInt (line) + 12 : 12;
        g.setColour (theme::dim);
        g.setFont (theme::font (13));
        const auto rows = StringArray::fromLines (note);
        for (int i = 0; i < rows.size(); ++i) g.drawText (rows[i], 12, top + 16 * i, getWidth() - 20, 16, Justification::centredLeft, false);
    }
    focusRing (g, *this, column);

    const int half = getWidth() / 2;
    g.setColour (theme::dim);
    g.setFont (theme::font (13));
    g.drawText ("Amount", 0, 324, half, 16, Justification::centredLeft, false);
    g.drawText ("Compression", half, 324, getWidth() - half, 16, Justification::centredRight, false);
    const auto big = theme::font (24, theme::Weight::semibold), unit = theme::font (13, theme::Weight::semibold);
    g.setFont (big);
    if (typing == nullptr)
    {
        g.setColour (theme::text);
        g.drawText (getTextFromValue (getValue()), 0, 344, half, 30, Justification::centredLeft, false);
    }
    g.setColour (number == "0.0" ? theme::off : theme::accent);
    const float unitWidth = GlyphArrangement::getStringWidth (unit, "dB");
    g.drawText (number, Rectangle<float> ((float) half, 344, (float) (getWidth() - half) - unitWidth - 4, 30), Justification::centredRight, false);
    g.setFont (unit);
    const float base = 359 + (big.getAscent() - big.getDescent()) / 2;      // meme ligne de base que le nombre
    g.drawSingleLineText ("dB", roundToInt ((float) getWidth() - unitWidth), roundToInt (base));
}

void Column::mouseDown (const MouseEvent& e)
{
    ignoreDrag = e.mods.isAltDown() || e.mods.isPopupMenu();
    if (e.mods.isAltDown()) setValue (param.convertFrom0to1 (param.getDefaultValue()), sendNotificationSync);
    if (! ignoreDrag) Slider::mouseDown (e);
}
void Column::mouseDrag (const MouseEvent& e) { if (! ignoreDrag) Slider::mouseDrag (e); }
void Column::mouseUp (const MouseEvent& e) { if (! ignoreDrag) Slider::mouseUp (e); ignoreDrag = false; }

void Column::mouseDoubleClick (const MouseEvent&)
{
    typing = std::make_unique<TextEditor>();
    typing->setFont (theme::font (24, theme::Weight::semibold));
    typing->setBorder ({ 0, 0, 0, 0 });
    typing->setIndents (0, 0);
    typing->setBounds (0, 344, 80, 30);
    typing->setText (getTextFromValue (getValue()), dontSendNotification);
    typing->onReturnKey = [this] { finishTyping (true); };
    typing->onEscapeKey = [this] { finishTyping (false); };
    typing->onFocusLost = [this] { finishTyping (true); };
    addAndMakeVisible (*typing);
    typing->grabKeyboardFocus();
    typing->selectAll();
    repaint();
}

void Column::finishTyping (bool keep)
{
    if (typing == nullptr) return;
    auto editor = std::move (typing);
    editor->onFocusLost = nullptr;
    // Une saisie sans aucun chiffre laisse la valeur telle quelle.
    if (keep && editor->getText().containsAnyOf ("0123456789"))
        setValue (param.convertFrom0to1 (param.getValueForText (editor->getText())), sendNotificationSync);
    // Le champ est peut-etre en train de nous appeler : il est detruit juste apres.
    MessageManager::callAsync ([e = std::shared_ptr<TextEditor> (editor.release())] {});
    repaint();
}

//==============================================================================
FlatButton::FlatButton (const String& t, Style, const String& tip) : Button (t)
{
    setButtonText (t);
    setTitle (t);
    setTooltip (tip);
    setMouseClickGrabsKeyboardFocus (false);
}

void FlatButton::paintButton (Graphics& g, bool, bool)
{
    g.setColour (theme::text);
    g.setFont (theme::font (13));
    g.drawText (getButtonText(), getLocalBounds(), Justification::centredLeft, false);
    focusRing (g, *this, getLocalBounds().toFloat());
}

//==============================================================================
LNvoxEditor::LNvoxEditor (LNvoxProcessor& p)
    : AudioProcessorEditor (p), column (p.state), processor (p),
      inputSwitch ("Turn input on", FlatButton::Style::link, "Lets your microphone in. Wear headphones to avoid feedback."),
      audioSettings ("Audio settings", FlatButton::Style::link, "Choose your microphone, your output and the delay.")
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.addAndMakeVisible (column);
    content.addChildComponent (inputSwitch);
    content.addChildComponent (audioSettings);
    lastBlocks = processor.blocks.load();
    // A lire avant tout : poser les limites redimensionne la fenetre, donc ecrase la taille enregistree.
    const int width = jlimit (minWidth, maxWidth, (int) processor.state.state.getProperty ("uiWidth", baseWidth));
    setResizable (true, true);
    applySize (width);
    startTimerHz (30);
}

LNvoxEditor::~LNvoxEditor() { stopTimer(); setLookAndFeel (nullptr); }

void LNvoxEditor::applySize (int width)
{
    const double ratio = baseWidth / (double) contentHeight();
    getConstrainer()->setFixedAspectRatio (ratio);
    setResizeLimits (minWidth, roundToInt (minWidth / ratio), maxWidth, roundToInt (maxWidth / ratio));
    setSize (width, roundToInt (width / ratio));
}

void LNvoxEditor::setStandalone (Standalone s)
{
    const int width = getWidth();
    standalone = std::move (s);
    inputSwitch.onClick = [this] { standalone.setInput (! standalone.inputOn()); updateStandalone(); };
    audioSettings.onClick = [this] { standalone.openSettings(); };
    inputSwitch.setVisible (true);
    audioSettings.setVisible (true);
    updateStandalone();
    applySize (width);
}

void LNvoxEditor::updateStandalone()
{
    if (! standalone.inputOn) return;
    const bool on = standalone.inputOn();
    inputSwitch.setButtonText (on ? "Turn input off" : "Turn input on");
    column.setNote (! standalone.deviceReady() ? "No sound device.\nOpen Audio settings."
                    : on ? "" : "Put headphones on,\nthen turn the input on");
    auto width = [] (const FlatButton& b) { return GlyphArrangement::getStringWidthInt (theme::font (13), b.getButtonText()) + 2; };
    inputSwitch.setBounds (20, 450, width (inputSwitch), 24);
    audioSettings.setBounds (baseWidth - 20 - width (audioSettings), 450, width (audioSettings), 24);
}

void LNvoxEditor::resized()
{
    content.setTransform (AffineTransform::scale ((float) getWidth() / (float) baseWidth));
    content.setBounds (0, 0, baseWidth, contentHeight());
    column.setBounds (20, 56, baseWidth - 40, 374);
    processor.state.state.setProperty ("uiWidth", getWidth(), nullptr);
}

void LNvoxEditor::refresh()
{
    const auto now = processor.blocks.load (std::memory_order_relaxed);
    idle = now == lastBlocks ? idle + 1 : 0;       // lecture arretee : l'affichage revient a zero
    lastBlocks = now;
    const float db = idle > 10 ? 0.0f : processor.reductionDb.load (std::memory_order_relaxed);
    if (tick % 3 == 0) updateStandalone();
    if (++tick % 3 == 0 || idle > 10) shown = db;  // le nombre change 10 fois par seconde, pour rester lisible
    column.setReduction (db, shown);
}

void LNvoxEditor::Content::paint (Graphics& g)
{
    g.setColour (theme::text);
    g.setFont (theme::font (15, theme::Weight::semibold));
    g.drawText ("LNvox", 20, 20, 200, 20, Justification::centredLeft, false);
}
