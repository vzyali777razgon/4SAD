#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>

namespace sad
{
// Фиксированная задержка плагина при работе SadTune/SadPitch (10 мс)
inline int pitchLatencyFor (double sr) { return (int) std::lround (0.010 * sr); }

// Движок сдвига высоты для голоса.
//  1) Детектор высоты YIN на децимированном моно-сигнале (~24 кГц), шаг около 5 мс,
//     с выбором кандидата по непрерывности и защитой от скачков на октаву.
//  2) Сдвиг: читаем задержанный сигнал с плавающей задержкой (скорость чтения = ratio).
//     Когда смещение выходит за половину периода, прыгаем на период назад или вперёд,
//     точку стыка подбираем кросс-корреляцией по истории сигнала (бесшовный стык),
//     затем короткая кросс-фейда.
class PitchEngine
{
public:
    struct Target { float ratio = 1.f; float tauSec = 0.01f; };

    void prepare (double sr)
    {
        sampleRate = sr;
        latency = pitchLatencyFor (sr);
        d0 = (double) latency;
        dec = juce::jmax (1, (int) std::lround (sr / 24000.0));
        detRate = sr / (double) dec;
        minLag = juce::jmax (8, (int) std::floor (detRate / 1100.0));
        maxLag = (int) std::ceil (detRate / 55.0);
        ring.assign (4096, 0.f);
        scratch.assign ((size_t) (win + maxLag + 4), 0.f);
        diff.assign ((size_t) maxLag + 2, 0.f);
        cmnd.assign ((size_t) maxLag + 2, 0.f);
        for (auto& v : buf) v.assign ((size_t) (kMask + 1), 0.f);
        reset();
    }

    void reset()
    {
        for (auto& v : buf) std::fill (v.begin(), v.end(), 0.f);
        std::fill (ring.begin(), ring.end(), 0.f);
        wp = 0; dw = 0; acc = 0.f; accCount = 0; sinceHop = 0;
        dA = dB = d0; xfActive = false; xfG = 0.f; xfInc = 0.01f;
        curLog = targetLog = 0.f; smoothCoef = 0.01f;
        freq = 0.f; voiced = false; confidence = 0.f; miss = 0; nHist = 0; jumpCount = 0;
        hist[0] = hist[1] = hist[2] = hist[3] = hist[4] = 0.f;
        periodSamples = 0.01 * sampleRate;
    }

    int getLatency() const noexcept { return latency; }
    float getFreq() const noexcept { return voiced ? freq : 0.f; }
    float getConfidence() const noexcept { return voiced ? confidence : 0.f; }
    void setMix (float m) noexcept { mix = m; }
    void setApplyUnvoiced (bool b) noexcept { applyUnvoiced = b; }

    // fn (частота, озвучено) вызывается каждые ~5 мс и возвращает целевое отношение высоты
    template <typename Fn>
    void process (juce::AudioBuffer<float>& b, Fn&& fn)
    {
        const int n = b.getNumSamples();
        const int chs = juce::jmin (b.getNumChannels(), 2);
        if (chs == 0 || buf[0].empty()) return;

        float* io[2] = { b.getWritePointer (0), chs > 1 ? b.getWritePointer (1) : nullptr };

        for (int i = 0; i < n; ++i)
        {
            float mono = io[0][i];
            if (chs > 1) mono = 0.5f * (mono + io[1][i]);

            if (feedDetector (mono))
            {
                const Target t = fn (freq, voiced);
                targetLog = std::log (juce::jlimit (0.25f, 4.f, t.ratio));
                smoothCoef = 1.f - std::exp (-1.f / (juce::jmax (0.0002f, t.tauSec) * (float) sampleRate));
                if (voiced && freq > 0.f)
                    periodSamples = juce::jlimit (sampleRate / 1100.0, sampleRate / 55.0, sampleRate / (double) freq);
            }

            curLog += (targetLog - curLog) * smoothCoef;
            const double s = 1.0 - (double) std::exp (curLog);

            for (int c = 0; c < chs; ++c)
                buf[(size_t) c][(size_t) wp] = io[c][i];

            dA += s;
            dB += s;

            if (voiced || applyUnvoiced)
            {
                const double T = periodSamples;
                int guard = 0;
                while (dA - d0 < -0.5 * T && guard++ < 3) splice (T);
                while (dA - d0 >  0.5 * T && guard++ < 3) splice (-T);
            }
            else
            {
                const double step = juce::jlimit (-0.02, 0.02, dA - d0);   // плавно вернуться к центру
                dA -= step;
                dB -= step;
            }

            for (int c = 0; c < chs; ++c)
            {
                const float a = readHermite (c, dA);
                float wet = a;
                if (xfActive)
                {
                    const float bb = readHermite (c, dB);
                    wet = bb + (a - bb) * xfG;
                }
                const float dry = readHermite (c, d0);
                io[c][i] = dry + (wet - dry) * mix;
            }

            if (xfActive)
            {
                xfG += xfInc;
                if (xfG >= 1.f) xfActive = false;
            }
            wp = (wp + 1) & kMask;
        }
    }

private:
    static constexpr int kMask = 16383;
    static constexpr int win = 768, hop = 128, kMaxSeg = 480;

    // Прыжок на период. Точное место стыка ищем по совпадению недавней истории выхода
    // (то, что мы только что проиграли) с историей вокруг нового места чтения.
    void splice (double delta)
    {
        const double T = periodSamples;
        const double target = dA + delta;
        const int dAi = (int) std::lround (dA);
        const int baseCand = (int) std::lround (target);
        const int W = (int) juce::jlimit (32.0, (double) kMaxSeg, 0.6 * T);
        const double uTarget = target - d0;

        int K = (int) (0.2 * T);
        int kLo = juce::jmax ((int) std::ceil (-0.5 * T + 1.0 - uTarget), -K);
        int kHi = juce::jmin ((int) std::floor (0.5 * T - 1.0 - uTarget), K);
        kLo = juce::jmax (kLo, 4 - baseCand);
        kHi = juce::jmin (kHi, (kMask - W - 8) - baseCand);

        int bestK = 0;
        if (kLo <= kHi)
        {
            const float* x = buf[0].data();
            double ea = 0.0;
            for (int j = 0; j < W; ++j)
            {
                seg[(size_t) j] = x[(wp - dAi - j) & kMask];
                ea += (double) seg[(size_t) j] * (double) seg[(size_t) j];
            }
            double bestScore = -1.0e30;
            for (int k = kLo; k <= kHi; ++k)
            {
                const int cand = baseCand + k;
                double ab = 0.0, eb = 0.0;
                for (int j = 0; j < W; ++j)
                {
                    const double bb = x[(wp - cand - j) & kMask];
                    ab += (double) seg[(size_t) j] * bb;
                    eb += bb * bb;
                }
                const double score = ab / std::sqrt (ea * eb + 1.0e-12);
                if (score > bestScore) { bestScore = score; bestK = k; }
            }
        }

        dB = dA;
        dA = target + (double) bestK;
        xfG = 0.f;
        xfActive = true;
        xfInc = 1.f / juce::jlimit (24.f, (float) (0.004 * sampleRate), (float) (0.5 * std::abs (delta)));
    }

    float readHermite (int c, double d) const
    {
        const double pos = (double) wp - d;
        const int i0 = (int) std::floor (pos);
        const float f = (float) (pos - (double) i0);
        const float* b = buf[(size_t) c].data();
        const float ym1 = b[(i0 - 1) & kMask], y0 = b[i0 & kMask], y1 = b[(i0 + 1) & kMask], y2 = b[(i0 + 2) & kMask];
        const float c1 = 0.5f * (y1 - ym1);
        const float c2 = ym1 - 2.5f * y0 + 2.f * y1 - 0.5f * y2;
        const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
        return ((c3 * f + c2) * f + c1) * f + y0;
    }

    bool feedDetector (float mono)
    {
        acc += mono;
        if (++accCount < dec) return false;
        ring[dw & 4095u] = acc / (float) dec;
        ++dw;
        acc = 0.f;
        accCount = 0;
        if (++sinceHop < hop) return false;
        sinceHop = 0;
        if (dw < (size_t) (win + maxLag)) return false;
        runDetector();
        return true;
    }

    void runDetector()
    {
        const int total = win + maxLag;
        for (int i = 0; i < total; ++i)
            scratch[(size_t) i] = ring[(dw - (size_t) total + (size_t) i) & 4095u];

        double e = 0.0;
        for (int i = maxLag; i < total; ++i) e += (double) scratch[(size_t) i] * (double) scratch[(size_t) i];
        const double rms = std::sqrt (e / (double) win);

        bool found = false;
        float f = 0.f;

        if (rms > 0.0015)
        {
            for (int tau = 1; tau <= maxLag; ++tau)
            {
                double sum = 0.0;
                const int start = maxLag - tau;
                for (int j = 0; j < win; ++j)
                {
                    const double dlt = (double) scratch[(size_t) (start + j)]
                                     - (double) scratch[(size_t) (start + j + tau)];
                    sum += dlt * dlt;
                }
                diff[(size_t) tau] = (float) sum;
            }

            double run = 0.0;
            cmnd[0] = 1.f;
            for (int tau = 1; tau <= maxLag; ++tau)
            {
                run += (double) diff[(size_t) tau];
                cmnd[(size_t) tau] = run > 0.0 ? (float) ((double) diff[(size_t) tau] * (double) tau / run) : 1.f;
            }

            // кандидаты: локальные минимумы ниже порога
            int cand[8];
            int nc = 0;
            for (int tau = minLag; tau < maxLag - 1 && nc < 8; ++tau)
                if (cmnd[(size_t) tau] < 0.25f && cmnd[(size_t) tau] <= cmnd[(size_t) tau - 1]
                    && cmnd[(size_t) tau] <= cmnd[(size_t) tau + 1])
                    cand[nc++] = tau;

            int est = -1;
            if (nc > 0)
            {
                int bestC = 0;
                for (int i = 1; i < nc; ++i)
                    if (cmnd[(size_t) cand[i]] < cmnd[(size_t) cand[bestC]]) bestC = i;

                // самый короткий период среди почти равных по качеству (против выбора суб-октавы)
                est = cand[bestC];
                for (int i = 0; i < nc; ++i)
                    if (cmnd[(size_t) cand[i]] <= cmnd[(size_t) cand[bestC]] + 0.08f) { est = cand[i]; break; }

                // Combine periodicity confidence with continuity to avoid sticking to a weak octave.
                if (voiced && freq > 0.f)
                {
                    float bestScore = 1.0e9f;
                    for (int i = 0; i < nc; ++i)
                    {
                        const float fc = (float) (detRate / (double) cand[i]);
                        const float semitones = 12.f * std::abs (std::log2 (fc / freq));
                        const float score = cmnd[(size_t) cand[i]] + 0.025f * semitones;
                        if (score < bestScore) { bestScore = score; est = cand[i]; }
                    }
                }
            }
            else
            {
                int best = minLag;
                for (int tau = minLag; tau < maxLag; ++tau)
                    if (cmnd[(size_t) tau] < cmnd[(size_t) best]) best = tau;
                if (cmnd[(size_t) best] < 0.3f) est = best;
            }

            if (est > 1 && est < maxLag)
            {
                float t = (float) est;
                const float a = cmnd[(size_t) est - 1], bq = cmnd[(size_t) est], c = cmnd[(size_t) est + 1];
                const float den = a - 2.f * bq + c;
                if (std::abs (den) > 1.0e-9f)
                    t += juce::jlimit (-0.5f, 0.5f, 0.5f * (a - c) / den);
                if (t > 1.f)
                {
                    f = (float) (detRate / (double) t);
                    found = f >= 55.f && f <= 1100.f;
                    confidence = juce::jlimit (0.f, 1.f, 1.f - juce::jmax (0.f, bq));
                }
            }
        }
        if (! found)
            confidence *= 0.72f;

        // защита от внезапных скачков (больше ~5 полутонов) пока голос уже ведётся
        if (found && voiced && freq > 0.f && std::abs (std::log2 (f / freq)) > 0.4f)
        {
            if (++jumpCount < 3) { f = freq; }
            else { jumpCount = 0; nHist = 0; }    // скачок подтвердился: забываем старую историю
        }
        else
            jumpCount = 0;

        if (found)
        {
            miss = 0;
            hist[4] = hist[3]; hist[3] = hist[2]; hist[2] = hist[1]; hist[1] = hist[0]; hist[0] = std::log2 (f);
            nHist = juce::jmin (5, nHist + 1);
            float ordered[5] {};
            for (int h = 0; h < nHist; ++h)
            {
                const float value = hist[(size_t) h];
                int insertAt = h;
                while (insertAt > 0 && ordered[insertAt - 1] > value)
                {
                    ordered[insertAt] = ordered[insertAt - 1];
                    --insertAt;
                }
                ordered[insertAt] = value;
            }
            const float med = ordered[nHist / 2];
            freq = std::pow (2.f, med);
            voiced = true;
        }
        else if (++miss > 5)
        {
            voiced = false;
            confidence = 0.f;
            nHist = 0;
        }
    }

    double sampleRate = 44100.0, d0 = 441.0, detRate = 22050.0, periodSamples = 441.0;
    double dA = 441.0, dB = 441.0;
    int latency = 441, dec = 2, minLag = 27, maxLag = 315;
    int wp = 0, accCount = 0, sinceHop = 0, miss = 0, nHist = 0, jumpCount = 0;
    size_t dw = 0;
    float acc = 0.f, curLog = 0.f, targetLog = 0.f, smoothCoef = 0.01f;
    float freq = 0.f, xfG = 0.f, xfInc = 0.01f, mix = 1.f, confidence = 0.f, hist[5] = {};
    bool voiced = false, xfActive = false, applyUnvoiced = false;

    std::array<std::vector<float>, 2> buf;
    std::vector<float> ring, scratch, diff, cmnd;
    std::array<float, kMaxSeg> seg {};
};
} // namespace sad
