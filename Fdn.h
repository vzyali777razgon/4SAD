#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace sad
{
// Реверберация: диффузия на входе (4 all-pass) + 8 линий задержки с матрицей Хаусхолдера,
// затухание с демпфированием по высоким, лёгкая модуляция длины линий (убирает металлический звон).
class Fdn
{
public:
    static constexpr int N = 8;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        size = 1;
        while ((double) size < 0.5 * sr) size <<= 1;
        mask = size - 1;
        for (auto& v : line) v.assign ((size_t) size, 0.f);

        static const double apMs[4] = { 3.1, 4.7, 7.9, 11.3 };
        for (int i = 0; i < 4; ++i)
        {
            apLen[i] = (int) std::lround (apMs[i] * 0.001 * sr);
            ap[i].assign ((size_t) apLen[i] + 1, 0.f);
        }
        reset();
    }

    void reset()
    {
        for (auto& v : line) std::fill (v.begin(), v.end(), 0.f);
        for (auto& v : ap) std::fill (v.begin(), v.end(), 0.f);
        for (auto& p : apPos) p = 0;
        for (auto& z : damp) z = 0.f;
        wp = 0;
        for (int i = 0; i < N; ++i) { lfo[i] = 0.137f * (float) i; curLen[i] = tgtLen[i]; }
        initialised = false;
    }

    // size01 0..1, rt60 в секундах, dampHz частота демпфирования в петле, mod01 0..1
    void setParams (float size01, float rt60Sec, float dampHz, float mod01, float sizeMul)
    {
        static const double baseMs[N] = { 29.7, 37.1, 41.1, 43.7, 53.3, 59.9, 67.7, 73.1 };
        const double scale = (0.35 + 1.3 * (double) size01) * (double) sizeMul;
        for (int i = 0; i < N; ++i)
        {
            tgtLen[i] = juce_clamp (baseMs[i] * 0.001 * sr * scale, 16.0, (double) size - 64.0);
            gain[i] = (float) std::pow (10.0, -3.0 * tgtLen[i] / (std::max (0.05, (double) rt60Sec) * sr));
        }
        const float safeDampHz = (float) std::min ((double) dampHz, 0.45 * sr);
        dampA = 1.f - std::exp (-2.f * 3.14159265f * safeDampHz / (float) sr);
        modDepth = mod01 * 0.0004f * (float) sr;      // до 0.4 мс
        if (! initialised) { for (int i = 0; i < N; ++i) curLen[i] = tgtLen[i]; initialised = true; }
    }

    // моно вход -> стерео выход
    void process (float in, float& outL, float& outR)
    {
        // диффузия входа
        float x = in;
        for (int i = 0; i < 4; ++i)
        {
            auto& b = ap[i];
            const int len = apLen[i];
            const float d = b[(size_t) apPos[i]];
            const float y = d - 0.6f * x;
            b[(size_t) apPos[i]] = x + 0.6f * y;
            if (++apPos[i] >= len) apPos[i] = 0;
            x = y;
        }

        float o[N];
        float sum = 0.f;
        for (int i = 0; i < N; ++i)
        {
            curLen[i] += (tgtLen[i] - curLen[i]) * 0.0005;
            lfo[i] += (0.23f + 0.071f * (float) i) / (float) sr;
            if (lfo[i] >= 1.f) lfo[i] -= 1.f;
            const double d = curLen[i] + (double) (modDepth * std::sin (6.2831853f * lfo[i]));
            const double pos = (double) wp - d;
            const int i0 = (int) std::floor (pos);
            const float f = (float) (pos - (double) i0);
            const float a = line[i][(size_t) (i0 & mask)], c = line[i][(size_t) ((i0 + 1) & mask)];
            o[i] = a + (c - a) * f;
            sum += o[i];
        }

        const float k = 2.f / (float) N;
        for (int i = 0; i < N; ++i)
        {
            float fb = o[i] - k * sum;
            damp[i] += dampA * (fb - damp[i]);
            line[i][(size_t) wp] = x * 0.35f + gain[i] * damp[i];
        }
        wp = (wp + 1) & mask;

        outL = 0.35f * (o[0] - o[1] + o[2] - o[3] + o[4] - o[5] + o[6] - o[7]);
        outR = 0.35f * (o[0] + o[1] - o[2] - o[3] + o[4] + o[5] - o[6] - o[7]);
    }

private:
    static double juce_clamp (double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }

    double sr = 44100.0;
    int size = 0, mask = 0, wp = 0;
    std::array<std::vector<float>, N> line;
    std::array<std::vector<float>, 4> ap;
    int apLen[4] = {}, apPos[4] = {};
    double tgtLen[N] = {}, curLen[N] = {};
    float gain[N] = {}, damp[N] = {}, lfo[N] = {};
    float dampA = 0.5f, modDepth = 0.f;
    bool initialised = false;
};
} // namespace sad
