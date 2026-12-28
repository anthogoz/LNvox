// LNvox - AGPL-3.0-only
// Le plugin tel que l'hote le voit : reglages, projet, contournement, interface, version autonome.
// Options : --shots dossier | --save-project fichier | --open-project fichier | --list-parameters
#include "AudioSettings.h"
#include "PluginEditor.h"
#include <cstdio>

using namespace juce;
static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("  [%s] %s\n", ok ? "ok" : "ECHEC", what); if (! ok) ++failures; }

static AudioBuffer<float> hiss (int channels, int n)
{
    AudioBuffer<float> b (channels, n); Random r (5);
    for (int c = 0; c < channels; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, 0.2f * (r.nextFloat() * 2 - 1));
    return b;
}
static AudioBuffer<float> tone (int channels, int n, double fs, float peak)
{
    AudioBuffer<float> b (channels, n);
    for (int c = 0; c < channels; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, peak * (float) std::sin (MathConstants<double>::twoPi * 1000 * i / fs));
    return b;
}
static void play (LNvoxProcessor& p, AudioBuffer<float>& b)
{
    MidiBuffer m;
    for (int i = 0; i < b.getNumSamples(); i += 256)
    { AudioBuffer<float> part (b.getArrayOfWritePointers(), b.getNumChannels(), i, jmin (256, b.getNumSamples() - i)); p.processBlock (part, m); }
}
static void set (LNvoxProcessor& p, const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static bool same (const AudioBuffer<float>& a, const AudioBuffer<float>& b, int from)
{
    for (int c = 0; c < a.getNumChannels(); ++c) for (int i = from; i < a.getNumSamples(); ++i) if (std::abs (a.getSample (c, i) - b.getSample (c, i)) > 1e-7f) return false;
    return true;
}

static void shot (Component& c, const File& f, float scale)
{
    f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds(), true, scale), o);
}
/** Souris simulee sur la colonne, en pixels depuis le point de depart. */
static void drag (Column& c, float up, ModifierKeys mods = ModifierKeys::leftButtonModifier)
{
    const Point<float> from (100, 150), to (100, 150 - up);
    auto event = [&] (Point<float> p, bool moved) { const auto t = Time::getCurrentTime(); return MouseEvent (Desktop::getInstance().getMainMouseSource(), p, mods, 0, 0, 0, 0, 0, &c, &c, t, from, t, 1, moved); };
    c.mouseDown (event (from, false)); c.mouseDrag (event (to, true)); c.mouseUp (event (to, true));
}
static float value (LNvoxProcessor& p, const char* id) { return p.state.getRawParameterValue (id)->load(); }

//==============================================================================
/** Carte son fictive : trois entrees, quatre sorties. */
struct FakeDevice final : AudioIODevice
{
    FakeDevice() : AudioIODevice ("Fake", "Fake") {}
    StringArray getOutputChannelNames() override { return { "1", "2", "3", "4" }; }
    StringArray getInputChannelNames() override { return { "1", "2", "3" }; }
    Array<double> getAvailableSampleRates() override { return { 48000.0 }; }
    Array<int> getAvailableBufferSizes() override { return { 480 }; }
    int getDefaultBufferSize() override { return 480; }
    String open (const BigInteger&, const BigInteger&, double, int) override { return {}; }
    void close() override {}
    bool isOpen() override { return true; }
    void start (AudioIODeviceCallback*) override {}
    void stop() override {}
    bool isPlaying() override { return true; }
    String getLastError() override { return {}; }
    int getCurrentBufferSizeSamples() override { return 480; }
    double getCurrentSampleRate() override { return 48000; }
    int getCurrentBitDepth() override { return 32; }
    BigInteger getActiveOutputChannels() const override { return 15; }
    BigInteger getActiveInputChannels() const override { return 7; }
    int getOutputLatencyInSamples() override { return 0; }
    int getInputLatencyInSamples() override { return 0; }
};

static FlatButton* link (Component& root, const String& title)
{
    for (auto* c : root.getChildren())
    {
        if (auto* b = dynamic_cast<FlatButton*> (c); b != nullptr && b->isVisible() && b->getTitle() == title) return b;
        if (auto* b = link (*c, title)) return b;
    }
    return nullptr;
}

static void standaloneTests()
{
    const int total = 48000;
    const auto mic = hiss (1, total); AudioBuffer<float> other (1, total); Random rng (4);
    for (int i = 0; i < total; ++i) other.setSample (0, i, rng.nextFloat() - 0.5f);

    // Blocs de 1000 alors que la carte annonce 480 : l'entree 2 seule doit passer, a gauche comme a droite.
    auto run = [&] (bool on, int channel, int numIn)
    {
        LNvoxProcessor p; AudioHost h (p); FakeDevice d; h.inputOn = on; h.inputChannel = channel;
        h.audioDeviceAboutToStart (&d);
        AudioBuffer<float> out (4, total); for (int c = 0; c < 4; ++c) FloatVectorOperations::fill (out.getWritePointer (c), 9.0f, total);
        for (int i = 0; i < total; i += 1000)
        {
            const float* in[] = { other.getReadPointer (0, i), mic.getReadPointer (0, i), other.getReadPointer (0, i) };
            float* o[] = { out.getWritePointer (0, i), out.getWritePointer (1, i), out.getWritePointer (2, i), out.getWritePointer (3, i) };
            h.audioDeviceIOCallbackWithContext (in, numIn, o, 4, 1000, {});
        }
        h.audioDeviceStopped();
        return out;
    };
    auto peak = [&] (const AudioBuffer<float>& b, int c) { return b.getMagnitude (c, 0, total); };
    AudioBuffer<float> want (2, total); for (int c = 0; c < 2; ++c) want.copyFrom (c, 0, mic, 0, 0, total);
    { LNvoxProcessor q; q.setPlayConfigDetails (2, 2, 48000, 480); q.prepareToPlay (48000, 480); play (q, want); }
    auto matches = [&] (const AudioBuffer<float>& b) { AudioBuffer<float> two (2, total); for (int c = 0; c < 2; ++c) two.copyFrom (c, 0, b, c, 0, total); return same (two, want, 0); };

    const auto on = run (true, 1, 3);
    check (matches (on) && peak (on, 0) > 0.001f, "autonome : l'entree choisie sort compressee des deux cotes, meme avec de grands blocs");
    check (peak (on, 2) == 0 && peak (on, 3) == 0, "autonome : les autres sorties restent muettes");
    const auto off = run (false, 1, 3);
    check (peak (off, 0) == 0 && peak (off, 1) == 0, "autonome : entree coupee = silence");
    check (peak (run (true, 0, 0), 0) == 0, "autonome : aucune entree = silence");
    check (matches (run (true, 7, 2)), "autonome : un numero d'entree trop grand retombe sur la derniere");

    LNvoxProcessor p; AudioHost h (p);
    check (! h.inputOn.load(), "autonome : entree coupee au premier lancement");
    std::unique_ptr<LNvoxEditor> e (static_cast<LNvoxEditor*> (p.createEditor()));
    check (link (*e, "Turn input on") == nullptr && link (*e, "Audio settings") == nullptr, "plugin : pas de reglage de carte son dans un DAW");
    int opened = 0; bool ready = false;
    e->setStandalone ({ [&] { return h.inputOn.load(); }, [&] (bool v) { h.inputOn = v; }, [&] { return ready; }, [&] { ++opened; } });
    check (e->getWidth() == 240 && e->getHeight() == 496, "autonome : la fenetre s'agrandit pour les deux liens");
    check (e->column.noteText().startsWith ("No sound device"), "autonome : l'absence de carte son est dite");
    ready = true;
    auto* input = link (*e, "Turn input on"); auto* audio = link (*e, "Audio settings");
    check (input != nullptr && audio != nullptr && ! input->getBounds().intersects (audio->getBounds()) && audio->getRight() <= 220, "autonome : les deux liens tiennent en bas");
    if (input != nullptr && audio != nullptr) { input->onClick(); audio->onClick(); }
    check (h.inputOn.load() && input != nullptr && input->getButtonText() == "Turn input off" && opened == 1 && e->column.noteText().isEmpty(),
           "autonome : ouvrir l'entree et les reglages en un clic");
}

//==============================================================================
// Un projet partage doit s'ouvrir dans toutes les versions : voir tests/projects.
static void saveProject (const File& file)
{
    LNvoxProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
    set (p, "amount", 37);
    MemoryBlock b; p.getStateInformation (b); file.replaceWithData (b.getData(), b.getSize());
}

static StringArray openProject (const File& file)
{
    LNvoxProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
    MemoryBlock b; file.loadFileAsData (b); p.setStateInformation (b.getData(), (int) b.getSize());
    StringArray out;
    for (auto* a : p.getParameters()) { auto* r = dynamic_cast<RangedAudioParameter*> (a); out.add (r->getParameterID() + " = " + r->getCurrentValueAsText()); }
    return out;
}

// Tout ce dont dependent les projets et les automations : ordre, identifiant, defaut, bornes, courbe, choix.
static StringArray listParameters()
{
    LNvoxProcessor p; StringArray out;
    for (auto* a : p.getParameters())
    {
        auto* r = dynamic_cast<RangedAudioParameter*> (a);
        StringArray v;
        if (auto* c = dynamic_cast<AudioParameterChoice*> (a)) v = c->choices;
        else for (float n : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f }) v.add (String (r->convertFrom0to1 (n), 2));
        out.add (r->getParameterID() + " | default " + String (r->convertFrom0to1 (r->getDefaultValue()), 2) + " | " + v.joinIntoString (", "));
    }
    return out;
}

static StringArray lines (const File& f) { StringArray l; f.readLines (l); l.removeEmptyStrings(); return l; }
static bool startsWith (const StringArray& all, const StringArray& first)
{
    if (first.isEmpty() || all.size() < first.size()) return false;
    for (int i = 0; i < first.size(); ++i) if (all[i] != first[i]) { std::printf ("   attendu : %s\n   obtenu  : %s\n", first[i].toRawUTF8(), all[i].toRawUTF8()); return false; }
    return true;
}

static void sharingTests()
{
    const File dir (LNVOX_PROJECTS_DIR);
    check (startsWith (listParameters(), lines (dir.getChildFile ("parameters.txt"))), "reglages publies inchanges, nouveaux a la fin");
    const auto expected = lines (dir.getChildFile ("expected.txt"));
    const auto projects = dir.findChildFiles (File::findFiles, false, "*.state");
    check (! projects.isEmpty(), "projets de reference presents");
    for (const auto& f : projects) check (startsWith (openProject (f), expected), ("projet partage : " + f.getFileName()).toRawUTF8());

    auto xmlOf = [] (LNvoxProcessor& p) { MemoryBlock b; p.getStateInformation (b); return AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); };
    auto load = [] (LNvoxProcessor& p, const XmlElement& x) { MemoryBlock b; AudioProcessor::copyXmlToBinary (x, b); p.setStateInformation (b.getData(), (int) b.getSize()); };
    auto find = [] (XmlElement& x, const char* id) { return x.getChildByAttribute ("id", id); };

    LNvoxProcessor a; set (a, "amount", 72);
    auto older = xmlOf (a);
    check (older->getStringAttribute ("version") == JucePlugin_VersionString, "version enregistree dans le projet");
    older->removeChildElement (find (*older, "amount"), true); older->removeAttribute ("version");
    LNvoxProcessor b; set (b, "amount", 20); load (b, *older);
    check (value (b, "amount") == 50, "projet plus ancien : reglage absent remis par defaut");

    auto newer = xmlOf (a);
    newer->setAttribute ("version", "9.0.0");
    auto* extra = newer->createNewChildElement ("PARAM"); extra->setAttribute ("id", "futureSetting"); extra->setAttribute ("value", 0.7);
    LNvoxProcessor c; c.setPlayConfigDetails (2, 2, 48000, 512); c.prepareToPlay (48000, 512); load (c, *newer);
    check (value (c, "amount") == 72, "projet plus recent : reglages connus gardes");
    auto resaved = xmlOf (c);
    check (find (*resaved, "futureSetting") != nullptr && std::abs (find (*resaved, "futureSetting")->getDoubleAttribute ("value") - 0.7) < 1.0e-6, "projet plus recent : reglage inconnu conserve en reenregistrant");
    find (*newer, "amount")->setAttribute ("value", 400.0); load (c, *newer);
    auto x = hiss (2, 512); MidiBuffer m; c.processBlock (x, m);
    check (value (c, "amount") == 100, "valeur hors limites ramenee dans les bornes");
}

int main (int argc, char** argv)
{
    const ScopedJuceInitialiser_GUI gui;
    const String option = argc > 1 ? argv[1] : "";
    const auto target = File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : ".");
    if (option == "--save-project" && argc > 2) { saveProject (target); return 0; }
    if (option == "--open-project" && argc > 2) { std::printf ("%s\n", openProject (target).joinIntoString ("\n").toRawUTF8()); return 0; }
    if (option == "--list-parameters") { std::printf ("%s\n", listParameters().joinIntoString ("\n").toRawUTF8()); return 0; }
    if (option == "--shots" && argc > 2)
    {
        LNvoxProcessor p; p.setPlayConfigDetails (2, 2, 48000, 256); p.prepareToPlay (48000, 256);
        std::unique_ptr<LNvoxEditor> e (static_cast<LNvoxEditor*> (p.createEditor()));
        shot (*e, target.getChildFile ("ui-1-idle.png"), 2);
        // 0,364 de crete a 50 % : -6,4 dB, comme sur la maquette.
        auto b = tone (2, 48000, 48000, 0.364f); play (p, b); for (int i = 0; i < 3; ++i) e->refresh();
        shot (*e, target.getChildFile ("ui-2-main.png"), 2);
        set (p, "amount", 75); b = tone (2, 48000, 48000, 0.515f); play (p, b); for (int i = 0; i < 3; ++i) e->refresh();
        shot (*e, target.getChildFile ("ui-3-loud.png"), 2);
        set (p, "amount", 50); for (int i = 0; i < 15; ++i) e->refresh();
        AudioHost h (p); e->setStandalone ({ [&] { return h.inputOn.load(); }, [&] (bool v) { h.inputOn = v; }, [] { return true; }, [] {} });
        shot (*e, target.getChildFile ("ui-4-app.png"), 2);
        set (p, "amount", 95); shot (*e, target.getChildFile ("ui-5-app-high.png"), 2);
        return 0;
    }
    {
        LNvoxProcessor p;
        check (p.getParameters().size() == 2 && p.state.getParameter ("amount")->getCurrentValueAsText() == "50%", "un seul reglage visible, a 50% au depart");
        p.setPlayConfigDetails (2, 2, 48000, 256); p.prepareToPlay (48000, 256);
        check (p.getLatencySamples() == 0, "aucune latence");
        const auto s6 = tone (2, 48000 * 2, 48000, 0.5012f); auto t6 = s6; play (p, t6);
        const double db = Decibels::gainToDecibels (t6.getRMSLevel (0, 48000, 48000) / s6.getRMSLevel (0, 48000, 48000));
        check (std::abs (db - 4.05) < 0.1, "a 50, un son a -6 dB monte de 4 dB");
        check (std::abs (p.reductionDb.load() + 7.95) < 0.1, "l'indicateur montre 8 dB de compression");
        p.reset(); const auto x = hiss (2, 48000 * 4); auto y = x; play (p, y);
        LNvoxProcessor direct; lnvox::Engine e; e.setAmount (0.5f); e.prepare (48000); auto z = x;
        for (int i = 0; i < z.getNumSamples(); i += 256) { float* io[] = { z.getWritePointer (0, i), z.getWritePointer (1, i) }; e.process (io, 2, 256); }
        check (same (y, z, 0), "meme son que le moteur teste seul");

        set (p, "bypass", 1); auto w = x; play (p, w);
        check (same (w, x, 48000), "contourne : son d'origine");
        set (p, "bypass", 0); set (p, "amount", 83);
        MemoryBlock saved; p.getStateInformation (saved);
        LNvoxProcessor q; q.setStateInformation (saved.getData(), (int) saved.getSize());
        check (q.state.getParameter ("amount")->getCurrentValueAsText() == "83%", "le projet retrouve le reglage");
        q.setStateInformation ("abc", 3);
        check (q.state.getParameter ("amount")->getCurrentValueAsText() == "83%", "un etat illisible est ignore");

        LNvoxProcessor mono; mono.setPlayConfigDetails (1, 1, 44100, 256); mono.prepareToPlay (44100, 256);
        auto m = hiss (1, 44100 * 2); const auto m0 = m; play (mono, m);
        check (m.getRMSLevel (0, 44100, 44100) > 1.3f * m0.getRMSLevel (0, 44100, 44100), "fonctionne en mono");
    }
    {
        LNvoxProcessor p; p.setPlayConfigDetails (2, 2, 48000, 256); p.prepareToPlay (48000, 256); set (p, "amount", 60);
        std::unique_ptr<AudioProcessorEditor> owner (p.createEditor()); auto& e = *static_cast<LNvoxEditor*> (owner.get());
        auto b = hiss (2, 48000 * 2); play (p, b);
        for (int i = 0; i < 3; ++i) e.refresh();
        check (e.column.reductionText().getFloatValue() < -4, "l'interface montre la compression");
        {
            // L'orange pend de la ligne blanche, et le fond de la colonne reste gris.
            p.reductionDb = -6; for (int i = 0; i < 3; ++i) { ++p.blocks; e.refresh(); }
            const auto im = e.column.createComponentSnapshot (e.column.getLocalBounds()); const int line = roundToInt (Column::columnHeight * 0.4f), end = line + Column::columnHeight / 4;
            auto is = [&] (int py, Colour c) { return im.getPixelAt (100, py).getARGB() == c.getARGB(); };
            check (is (line - 4, theme::field) && is (line + 1, theme::text) && is (line + 5, theme::accent) && is (end - 3, theme::accent) && is (end + 3, theme::fill), "l'orange descend depuis la ligne blanche, a l'echelle");
        }
        for (int i = 0; i < 15; ++i) e.refresh();
        check (e.column.reductionText() == "0.0", "lecture arretee : retour a zero");
        set (p, "amount", 40); drag (e.column, 0.25f * Column::columnHeight);
        check (std::abs (value (p, "amount") - 65) <= 1, "la ligne suit la souris : un quart de colonne = 25 %");
        drag (e.column, -1000); check (value (p, "amount") == 0, "tout en bas = 0 %");
        drag (e.column, 2000); check (value (p, "amount") == 100, "tout en haut = 100 %");
        drag (e.column, 0, ModifierKeys::leftButtonModifier | ModifierKeys::altModifier); check (value (p, "amount") == 50, "Alt+clic = valeur de depart");
        e.setSize (360, 690);
        owner = nullptr; owner.reset (p.createEditor());
        check (owner->getWidth() == 360, "la taille de fenetre est gardee");
    }
    sharingTests();
    standaloneTests();
    std::printf (failures ? "%d echec(s)\n" : "tout est bon\n", failures);
    return failures ? 1 : 0;
}
