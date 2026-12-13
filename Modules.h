#pragma once
#include "Module.h"

namespace sad
{
//==============================================================================
// SadEQ: 3 полосы (low shelf / peak / high shelf)
class SadEQ : public Module
{
public:
    SadEQ() : Module ("SadEQ", "eq") {}

    void addParameters (Layout& l) override
    {
        addFloat (l, "eq_low",     "EQ Low",      -12.f, 12.f, 0.1f, 0.f, " dB");
        addFloat (l, "eq_mid",     "EQ Mid",      -12.f, 12.f, 0.1f, 0.f, " dB");
        addLogFloat (l, "eq_midfreq", "EQ Mid Freq", 200.f, 8000.f, 1.f, 1500.f, " Hz");
        addFloat (l, "eq_high",    "EQ High",     -12.f, 12.f, 0.1f, 0.f, " dB");
        addFloat (l, "eq_q",       "EQ Q",        0.3f, 4.f, 0.01f, 1.f);
    }

    void attach (Apvts& a) override
    {
        pLow  = a.getRawParameterValue ("eq_low");
        pMid  = a.getRawParameterValue ("eq_mid");
        pFreq = a.getRawParameterValue ("eq_midfreq");
        pHigh = a.getRawParameterValue ("eq_high");
        pQ    = a.getRawParameterValue ("eq_q");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        low.prepare (s); mid.prepare (s); high.prepare (s);
        lastLow = lastMid = lastFreq = lastHigh = lastQ = 1.0e9f;
    }

    void reset() override { low.reset(); mid.reset(); high.reset(); }

    void process (juce::AudioBuffer<float>& b) override
    {
        updateCoeffs();
        juce::dsp::AudioBlock<float> block (b);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        low.process (ctx); mid.process (ctx); high.process (ctx);
    }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;
    using Dup    = juce::dsp::ProcessorDuplicator<Filter, Coeffs>;

    void updateCoeffs()
    {
        const float lo = pLow->load(), mi = pMid->load(), fr = pFreq->load(), hi = pHigh->load(), q = pQ->load();
        if (lo != lastLow)
            *low.state = *Coeffs::makeLowShelf (sr, clampFrequency (120.f, sr), 0.707f, dB (lo));
        if (mi != lastMid || fr != lastFreq || q != lastQ)
            *mid.state = *Coeffs::makePeakFilter (sr, clampFrequency (fr, sr), q, dB (mi));
        if (hi != lastHigh)
            *high.state = *Coeffs::makeHighShelf (sr, clampFrequency (8000.f, sr), 0.707f, dB (hi));
        lastLow = lo; lastMid = mi; lastFreq = fr; lastHigh = hi; lastQ = q;
    }

    Dup low, mid, high;
    double sr = 44100.0;
    float lastLow = 0, lastMid = 0, lastFreq = 0, lastHigh = 0, lastQ = 0;
    Param pLow = nullptr, pMid = nullptr, pFreq = nullptr, pHigh = nullptr, pQ = nullptr;
};

//==============================================================================
// SadComp: компрессор с мягким коленом, тремя характерами и измерителем GR
class SadComp : public Module
{
public:
    std::atomic<float> grMeter { 0.f };   // сжатие в дБ (для интерфейса)

    SadComp() : Module ("SadComp", "comp") {}

    void addParameters (Layout& l) override
    {
        addChoice (l, "comp_mode", "Comp Mode", { "Clean", "FET", "Opto" }, 0);
        addFloat (l, "comp_thresh",  "Comp Threshold", -60.f, 0.f,    0.1f, -18.f, " dB");
        addFloat (l, "comp_ratio",   "Comp Ratio",       1.f, 20.f,   0.1f,   3.f, ":1");
        addLogFloat (l, "comp_attack",  "Comp Attack",      0.1f, 100.f, 0.1f,   8.f, " ms");
        addLogFloat (l, "comp_release", "Comp Release",    10.f, 800.f,  1.f,  120.f, " ms");
        addFloat (l, "comp_makeup",  "Comp Makeup",      0.f, 24.f,   0.1f,   3.f, " dB");
        addFloat (l, "comp_mix",     "Comp Mix",         0.f, 100.f,  1.f, 100.f, " %");
    }

    void attach (Apvts& a) override
    {
        mode    = a.getRawParameterValue ("comp_mode");
        thresh  = a.getRawParameterValue ("comp_thresh");
        ratio   = a.getRawParameterValue ("comp_ratio");
        attack  = a.getRawParameterValue ("comp_attack");
        release = a.getRawParameterValue ("comp_release");
        makeup  = a.getRawParameterValue ("comp_makeup");
        mix     = a.getRawParameterValue ("comp_mix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = (float) s.sampleRate;
        for (auto& f : scHp) f.set (90.f, s.sampleRate);
        reset();
    }

    void reset() override { gr = 0.f; for (auto& f : scHp) f.clear(); }

    void process (juce::AudioBuffer<float>& b) override
    {
        const int md = (int) mode->load();
        float atkMs = attack->load(), relMs = release->load(), knee = 4.f;
        switch (md)
        {
            case 1:  atkMs *= 0.35f; relMs *= 0.6f; knee = 0.5f; break;   // FET: быстрый и жёсткий
            case 2:  atkMs *= 1.8f;  relMs *= 1.6f; knee = 9.f;  break;   // Opto: медленный, мягкий, с зависимым отпусканием
            default: break;
        }

        const float aA = std::exp (-1.f / (atkMs * 0.001f * sr));
        float aR = std::exp (-1.f / (relMs * 0.001f * sr));
        const float thr = thresh->load(), slope = 1.f - 1.f / ratio->load();
        const float makeLin = dB (makeup->load()), m = mix->load() * 0.01f;
        const int chs = juce::jmin (b.getNumChannels(), 2), n = b.getNumSamples();
        float peakGr = 0.f;

        for (int i = 0; i < n; ++i)
        {
            float lvl = 0.f;
            for (int c = 0; c < chs; ++c)
            {
                const float x = b.getReadPointer (c)[i];
                lvl = juce::jmax (lvl, std::abs (x - scHp[(size_t) c].lp (x)));   // детектор без нижних частот
            }

            const float over = 20.f * std::log10 (juce::jmax (lvl, 1.0e-6f)) - thr;
            float target;
            if (2.f * over < -knee)                    target = 0.f;
            else if (2.f * std::abs (over) <= knee)    target = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.f * knee);
            else                                       target = slope * over;

            if (target > gr)
                gr = aA * gr + (1.f - aA) * target;
            else
            {
                if (md == 2) aR = std::exp (-1.f / (relMs * (1.f + gr * 0.2f) * 0.001f * sr));   // чем сильнее сжатие, тем дольше отпускает
                gr = aR * gr + (1.f - aR) * target;
            }
            peakGr = juce::jmax (peakGr, gr);

            const float g = std::pow (10.f, -gr / 20.f) * makeLin;
            for (int c = 0; c < b.getNumChannels(); ++c)
            {
                auto* d = b.getWritePointer (c);
                d[i] = d[i] + m * (d[i] * g - d[i]);
            }
        }
        grMeter.store (peakGr);
    }

private:
    float sr = 44100.f, gr = 0.f;
    OnePole scHp[2];
    Param mode = nullptr, thresh = nullptr, ratio = nullptr, attack = nullptr, release = nullptr, makeup = nullptr, mix = nullptr;
};

//==============================================================================
// SadSat: сатурация (Tape / Tube / Solid) с тоном, выходом и миксом
class SadSat : public Module
{
public:
    SadSat() : Module ("SadSat", "sat") {}

    void addParameters (Layout& l) override
    {
        addChoice (l, "sat_type", "Sat Type", { "Tape", "Tube", "Solid" }, 0);
        addFloat (l, "sat_drive", "Sat Drive",  0.f, 24.f, 0.1f, 6.f, " dB");
        addFloat (l, "sat_tone",  "Sat Tone",   0.f, 100.f, 1.f, 70.f, " %");
        addFloat (l, "sat_out",   "Sat Output", -12.f, 12.f, 0.1f, 0.f, " dB");
        addFloat (l, "sat_mix",   "Sat Mix",    0.f, 100.f, 1.f, 40.f, " %");
    }

    void attach (Apvts& a) override
    {
        type  = a.getRawParameterValue ("sat_type");
        drive = a.getRawParameterValue ("sat_drive");
        tone  = a.getRawParameterValue ("sat_tone");
        out   = a.getRawParameterValue ("sat_out");
        mix   = a.getRawParameterValue ("sat_mix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override { sr = s.sampleRate; reset(); }
    void reset() override { for (auto& f : lp) f.clear(); dc[0] = dc[1] = 0.f; vPrev[0] = vPrev[1] = 0.f; }

    void process (juce::AudioBuffer<float>& b) override
    {
        const float g = dB (drive->load());
        const float comp = 1.f / std::pow (g, 0.6f);
        const float outG = dB (out->load());
        const float m = mix->load() * 0.01f;
        const int t = (int) type->load();
        const float fc = 1500.f * std::pow (20000.f / 1500.f, tone->load() * 0.01f);
        const float dcA = 2.f * kPi * 15.f / (float) sr;
        for (auto& f : lp) f.set (fc, sr);

        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            auto* d = b.getWritePointer (c);
            const size_t ci = (size_t) juce::jmin (c, 1);
            float vp = vPrev[ci];
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float x = d[i];
                const float v = x * g;
                float y = shape (t, v, vp) * comp;      // с подавлением алиасинга (ADAA 1-го порядка)
                vp = v;

                dc[ci] += dcA * (y - dc[ci]);
                y -= dc[ci];
                y = lp[ci].lp (y) * outG;
                d[i] = x + m * (y - x);
            }
            vPrev[ci] = vp;
        }
    }

private:
    static float logCosh (float x)
    {
        const float a = std::abs (x);
        return a + std::log1p (std::exp (-2.f * a)) - 0.69314718f;
    }

    // Значение функции и её первообразной: y = (F(v) - F(vp)) / (v - vp)
    static float shape (int t, float v, float vp)
    {
        const float dv = v - vp;
        const bool close = std::abs (dv) < 1.0e-4f;
        const float mid = 0.5f * (v + vp);
        switch (t)
        {
            case 0:  // Tape
                return close ? std::tanh (mid) : (logCosh (v) - logCosh (vp)) / dv;
            case 1:  // Tube: асимметрия даёт чётные гармоники
            {
                static const float bias = 0.35f, tb = std::tanh (bias);
                if (close) return std::tanh (mid + bias) - tb;
                return (logCosh (v + bias) - logCosh (vp + bias)) / dv - tb;
            }
            default: // Solid: жёсткий клиппер
            {
                auto F = [] (float x) { const float a = std::abs (x); return a <= 1.f ? 0.5f * x * x : a - 0.5f; };
                return close ? juce::jlimit (-1.f, 1.f, mid) : (F (v) - F (vp)) / dv;
            }
        }
    }

    double sr = 44100.0;
    OnePole lp[2];
    float dc[2] = { 0.f, 0.f }, vPrev[2] = { 0.f, 0.f };
    Param type = nullptr, drive = nullptr, tone = nullptr, out = nullptr, mix = nullptr;
};

//==============================================================================
// SadLimiter: входной гейн + лимитер с потолком
class SadLimiter : public Module
{
public:
    std::atomic<float> uiReductionDb { 0.f };

    SadLimiter() : Module ("SadLimiter", "limiter") {}

    void addParameters (Layout& l) override
    {
        addFloat (l, "lim_gain",    "Limiter Gain",    0.f,  24.f, 0.1f, 0.f, " dB");
        addFloat (l, "lim_ceiling", "Limiter Ceiling", -12.f, 0.f, 0.1f, -1.f, " dB");
        addLogFloat (l, "lim_release", "Limiter Release", 10.f, 500.f, 1.f, 80.f, " ms");
    }

    void attach (Apvts& a) override
    {
        gainDb  = a.getRawParameterValue ("lim_gain");
        ceiling = a.getRawParameterValue ("lim_ceiling");
        release = a.getRawParameterValue ("lim_release");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        limiter.prepare (s);
        inGain.prepare (s);
        inGain.setRampDurationSeconds (0.02);
    }

    void reset() override { limiter.reset(); inGain.reset(); uiReductionDb.store (0.f); }

    void process (juce::AudioBuffer<float>& b) override
    {
        inGain.setGainDecibels (gainDb->load());
        limiter.setThreshold (ceiling->load());
        limiter.setRelease (release->load());

        juce::dsp::AudioBlock<float> block (b);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        inGain.process (ctx);
        float inputPeak = 0.f;
        for (int c = 0; c < b.getNumChannels(); ++c)
            inputPeak = juce::jmax (inputPeak, b.getMagnitude (c, 0, b.getNumSamples()));
        limiter.process (ctx);
        float outputPeak = 0.f;
        for (int c = 0; c < b.getNumChannels(); ++c)
            outputPeak = juce::jmax (outputPeak, b.getMagnitude (c, 0, b.getNumSamples()));
        const float reduction = inputPeak > outputPeak && outputPeak > 1.0e-6f
                              ? 20.f * std::log10 (inputPeak / outputPeak) : 0.f;
        uiReductionDb.store (juce::jmax (0.f, reduction));
    }

private:
    juce::dsp::Limiter<float> limiter;
    juce::dsp::Gain<float> inGain;
    Param gainDb = nullptr, ceiling = nullptr, release = nullptr;
};

// Заглушка на случай будущих модулей
class SadStub : public Module
{
public:
    using Module::Module;
};
} // namespace sad
