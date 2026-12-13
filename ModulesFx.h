#pragma once
#include "Module.h"
#include "Fdn.h"

namespace sad
{
//==============================================================================
// SadNoise: гейт / экспандер с гистерезисом и удержанием
class SadNoise : public Module
{
public:
    std::atomic<float> uiReductionDb { 0.f };

    SadNoise() : Module ("SadNoise", "noise") {}

    void addParameters (Layout& l) override
    {
        addFloat (l, "noise_thresh",  "Noise Threshold", -80.f, -20.f, 0.1f, -45.f, " dB");
        addFloat (l, "noise_reduce",  "Noise Reduction",   0.f,  40.f, 0.1f,  24.f, " dB");
        addFloat (l, "noise_release", "Noise Release",    20.f, 600.f, 1.f,  150.f, " ms");
        addFloat (l, "noise_hold",    "Noise Hold",         0.f, 250.f, 1.f,   55.f, " ms");
    }

    void attach (Apvts& a) override
    {
        thresh  = a.getRawParameterValue ("noise_thresh");
        reduce  = a.getRawParameterValue ("noise_reduce");
        release = a.getRawParameterValue ("noise_release");
        hold    = a.getRawParameterValue ("noise_hold");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override { sr = (float) s.sampleRate; reset(); }
    void reset() override { envPower = 0.f; gain = 1.f; gateOpen = true; holdSamples = 0; uiReductionDb.store (0.f); }

    // Linked RMS detection, hysteresis and hold keep quiet syllables from being clipped.
    void process (juce::AudioBuffer<float>& b) override
    {
        const float th = thresh->load(), maxCut = reduce->load();
        const float aEnv = 1.f - std::exp (-1.f / (0.003f * sr));
        const float rEnv = 1.f - std::exp (-1.f / (0.06f * sr));
        const float aOpen = 1.f - std::exp (-1.f / (0.003f * sr));
        const float aClose = 1.f - std::exp (-1.f / (juce::jmax (20.f, release->load()) * 0.001f * sr));
        const int chs = b.getNumChannels(), n = b.getNumSamples();
        const int requestedHold = juce::roundToInt (hold->load() * 0.001f * sr);
        float peakReduction = 0.f;

        for (int i = 0; i < n; ++i)
        {
            float power = 0.f;
            for (int c = 0; c < chs; ++c)
            {
                const float x = b.getReadPointer (c)[i];
                power += x * x;
            }
            power /= (float) juce::jmax (1, chs);
            envPower += (power > envPower ? aEnv : rEnv) * (power - envPower);

            const float envDb = 10.f * std::log10 (juce::jmax (envPower, 1.0e-12f));
            if (gateOpen)
            {
                if (envDb >= th - 3.f)
                    holdSamples = requestedHold;
                else if (holdSamples > 0)
                    --holdSamples;
                else
                    gateOpen = false;
            }
            else if (envDb >= th)
            {
                gateOpen = true;
                holdSamples = requestedHold;
            }

            const float cutDb = gateOpen ? 0.f : juce::jmin (maxCut, juce::jmax (0.f, (th - envDb) * 2.f));
            const float target = dB (-cutDb);

            gain += (target - gain) * (target > gain ? aOpen : aClose);
            peakReduction = juce::jmax (peakReduction, -20.f * std::log10 (juce::jmax (gain, 1.0e-6f)));
            for (int c = 0; c < chs; ++c) b.getWritePointer (c)[i] *= gain;
        }
        uiReductionDb.store (peakReduction);
    }

private:
    float sr = 44100.f, envPower = 0.f, gain = 1.f;
    int holdSamples = 0;
    bool gateOpen = true;
    Param thresh = nullptr, reduce = nullptr, release = nullptr, hold = nullptr;
};

//==============================================================================
// SadChEQ: канальный эквалайзер: HPF + 4 полосы (LF shelf, LMF, HMF, HF shelf)
class SadChEQ : public Module
{
public:
    SadChEQ() : Module ("SadChEQ", "cheq") {}

    void addParameters (Layout& l) override
    {
        addLogFloat (l, "cheq_hpf",  "ChEQ HPF",     20.f, 350.f, 1.f, 20.f, " Hz");
        addFloat (l, "cheq_lf",   "ChEQ LF",     -12.f, 12.f, 0.1f, 0.f, " dB");
        addLogFloat (l, "cheq_lmff", "ChEQ LMF Hz", 200.f, 2500.f, 1.f, 600.f, " Hz");
        addFloat (l, "cheq_lmf",  "ChEQ LMF",    -12.f, 12.f, 0.1f, 0.f, " dB");
        addFloat (l, "cheq_lmfq", "ChEQ LMF Q",  0.3f, 4.f, 0.01f, 0.9f);
        addLogFloat (l, "cheq_hmff", "ChEQ HMF Hz", 600.f, 7000.f, 1.f, 3000.f, " Hz");
        addFloat (l, "cheq_hmf",  "ChEQ HMF",    -12.f, 12.f, 0.1f, 0.f, " dB");
        addFloat (l, "cheq_hmfq", "ChEQ HMF Q",  0.3f, 4.f, 0.01f, 0.9f);
        addFloat (l, "cheq_hf",   "ChEQ HF",     -12.f, 12.f, 0.1f, 0.f, " dB");
    }

    void attach (Apvts& a) override
    {
        const char* ids[9] = { "cheq_hpf", "cheq_lf", "cheq_lmff", "cheq_lmf", "cheq_lmfq", "cheq_hmff", "cheq_hmf", "cheq_hmfq", "cheq_hf" };
        for (int i = 0; i < 9; ++i) p[i] = a.getRawParameterValue (ids[i]);
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        hpf.prepare (s); lf.prepare (s); lmf.prepare (s); hmf.prepare (s); hf.prepare (s);
        for (auto& v : last) v = 1.0e9f;
    }

    void reset() override { hpf.reset(); lf.reset(); lmf.reset(); hmf.reset(); hf.reset(); }

    void process (juce::AudioBuffer<float>& b) override
    {
        float v[9];
        for (int i = 0; i < 9; ++i) v[i] = p[i]->load();

        if (v[0] != last[0]) *hpf.state = *Coeffs::makeHighPass (sr, clampFrequency (juce::jmax (20.f, v[0]), sr), 0.707f);
        if (v[1] != last[1]) *lf.state  = *Coeffs::makeLowShelf (sr, clampFrequency (100.f, sr), 0.707f, dB (v[1]));
        if (v[2] != last[2] || v[3] != last[3] || v[4] != last[4]) *lmf.state = *Coeffs::makePeakFilter (sr, clampFrequency (v[2], sr), v[4], dB (v[3]));
        if (v[5] != last[5] || v[6] != last[6] || v[7] != last[7]) *hmf.state = *Coeffs::makePeakFilter (sr, clampFrequency (v[5], sr), v[7], dB (v[6]));
        if (v[8] != last[8]) *hf.state  = *Coeffs::makeHighShelf (sr, clampFrequency (8000.f, sr), 0.707f, dB (v[8]));
        for (int i = 0; i < 9; ++i) last[i] = v[i];

        juce::dsp::AudioBlock<float> block (b);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        if (v[0] > 25.f) hpf.process (ctx);
        lf.process (ctx); lmf.process (ctx); hmf.process (ctx); hf.process (ctx);
    }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;
    using Dup    = juce::dsp::ProcessorDuplicator<Filter, Coeffs>;

    Dup hpf, lf, lmf, hmf, hf;
    double sr = 44100.0;
    float last[9] = {};
    Param p[9] = {};
};

//==============================================================================
// SadDeEss: де-эссер, работает по соотношению верхней полосы к общей громкости (не зависит от уровня)
class SadDeEss : public Module
{
public:
    std::atomic<float> uiReductionDb { 0.f };

    SadDeEss() : Module ("SadDeEss", "deess") {}

    void addParameters (Layout& l) override
    {
        addChoice (l, "deess_mode", "DeEss Mode", { "Split", "Wide" }, 0);
        addFloat (l, "deess_amount", "DeEss Amount", 0.f, 100.f, 1.f, 55.f, " %");
        addLogFloat (l, "deess_freq",   "DeEss Freq", 3000.f, 12000.f, 10.f, 6500.f, " Hz");
        addFloat (l, "deess_mix",    "DeEss Mix", 0.f, 100.f, 1.f, 100.f, " %");
    }

    void attach (Apvts& a) override
    {
        mode   = a.getRawParameterValue ("deess_mode");
        amount = a.getRawParameterValue ("deess_amount");
        freq   = a.getRawParameterValue ("deess_freq");
        mix    = a.getRawParameterValue ("deess_mix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        hp.prepare (s);
        scratch.setSize ((int) s.numChannels, juce::jmax (1, (int) s.maximumBlockSize));
        lastFreq = -1.f;
        reset();
    }

    void reset() override { hp.reset(); envHp = envFull = 0.f; gSm = 1.f; uiReductionDb.store (0.f); }

    void process (juce::AudioBuffer<float>& b) override
    {
        const int n = b.getNumSamples(), chs = b.getNumChannels();
        const int capacity = scratch.getNumSamples();
        jassert (chs <= scratch.getNumChannels());

        const float f = freq->load();
        if (f != lastFreq) { *hp.state = *Coeffs::makeHighPass (sr, clampFrequency (f, sr), 0.707f); lastFreq = f; }

        juce::dsp::AudioBlock<float> whole (scratch);
        const float s = (float) sr, am = amount->load() * 0.01f, m = mix->load() * 0.01f;
        const bool wide = mode->load() > 0.5f;
        const float thrR = 0.55f - 0.45f * am;
        const float minG = dB (-6.f - 18.f * am);
        const float aE = 1.f - std::exp (-1.f / (0.002f * s)), rE = 1.f - std::exp (-1.f / (0.05f * s));
        const float aG = 1.f - std::exp (-1.f / (0.001f * s)), rG = 1.f - std::exp (-1.f / (0.06f * s));
        float peakReduction = 0.f;

        for (int start = 0; start < n; start += capacity)
        {
            const int count = juce::jmin (capacity, n - start);
            for (int c = 0; c < chs; ++c)
                scratch.copyFrom (c, 0, b, c, start, count);

            auto sub = whole.getSubBlock (0, (size_t) count);
            juce::dsp::ProcessContextReplacing<float> ctx (sub);
            hp.process (ctx);

            for (int i = 0; i < count; ++i)
            {
                float hpPower = 0.f, fullPower = 0.f;
                for (int c = 0; c < chs; ++c)
                {
                    const float h = scratch.getReadPointer (c)[i];
                    const float x = b.getReadPointer (c)[start + i];
                    hpPower += h * h;
                    fullPower += x * x;
                }
                const float invChannels = 1.f / (float) juce::jmax (1, chs);
                const float hpLevel = std::sqrt (hpPower * invChannels);
                const float fullLevel = std::sqrt (fullPower * invChannels);
                envHp   += (hpLevel   > envHp   ? aE : rE) * (hpLevel   - envHp);
                envFull += (fullLevel > envFull ? aE : rE) * (fullLevel - envFull);

                float target = 1.f;
                if (am > 0.f && envFull > 1.0e-4f)
                {
                    const float r = envHp / envFull;
                    if (r > thrR) target = juce::jmax (minG, thrR / r);
                }
                gSm += (target - gSm) * (target < gSm ? aG : rG);
                peakReduction = juce::jmax (peakReduction, -20.f * std::log10 (juce::jmax (gSm, 1.0e-6f)));

                for (int c = 0; c < chs; ++c)
                {
                    const float x = b.getReadPointer (c)[start + i];
                    const float h = scratch.getReadPointer (c)[i];
                    const float y = wide ? x * gSm : x - h + h * gSm;
                    b.getWritePointer (c)[start + i] = x + m * (y - x);
                }
            }
            uiReductionDb.store (peakReduction);
        }
    }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;
    using Dup    = juce::dsp::ProcessorDuplicator<Filter, Coeffs>;

    Dup hp;
    juce::AudioBuffer<float> scratch;
    double sr = 44100.0;
    float lastFreq = -1.f, envHp = 0.f, envFull = 0.f, gSm = 1.f;
    Param mode = nullptr, amount = nullptr, freq = nullptr, mix = nullptr;
};

//==============================================================================
// SadStereo: ширина (M/S), баланс-вращение, моно-низ в боковом канале
class SadStereo : public Module
{
public:
    SadStereo() : Module ("SadStereo", "stereo") {}

    void addParameters (Layout& l) override
    {
        addFloat (l, "stereo_width",   "Stereo Width",    0.f, 200.f, 1.f, 100.f, " %");
        addFloat (l, "stereo_mix",     "Stereo Mix",      0.f, 100.f, 1.f, 100.f, " %");
        addFloat (l, "stereo_rotate",  "Stereo Rotate", -100.f, 100.f, 1.f, 0.f, " %");
        addFloat (l, "stereo_sidecut", "Stereo Side Cut", 20.f, 600.f, 1.f, 20.f, " Hz");
    }

    void attach (Apvts& a) override
    {
        width  = a.getRawParameterValue ("stereo_width");
        mix    = a.getRawParameterValue ("stereo_mix");
        rotate = a.getRawParameterValue ("stereo_rotate");
        cut    = a.getRawParameterValue ("stereo_sidecut");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override { sr = s.sampleRate; lpS = 0.f; }
    void reset() override { lpS = 0.f; }

    void process (juce::AudioBuffer<float>& b) override
    {
        if (b.getNumChannels() < 2) return;

        const float w = width->load() * 0.01f, m = mix->load() * 0.01f;
        const float rot = rotate->load() * 0.01f;
        const float gL = std::cos ((rot + 1.f) * kPi * 0.25f) * 1.41421356f;
        const float gR = std::sin ((rot + 1.f) * kPi * 0.25f) * 1.41421356f;
        const bool cutOn = cut->load() > 25.f;
        const float cutoff = clampFrequency (cut->load(), sr);
        const float a = 1.f - std::exp (-2.f * kPi * cutoff / (float) sr);

        auto* L = b.getWritePointer (0);
        auto* R = b.getWritePointer (1);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float l = L[i], r = R[i];
            const float mid = (l + r) * 0.5f;
            float side = (l - r) * 0.5f;
            if (cutOn) { lpS += a * (side - lpS); side -= lpS; }
            side *= w;
            const float nl = (mid + side) * gL, nr = (mid - side) * gR;
            L[i] = l + m * (nl - l);
            R[i] = r + m * (nr - r);
        }
    }

private:
    double sr = 44100.0;
    float lpS = 0.f;
    Param width = nullptr, mix = nullptr, rotate = nullptr, cut = nullptr;
};

//==============================================================================
// SadDelay: стерео дилей, темп-синхронизация, фильтры в обратной связи
class SadDelay : public Module
{
public:
    SadDelay() : Module ("SadDelay", "delay") {}

    void addParameters (Layout& l) override
    {
        addChoice (l, "delay_sync", "Delay Sync", { "Free", "1/2", "1/4", "1/8", "1/16", "1/4D", "1/8D", "1/8T" }, 2);
        addChoice (l, "delay_mode", "Delay Mode", { "Stereo", "Ping-Pong" }, 0);
        addLogFloat (l, "delay_time", "Delay Time",   1.f, 1500.f, 1.f, 350.f, " ms");
        addFloat (l, "delay_fb",   "Delay Repeats", 0.f, 95.f, 1.f, 35.f, " %");
        addFloat (l, "delay_mix",  "Delay Mix",     0.f, 100.f, 1.f, 22.f, " %");
        addLogFloat (l, "delay_lo",   "Delay Lo Cut",  20.f, 2000.f, 1.f, 120.f, " Hz");
        addLogFloat (l, "delay_hi",   "Delay Hi Cut",  1000.f, 20000.f, 10.f, 9000.f, " Hz");
    }

    void attach (Apvts& a) override
    {
        sync = a.getRawParameterValue ("delay_sync");
        mode = a.getRawParameterValue ("delay_mode");
        time = a.getRawParameterValue ("delay_time");
        fb   = a.getRawParameterValue ("delay_fb");
        mix  = a.getRawParameterValue ("delay_mix");
        lo   = a.getRawParameterValue ("delay_lo");
        hi   = a.getRawParameterValue ("delay_hi");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        size = juce::nextPowerOfTwo ((int) (2.3 * sr));
        mask = size - 1;
        for (auto& v : buf) v.assign ((size_t) size, 0.f);
        reset();
    }

    void reset() override
    {
        for (auto& v : buf) std::fill (v.begin(), v.end(), 0.f);
        for (auto& f : lpF) f.clear();
        for (auto& f : hpF) f.clear();
        wp = 0;
        cur = -1.0;
    }

    void setBpm (double b) override { if (b > 20.0 && b < 400.0) bpm = b; }

    void process (juce::AudioBuffer<float>& b) override
    {
        static const float beats[8] = { 0.f, 2.f, 1.f, 0.5f, 0.25f, 1.5f, 0.75f, 1.f / 3.f };
        const int s = juce::jlimit (0, 7, (int) sync->load());
        const double ms = (s == 0) ? (double) time->load() : 60000.0 / bpm * (double) beats[s];
        const double target = juce::jlimit (1.0, 1900.0, ms) * sr * 0.001;
        if (cur < 0.0) cur = target;

        const float feedback = fb->load() * 0.01f, m = mix->load() * 0.01f;
        for (auto& f : lpF) f.set (hi->load(), sr);
        for (auto& f : hpF) f.set (lo->load(), sr);
        const int chs = juce::jmin (b.getNumChannels(), 2);
        const bool pingPong = chs == 2 && mode->load() > 0.5f;

        auto filt = [this] (size_t c, float x)
        {
            float y = lpF[c].lp (x);
            return y - hpF[c].lp (y);
        };

        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            cur += (target - cur) * 0.0008;

            if (pingPong)
            {
                auto* L = b.getWritePointer (0);
                auto* R = b.getWritePointer (1);
                const float inL = L[i], inR = R[i], mono = 0.5f * (inL + inR);
                const float yL = filt (0, readLinear (buf[0], mask, wp, cur));
                const float yR = filt (1, readLinear (buf[1], mask, wp, cur));
                buf[0][(size_t) wp] = std::tanh (mono + yR * feedback);   // вход идёт в левую линию, дальше эхо прыгает между сторонами
                buf[1][(size_t) wp] = std::tanh (yL * feedback);
                L[i] = inL + yL * m;
                R[i] = inR + yR * m;
            }
            else
            {
                for (int c = 0; c < chs; ++c)
                {
                    auto* d = b.getWritePointer (c);
                    const float in = d[i];
                    const float y = filt ((size_t) c, readLinear (buf[(size_t) c], mask, wp, cur));
                    buf[(size_t) c][(size_t) wp] = std::tanh (in + y * feedback);
                    d[i] = in + y * m;
                }
            }
            wp = (wp + 1) & mask;
        }
    }

private:
    double sr = 44100.0, bpm = 120.0, cur = -1.0;
    int size = 0, mask = 0, wp = 0;
    std::array<std::vector<float>, 2> buf;
    std::array<OnePole, 2> lpF, hpF;
    Param sync = nullptr, mode = nullptr, time = nullptr, fb = nullptr, mix = nullptr, lo = nullptr, hi = nullptr;
};

//==============================================================================
// SadReverb: ревербератор на Freeverb: четыре характера, пре-дилей, Hi Cut
class SadReverb : public Module
{
public:
    SadReverb() : Module ("SadReverb", "reverb") {}

    void addParameters (Layout& l) override
    {
        addChoice (l, "reverb_type", "Reverb Type", { "Room", "Plate", "Chamber", "Hall" }, 1);
        addFloat (l, "reverb_size",  "Reverb Size",  0.f, 100.f, 1.f, 50.f, " %");
        addFloat (l, "reverb_decay", "Reverb Decay", 0.f, 100.f, 1.f, 50.f, " %");
        addFloat (l, "reverb_pre",   "Reverb Pre",   0.f, 100.f, 1.f, 15.f, " ms");
        addLogFloat (l, "reverb_hicut", "Reverb Hi Cut", 2000.f, 20000.f, 10.f, 11000.f, " Hz");
        addFloat (l, "reverb_mod",   "Reverb Mod",   0.f, 100.f, 1.f, 35.f, " %");
        addFloat (l, "reverb_mix",   "Reverb Mix",   0.f, 100.f, 1.f, 16.f, " %");
    }

    void attach (Apvts& a) override
    {
        type  = a.getRawParameterValue ("reverb_type");
        size  = a.getRawParameterValue ("reverb_size");
        decay = a.getRawParameterValue ("reverb_decay");
        pre   = a.getRawParameterValue ("reverb_pre");
        hicut = a.getRawParameterValue ("reverb_hicut");
        mod   = a.getRawParameterValue ("reverb_mod");
        mix   = a.getRawParameterValue ("reverb_mix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        fdn.prepare (sr);
        preSize = juce::nextPowerOfTwo ((int) (0.15 * sr));
        preMask = preSize - 1;
        preBuf.assign ((size_t) preSize, 0.f);
        reset();
    }

    void reset() override
    {
        fdn.reset();
        std::fill (preBuf.begin(), preBuf.end(), 0.f);
        for (auto& f : lp) f.clear();
        inHp.clear();
        pw = 0;
    }

    void process (juce::AudioBuffer<float>& b) override
    {
        const int n = b.getNumSamples(), chs = juce::jmin (b.getNumChannels(), 2);

        float sizeMul, rtMul, dampHz;
        switch ((int) type->load())
        {
            case 0:  sizeMul = 0.55f; rtMul = 0.6f; dampHz = 5000.f; break;   // Room
            case 1:  sizeMul = 0.8f;  rtMul = 1.0f; dampHz = 9000.f; break;   // Plate
            case 2:  sizeMul = 1.0f;  rtMul = 1.1f; dampHz = 6500.f; break;   // Chamber
            default: sizeMul = 1.5f;  rtMul = 1.5f; dampHz = 4500.f; break;   // Hall
        }
        const float rt60 = 0.3f * std::pow (20.f, decay->load() * 0.01f) * rtMul;
        fdn.setParams (size->load() * 0.01f, rt60, dampHz, mod->load() * 0.01f, sizeMul);

        const int preN = juce::jlimit (0, preMask - 4, (int) (pre->load() * 0.001 * sr));
        const float m = mix->load() * 0.01f * kWetGain;
        for (auto& f : lp) f.set (hicut->load(), sr);
        inHp.set (150.f, sr);

        for (int i = 0; i < n; ++i)
        {
            float mono = b.getReadPointer (0)[i];
            if (chs > 1) mono = 0.5f * (mono + b.getReadPointer (1)[i]);
            mono -= inHp.lp (mono);                                  // низ в реверберацию не отправляем

            preBuf[(size_t) pw] = mono;
            const float delayed = preBuf[(size_t) ((pw - preN) & preMask)];
            pw = (pw + 1) & preMask;

            float wl, wr;
            fdn.process (delayed, wl, wr);
            wl = lp[0].lp (wl);
            wr = lp[1].lp (wr);

            if (chs > 1)
            {
                b.getWritePointer (0)[i] += wl * m;
                b.getWritePointer (1)[i] += wr * m;
            }
            else
                b.getWritePointer (0)[i] += 0.5f * (wl + wr) * m;
        }
    }

private:
    static constexpr float kWetGain = 2.5f;

    Fdn fdn;
    std::vector<float> preBuf;
    std::array<OnePole, 2> lp;
    OnePole inHp;
    double sr = 44100.0;
    int preSize = 0, preMask = 0, pw = 0;
    Param type = nullptr, size = nullptr, decay = nullptr, pre = nullptr, hicut = nullptr, mod = nullptr, mix = nullptr;
};

//==============================================================================
// Общее ядро для хоруса, флэнджера и флэнгуса: модулируемая задержка с обратной связью
class ModFxCore
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        size = juce::nextPowerOfTwo ((int) (0.06 * sr) + 8);
        mask = size - 1;
        for (auto& v : buf) v.assign ((size_t) size, 0.f);
        for (auto& f : fbLp) f.set (7000.f, sr);
        reset();
    }

    void reset()
    {
        for (auto& v : buf) std::fill (v.begin(), v.end(), 0.f);
        for (auto& f : fbLp) f.clear();
        wp = 0; phase = 0.f;
    }

    void process (juce::AudioBuffer<float>& b, float rateHz, float baseMs, float depthMs, float fb, float mix, int voices)
    {
        const int chs = juce::jmin (b.getNumChannels(), 2);
        const float inc = rateHz / (float) sr, msToS = (float) sr * 0.001f;

        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            for (int c = 0; c < chs; ++c)
            {
                auto* d = b.getWritePointer (c);
                const float in = d[i];
                const float ph = phase + 0.25f * (float) c;

                float wet = readLinear (buf[(size_t) c], mask, wp,
                                        (double) ((baseMs + depthMs * std::sin (2.f * kPi * ph)) * msToS));
                if (voices > 1)
                {
                    const float w2 = readLinear (buf[(size_t) c], mask, wp,
                                                 (double) ((baseMs + depthMs * std::sin (2.f * kPi * (ph + 0.5f))) * msToS));
                    wet = 0.5f * (wet + w2);
                }
                buf[(size_t) c][(size_t) wp] = in + fb * fbLp[(size_t) c].lp (wet);
                d[i] = in + (wet - in) * mix;
            }
            wp = (wp + 1) & mask;
            phase += inc;
            if (phase >= 1.f) phase -= 1.f;
        }
    }

private:
    double sr = 44100.0;
    int size = 0, mask = 0, wp = 0;
    float phase = 0.f;
    std::array<std::vector<float>, 2> buf;
    std::array<OnePole, 2> fbLp;
};

class SadChorus : public Module
{
public:
    SadChorus() : Module ("SadChorus", "chorus") {}
    void addParameters (Layout& l) override
    {
        addLogFloat (l, "chorus_rate",  "Chorus Rate",  0.05f, 5.f, 0.01f, 0.6f, " Hz");
        addFloat (l, "chorus_depth", "Chorus Depth", 0.f, 100.f, 1.f, 50.f, " %");
        addFloat (l, "chorus_mix",   "Chorus Mix",   0.f, 100.f, 1.f, 40.f, " %");
    }
    void attach (Apvts& a) override
    {
        rate = a.getRawParameterValue ("chorus_rate"); depth = a.getRawParameterValue ("chorus_depth");
        mix = a.getRawParameterValue ("chorus_mix");
    }
    void prepare (const juce::dsp::ProcessSpec& s) override { core.prepare (s.sampleRate); }
    void reset() override { core.reset(); }
    void process (juce::AudioBuffer<float>& b) override
    {
        core.process (b, rate->load(), 14.f, 6.f * depth->load() * 0.01f, 0.f, mix->load() * 0.01f, 2);
    }
private:
    ModFxCore core;
    Param rate = nullptr, depth = nullptr, mix = nullptr;
};

class SadFlanger : public Module
{
public:
    SadFlanger() : Module ("SadFlanger", "flanger") {}
    void addParameters (Layout& l) override
    {
        addLogFloat (l, "flanger_rate",  "Flanger Rate",  0.05f, 5.f, 0.01f, 0.3f, " Hz");
        addFloat (l, "flanger_depth", "Flanger Depth", 0.f, 100.f, 1.f, 60.f, " %");
        addFloat (l, "flanger_fb",    "Flanger Feedback", -90.f, 90.f, 1.f, 45.f, " %");
        addFloat (l, "flanger_mix",   "Flanger Mix",   0.f, 100.f, 1.f, 50.f, " %");
    }
    void attach (Apvts& a) override
    {
        rate = a.getRawParameterValue ("flanger_rate"); depth = a.getRawParameterValue ("flanger_depth");
        fb = a.getRawParameterValue ("flanger_fb"); mix = a.getRawParameterValue ("flanger_mix");
    }
    void prepare (const juce::dsp::ProcessSpec& s) override { core.prepare (s.sampleRate); }
    void reset() override { core.reset(); }
    void process (juce::AudioBuffer<float>& b) override
    {
        core.process (b, rate->load(), 2.6f, 2.0f * depth->load() * 0.01f, fb->load() * 0.01f, mix->load() * 0.01f, 1);
    }
private:
    ModFxCore core;
    Param rate = nullptr, depth = nullptr, fb = nullptr, mix = nullptr;
};

// Флэнгус: между хорусом и флэнджером (два голоса, средняя задержка, небольшая обратная связь)
class SadFlangus : public Module
{
public:
    SadFlangus() : Module ("SadFlangus", "flangus") {}
    void addParameters (Layout& l) override
    {
        addLogFloat (l, "flangus_rate",  "Flangus Rate",  0.05f, 5.f, 0.01f, 0.45f, " Hz");
        addFloat (l, "flangus_depth", "Flangus Depth", 0.f, 100.f, 1.f, 55.f, " %");
        addFloat (l, "flangus_mix",   "Flangus Mix",   0.f, 100.f, 1.f, 45.f, " %");
    }
    void attach (Apvts& a) override
    {
        rate = a.getRawParameterValue ("flangus_rate"); depth = a.getRawParameterValue ("flangus_depth");
        mix = a.getRawParameterValue ("flangus_mix");
    }
    void prepare (const juce::dsp::ProcessSpec& s) override { core.prepare (s.sampleRate); }
    void reset() override { core.reset(); }
    void process (juce::AudioBuffer<float>& b) override
    {
        core.process (b, rate->load(), 6.5f, 4.0f * depth->load() * 0.01f, 0.35f, mix->load() * 0.01f, 2);
    }
private:
    ModFxCore core;
    Param rate = nullptr, depth = nullptr, mix = nullptr;
};

//==============================================================================
// SadPhaser: на базе juce::dsp::Phaser
class SadPhaser : public Module
{
public:
    SadPhaser() : Module ("SadPhaser", "phaser") {}
    void addParameters (Layout& l) override
    {
        addLogFloat (l, "phaser_rate",  "Phaser Rate",  0.05f, 5.f, 0.01f, 0.4f, " Hz");
        addFloat (l, "phaser_depth", "Phaser Depth", 0.f, 100.f, 1.f, 60.f, " %");
        addLogFloat (l, "phaser_freq",  "Phaser Center", 200.f, 4000.f, 1.f, 900.f, " Hz");
        addFloat (l, "phaser_fb",    "Phaser Feedback", -90.f, 90.f, 1.f, 30.f, " %");
        addFloat (l, "phaser_mix",   "Phaser Mix",   0.f, 100.f, 1.f, 40.f, " %");
    }
    void attach (Apvts& a) override
    {
        rate = a.getRawParameterValue ("phaser_rate"); depth = a.getRawParameterValue ("phaser_depth");
        fb = a.getRawParameterValue ("phaser_fb"); mix = a.getRawParameterValue ("phaser_mix");
        freq = a.getRawParameterValue ("phaser_freq");
    }
    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        phaser.prepare (s);
        phaser.setCentreFrequency (900.f);
    }
    void reset() override { phaser.reset(); }
    void process (juce::AudioBuffer<float>& b) override
    {
        phaser.setCentreFrequency (clampFrequency (freq->load(), sr));
        phaser.setRate (rate->load());
        phaser.setDepth (depth->load() * 0.01f);
        phaser.setFeedback (fb->load() * 0.01f);
        phaser.setMix (mix->load() * 0.01f);
        juce::dsp::AudioBlock<float> block (b);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        phaser.process (ctx);
    }
private:
    juce::dsp::Phaser<float> phaser;
    double sr = 44100.0;
    Param rate = nullptr, depth = nullptr, fb = nullptr, mix = nullptr, freq = nullptr;
};

//==============================================================================
// SadDoubler: 2 или 4 «дубля» голоса: своя задержка, медленный детюн и панорама у каждого
class SadDoubler : public Module
{
public:
    SadDoubler() : Module ("SadDoubler", "doubler") {}

    void addParameters (Layout& l) override
    {
        addChoice (l, "doubler_voices", "Doubler Voices", { "2", "4" }, 0);
        addFloat (l, "doubler_detune", "Doubler Detune", 0.f, 40.f, 0.1f, 12.f, " ct");
        addLogFloat (l, "doubler_delay",  "Doubler Delay",  5.f, 50.f, 0.1f, 22.f, " ms");
        addFloat (l, "doubler_width",  "Doubler Width",  0.f, 100.f, 1.f, 80.f, " %");
        addFloat (l, "doubler_mix",    "Doubler Mix",    0.f, 100.f, 1.f, 35.f, " %");
    }

    void attach (Apvts& a) override
    {
        voices = a.getRawParameterValue ("doubler_voices");
        detune = a.getRawParameterValue ("doubler_detune");
        delay  = a.getRawParameterValue ("doubler_delay");
        width  = a.getRawParameterValue ("doubler_width");
        mix    = a.getRawParameterValue ("doubler_mix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        size = juce::nextPowerOfTwo ((int) (0.12 * sr));
        mask = size - 1;
        buf.assign ((size_t) size, 0.f);
        reset();
    }

    void reset() override
    {
        std::fill (buf.begin(), buf.end(), 0.f);
        wp = 0;
        for (int v = 0; v < 4; ++v) { ph[v] = 0.23f * (float) v; ph2[v] = 0.41f * (float) v; }
    }

    void process (juce::AudioBuffer<float>& b) override
    {
        static const float pans[2][4] = { { -1.f, 1.f, 0.f, 0.f }, { -1.f, 1.f, -0.5f, 0.5f } };
        const int nv = voices->load() > 0.5f ? 4 : 2;
        const float cents = detune->load(), width01 = width->load() * 0.01f, m = mix->load() * 0.01f;
        const double baseS = (double) delay->load() * 0.001 * sr;
        const int chs = juce::jmin (b.getNumChannels(), 2);
        const float norm = nv == 2 ? 1.f : 0.7f;

        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float dryL = b.getReadPointer (0)[i];
            const float dryR = chs > 1 ? b.getReadPointer (1)[i] : dryL;
            const float mono = 0.5f * (dryL + dryR);
            buf[(size_t) wp] = mono;

            float oL = 0.f, oR = 0.f;
            for (int v = 0; v < nv; ++v)
            {
                const float rate = 0.37f + 0.21f * (float) v;
                const double depthS = juce::jmin ((std::pow (2.0, cents / 1200.0) - 1.0) * sr / (2.0 * kPi * (double) rate),
                                                  0.45 * baseS);
                const double wobble = 0.7 * std::sin (2.f * kPi * ph[v]) + 0.3 * std::sin (2.f * kPi * ph2[v]);
                const double d = baseS * (1.0 + 0.18 * v) + depthS * wobble;
                const float sig = readLinear (buf, mask, wp, juce::jmax (2.0, d));
                const float pan = pans[nv == 2 ? 0 : 1][v] * width01;
                oL += sig * std::sqrt (0.5f * (1.f - pan));
                oR += sig * std::sqrt (0.5f * (1.f + pan));
                ph[v] += rate / (float) sr;
                if (ph[v] >= 1.f) ph[v] -= 1.f;
                ph2[v] += rate * 2.37f / (float) sr;
                if (ph2[v] >= 1.f) ph2[v] -= 1.f;
            }
            oL *= norm; oR *= norm;

            if (chs > 1)
            {
                b.getWritePointer (0)[i] = dryL + m * (oL - dryL);
                b.getWritePointer (1)[i] = dryR + m * (oR - dryR);
            }
            else
            {
                const float wet = 0.5f * (oL + oR);
                b.getWritePointer (0)[i] = dryL + m * (wet - dryL);
            }

            wp = (wp + 1) & mask;
        }
    }

private:
    double sr = 44100.0;
    int size = 0, mask = 0, wp = 0;
    std::vector<float> buf;
    float ph[4] = {}, ph2[4] = {};
    Param voices = nullptr, detune = nullptr, delay = nullptr, width = nullptr, mix = nullptr;
};
} // namespace sad
