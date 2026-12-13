#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <mutex>
#include "Modules.h"
#include "ModulesFx.h"
#include "ModulesPitch.h"

namespace sad
{
// Рэк: все доступные модули + текущая цепочка (какие модули включены в цепочку и в каком порядке).
// Цепочка хранится в трёх буферах: UI публикует новый снимок, аудиопоток
// закрепляет читаемый снимок атомарным индексом и не ждёт UI-блокировок.
class Rack
{
public:
    static constexpr int kMax = 32;

    Rack()
    {
        for (auto& resetRequested : resetRequests)
            resetRequested.store (false, std::memory_order_relaxed);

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
    int chainSize() const
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        return chains[(size_t) active.load (std::memory_order_relaxed)].count;
    }

    int orderAt (int pos) const
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        const auto& c = chains[(size_t) active.load (std::memory_order_relaxed)];
        return pos >= 0 && pos < c.count ? c.ids[(size_t) pos] : -1;
    }

    std::vector<int> orderSnapshot() const
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        const auto& c = chains[(size_t) active.load (std::memory_order_relaxed)];
        std::vector<int> order;
        order.reserve ((size_t) c.count);
        order.insert (order.end(), c.ids.begin(), c.ids.begin() + c.count);
        return order;
    }

    bool inChain (int moduleIndex) const
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        const auto& c = chains[(size_t) active.load (std::memory_order_relaxed)];
        for (int i = 0; i < c.count; ++i)
            if (c.ids[(size_t) i] == moduleIndex)
                return true;
        return false;
    }

    std::vector<int> poolModules() const
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        const auto& c = chains[(size_t) active.load (std::memory_order_relaxed)];
        std::vector<int> pool;
        for (int i = 0; i < numModules(); ++i)
        {
            bool found = false;
            for (int pos = 0; pos < c.count; ++pos)
                found = found || c.ids[(size_t) pos] == i;
            if (! found) pool.push_back (i);
        }
        return pool;
    }

    // Следующие методы вызываются только из потока UI
    void moveModule (int from, int to)
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        auto c = chains[(size_t) active.load (std::memory_order_relaxed)];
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
        const std::lock_guard<std::mutex> lock (chainMutex);
        auto c = chains[(size_t) active.load (std::memory_order_relaxed)];
        if (pos < 0 || pos >= c.count)
            return;

        for (int i = pos; i < c.count - 1; ++i)
            c.ids[(size_t) i] = c.ids[(size_t) i + 1];
        --c.count;
        publish (c);
    }

    void addToChain (int moduleIndex)
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        auto c = chains[(size_t) active.load (std::memory_order_relaxed)];
        if (moduleIndex < 0 || moduleIndex >= numModules() || c.count >= kMax)
            return;

        for (int i = 0; i < c.count; ++i)
            if (c.ids[(size_t) i] == moduleIndex)
                return;

        resetRequests[(size_t) moduleIndex].store (true, std::memory_order_release);
        c.ids[(size_t) c.count++] = moduleIndex;
        publish (c);
    }

    juce::String getOrderString() const
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        const auto& c = chains[(size_t) active.load (std::memory_order_relaxed)];
        juce::StringArray ids;
        for (int pos = 0; pos < c.count; ++pos)
            ids.add (modules[(size_t) c.ids[(size_t) pos]]->getId());
        return ids.joinIntoString (",");
    }

    void setOrderFromString (const juce::String& s)
    {
        const std::lock_guard<std::mutex> lock (chainMutex);
        Chain c;
        for (auto& id : juce::StringArray::fromTokens (s, ",", ""))
            for (int i = 0; i < numModules(); ++i)
                if (modules[(size_t) i]->getId() == id && c.count < kMax)
                {
                    bool dup = false;
                    for (int k = 0; k < c.count; ++k) dup = dup || c.ids[(size_t) k] == i;
                    if (! dup) c.ids[(size_t) c.count++] = i;
                }
        for (int i = 0; i < numModules(); ++i)
            resetRequests[(size_t) i].store (true, std::memory_order_release);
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
        latency = 0;
        for (auto& m : modules)
            latency += juce::jmax (0, m->getLatency());
        for (auto& v : compBuf) v.assign ((size_t) juce::jmax (1, latency), 0.f);
        compPos = 0;
        compPrimed = false;
    }

    void reset()
    {
        for (size_t i = 0; i < modules.size(); ++i)
        {
            modules[i]->reset();
            resetRequests[i].store (false, std::memory_order_relaxed);
        }
        for (auto& v : compBuf) std::fill (v.begin(), v.end(), 0.f);
        compPos = 0;
        compDelay = 0;
        compPrimed = false;
    }

    int getLatency() const noexcept { return latency; }
    void setBpm (double bpm) { for (auto& m : modules) m->setBpm (bpm); }

    void process (juce::AudioBuffer<float>& buffer)
    {
        int chainIndex;
        for (;;)
        {
            chainIndex = active.load (std::memory_order_acquire);
            audioReader.store (chainIndex, std::memory_order_release);
            if (chainIndex == active.load (std::memory_order_acquire))
                break;
            audioReader.store (-1, std::memory_order_release);
        }

        const auto& c = chains[(size_t) chainIndex];
        int activeLatency = 0;
        for (int pos = 0; pos < c.count; ++pos)
        {
            const auto idx = (size_t) c.ids[(size_t) pos];
            if (resetRequests[idx].exchange (false, std::memory_order_acq_rel))
                modules[idx]->reset();
            if (onFlags[idx]->load() > 0.5f)
            {
                modules[idx]->process (buffer);
                activeLatency += juce::jmax (0, modules[idx]->getLatency());
            }
        }
        audioReader.store (-1, std::memory_order_release);

        applyCompensation (buffer, juce::jmax (0, latency - activeLatency));
    }

    void processBypass (juce::AudioBuffer<float>& buffer)
    {
        applyCompensation (buffer, latency);
    }

private:
    void applyCompensation (juce::AudioBuffer<float>& buffer, int delaySamples)
    {
        if (delaySamples <= 0 || latency <= 0)
        {
            compPrimed = false;
            compDelay = 0;
            return;
        }

        if (! compPrimed || compDelay != delaySamples)
        {
            for (auto& v : compBuf) std::fill (v.begin(), v.end(), 0.f);
            compPos = 0;
            compDelay = delaySamples;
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
                if (++pp >= delaySamples) pp = 0;
            }
        }
        compPos = (compPos + buffer.getNumSamples()) % delaySamples;
    }

    struct Chain
    {
        std::array<int, kMax> ids {};
        int count = 0;
    };

    void publish (const Chain& c)
    {
        const int current = active.load (std::memory_order_acquire);
        const int reader = audioReader.load (std::memory_order_acquire);
        int next = 0;
        while (next == current || next == reader)
            ++next;
        chains[(size_t) next] = c;
        active.store (next, std::memory_order_release);
    }

    template <typename T, typename... Args>
    void add (Args&&... args) { modules.push_back (std::make_unique<T> (std::forward<Args> (args)...)); }

    std::vector<std::unique_ptr<Module>> modules;
    std::vector<std::atomic<float>*> onFlags;
    std::array<std::atomic<bool>, kMax> resetRequests;
    std::array<Chain, 3> chains {};
    mutable std::mutex chainMutex;
    std::atomic<int> active { 0 }, audioReader { -1 };

    int latency = 0, compPos = 0, compDelay = 0;
    bool compPrimed = false;
    std::array<std::vector<float>, 2> compBuf;
};
} // namespace sad
