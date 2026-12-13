#include "PitchEngine.h"
#include <cmath>
#include <iostream>

namespace
{
bool detectsFrequency (double sampleRate, float targetHz)
{
    sad::PitchEngine engine;
    engine.prepare (sampleRate);
    engine.setMix (0.f);

    constexpr int blockSize = 256;
    juce::AudioBuffer<float> block (1, blockSize);
    constexpr int blockCount = 60;
    double phase = 0.0;
    float detectedHz = 0.f;
    float confidence = 0.f;

    for (int blockIndex = 0; blockIndex < blockCount; ++blockIndex)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            block.getWritePointer (0)[i] = 0.4f * std::sin ((float) phase);
            phase += 2.0 * juce::MathConstants<double>::pi * targetHz / sampleRate;
        }

        engine.process (block, [&] (float frequency, bool voiced)
        {
            if (voiced)
            {
                detectedHz = frequency;
                confidence = engine.getConfidence();
            }
            return sad::PitchEngine::Target {};
        });
    }

    const float centsError = detectedHz > 0.f ? std::abs (1200.f * std::log2 (detectedHz / targetHz)) : 1.0e6f;
    if (centsError > 35.f || confidence < 0.35f)
    {
        std::cerr << "Pitch detection failed at " << targetHz << " Hz / " << sampleRate
                  << " Hz: detected " << detectedHz << " Hz, confidence " << confidence << '\n';
        return false;
    }
    return true;
}

bool detectsHarmonicVoice (double sampleRate, float fundamentalHz)
{
    sad::PitchEngine engine;
    engine.prepare (sampleRate);
    engine.setMix (0.f);

    constexpr int blockSize = 256, blockCount = 60;
    juce::AudioBuffer<float> block (1, blockSize);
    double phase = 0.0;
    float detectedHz = 0.f;

    for (int blockIndex = 0; blockIndex < blockCount; ++blockIndex)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            const double p = phase;
            block.getWritePointer (0)[i] = 0.1f * std::sin ((float) p)
                                           + 0.28f * std::sin ((float) (2.0 * p))
                                           + 0.36f * std::sin ((float) (3.0 * p))
                                           + 0.16f * std::sin ((float) (4.0 * p));
            phase += 2.0 * juce::MathConstants<double>::pi * fundamentalHz / sampleRate;
        }

        engine.process (block, [&] (float frequency, bool voiced)
        {
            if (voiced)
                detectedHz = frequency;
            return sad::PitchEngine::Target {};
        });
    }

    const float centsError = detectedHz > 0.f
                           ? std::abs (1200.f * std::log2 (detectedHz / fundamentalHz)) : 1.0e6f;
    if (centsError > 35.f)
    {
        std::cerr << "Harmonic voice pitch failed at " << fundamentalHz << " Hz / " << sampleRate
                  << " Hz: detected " << detectedHz << " Hz\n";
        return false;
    }
    return true;
}

bool shiftsFrequency()
{
    constexpr double sampleRate = 48000.0;
    constexpr float inputHz = 220.f;
    constexpr float semitones = 7.f;
    const float expectedHz = inputHz * std::pow (2.f, semitones / 12.f);

    sad::PitchEngine engine;
    engine.prepare (sampleRate);
    engine.setMix (1.f);

    constexpr int blockSize = 256, blockCount = 180;
    juce::AudioBuffer<float> block (1, blockSize);
    std::vector<float> output;
    output.reserve ((size_t) blockSize * blockCount);
    double phase = 0.0;

    for (int blockIndex = 0; blockIndex < blockCount; ++blockIndex)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            block.getWritePointer (0)[i] = 0.4f * std::sin ((float) phase);
            phase += 2.0 * juce::MathConstants<double>::pi * inputHz / sampleRate;
        }

        engine.process (block, [=] (float, bool)
        {
            return sad::PitchEngine::Target { std::pow (2.f, semitones / 12.f), 0.02f };
        });
        for (int i = 0; i < blockSize; ++i)
            output.push_back (block.getReadPointer (0)[i]);
    }

    const int begin = (int) output.size() / 2;
    int crossings = 0;
    for (int i = begin + 1; i < (int) output.size(); ++i)
        if (output[(size_t) (i - 1)] <= 0.f && output[(size_t) i] > 0.f)
            ++crossings;
    const float measuredHz = (float) crossings * (float) sampleRate
                           / (float) ((int) output.size() - begin);
    const float centsError = std::abs (1200.f * std::log2 (measuredHz / expectedHz));
    if (centsError > 60.f)
    {
        std::cerr << "Pitch shift failed: expected " << expectedHz << " Hz, measured "
                  << measuredHz << " Hz\n";
        return false;
    }
    return true;
}
}

int main()
{
    bool passed = true;
    for (const float frequency : { 55.f, 82.4f, 110.f, 220.f, 440.f, 880.f })
        for (const double sampleRate : { 44100.0, 48000.0, 96000.0 })
            passed = detectsFrequency (sampleRate, frequency) && passed;
    for (const float frequency : { 82.4f, 110.f, 220.f })
        for (const double sampleRate : { 44100.0, 96000.0 })
            passed = detectsHarmonicVoice (sampleRate, frequency) && passed;
    passed = shiftsFrequency() && passed;

    if (passed)
        std::cout << "PitchEngine tests passed\n";
    return passed ? 0 : 1;
}
