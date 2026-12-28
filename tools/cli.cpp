// LNvox - AGPL-3.0-only
// lnvox-cli entree.wav sortie.wav [quantite 0..100]
#include "WavFile.h"
#include "lnvox/Engine.h"
#include <cstdio>
#include <cstdlib>

int main (int argc, char** argv)
{
    if (argc < 3) { std::fputs ("lnvox-cli input.wav output.wav [amount 0..100, default 50]\n", stderr); return 2; }
    try
    {
        auto a = wav::read (argv[1]);
        if (a.channels.size() > 2) throw std::runtime_error ("mono or stereo only");
        lnvox::Engine e;
        e.setAmount (argc > 3 ? (float) std::atof (argv[3]) / 100 : 0.5f);
        e.prepare (a.sampleRate);
        float* io[2] {};
        for (size_t i = 0; i < a.length(); i += 256)
        {
            for (size_t c = 0; c < a.channels.size(); ++c) io[c] = a.channels[c].data() + i;
            e.process (io, (int) a.channels.size(), (int) std::min<size_t> (256, a.length() - i));
        }
        wav::write (argv[2], a);
    }
    catch (const std::exception& e) { std::fprintf (stderr, "error: %s\n", e.what()); return 1; }
    return 0;
}
