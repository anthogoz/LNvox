// LNvox - AGPL-3.0-only
#include "lnvox/Engine.h"
#include <algorithm>
#include <cmath>

namespace lnvox {

namespace {
// Regles sur de vraies voix chantees : voir bench/.
constexpr double kHoldMs = 6.5;        // propre jusqu'a 82 Hz, le mi grave d'une voix de basse
constexpr double kFastDownMs = 1;
constexpr double kSlowUpMs = 450, kSlowDownMs = 170;
constexpr double kRampMs = 30;         // changement du reglage, sans claquement
constexpr double kMeterMs = 150;
constexpr double kNothing = 1e-9;      // -180 dB

double coefficient (double ms, double sampleRate) { return 1 - std::exp (-1000 / (ms * sampleRate)); }
}

void Level::prepare (double sampleRate)
{
    slotLength = std::max (1, (int) std::lround (kHoldMs * 0.001 * sampleRate / kSlots));
    fastDown = coefficient (kFastDownMs, sampleRate);
    slowUp = coefficient (kSlowUpMs, sampleRate);
    slowDown = coefficient (kSlowDownMs, sampleRate);
    reset();
}

void Level::reset() { slots.fill (0); slot = inSlot = 0; held = fast = slow = 0; }

double Level::tick (double peak)
{
    if (++inSlot > slotLength)
    {
        inSlot = 1;
        slot = (slot + 1) % kSlots;
        slots[(size_t) slot] = 0;
        held = *std::max_element (slots.begin(), slots.end());
    }
    slots[(size_t) slot] = std::max (slots[(size_t) slot], peak);
    held = std::max (held, peak);
    fast = held > fast ? held : fast + fastDown * (held - fast);
    slow += (fast > slow ? slowUp : slowDown) * (fast - slow);
    if (slow < kNothing) slow = 0;
    return std::max (fast, slow);
}

//==============================================================================
void Engine::prepare (double sampleRate)
{
    level.prepare (sampleRate);
    rampLength = std::max (1, (int) std::lround (kRampMs * 0.001 * sampleRate));
    meterUp = coefficient (kMeterMs, sampleRate);
    reset();
}

void Engine::reset() { level.reset(); boost = target; ramp = 0; meter = 1; reduction = 0; }

void Engine::setAmount (float a)
{
    a = std::isfinite (a) ? std::clamp (a, 0.0f, 1.0f) : 0.0f;
    if (a == amount) return;
    amount = a;
    target = a > 0 ? std::pow (10, a * kMaxDb / 20) : 1.0;
    ramp = rampLength;
    step = (target - boost) / rampLength;
}

void Engine::process (float* const* io, int channels, int samples)
{
    channels = std::min (channels, kMaxChannels);
    if (channels < 1) return;
    for (int i = 0; i < samples; ++i)
    {
        if (ramp > 0) boost = --ramp > 0 ? boost + step : target;
        double peak = 0;
        for (int c = 0; c < channels; ++c)
        {
            if (! std::isfinite (io[c][i])) io[c][i] = 0;
            peak = std::max (peak, (double) std::abs (io[c][i]));
        }
        const double held = 1 / (1 + (boost - 1) * level.tick (peak)), gain = boost * held;   // boost = 1 : gain vaut exactement 1
        for (int c = 0; c < channels; ++c) io[c][i] = (float) (io[c][i] * gain);
        meter = held < meter ? held : meter + meterUp * (held - meter);
    }
    reduction = meter > 0.9999 ? 0.0f : (float) (20 * std::log10 (meter));
}

} // namespace lnvox
