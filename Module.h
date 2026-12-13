#pragma once
#include <cmath>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace sad
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
using Apvts  = juce::AudioProcessorValueTreeState;
using Param  = std::atomic<float>*;

constexpr float kPi = 3.14159265358979f;

inline float clampFrequency (float frequency, double sampleRate)
{
    const float upper = juce::jmax (1.f, (float) sampleRate * 0.45f);
    return juce::jlimit (1.f, upper, frequency);
}

// Базовый класс любого модуля цепочки (SadComp, SadEQ и т.д.).
class Module
{
public:
    Module (juce::String displayName, juce::String moduleId)
        : name (std::move (displayName)), id (std::move (moduleId)) {}
    virtual ~Module() = default;

    const juce::String& getName() const noexcept { return name; }
    const juce::String& getId() const noexcept   { return id; }

    virtual void addParameters (Layout&) {}
    virtual void attach (Apvts&) {}
    virtual void prepare (const juce::dsp::ProcessSpec&) {}
    virtual void reset() {}
    virtual void process (juce::AudioBuffer<float>&) {}
    virtual int  getLatency() const { return 0; }     // задержка модуля в сэмплах
    virtual void setBpm (double) {}

protected:
    static void addFloat (Layout& layout, const juce::String& paramId, const juce::String& label,
                          float lo, float hi, float step, float def, const juce::String& unit = {})
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { paramId, 1 }, label,
            juce::NormalisableRange<float> (lo, hi, step), def,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    }

    static void addLogFloat (Layout& layout, const juce::String& paramId, const juce::String& label,
                             float lo, float hi, float step, float def, const juce::String& unit = {})
    {
        auto range = juce::NormalisableRange<float> (lo, hi, step);
        range.setSkewForCentre (std::sqrt (lo * hi));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { paramId, 1 }, label, range, def,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    }

    static void addChoice (Layout& layout, const juce::String& paramId, const juce::String& label,
                           const juce::StringArray& items, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { paramId, 1 }, label, items, def));
    }

    static float dB (float db) { return juce::Decibels::decibelsToGain (db); }

private:
    juce::String name, id;
};

// Простой однополюсный фильтр
struct OnePole
{
    float a = 0.f, z = 0.f;
    void set (float fc, double sr)
    {
        const float safeRate = juce::jmax (1.f, (float) sr);
        const float safeFrequency = juce::jlimit (1.f, juce::jmax (1.f, safeRate * 0.45f), fc);
        a = 1.f - std::exp (-2.f * kPi * safeFrequency / safeRate);
    }
    float lp (float x) { z += a * (x - z); return z; }
    void clear() { z = 0.f; }
};

// Линейное чтение из кольцевого буфера: delay = задержка в сэмплах от позиции wp
inline float readLinear (const std::vector<float>& b, int mask, int wp, double delay)
{
    const double pos = (double) wp - delay;
    const int i0 = (int) std::floor (pos);
    const float f = (float) (pos - (double) i0);
    const float a = b[(size_t) (i0 & mask)], c = b[(size_t) ((i0 + 1) & mask)];
    return a + (c - a) * f;
}
} // namespace sad
