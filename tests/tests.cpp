// LNvox - AGPL-3.0-only
// Suites independantes : lnvox-tests <suite>. Signaux synthetiques, reserves aux tests automatiques.
#include "lnvox/Engine.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>
#include <new>
#include <random>
#include <string>
#include <utility>
#include <vector>

static std::atomic<long> allocations { 0 };
void* operator new (std::size_t n) { ++allocations; if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

using lnvox::Engine;
using Signal = std::vector<float>;
static int failures = 0;
static void check (bool ok, const std::string& what, double value, const char* rule)
{
    std::printf ("  [%s] %-52s %12.4f   (%s)\n", ok ? "ok" : "ECHEC", what.c_str(), value, rule);
    if (! ok) ++failures;
}

namespace {
const double rates[] = { 44100, 48000, 88200, 96000, 176400, 192000 };

Signal hiss (double fs, double seconds, double db, unsigned seed = 1)
{
    std::mt19937 r (seed); std::normal_distribution<float> d (0, (float) std::pow (10, db / 20));
    Signal x ((size_t) (fs * seconds)); for (auto& v : x) v = d (r);
    return x;
}
Signal sine (double fs, double seconds, double hz, double db)
{
    Signal x ((size_t) (fs * seconds));
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (std::pow (10, db / 20) * std::sin (2 * 3.14159265358979 * hz * (double) i / fs));
    return x;
}
Signal join (std::initializer_list<Signal> parts) { Signal x; for (auto& p : parts) x.insert (x.end(), p.begin(), p.end()); return x; }
Signal render (Signal x, double fs, float amount, int block = 256)
{
    Engine e; e.setAmount (amount); e.prepare (fs);
    for (size_t i = 0; i < x.size(); i += (size_t) block)
    { float* io[] = { x.data() + i }; e.process (io, 1, (int) std::min ((size_t) block, x.size() - i)); }
    return x;
}
double db (const Signal& x, double fs, double t0, double t1)
{
    double s = 0; const auto a = (size_t) (t0 * fs), b = (size_t) (t1 * fs);
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return 10 * std::log10 (s / (double) (b - a) + 1e-20);
}
double gain (const Signal& y, const Signal& x, double fs, double t0, double t1) { return db (y, fs, t0, t1) - db (x, fs, t0, t1); }
double peak (const Signal& x) { double p = 0; for (float v : x) p = std::max (p, (double) std::abs (v)); return p; }
/** La courbe voulue, ecrite ici une seconde fois pour ne pas se fier au moteur. */
double wanted (double amount, double inDb) { const double m = std::pow (10, 1.2 * amount); return 20 * std::log10 (m / (1 + (m - 1) * std::pow (10, inDb / 20))); }
std::string at (const std::string& s, double fs) { return s + " @ " + std::to_string ((int) fs); }

void transparent()
{
    for (double fs : rates)
    {
        const auto x = join ({ hiss (fs, 1, -50), sine (fs, 1, 220, -3), hiss (fs, 1, -12, 2) });
        const auto y = render (x, fs, 0);
        double worst = 0; for (size_t i = 0; i < x.size(); ++i) worst = std::max (worst, (double) std::abs (x[i] - y[i]));
        check (worst == 0, at ("a 0, ecart maximal", fs), worst, "= 0, au bit pres");
    }
}
void latency()
{
    // Une impulsion seule ressort au meme echantillon, a son niveau prevu.
    for (double fs : rates)
    {
        Signal x ((size_t) fs / 10); x[1000] = 0.25f;
        const auto y = render (x, fs, 0.5f);
        const auto where = (int) (std::max_element (y.begin(), y.end()) - y.begin());
        check (where == 1000 && Engine::latencySamples() == 0, at ("retard d'une impulsion, echantillons", fs), where - 1000, "= 0");
        double rest = 0; for (int i = 0; i < 1000; ++i) rest = std::max (rest, (double) std::abs (y[(size_t) i]));
        check (rest == 0, at ("son avant l'impulsion", fs), rest, "= 0");
    }
}
void blocks()
{
    const auto x = join ({ hiss (48000, 1, -50), sine (48000, 1, 220, -6), hiss (48000, 1, -30, 2) });
    const auto ref = render (x, 48000, 0.6f, 256);
    for (int n : { 1, 7, 64, 480, 1024, 8192 })
        check (render (x, 48000, 0.6f, n) == ref, "bloc de " + std::to_string (n), n, "sortie identique");
}
void realtime()
{
    Engine e; e.prepare (48000);
    auto x = hiss (48000, 2, -20);
    const long before = allocations;
    e.setAmount (0.7f);
    for (size_t i = 0; i + 64 <= x.size(); i += 64) { float* io[] = { x.data() + i }; e.process (io, 1, 64); }
    e.reset();
    const long made = allocations - before;   // lu avant check(), dont les textes allouent
    check (made == 0, "allocations pendant le traitement", (double) made, "= 0");
}
void curve()
{
    for (double fs : rates)
        for (float amount : { 0.25f, 0.5f, 1.0f })
        {
            double worst = 0;
            for (int in = -60; in <= 0; in += 6) { const auto x = sine (fs, 0.5, 1000, in); worst = std::max (worst, std::abs (gain (render (x, fs, amount), x, fs, 0.3, 0.5) - wanted (amount, in))); }
            check (worst < 0.1, at ("courbe a " + std::to_string ((int) (100 * amount)) + ", pire ecart, dB", fs), worst, "< 0,1");
        }
}
void ceiling()
{
    // Des sauts brutaux, a la crete maximale : l'attaque sans anticipation ne doit rien laisser depasser.
    for (double fs : rates)
    {
        auto x = join ({ hiss (fs, 0.5, -60), sine (fs, 0.3, 97, 0), hiss (fs, 0.5, -50, 2), sine (fs, 0.3, 3100, 0), hiss (fs, 1, -10, 3) });
        for (auto& v : x) v = std::clamp (v, -1.0f, 1.0f);
        for (size_t i = 0; i < x.size(); i += (size_t) (fs / 7)) x[i] = i % 2 ? 1.0f : -1.0f;
        for (float amount : { 0.3f, 1.0f }) { const double p = peak (render (x, fs, amount)); check (p <= 1.000001, at (amount < 1 ? "crete de sortie a 30" : "crete de sortie a 100", fs), p, "<= 1"); }
    }
}
void timing()
{
    for (double fs : rates)
    {
        // Une note faible, un pic bref, puis la meme note : elle revient aussitot. Apres une longue note, plus lentement.
        auto after = [&] (double loud, double wait)
        {
            const auto x = join ({ sine (fs, 0.5, 1000, -40), sine (fs, loud, 1000, -6), sine (fs, 2, 1000, -40) });
            const auto y = render (x, fs, 0.5f); const double t = 0.5 + loud + wait;
            return gain (y, x, fs, t, t + 0.005) - gain (y, x, fs, 0.4, 0.5);
        };
        const double quick = after (0.005, 0.015), hold = after (1, 0.015), mid = after (1, 0.3), end = after (1, 1.2);
        check (quick > -0.5, at ("15 ms apres un pic de 5 ms, dB sous la normale", fs), quick, "> -0,5");
        check (hold < -5, at ("15 ms apres une note de 1 s, dB", fs), hold, "< -5");
        check (mid < -0.5 && mid > -3.5, at ("300 ms apres une note de 1 s, dB", fs), mid, "de -3,5 a -0,5");
        check (end > -0.2, at ("1,2 s apres une note de 1 s, dB", fs), end, "> -0,2");
    }
}
/** Harmoniques 2 a 5 d'une note tenue, par rapport a la note. */
double harmonics (const Signal& y, double fs, double hz)
{
    const auto a = (size_t) fs, n = (size_t) std::lround (std::round (0.5 * hz) / hz * fs); double level[6] {};
    for (int h = 1; h <= 5; ++h)
    {
        double re = 0, im = 0;
        for (size_t i = 0; i < n; ++i)
        { const double p = 2 * 3.14159265358979 * hz * h * (double) i / fs, w = 1 - std::cos (2 * 3.14159265358979 * (double) i / (double) n); re += w * y[a + i] * std::cos (p); im += w * y[a + i] * std::sin (p); }
        level[h] = re * re + im * im;
    }
    return 10 * std::log10 ((level[2] + level[3] + level[4] + level[5]) / level[1] + 1e-20);
}
void clean()
{
    for (double fs : rates) for (double hz : { 82.4, 110.0, 220.0, 880.0 })
    {
        const double d = harmonics (render (sine (fs, 2, hz, -9), fs, 1), fs, hz);
        check (d < -60, at ("distorsion a 100, note tenue de " + std::to_string ((int) hz) + " Hz, dB", fs), d, "< -60");
    }
}
void change()
{
    // Le reglage saute d'un bout a l'autre pendant une note : pas de marche dans le son.
    for (double fs : rates)
    {
        auto x = sine (fs, 1, 100, -12); Engine e; e.prepare (fs); double jump = 0, last = 0; int n = 0;
        for (size_t i = 0; i + 64 <= x.size(); i += 64)
        {
            if (++n % 40 == 0) e.setAmount (n % 80 ? 1.0f : 0.0f);
            float* io[] = { x.data() + i }; e.process (io, 1, 64);
            for (size_t k = i; k < i + 64; ++k) { jump = std::max (jump, std::abs (x[k] - last)); last = x[k]; }
        }
        const double natural = 2 * 3.14159265358979 * 100 / fs;      // pente maximale d'un 100 Hz a pleine echelle
        check (jump < natural, at ("plus grand saut entre deux echantillons", fs), jump, "< pente du son");
    }
}
void stereo()
{
    const double fs = 48000; auto l = sine (fs, 1, 1000, -6), r = sine (fs, 1, 1500, -36); const auto l0 = l, r0 = r;
    Engine e; e.setAmount (0.5f); e.prepare (fs);
    float* io[] = { l.data(), r.data() }; e.process (io, 2, (int) l.size());
    const double dl = gain (l, l0, fs, 0.5, 1), dr = gain (r, r0, fs, 0.5, 1);
    check (std::abs (dl - dr) < 0.01, "meme gain a gauche et a droite, ecart dB", dl - dr, "< 0,01");
    check (std::abs (e.reductionDb() - (float) (wanted (0.5, -6) - 12)) < 0.1, "indicateur, dB", e.reductionDb(), "= compression de la courbe");
}
void silence()
{
    const auto q = render (Signal (96000), 48000, 1);
    check (peak (q) == 0, "silence en entree", peak (q), "= 0");
    Engine e; e.setAmount (1); e.prepare (48000);
    auto x = join ({ sine (48000, 1, 200, -3), Signal (3 * 48000) }); float* io[] = { x.data() }; e.process (io, 1, (int) x.size());
    check (e.reductionDb() == 0, "indicateur apres 3 s de silence, dB", e.reductionDb(), "= 0");
}
void robustness()
{
    // Les frequences tres basses ne servent pas en studio, mais le son doit y rester fini.
    for (double fs : { 1000.0, 8000.0, 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0, 768000.0 })
    {
        auto x = hiss (fs, 3, 0); for (size_t i = 0; i < x.size(); i += 5000) x[i] = 1000;
        x[100] = std::numeric_limits<float>::quiet_NaN(); x[200] = std::numeric_limits<float>::infinity();
        Engine e; e.prepare (fs); double top = 0; bool finite = true; std::mt19937 r (3);
        for (size_t i = 0; i + 50 <= x.size(); i += 50)
        {
            e.setAmount ((float) (r() % 101) / 100); float* io[] = { x.data() + i }; e.process (io, 1, 50);
            for (size_t k = i; k < i + 50; ++k) { finite &= (bool) std::isfinite (x[k]); top = std::max (top, (double) std::abs (x[k])); }
        }
        check (finite && top <= 1000, at ("NaN, infini, curseur secoue : crete", fs), top, "fini, <= 1000");
    }
}
void cpu()
{
    for (double fs : { 48000.0, 192000.0 })
    {
        auto l = hiss (fs, 10, -20), r = l; Engine e; e.setAmount (0.5f); e.prepare (fs);
        const auto t = std::chrono::steady_clock::now();
        for (size_t i = 0; i + 64 <= l.size(); i += 64) { float* io[] = { l.data() + i, r.data() + i }; e.process (io, 2, 64); }
        const double pc = 10 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count();
        check (pc < 2, at ("stereo, % d'un coeur", fs), pc, "< 2 %");
    }
}
}

int main (int argc, char** argv)
{
    const std::string s = argc > 1 ? argv[1] : "";
    const std::pair<const char*, void (*)()> all[] = { { "transparent", transparent }, { "latency", latency }, { "blocks", blocks }, { "realtime", realtime }, { "curve", curve }, { "ceiling", ceiling },
        { "timing", timing }, { "clean", clean }, { "change", change }, { "stereo", stereo }, { "silence", silence }, { "robustness", robustness }, { "cpu", cpu } };
    bool found = false;
    for (auto& [name, f] : all) if (s.empty() || s == name) { std::printf ("%s\n", name); f(); found = true; }
    if (! found) return 2;
    std::printf (failures ? "%d echec(s)\n" : "tout est bon\n", failures);
    return failures ? 1 : 0;
}
