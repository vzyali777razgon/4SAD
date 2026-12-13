#pragma once
#include "Module.h"
#include "PitchEngine.h"

namespace sad
{
// Маски допустимых нот лада (бит = число полутонов от тоники)
inline int scaleMask (int scale)
{
    static const int masks[8] = { 0xFFF, 0xAB5, 0x5AD, 0x9AD, 0x295, 0x4A9, 0x4E9, 0x6AD };
    return masks[scale < 0 ? 0 : (scale > 7 ? 7 : scale)];
}

//==============================================================================
// SadTune: автотюн. Ключ и лад, скорость (0 = робот) и сила коррекции.
class SadTune : public Module
{
public:
    std::atomic<float> uiMidi { 0.f };     // обнаруженная нота (MIDI, дробная); 0 если нет голоса
    std::atomic<int>   uiTarget { -1 };    // нота, в которую тянем

    SadTune() : Module ("SadTune", "tune") {}

    void addParameters (Layout& l) override
    {
        addChoice (l, "tune_key", "Tune Key", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);
        addChoice (l, "tune_scale", "Tune Scale",
                   { "Chromatic", "Major", "Minor", "Harm Minor", "Pent Major", "Pent Minor", "Blues", "Dorian" }, 0);
        addFloat (l, "tune_speed",  "Tune Speed",  0.f, 400.f, 1.f, 20.f, " ms");
        addFloat (l, "tune_amount", "Tune Amount", 0.f, 100.f, 1.f, 100.f, " %");
        addFloat (l, "tune_ref",    "Tune Ref",    415.f, 466.f, 0.1f, 440.f, " Hz");
    }

    void attach (Apvts& a) override
    {
        key    = a.getRawParameterValue ("tune_key");
        scale  = a.getRawParameterValue ("tune_scale");
        speed  = a.getRawParameterValue ("tune_speed");
        amount = a.getRawParameterValue ("tune_amount");
        ref    = a.getRawParameterValue ("tune_ref");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        engine.prepare (s.sampleRate);
        lastNote = lastKey = lastScale = -1;
    }
    void reset() override
    {
        engine.reset();
        lastNote = lastKey = lastScale = -1;
    }
    int getLatency() const override { return engine.getLatency(); }

    void process (juce::AudioBuffer<float>& b) override
    {
        const int k = (int) key->load();
        const int scaleIndex = (int) scale->load();
        const int mask = scaleMask (scaleIndex);
        const float refHz = ref->load();
        const float amt = amount->load() * 0.01f;
        const float tau = juce::jmax (0.0005f, speed->load() * 0.001f);

        engine.setMix (1.f);
        engine.setApplyUnvoiced (false);
        engine.process (b, [&] (float f, bool voiced)
        {
            PitchEngine::Target t;
            t.ratio = 1.f;
            t.tauSec = 0.02f;
            if (! voiced || f < 50.f)
            {
                uiMidi.store (0.f);
                uiTarget.store (-1);
                return t;
            }

            const float midi = 69.f + 12.f * std::log2 (f / refHz);
            if (k != lastKey || scaleIndex != lastScale)
            {
                lastNote = -1;
                lastKey = k;
                lastScale = scaleIndex;
            }
            int note = lastNote;
            if (note < 0 || std::abs (midi - (float) note) > 0.7f)
            {
                float bestDist = 1.0e9f;
                for (int n = (int) std::floor (midi) - 2; n <= (int) std::ceil (midi) + 2; ++n)
                {
                    const int pc = ((n - k) % 12 + 12) % 12;
                    if (((mask >> pc) & 1) == 0) continue;
                    const float dist = std::abs ((float) n - midi);
                    if (dist < bestDist) { bestDist = dist; note = n; }
                }
                lastNote = note;
            }

            const float full = std::pow (2.f, ((float) note - midi) / 12.f);
            t.ratio = std::pow (full, amt);
            t.tauSec = tau;
            uiMidi.store (midi);
            uiTarget.store (note);
            return t;
        });
    }

private:
    PitchEngine engine;
    int lastNote = -1, lastKey = -1, lastScale = -1;
    Param key = nullptr, scale = nullptr, speed = nullptr, amount = nullptr, ref = nullptr;
};

//==============================================================================
// SadPitch: сдвиг высоты в полутонах и центах
class SadPitch : public Module
{
public:
    SadPitch() : Module ("SadPitch", "pitch") {}

    void addParameters (Layout& l) override
    {
        addFloat (l, "pitch_semi", "Pitch", -12.f, 12.f, 1.f, 0.f, " st");
        addFloat (l, "pitch_fine", "Pitch Fine", -100.f, 100.f, 1.f, 0.f, " ct");
        addFloat (l, "pitch_mix",  "Pitch Mix", 0.f, 100.f, 1.f, 100.f, " %");
    }

    void attach (Apvts& a) override
    {
        semi = a.getRawParameterValue ("pitch_semi");
        fine = a.getRawParameterValue ("pitch_fine");
        mix  = a.getRawParameterValue ("pitch_mix");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override { engine.prepare (s.sampleRate); }
    void reset() override { engine.reset(); }
    int getLatency() const override { return engine.getLatency(); }

    void process (juce::AudioBuffer<float>& b) override
    {
        const float ratio = std::pow (2.f, (semi->load() + fine->load() * 0.01f) / 12.f);
        engine.setMix (mix->load() * 0.01f);
        engine.setApplyUnvoiced (true);
        engine.process (b, [ratio] (float, bool)
        {
            PitchEngine::Target t;
            t.ratio = ratio;
            t.tauSec = 0.02f;
            return t;
        });
    }

private:
    PitchEngine engine;
    Param semi = nullptr, fine = nullptr, mix = nullptr;
};
} // namespace sad
