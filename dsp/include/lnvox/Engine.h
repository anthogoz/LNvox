// LNvox - AGPL-3.0-only
// Compresseur de voix a un seul reglage, sans aucune latence.
//
// Courbe : gain = M / (1 + (M - 1) * niveau). M est le gain des sons faibles, de 1 (aucun effet) a 24 dB.
// Un son a 0 dB y reste, un son faible monte de M, et le passage de l'un a l'autre est progressif : ni seuil, ni ratio a choisir.
// Le niveau suivi n'est jamais sous la crete de l'echantillon en cours : la sortie ne depasse donc pas 0 dB si l'entree ne le depasse pas.
#pragma once
#include <array>

namespace lnvox {

constexpr int kMaxChannels = 2;

/** Niveau de la voix : monte aussitot, redescend vite apres un pic bref et lentement apres une note tenue. */
class Level
{
public:
    void prepare (double sampleRate);
    void reset();
    double tick (double peak);
private:
    static constexpr int kSlots = 16;
    std::array<double, kSlots> slots {};   // crete de chaque tranche recente : couvre un demi-cycle grave, sinon le gain suivrait l'onde
    int slot = 0, inSlot = 0, slotLength = 1;
    double held = 0, fast = 0, slow = 0, fastDown = 1, slowUp = 1, slowDown = 1;
};

class Engine
{
public:
    static constexpr double kMaxDb = 24;

    void prepare (double sampleRate);
    void reset();
    /** 0 = aucun effet, son identique au bit pres ; 1 = maximum. */
    void setAmount (float a);
    static constexpr int latencySamples() { return 0; }
    /** Traitement sur place, 1 ou 2 canaux, toute taille de bloc. Le meme gain pour les deux canaux. */
    void process (float* const* io, int channels, int samples);
    /** Compression en cours, en dB (0 ou moins), sans compter la remontee des sons faibles. Pour l'indicateur. */
    float reductionDb() const { return reduction; }

private:
    Level level;
    float amount = 0;
    double boost = 1, target = 1, step = 0, meter = 1, meterUp = 1;
    int ramp = 0, rampLength = 1;
    float reduction = 0;
};

} // namespace lnvox
