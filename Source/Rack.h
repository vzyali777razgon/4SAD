#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include "Modules.h"
#include "ModulesFx.h"
#include "ModulesPitch.h"

namespace sad
{
// Рэк: все доступные модули + текущая цепочка (какие модули включены в цепочку и в каком порядке).
// Цепочка хранится в двух буферах: UI пишет в неактивный и переключает индекс,
// аудиопоток читает активный. Без блокировок.
class Rack
{
public:
    static constexpr int kMax = 32;

    Rack()
    {
        // Реестр модулей (индекс = номер в этом списке)
        add<SadNoise>();
        add<SadTune>();
        add<SadPitch>();
        add<SadEQ>();
        add<SadChEQ>();
        add<SadComp>();
        add<SadSat>();
        add<SadDeEss>();
        add<SadDoubler>();
        add<SadDelay>();
        add<SadReverb>();
        add<SadStereo>();
        add<SadFlanger>();
        add<SadChorus>();
        add<SadPhaser>();
        add<SadFlangus>();
        add<SadLimiter>();

        // Цепочка по умолчанию
        setOrderFromString ("noise,tune,eq,comp,sat,deess,doubler,stereo,delay,reverb,limiter");
    }

    int numModules() const noexcept { return (int) modules.size(); }
    Module& getModule (int index) { return *modules[(size_t) index]; }

    //==========================================================================
    // Цепочка
    int chainSize() const noexcept { return chains[(size_t) active.load()].count; }
    int orderAt (int pos) const { return chains[(size_t) active.load()].ids[(size_t) pos]; }

    bool inChain (int moduleIndex) const
    {
        const auto& c = chains[(size_t) active.load()];
        for (int i = 0; i < c.count; ++i)
            if (c.ids[(size_t) i] == moduleIndex)
                return true;
        return false;
    }

    std::vector<int> poolModules() const
    {
        std::vector<int> pool;
        for (int i = 0; i < numModules(); ++i)
            if (! inChain (i))
                pool.push_back (i);
        return pool;
    }

    // Следующие методы вызываются только из потока UI
    void moveModule (int from, int to)
    {
        auto c = chains[(size_t) active.load()];
        if (from == to || from < 0 || to < 0 || from >= c.count || to >= c.count)
            return;

        const int v = c.ids[(size_t) from];
        if (from < to) for (int i = from; i < to; ++i) c.ids[(size_t) i] = c.ids[(size_t) i + 1];
        else           for (int i = from; i > to; --i) c.ids[(size_t) i] = c.ids[(size_t) i - 1];
        c.ids[(size_t) to] = v;
        publish (c);
    }

    void removeFromChain (int pos)
    {
        auto c = chains[(size_t) active.load()];
        if (pos < 0 || pos >= c.count)
            return;

        for (int i = pos; i < c.count - 1; ++i)
            c.ids[(size_t) i] = c.ids[(size_t) i + 1];
        --c.count;
        publish (c);
    }

    void addToChain (int moduleIndex)
    {
        auto c = chains[(size_t) active.load()];
        if (moduleIndex < 0 || moduleIndex >= numModules() || c.count >= kMax || inChain (moduleIndex))
            return;

        modules[(size_t) moduleIndex]->reset();
        c.ids[(size_t) c.count++] = moduleIndex;
        publish (c);
    }

    juce::String getOrderString() const
    {
        juce::StringArray ids;
        for (int pos = 0; pos < chainSize(); ++pos)
            ids.add (modules[(size_t) orderAt (pos)]->getId());
        return ids.joinIntoString (",");
    }

    void setOrderFromString (const juce::String& s)
    {
        Chain c;
        for (auto& id : juce::StringArray::fromTokens (s, ",", ""))
            for (int i = 0; i < numModules(); ++i)
                if (modules[(size_t) i]->getId() == id && c.count < kMax)
                {
                    bool dup = false;
                    for (int k = 0; k < c.count; ++k) dup = dup || c.ids[(size_t) k] == i;
                    if (! dup) c.ids[(size_t) c.count++] = i;
                }
        publish (c);
    }

    //==========================================================================
    void addParameters (Layout& layout)
    {
        for (auto& m : modules)
        {
            m->addParameters (layout);
            layout.add (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { m->getId() + "_on", 1 }, m->getName() + " On", true));
        }
    }

    void attach (Apvts& apvts)
    {
        onFlags.clear();
        for (auto& m : modules)
        {
            m->attach (apvts);
            onFlags.push_back (apvts.getRawParameterValue (m->getId() + "_on"));
        }
    }

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        for (auto& m : modules) m->prepare (spec);
        latency = pitchLatencyFor (spec.sampleRate);
        for (auto& v : compBuf) v.assign ((size_t) juce::jmax (1, latency), 0.f);
        compPos = 0;
        compPrimed = false;
    }

    void reset() { for (auto& m : modules) m->reset(); }

    int getLatency() const noexcept { return latency; }
    void setBpm (double bpm) { for (auto& m : modules) m->setBpm (bpm); }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const auto& c = chains[(size_t) active.load()];
        int activeLatency = 0;
        for (int pos = 0; pos < c.count; ++pos)
        {
            const auto idx = (size_t) c.ids[(size_t) pos];
            if (onFlags[idx]->load() > 0.5f)
            {
                modules[idx]->process (buffer);
                if (modules[idx]->getLatency() > 0) ++activeLatency;
            }
        }

        // Держим общую задержку постоянной: если ни SadTune, ни SadPitch не работают, задерживаем сами
        if (activeLatency > 0 || latency <= 0)
        {
            compPrimed = false;
            return;
        }
        if (! compPrimed)
        {
            for (auto& v : compBuf) std::fill (v.begin(), v.end(), 0.f);
            compPos = 0;
            compPrimed = true;
        }
        const int chs = juce::jmin (buffer.getNumChannels(), 2);
        for (int ch = 0; ch < chs; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            auto& cb = compBuf[(size_t) ch];
            int pp = compPos;
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const float in = d[i];
                d[i] = cb[(size_t) pp];
                cb[(size_t) pp] = in;
                if (++pp >= latency) pp = 0;
            }
        }
        compPos = (compPos + buffer.getNumSamples()) % juce::jmax (1, latency);
    }

private:
    struct Chain
    {
        std::array<int, kMax> ids {};
        int count = 0;
    };

    void publish (const Chain& c)
    {
        const int next = 1 - active.load();
        chains[(size_t) next] = c;
        active.store (next);
    }

    template <typename T, typename... Args>
    void add (Args&&... args) { modules.push_back (std::make_unique<T> (std::forward<Args> (args)...)); }

    std::vector<std::unique_ptr<Module>> modules;
    std::vector<std::atomic<float>*> onFlags;
    std::array<Chain, 2> chains {};
    std::atomic<int> active { 0 };

    int latency = 0, compPos = 0;
    bool compPrimed = false;
    std::array<std::vector<float>, 2> compBuf;
};
} // namespace sad
