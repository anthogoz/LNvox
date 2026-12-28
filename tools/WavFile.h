// LNvox - AGPL-3.0-only
// Lecture et ecriture WAV minimales : PCM 16/24/32 bits et flottant 32 bits.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace wav {

struct Audio
{
    double sampleRate = 48000;
    std::vector<std::vector<float>> channels;
    size_t length() const { return channels.empty() ? 0 : channels[0].size(); }
};

inline Audio read (const std::filesystem::path& path)
{
    std::ifstream f (path, std::ios::binary);
    if (! f) throw std::runtime_error ("cannot read file");
    const std::vector<uint8_t> b ((std::istreambuf_iterator<char> (f)), {});
    auto u16 = [&] (size_t p) { return (uint32_t) b[p] | (uint32_t) b[p + 1] << 8; };
    auto u32 = [&] (size_t p) { return u16 (p) | u16 (p + 2) << 16; };
    if (b.size() < 12 || std::memcmp (b.data(), "RIFF", 4) != 0 || std::memcmp (b.data() + 8, "WAVE", 4) != 0)
        throw std::runtime_error ("not a WAV file");
    Audio a;
    uint32_t format = 0, chans = 0, bits = 0;
    for (size_t p = 12; p + 8 <= b.size();)
    {
        const size_t size = u32 (p + 4), body = p + 8;
        if (std::memcmp (b.data() + p, "fmt ", 4) == 0 && size >= 16 && body + size <= b.size())
        {
            format = u16 (body); chans = u16 (body + 2); a.sampleRate = u32 (body + 4); bits = u16 (body + 14);
            if (format == 0xfffe && size >= 26) format = u16 (body + 24);
        }
        else if (std::memcmp (b.data() + p, "data", 4) == 0)
        {
            const bool known = (format == 1 && (bits == 16 || bits == 24 || bits == 32)) || (format == 3 && bits == 32);
            if (! known || chans == 0 || a.sampleRate <= 0) throw std::runtime_error ("unsupported WAV format");
            const size_t bytes = bits / 8, avail = std::min (size, b.size() - body);
            const size_t n = avail / (bytes * chans);
            a.channels.assign (chans, std::vector<float> (n));
            for (size_t i = 0; i < n; ++i)
                for (size_t c = 0; c < chans; ++c)
                {
                    const size_t q = body + (i * chans + c) * bytes;
                    float v = 0;
                    if (format == 3) std::memcpy (&v, b.data() + q, 4);
                    else if (bits == 16) v = (float) (int16_t) u16 (q) / 32768.0f;
                    else if (bits == 24) v = (float) ((int32_t) ((u16 (q) << 8) | (uint32_t) b[q + 2] << 24) >> 8) / 8388608.0f;
                    else v = (float) ((double) (int32_t) u32 (q) / 2147483648.0);
                    a.channels[c][i] = v;
                }
            return a;
        }
        p = body + size + (size & 1);
    }
    throw std::runtime_error ("no audio data");
}

/** Ecrit en flottant 32 bits, sans ecretage ni bruit de quantification ajoutes. */
inline void write (const std::filesystem::path& path, const Audio& a)
{
    std::ofstream f (path, std::ios::binary);
    if (! f) throw std::runtime_error ("cannot write file");
    auto p16 = [&] (uint32_t v) { const char c[2] = { (char) (v & 255), (char) (v >> 8 & 255) }; f.write (c, 2); };
    auto p32 = [&] (uint32_t v) { p16 (v & 0xffff); p16 (v >> 16); };
    const auto ch = (uint32_t) a.channels.size(), n = (uint32_t) a.length(), sr = (uint32_t) (a.sampleRate + 0.5);
    const uint32_t bytes = n * ch * 4;
    f.write ("RIFF", 4); p32 (48 + bytes); f.write ("WAVEfmt ", 8); p32 (16); p16 (3); p16 (ch); p32 (sr); p32 (sr * ch * 4); p16 (ch * 4); p16 (32);
    f.write ("fact", 4); p32 (4); p32 (n);
    f.write ("data", 4); p32 (bytes);
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t c = 0; c < ch; ++c) f.write (reinterpret_cast<const char*> (&a.channels[c][i]), 4);
    if (! f) throw std::runtime_error ("write interrupted");
}

} // namespace wav
