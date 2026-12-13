#pragma once
#include <vector>
#include "PluginProcessor.h"
#include "Skins.h"
#include "SadLookAndFeel.h"
#include "Widgets.h"

namespace sad::ui
{
struct KnobSpec  { const char* paramId; const char* label; const char* hint; };
struct ComboSpec { const char* paramId; const char* hint; };

inline const std::vector<KnobSpec>& knobsFor (const juce::String& id)
{
    static const std::vector<KnobSpec> none;
    static const std::vector<KnobSpec> noise = {
        { "noise_thresh",  "Thresh",  "Порог: тише этого уровня шум режется" },
        { "noise_reduce",  "Reduce",  "На сколько дБ приглушать шум" },
        { "noise_release", "Release", "Как плавно закрывается шумодав" },
        { "noise_hold",    "Hold",    "Время удержания шумодава открытым после сигнала" } };
    static const std::vector<KnobSpec> tune = {
        { "tune_speed",  "Speed",  "Скорость подтяжки. 0 это робот, больше это естественнее" },
        { "tune_amount", "Amount", "Сила коррекции в процентах" },
        { "tune_ref",    "Ref",    "Эталонный строй: частота ноты ля, по умолчанию 440 Гц" },
        { "tune_humanize", "Human", "Сохраняет лёгкую естественную расстройку голоса" },
        { "tune_vibrato",  "Vibrato", "Сохраняет и контролирует естественный вибрато" } };
    static const std::vector<KnobSpec> pitch = {
        { "pitch_semi", "Pitch", "Сдвиг в полутонах" },
        { "pitch_fine", "Fine",  "Точная подстройка в центах" },
        { "pitch_mix",  "Mix",   "Баланс оригинала и сдвинутого голоса" } };
    static const std::vector<KnobSpec> eq = {
        { "eq_low",     "Low",  "Низ: полка на 120 Гц, плюс или минус 12 дБ" },
        { "eq_mid",     "Mid",  "Середина: усиление или срез на выбранной частоте" },
        { "eq_midfreq", "Freq", "Частота средней полосы" },
        { "eq_high",    "High", "Верх: полка на 8 кГц, добавляет воздух" },
        { "eq_q",       "Q",    "Острота средней полосы: больше значит уже" } };
    static const std::vector<KnobSpec> cheq = {
        { "cheq_hpf",  "HPF",    "Срез низа, убирает гул и бубнёж" },
        { "cheq_lf",   "LF",     "Низ: полка на 100 Гц" },
        { "cheq_lmff", "LMF Hz", "Частота нижней середины" },
        { "cheq_lmf",  "LMF",    "Нижняя середина: плотность или бубнёж" },
        { "cheq_lmfq", "LMF Q",  "Ширина нижней середины" },
        { "cheq_hmff", "HMF Hz", "Частота верхней середины" },
        { "cheq_hmf",  "HMF",    "Верхняя середина: разборчивость и присутствие" },
        { "cheq_hmfq", "HMF Q",  "Ширина верхней середины" },
        { "cheq_hf",   "HF",     "Верх: полка на 8 кГц, воздух" } };
    static const std::vector<KnobSpec> comp = {
        { "comp_thresh",  "Thresh",  "Порог: выше этого уровня начинается сжатие" },
        { "comp_ratio",   "Ratio",   "Степень сжатия сигнала выше порога" },
        { "comp_attack",  "Attack",  "Как быстро компрессор реагирует на громкое" },
        { "comp_release", "Release", "Как быстро компрессор отпускает сигнал" },
        { "comp_makeup",  "Gain",    "Подъём громкости после сжатия" },
        { "comp_mix",     "Mix",     "Параллельная компрессия: смешать с оригиналом" } };
    static const std::vector<KnobSpec> sat = {
        { "sat_drive", "Drive",  "Сколько насыщения добавить" },
        { "sat_tone",  "Tone",   "Яркость после насыщения" },
        { "sat_out",   "Output", "Громкость на выходе модуля" },
        { "sat_mix",   "Mix",    "Баланс чистого и насыщенного сигнала" } };
    static const std::vector<KnobSpec> deess = {
        { "deess_amount", "Amount", "Сила подавления шипящих" },
        { "deess_freq",   "Freq",   "С какой частоты искать шипящие" },
        { "deess_mix",    "Mix",    "Баланс оригинала и обработки" } };
    static const std::vector<KnobSpec> doubler = {
        { "doubler_detune", "Detune", "Расстройка дублей в центах" },
        { "doubler_delay",  "Delay",  "Сдвиг дублей во времени" },
        { "doubler_width",  "Width",  "Насколько дубли разведены по сторонам" },
        { "doubler_mix",    "Mix",    "Громкость дублей" } };
    static const std::vector<KnobSpec> stereo = {
        { "stereo_width",   "Width",    "Ширина стерео. 100 процентов это без изменений" },
        { "stereo_mix",     "Mix",      "Баланс оригинала и обработки" },
        { "stereo_rotate",  "Rotate",   "Смещение стереокартины влево или вправо" },
        { "stereo_sidecut", "Side Cut", "Убирает низ из боковых каналов, низ остаётся по центру" } };
    static const std::vector<KnobSpec> delay = {
        { "delay_time", "Time",    "Время эха. Работает при режиме Free" },
        { "delay_fb",   "Repeats", "Сколько повторов" },
        { "delay_mix",  "Mix",     "Громкость эха" },
        { "delay_lo",   "Lo Cut",  "Срез низа в повторах" },
        { "delay_hi",   "Hi Cut",  "Срез верха в повторах, делает их мягче" } };
    static const std::vector<KnobSpec> reverb = {
        { "reverb_size",  "Size",   "Размер помещения" },
        { "reverb_decay", "Decay",  "Длина хвоста" },
        { "reverb_pre",   "Pre",    "Пауза до начала реверберации" },
        { "reverb_hicut", "Hi Cut", "Срез верха в реверберации" },
        { "reverb_mod",   "Mod",    "Лёгкое движение хвоста, убирает металлический звон" },
        { "reverb_mix",   "Mix",    "Громкость реверберации" } };
    static const std::vector<KnobSpec> flanger = {
        { "flanger_rate",  "Rate",     "Скорость свипа" },
        { "flanger_depth", "Depth",    "Глубина свипа" },
        { "flanger_fb",    "Feedback", "Обратная связь, добавляет металл" },
        { "flanger_mix",   "Mix",      "Громкость эффекта" } };
    static const std::vector<KnobSpec> chorus = {
        { "chorus_rate",  "Rate",  "Скорость модуляции" },
        { "chorus_depth", "Depth", "Глубина модуляции" },
        { "chorus_mix",   "Mix",   "Громкость эффекта" } };
    static const std::vector<KnobSpec> phaser = {
        { "phaser_rate",  "Rate",     "Скорость движения" },
        { "phaser_depth", "Depth",    "Глубина" },
        { "phaser_freq",  "Center",   "Центральная частота эффекта" },
        { "phaser_fb",    "Feedback", "Обратная связь" },
        { "phaser_mix",   "Mix",      "Громкость эффекта" } };
    static const std::vector<KnobSpec> flangus = {
        { "flangus_rate",  "Rate",  "Скорость модуляции" },
        { "flangus_depth", "Depth", "Глубина модуляции" },
        { "flangus_mix",   "Mix",   "Громкость эффекта" } };
    static const std::vector<KnobSpec> lim = {
        { "lim_gain",    "Gain",    "Входной подъём: чем больше, тем громче и плотнее" },
        { "lim_ceiling", "Ceiling", "Потолок: выше этого уровня звук не пройдёт" },
        { "lim_release", "Release", "Скорость возврата лимитера" } };

    if (id == "noise")   return noise;
    if (id == "tune")    return tune;
    if (id == "pitch")   return pitch;
    if (id == "eq")      return eq;
    if (id == "cheq")    return cheq;
    if (id == "comp")    return comp;
    if (id == "sat")     return sat;
    if (id == "deess")   return deess;
    if (id == "doubler") return doubler;
    if (id == "stereo")  return stereo;
    if (id == "delay")   return delay;
    if (id == "reverb")  return reverb;
    if (id == "flanger") return flanger;
    if (id == "chorus")  return chorus;
    if (id == "phaser")  return phaser;
    if (id == "flangus") return flangus;
    if (id == "limiter") return lim;
    return none;
}

inline const std::vector<ComboSpec>& combosFor (const juce::String& id)
{
    static const std::vector<ComboSpec> none;
    static const std::vector<ComboSpec> tune   = { { "tune_key", "Тональность трека" },
                                                   { "tune_scale", "Лад: в какие ноты тянуть голос" } };
    static const std::vector<ComboSpec> comp   = { { "comp_mode", "Характер: Clean чистый, FET быстрый и жёсткий, Opto мягкий" } };
    static const std::vector<ComboSpec> sat    = { { "sat_type", "Тип: Tape мягкий, Tube с чётными гармониками, Solid жёсткий" } };
    static const std::vector<ComboSpec> deess  = { { "deess_mode", "Split режет только верх, Wide приглушает всё" } };
    static const std::vector<ComboSpec> dbl    = { { "doubler_voices", "Сколько дублей" } };
    static const std::vector<ComboSpec> delay  = { { "delay_sync", "Привязка ко времени трека. Free задаёт время в миллисекундах" },
                                                   { "delay_mode", "Stereo: обычное эхо. Ping-Pong: эхо прыгает слева направо" } };
    static const std::vector<ComboSpec> reverb = { { "reverb_type", "Тип помещения" } };

    if (id == "tune")    return tune;
    if (id == "comp")    return comp;
    if (id == "sat")     return sat;
    if (id == "deess")   return deess;
    if (id == "doubler") return dbl;
    if (id == "delay")   return delay;
    if (id == "reverb")  return reverb;
    return none;
}

//==============================================================================
// Живая кривая SadEQ
class EqGraph : public juce::Component, private juce::Timer
{
public:
    explicit EqGraph (juce::AudioProcessorValueTreeState& a)
    {
        pLow  = a.getRawParameterValue ("eq_low");
        pMid  = a.getRawParameterValue ("eq_mid");
        pFreq = a.getRawParameterValue ("eq_midfreq");
        pHigh = a.getRawParameterValue ("eq_high");
        setInterceptsMouseClicks (false, false);
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff796048), r.getX(), r.getY(),
                                                  juce::Colour (0xff3a2413), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 10.f);
        const auto glass = r.reduced (3.f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1c12), glass.getX(), glass.getY(),
                                                  juce::Colour (0xff120d09), glass.getX(), glass.getBottom(), false));
        g.fillRoundedRectangle (glass, 7.f);
        g.setColour (juce::Colour (0xffb48a52).withAlpha (0.58f));
        g.drawRoundedRectangle (glass, 7.f, 1.f);

        g.setColour (juce::Colour (0xff5a4230).withAlpha (0.6f));
        for (int i = 1; i < 4; ++i)
            g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * (float) i / 4.f), r.getX() + 4.f, r.getRight() - 4.f);
        for (float f : { 100.f, 1000.f, 10000.f })
            g.drawVerticalLine ((int) (r.getX() + r.getWidth() * std::log10 (f / 20.f) / 3.f), r.getY() + 4.f, r.getBottom() - 4.f);

        using Coeffs = juce::dsp::IIR::Coefficients<float>;
        const float sr = 48000.f;
        auto lo = Coeffs::makeLowShelf   (sr, 120.f, 0.707f, juce::Decibels::decibelsToGain (pLow->load()));
        auto mi = Coeffs::makePeakFilter (sr, pFreq->load(), 1.0f, juce::Decibels::decibelsToGain (pMid->load()));
        auto hi = Coeffs::makeHighShelf  (sr, 8000.f, 0.707f, juce::Decibels::decibelsToGain (pHigh->load()));

        juce::Path curve;
        for (int i = 0; i <= (int) r.getWidth(); i += 2)
        {
            const double f = 20.0 * std::pow (1000.0, (double) i / (double) r.getWidth());
            const double mag = lo->getMagnitudeForFrequency (f, sr) * mi->getMagnitudeForFrequency (f, sr)
                             * hi->getMagnitudeForFrequency (f, sr);
            const float db = juce::jlimit (-15.f, 15.f, (float) juce::Decibels::gainToDecibels (mag));
            const float y = juce::jmap (db, -15.f, 15.f, r.getBottom() - 6.f, r.getY() + 6.f);
            const float x = r.getX() + (float) i;
            if (i == 0) curve.startNewSubPath (x, y);
            else        curve.lineTo (x, y);
        }
        g.setColour (juce::Colour (0xffff7a3d).withAlpha (0.35f));
        g.strokePath (curve, juce::PathStrokeType (5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xffffa066));
        g.strokePath (curve, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

private:
    void timerCallback() override
    {
        const float a = pLow->load(), b = pMid->load(), c = pFreq->load(), d = pHigh->load();
        if (a != l0 || b != l1 || c != l2 || d != l3)
        {
            l0 = a; l1 = b; l2 = c; l3 = d;
            repaint();
        }
    }

    std::atomic<float>* pLow = nullptr; std::atomic<float>* pMid = nullptr;
    std::atomic<float>* pFreq = nullptr; std::atomic<float>* pHigh = nullptr;
    float l0 = 1e9f, l1 = 1e9f, l2 = 1e9f, l3 = 1e9f;
};

//==============================================================================
// Янтарный LCD с уровнем сжатия SadComp
class GrMeter : public juce::Component, private juce::Timer
{
public:
    GrMeter (std::atomic<float>& source, juce::String titleIn, juce::Colour accentIn, float rangeIn = 20.f)
        : src (source), title (std::move (titleIn)), accent (accentIn), range (rangeIn)
    {
        setInterceptsMouseClicks (false, false);
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        auto bezel = juce::ColourGradient (juce::Colour (0xff55535a), r.getX(), r.getY(),
                                           juce::Colour (0xff101115), r.getRight(), r.getBottom(), false);
        g.setGradientFill (bezel);
        g.fillRoundedRectangle (r, 8.f);
        const auto glass = r.reduced (3.f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff261b0c), glass.getX(), glass.getY(),
                                                 juce::Colour (0xff090a0d), glass.getX(), glass.getBottom(), false));
        g.fillRoundedRectangle (glass, 6.f);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawLine (glass.getX() + 7.f, glass.getY() + 1.f, glass.getRight() - 7.f, glass.getY() + 1.f, 0.8f);

        g.setColour (accent.withAlpha (0.88f));
        g.setFont (studioFont (9.f, true));
        g.drawText (title, r.reduced (8.f, 2.f).withHeight (12.f), juce::Justification::centredLeft);

        const auto bar = r.reduced (8.f, 0.f).withTrimmedTop (r.getHeight() * 0.5f).withTrimmedBottom (6.f);
        g.setColour (juce::Colour (0xff4a3208));
        g.fillRoundedRectangle (bar, 3.f);
        g.setColour (accent);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.f, 1.f, shown / range)), 3.f);

        g.setFont (studioFont (12.f, true));
        g.setColour (accent);
        g.drawText (juce::String (shown, 1), r.reduced (8.f, 2.f).withHeight (14.f), juce::Justification::centredRight);
    }

private:
    void timerCallback() override
    {
        const float v = src.load();
        const float next = shown + (v - shown) * 0.4f;
        if (std::abs (next - shown) > 0.02f) { shown = next; repaint(); }
    }

    std::atomic<float>& src;
    juce::String title;
    juce::Colour accent;
    float range;
    float shown = 0.f;
};

//==============================================================================
// Individual instrument panels for modules without a dedicated analyser.
class SignatureDisplay : public juce::Component, private juce::Timer
{
public:
    SignatureDisplay (juce::String moduleId, juce::AudioProcessorValueTreeState& apvts)
        : id (std::move (moduleId)), accent (juce::Colour (skinFor (id).trim))
    {
        auto bind = [&] (int index, const char* parameter)
        {
            params[(size_t) index] = apvts.getRawParameterValue (parameter);
        };

        if (id == "pitch") { bind (0, "pitch_semi"); bind (1, "pitch_fine"); }
        else if (id == "sat") { bind (0, "sat_drive"); bind (1, "sat_tone"); bind (2, "sat_type"); }
        else if (id == "cheq")
        {
            bind (0, "cheq_lf"); bind (1, "cheq_lmf"); bind (2, "cheq_hmf");
            bind (3, "cheq_hf"); bind (4, "cheq_hpf");
        }
        else if (id == "doubler") { bind (0, "doubler_width"); bind (1, "doubler_voices"); }
        else if (id == "delay") { bind (0, "delay_fb"); bind (1, "delay_sync"); bind (2, "delay_mode"); }
        else if (id == "reverb") { bind (0, "reverb_size"); bind (1, "reverb_decay"); bind (2, "reverb_type"); }
        else if (id == "stereo") bind (0, "stereo_width");
        else if (id == "flanger") { bind (0, "flanger_rate"); bind (1, "flanger_depth"); bind (2, "flanger_fb"); }
        else if (id == "chorus") { bind (0, "chorus_rate"); bind (1, "chorus_depth"); }
        else if (id == "phaser") { bind (0, "phaser_rate"); bind (1, "phaser_depth"); bind (2, "phaser_fb"); }
        else if (id == "flangus") { bind (0, "flangus_rate"); bind (1, "flangus_depth"); }

        setInterceptsMouseClicks (false, false);
        startTimerHz (20);
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r.translated (0.f, 2.f), 9.f);
        g.setGradientFill (juce::ColourGradient (accent.brighter (0.42f), r.getX(), r.getY(),
                                                  accent.darker (1.1f), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 9.f);
        auto screen = r.reduced (3.f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff24272c), screen.getX(), screen.getY(),
                                                  juce::Colour (0xff07090d), screen.getRight(), screen.getBottom(), false));
        g.fillRoundedRectangle (screen, 7.f);
        g.setColour (accent.withAlpha (0.84f));
        g.drawRoundedRectangle (screen, 7.f, 1.f);

        auto glass = screen.withHeight (screen.getHeight() * 0.34f).reduced (2.f, 1.f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.15f), glass.getX(), glass.getY(),
                                                  juce::Colours::white.withAlpha (0.f), glass.getX(), glass.getBottom(), false));
        g.fillRoundedRectangle (glass, 5.f);

        auto plot = screen.reduced (10.f, 8.f).withTrimmedTop (14.f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawHorizontalLine ((int) plot.getCentreY(), plot.getX(), plot.getRight());
        g.drawVerticalLine ((int) plot.getCentreX(), plot.getY(), plot.getBottom());
        g.setColour (accent.withAlpha (0.78f));
        g.setFont (studioFont (8.5f, true));
        g.drawText (caption(), screen.reduced (8.f, 2.f).withHeight (13.f), juce::Justification::centredLeft);

        if (id == "pitch")
            paintPitch (g, plot);
        else if (id == "sat")
            paintTubes (g, plot);
        else if (id == "cheq")
            paintChannelBands (g, plot);
        else if (id == "doubler")
            paintVoices (g, plot);
        else if (id == "delay")
            paintRepeats (g, plot);
        else if (id == "reverb")
            paintTail (g, plot);
        else if (id == "stereo")
            paintWidth (g, plot);
        else
            paintModulation (g, plot);
    }

private:
    float value (int index, float fallback = 0.f) const
    {
        return params[(size_t) index] != nullptr ? params[(size_t) index]->load() : fallback;
    }

    juce::String caption() const
    {
        if (id == "pitch") return "PITCH SHIFTER  /  SEMITONE ENGINE";
        if (id == "sat") return "HARMONIC DRIVE  /  ANALOG STAGE";
        if (id == "cheq") return "CHANNEL TONE  /  FIVE BAND";
        if (id == "doubler") return "VOICE FIELD  /  STEREO DOUBLES";
        if (id == "delay") return "ECHO MATRIX  /  FEEDBACK";
        if (id == "reverb") return "ROOM RESPONSE  /  DECAY";
        if (id == "stereo") return "MID  /  SIDE  /  WIDTH";
        if (id == "flanger") return "JET SWEEP  /  MODULATION";
        if (id == "chorus") return "VOICE MOTION  /  MODULATION";
        if (id == "phaser") return "PHASE ARRAY  /  SWEEP";
        return "COMBINED MODULATOR  /  FLANGUS";
    }

    void paintPitch (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const float semi = value (0), cents = value (1);
        const float centre = r.getCentreX(), y = r.getCentreY();
        for (int i = -6; i <= 6; ++i)
        {
            const float x = centre + r.getWidth() * (float) i / 12.f;
            g.setColour (juce::Colours::white.withAlpha (i == 0 ? 0.48f : 0.16f));
            g.drawLine (x, y - (i == 0 ? 10.f : 4.f), x, y + (i == 0 ? 10.f : 4.f), i == 0 ? 1.4f : 0.8f);
        }
        const float pos = centre + juce::jlimit (-6.f, 6.f, semi + cents / 100.f) * r.getWidth() / 12.f;
        g.setColour (accent.withAlpha (0.24f));
        g.fillEllipse (pos - 10.f, y - 10.f, 20.f, 20.f);
        g.setColour (accent.brighter (0.35f));
        g.fillEllipse (pos - 4.f, y - 4.f, 8.f, 8.f);
        g.setFont (studioFont (12.f, true));
        g.drawText (juce::String (semi, 0) + " st   " + juce::String (cents, 0) + " ct",
                    r.withTrimmedTop (r.getHeight() - 15.f), juce::Justification::centred);
    }

    void paintTubes (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const float drive = juce::jlimit (0.f, 1.f, value (0) / 24.f);
        const float tone = juce::jlimit (0.f, 1.f, value (1) * 0.01f);
        for (int i = 0; i < 2; ++i)
        {
            auto tube = juce::Rectangle<float> (r.getWidth() * 0.23f, r.getHeight() * 0.74f)
                            .withCentre ({ r.getX() + r.getWidth() * (0.35f + 0.3f * (float) i), r.getCentreY() });
            g.setColour (accent.withAlpha (0.12f + drive * 0.18f));
            g.fillRoundedRectangle (tube.expanded (4.f), tube.getWidth() * 0.45f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd9efff).withAlpha (0.45f),
                                                     tube.getX(), tube.getY(),
                                                     juce::Colour (0xff414752).withAlpha (0.55f),
                                                     tube.getRight(), tube.getBottom(), false));
            g.fillRoundedRectangle (tube, tube.getWidth() * 0.45f);
            g.setColour (accent.withAlpha (0.9f));
            g.drawRoundedRectangle (tube, tube.getWidth() * 0.45f, 1.2f);
            const float filamentY = tube.getY() + tube.getHeight() * (0.55f - 0.22f * drive);
            g.setColour (juce::Colour (0xffffa346).interpolatedWith (accent, tone * 0.45f)
                             .withAlpha (0.45f + 0.5f * drive));
            g.drawLine (tube.getX() + 4.f, filamentY, tube.getRight() - 4.f, filamentY, 2.f);
        }
        g.setColour (accent);
        g.setFont (studioFont (9.f, true));
        const char* typeNames[] = { "TAPE", "TUBE", "SOLID" };
        const int type = juce::jlimit (0, 2, (int) value (2));
        g.drawText (typeNames[type], r.withTrimmedTop (r.getHeight() - 13.f), juce::Justification::centred);
    }

    void paintChannelBands (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const float values[5] = { value (4) / 350.f, 0.5f + std::abs (value (0)) / 24.f,
                                  0.5f + std::abs (value (1)) / 24.f,
                                  0.5f + std::abs (value (2)) / 24.f,
                                  0.5f + std::abs (value (3)) / 24.f };
        for (int i = 0; i < 5; ++i)
        {
            const float x = r.getX() + r.getWidth() * (0.13f + 0.18f * (float) i);
            const float h = r.getHeight() * juce::jlimit (0.12f, 0.92f, values[i]);
            auto band = juce::Rectangle<float> (r.getWidth() * 0.09f, h)
                            .withBottom (r.getBottom() - 3.f).withX (x);
            g.setColour (accent.withAlpha (0.16f));
            g.fillRoundedRectangle (band.expanded (2.f), 2.f);
            g.setColour (accent.withAlpha (0.8f));
            g.fillRoundedRectangle (band, 2.f);
        }
    }

    void paintVoices (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const float width = juce::jlimit (0.f, 1.f, value (0) * 0.01f);
        const int voices = value (1) > 0.5f ? 4 : 2;
        g.setColour (juce::Colours::white.withAlpha (0.2f));
        g.drawVerticalLine ((int) r.getCentreX(), r.getY() + 2.f, r.getBottom() - 2.f);
        for (int i = 0; i < voices; ++i)
        {
            const float side = i % 2 == 0 ? -1.f : 1.f;
            const float lane = voices == 2 ? 0.f : (i < 2 ? -0.22f : 0.22f);
            const float x = r.getCentreX() + side * r.getWidth() * (0.12f + 0.32f * width);
            const float y = r.getCentreY() + lane * r.getHeight();
            g.setColour (accent.withAlpha (0.18f));
            g.fillEllipse (x - 11.f, y - 11.f, 22.f, 22.f);
            g.setColour (accent.brighter (0.2f));
            g.fillEllipse (x - 4.f, y - 4.f, 8.f, 8.f);
            g.setColour (accent.withAlpha (0.42f));
            g.drawLine (r.getCentreX(), r.getCentreY(), x, y, 1.f);
        }
    }

    void paintRepeats (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const float feedback = juce::jlimit (0.f, 0.95f, value (0) * 0.01f);
        for (int i = 0; i < 7; ++i)
        {
            const float x = r.getX() + r.getWidth() * (0.08f + (float) i * 0.135f);
            const float h = r.getHeight() * (i == 0 ? 0.88f : std::pow (feedback, (float) i));
            auto tap = juce::Rectangle<float> (r.getWidth() * 0.075f, juce::jmax (3.f, h))
                           .withCentre ({ x, r.getCentreY() });
            g.setColour (accent.withAlpha (i == 0 ? 0.9f : 0.22f + 0.55f * (1.f - (float) i / 7.f)));
            g.fillRoundedRectangle (tap, 2.f);
            if (i < 6)
            {
                g.setColour (accent.withAlpha (0.2f));
                g.drawLine (tap.getRight() + 2.f, r.getCentreY(), tap.getRight() + 7.f, r.getCentreY(), 1.f);
            }
        }
        static const char* syncNames[] = { "FREE", "1/2", "1/4", "1/8", "1/16", "1/4D", "1/8D", "1/8T" };
        const int sync = juce::jlimit (0, 7, (int) value (1));
        g.setColour (accent.withAlpha (0.85f));
        const juce::String mode = value (2) > 0.5f ? "PING-PONG" : "STEREO";
        g.drawText (juce::String (syncNames[sync]) + "  /  " + mode,
                    r.withTrimmedTop (r.getHeight() - 13.f), juce::Justification::centred);
    }

    void paintTail (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const float decay = juce::jmap (juce::jlimit (0.f, 100.f, value (1, 50.f)), 0.f, 100.f, 0.5f, 8.f);
        const float size = juce::jlimit (0.f, 1.f, value (0) * 0.01f);
        juce::Path tail;
        for (int i = 0; i <= 64; ++i)
        {
            const float t = (float) i / 64.f;
            const float x = r.getX() + t * r.getWidth();
            const float envelope = std::exp (-t * (1.2f + 7.f / decay));
            const float wave = std::sin (t * (18.f + 28.f * size) + phase) * envelope * r.getHeight() * 0.42f;
            const float y = r.getCentreY() - wave;
            if (i == 0) tail.startNewSubPath (x, y);
            else        tail.lineTo (x, y);
        }
        g.setColour (accent.withAlpha (0.18f));
        g.strokePath (tail, juce::PathStrokeType (4.f));
        g.setColour (accent);
        g.strokePath (tail, juce::PathStrokeType (1.5f));
        static const char* roomNames[] = { "ROOM", "PLATE", "CHAMBER", "HALL" };
        const int room = juce::jlimit (0, 3, (int) value (2));
        g.setFont (studioFont (8.f, true));
        g.setColour (accent.withAlpha (0.7f));
        g.drawText (roomNames[room], r.withTrimmedTop (r.getHeight() - 12.f), juce::Justification::centredRight);
    }

    void paintWidth (juce::Graphics& g, juce::Rectangle<float> r)
    {
        auto ellipse = juce::Rectangle<float> (r.getWidth() * 0.66f, r.getHeight() * 0.86f)
                           .withCentre (r.getCentre());
        g.setColour (accent.withAlpha (0.16f));
        g.fillEllipse (ellipse);
        g.setColour (accent.withAlpha (0.8f));
        g.drawEllipse (ellipse, 1.2f);
        const float width = juce::jlimit (0.f, 2.f, value (0) * 0.01f);
        const float half = ellipse.getWidth() * 0.5f * width;
        juce::Path stereoField;
        stereoField.startNewSubPath (r.getCentreX(), r.getY());
        stereoField.cubicTo (r.getCentreX() + half, r.getY() + r.getHeight() * 0.2f,
                             r.getCentreX() + half, r.getY() + r.getHeight() * 0.8f,
                             r.getCentreX(), r.getBottom());
        stereoField.cubicTo (r.getCentreX() - half, r.getY() + r.getHeight() * 0.8f,
                             r.getCentreX() - half, r.getY() + r.getHeight() * 0.2f,
                             r.getCentreX(), r.getY());
        g.setColour (accent.withAlpha (0.34f));
        g.fillPath (stereoField);
        g.setColour (accent);
        g.strokePath (stereoField, juce::PathStrokeType (1.5f));
    }

    void paintModulation (juce::Graphics& g, juce::Rectangle<float> r)
    {
        const float depth = juce::jlimit (0.f, 1.f, value (1) * 0.01f);
        const float rate = juce::jlimit (0.05f, 12.f, value (0, 1.f));
        juce::Path wave;
        for (int i = 0; i <= 80; ++i)
        {
            const float t = (float) i / 80.f;
            const float x = r.getX() + t * r.getWidth();
            float v = std::sin (t * juce::MathConstants<float>::twoPi * (id == "phaser" ? 1.5f : 1.f) + phase);
            if (id == "flangus")
                v = 0.68f * v + 0.32f * std::sin (t * juce::MathConstants<float>::twoPi * 2.f + phase * 1.4f);
            const float y = r.getCentreY() - v * r.getHeight() * 0.46f * depth;
            if (i == 0) wave.startNewSubPath (x, y);
            else        wave.lineTo (x, y);
        }
        g.setColour (accent.withAlpha (0.18f));
        g.strokePath (wave, juce::PathStrokeType (5.f));
        g.setColour (accent.brighter (0.2f));
        g.strokePath (wave, juce::PathStrokeType (1.8f));
        g.setFont (studioFont (9.f, true));
        g.setColour (accent.withAlpha (0.75f));
        g.drawText (juce::String (rate, 2) + " Hz", r.withTrimmedTop (r.getHeight() - 13.f),
                    juce::Justification::centredRight);
    }

    void timerCallback() override
    {
        phase = std::fmod (phase + 0.07f, juce::MathConstants<float>::twoPi);
        repaint();
    }

    juce::String id;
    juce::Colour accent;
    std::array<Param, 5> params {};
    float phase = 0.f;
};

//==============================================================================
// Экран SadTune: текущая нота и в какую тянем
class NoteDisplay : public juce::Component, private juce::Timer
{
public:
    explicit NoteDisplay (SadTune& t) : tune (t)
    {
        setInterceptsMouseClicks (false, false);
        startTimerHz (20);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff65548f), r.getX(), r.getY(),
                                                  juce::Colour (0xff171326), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 8.f);
        auto glass = r.reduced (3.f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff171421), glass.getX(), glass.getY(),
                                                  juce::Colour (0xff09080e), glass.getRight(), glass.getBottom(), false));
        g.fillRoundedRectangle (glass, 6.f);
        g.setColour (juce::Colour (0xffb794ff).withAlpha (0.58f));
        g.drawRoundedRectangle (glass, 6.f, 1.f);
        auto reflection = glass.withHeight (glass.getHeight() * 0.3f).reduced (2.f, 1.f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.13f), reflection.getX(), reflection.getY(),
                                                  juce::Colours::white.withAlpha (0.f), reflection.getX(), reflection.getBottom(), false));
        g.fillRoundedRectangle (reflection, 4.f);

        g.setColour (juce::Colour (0xffd9ceff));
        if (midi <= 0.f)
        {
            g.setFont (studioFont (22.f, true));
            g.drawText ("LISTENING", r.withTrimmedBottom (14.f), juce::Justification::centred);
            drawScale (g, r);
            return;
        }

        auto text = r.withTrimmedBottom (17.f).reduced (10.f, 0.f);
        auto noteArea = text.removeFromLeft (text.getWidth() * 0.43f);
        g.setFont (studioFont (30.f, true));
        g.drawText (noteName (juce::roundToInt (midi)), noteArea, juce::Justification::centredLeft);

        g.setFont (studioFont (13.f, true));
        g.drawText ("TARGET  " + noteName (target), text.removeFromTop (18.f), juce::Justification::centredLeft);
        g.setFont (studioFont (10.f, true));
        g.setColour (juce::Colour (0xffaeb2c2));
        g.drawText (juce::String (correction, 0) + " ct  /  "
                    + juce::String (juce::roundToInt (confidence * 100.f)) + "% LOCK",
                    text, juce::Justification::centredLeft);

        drawScale (g, r);
        g.setColour (confidence > 0.7f ? juce::Colour (0xff66e9a6) :
                      confidence > 0.35f ? juce::Colour (0xfff0c46a) : juce::Colour (0xffcc4d67));
        g.drawRoundedRectangle (r.reduced (0.5f), 8.f, 1.5f);
    }

private:
    void drawScale (juce::Graphics& g, juce::Rectangle<float> r) const
    {
        auto meter = r.withTrimmedTop (r.getHeight() - 13.f).reduced (10.f, 2.f);
        g.setColour (juce::Colour (0xff24232d));
        g.fillRoundedRectangle (meter, 3.f);
        const float zeroX = meter.getCentreX();
        for (int i = -2; i <= 2; ++i)
        {
            const float x = zeroX + meter.getWidth() * (float) i * 0.25f;
            g.setColour (juce::Colours::white.withAlpha (i == 0 ? 0.65f : 0.2f));
            g.drawVerticalLine ((int) x, meter.getY() + 1.f, meter.getBottom() - 1.f);
        }
        const float position = zeroX + juce::jlimit (-50.f, 50.f, correction) * meter.getWidth() / 100.f;
        g.setColour (juce::Colour (0xffb794ff).withAlpha (0.25f));
        g.fillEllipse (position - 6.f, meter.getY() - 3.f, 12.f, meter.getHeight() + 6.f);
        g.setColour (juce::Colour (0xffe6dcff));
        g.fillRoundedRectangle (position - 1.5f, meter.getY() - 2.f, 3.f, meter.getHeight() + 4.f, 1.5f);
    }

    static juce::String noteName (int n)
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        if (n < 0) return "-";
        return juce::String (names[n % 12]) + juce::String (n / 12 - 1);
    }

    void timerCallback() override
    {
        const float m = tune.uiMidi.load();
        const int t = tune.uiTarget.load();
        const float c = tune.uiConfidence.load();
        const float ct = tune.uiCents.load();
        if (m != midi || t != target || c != confidence || ct != correction)
        {
            midi = m;
            target = t;
            confidence = c;
            correction = ct;
            repaint();
        }
    }

    SadTune& tune;
    float midi = 0.f;
    int target = -1;
    float confidence = 0.f, correction = 0.f;
};

//==============================================================================
// Подсветка клавиатуры SadTune: точки показывают ноты лада, золотая заливка это нота, в которую тянем
class PianoOverlay : public juce::Component, private juce::Timer
{
public:
    PianoOverlay (SadTune& t, juce::AudioProcessorValueTreeState& a) : tune (t)
    {
        pKey = a.getRawParameterValue ("tune_key");
        pScale = a.getRawParameterValue ("tune_scale");
        setInterceptsMouseClicks (false, false);
        startTimerHz (20);
    }

    void paint (juce::Graphics& g) override
    {
        const int key = (int) pKey->load();
        const int mask = scaleMask ((int) pScale->load());
        const int target = tune.uiTarget.load();
        const int targetPc = target >= 0 ? target % 12 : -1;
        auto allowed = [&] (int pc) { return ((mask >> (((pc - key) % 12 + 12) % 12)) & 1) != 0; };

        static const int whitePc[8] = { 0, 2, 4, 5, 7, 9, 11, 0 };
        const float w = (float) getWidth(), h = (float) getHeight(), kw = w / 8.f;

        for (int i = 0; i < 8; ++i)
        {
            const auto k = juce::Rectangle<float> ((float) i * kw, 0.f, kw, h).reduced (1.f, 0.f);
            if (targetPc == whitePc[i])
            {
                g.setColour (juce::Colour (0xfff0c46a).withAlpha (0.55f));
                g.fillRoundedRectangle (k, 3.f);
            }
            if (allowed (whitePc[i]))
            {
                g.setColour (juce::Colour (0xffc98a1a));
                g.fillEllipse (k.getCentreX() - 3.f, h - 11.f, 6.f, 6.f);
            }
        }
        for (int i = 0; i < 7; ++i)
        {
            if (i % 7 == 2 || i % 7 == 6) continue;
            const int pc = (whitePc[i] + 1) % 12;
            const juce::Rectangle<float> k ((float) (i + 1) * kw - kw * 0.3f, 0.f, kw * 0.6f, h * 0.6f);
            if (targetPc == pc)
            {
                g.setColour (juce::Colour (0xfff0c46a).withAlpha (0.85f));
                g.fillRoundedRectangle (k, 2.f);
            }
            if (allowed (pc))
            {
                g.setColour (juce::Colour (0xfff0c46a));
                g.fillEllipse (k.getCentreX() - 2.5f, k.getBottom() - 10.f, 5.f, 5.f);
            }
        }
    }

private:
    void timerCallback() override
    {
        const int key = (int) pKey->load(), sc = (int) pScale->load(), t = tune.uiTarget.load();
        if (key != lk || sc != ls || t != lt) { lk = key; ls = sc; lt = t; repaint(); }
    }

    SadTune& tune;
    Param pKey = nullptr, pScale = nullptr;
    int lk = -1, ls = -1, lt = -2;
};

//==============================================================================
class ModuleView : public juce::Component
{
public:
    ModuleView (SadAudioProcessor& proc, int moduleIndexIn, SadLookAndFeel& lafIn)
        : moduleIndex (moduleIndexIn),
          mod (proc.rack.getModule (moduleIndexIn)),
          skin (skinFor (mod.getId())),
          laf (lafIn),
          led (RoundIconButton::Icon::Led)
    {
        setHelpText (tr8 (skin.hint));

        addAndMakeVisible (led);
        led.setClickingTogglesState (true);
        led.setHelpText (tr8 ("Включить или выключить модуль"));
        ledAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, mod.getId() + "_on", led);

        for (const auto& cs : combosFor (mod.getId()))
        {
            auto* ci = combos.add (new ComboItem());
            if (auto* pc = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (cs.paramId)))
                ci->box.addItemList (pc->choices, 1);
            ci->box.setLookAndFeel (&laf);
            ci->box.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xd0101012));
            ci->box.setColour (juce::ComboBox::textColourId, juce::Colours::white);
            ci->box.setColour (juce::ComboBox::outlineColourId, juce::Colours::white.withAlpha (0.3f));
            ci->box.setColour (juce::ComboBox::arrowColourId, juce::Colours::white);
            ci->box.setHelpText (tr8 (cs.hint));
            addAndMakeVisible (ci->box);
            ci->att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, cs.paramId, ci->box);
        }

        for (const auto& ks : knobsFor (mod.getId()))
        {
            auto* k = knobs.add (new Knob());
            k->label = ks.label;
            auto& s = k->slider;
            s.setName (ks.paramId);
            s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
            s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s.setLookAndFeel (&laf);
            s.setColour (juce::Slider::rotarySliderFillColourId,    juce::Colour (skin.knob));
            s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (skin.titleFill));
            s.setColour (juce::Slider::thumbColourId,               juce::Colours::white);
            s.setScrollWheelEnabled (false);
            s.setPopupDisplayEnabled (true, true, nullptr);
            s.setHelpText (tr8 (ks.hint));
            addAndMakeVisible (s);
            k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ks.paramId, s);
        }

        if (mod.getId() == "eq")
        {
            topWidget = std::make_unique<EqGraph> (proc.apvts);
            topH = 100;
        }
        else if (auto* comp = dynamic_cast<SadComp*> (&mod))
        {
            topWidget = std::make_unique<GrMeter> (comp->grMeter, "GAIN REDUCTION", juce::Colour (0xffffa31a));
            topH = 62;
        }
        else if (auto* tune = dynamic_cast<SadTune*> (&mod))
        {
            topWidget = std::make_unique<NoteDisplay> (*tune);
            topH = 78;
            piano = std::make_unique<PianoOverlay> (*tune, proc.apvts);
            addAndMakeVisible (*piano);
        }
        else if (auto* noise = dynamic_cast<SadNoise*> (&mod))
        {
            topWidget = std::make_unique<GrMeter> (noise->uiReductionDb, "GATE ATTENUATION", juce::Colour (0xffb7bec8), 40.f);
            topH = 58;
        }
        else if (auto* deess = dynamic_cast<SadDeEss*> (&mod))
        {
            topWidget = std::make_unique<GrMeter> (deess->uiReductionDb, "SIBILANCE REDUCTION", juce::Colour (0xffe6bd77), 24.f);
            topH = 58;
        }
        else if (auto* limiter = dynamic_cast<SadLimiter*> (&mod))
        {
            topWidget = std::make_unique<GrMeter> (limiter->uiReductionDb, "LIMITING", juce::Colour (0xffa4aa91), 24.f);
            topH = 58;
        }
        else
        {
            topWidget = std::make_unique<SignatureDisplay> (mod.getId(), proc.apvts);
            topH = 84;
        }
        if (topWidget != nullptr)
            addAndMakeVisible (*topWidget);
    }

    ~ModuleView() override
    {
        for (auto* k : knobs) k->slider.setLookAndFeel (nullptr);
        for (auto* c : combos) c->box.setLookAndFeel (nullptr);
    }

    int getModuleIndex() const noexcept { return moduleIndex; }
    const Skin& getSkin() const noexcept { return skin; }
    void setRestingY (int y) { restingY = y; }
    void setSelected (bool s) { if (selected != s) { selected = s; repaint(); } }

    std::function<void (ModuleView*)> onSelect, onDropped;

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const auto r = bounds.reduced (10.f);
        const auto& rendered = renderedModuleImage (mod.getId());
        const bool hasRenderedAsset = rendered.isValid();
        if (hasRenderedAsset)
            g.drawImageWithin (rendered, bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                               juce::RectanglePlacement::stretchToFit);
        else
        {
            paintPedalBody (g, r, skin);
            const auto fastenerMetal = juce::Colour (skin.trim).withSaturation (0.18f);
            paintFastener (g, { r.getX() + 12.f, r.getY() + 62.f }, 7.f, fastenerMetal);
            paintFastener (g, { r.getRight() - 12.f, r.getY() + 62.f }, 7.f, fastenerMetal);
        }

        auto titlePlate = juce::Rectangle<float> (r.getX() + 34.f, r.getY() + 8.f, r.getWidth() - 46.f, 43.f);
        if (! hasRenderedAsset)
        {
            g.setColour (juce::Colours::black.withAlpha (0.42f));
            g.fillRoundedRectangle (titlePlate.translated (0.f, 2.f), 8.f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (skin.bottom).brighter (0.22f),
                                                      titlePlate.getX(), titlePlate.getY(),
                                                      juce::Colour (skin.bottom).darker (0.5f),
                                                      titlePlate.getX(), titlePlate.getBottom(), false));
            g.fillRoundedRectangle (titlePlate, 8.f);
            g.setColour (juce::Colour (skin.trim).withAlpha (0.68f));
            g.drawRoundedRectangle (titlePlate, 8.f, 1.f);
            g.setColour (juce::Colours::white.withAlpha (0.24f));
            g.drawLine (titlePlate.getX() + 9.f, titlePlate.getY() + 1.f,
                        titlePlate.getRight() - 9.f, titlePlate.getY() + 1.f, 0.8f);
        }
        if (hasRenderedAsset)
            titlePlate.translate (0.f, 10.f);
        drawChunkyText (g, tr8 (skin.title), titlePlate.reduced (3.f, 0.f), 34.f,
                        juce::Colour (skin.titleFill), juce::Colour (skin.titleOutline));
        g.setColour (juce::Colour (skin.label).withAlpha (0.72f));
        g.setFont (studioFont (7.5f, true));
        g.drawText ("4SAD  /  " + juce::String (skin.id).toUpperCase() + "  MODULE",
                    r.getX() + 37.f, r.getY() + 52.f + (hasRenderedAsset ? 10.f : 0.f),
                    r.getWidth() - 62.f, 11.f,
                    juce::Justification::centredLeft);

        g.setColour (juce::Colour (skin.label));
        g.setFont (studioFont (11.5f, true));
        for (size_t i = 0; i < labelRects.size() && i < (size_t) knobs.size(); ++i)
        {
            g.setColour (juce::Colour (skin.label).withAlpha (0.82f));
            g.setFont (studioFont (10.f, true));
            g.drawText (knobs[(int) i]->label.toUpperCase(), labelRects[i], juce::Justification::centred);

            g.setColour (juce::Colour (skin.titleFill));
            g.setFont (studioFont (10.f, true));
            g.drawText (knobs[(int) i]->slider.getTextFromValue (knobs[(int) i]->slider.getValue()),
                        valueRects[i], juce::Justification::centred);
        }

        if (selected)
        {
            g.setColour (juce::Colours::white.withAlpha (0.85f));
            g.drawRoundedRectangle (r.expanded (3.f), 29.f, 2.f);
        }
    }

    void resized() override
    {
        const auto r = getLocalBounds().reduced (10);
        const auto& rendered = renderedModuleImage (mod.getId());
        const bool hasRenderedAsset = rendered.isValid();
        led.setBounds (r.getX() + (hasRenderedAsset ? 17 : 12),
                       r.getY() + (hasRenderedAsset ? 26 : 14), 18, 18);

        auto body = r.withTrimmedTop (70).reduced (12, 0);
        const bool hasPiano = skin.pattern == Pattern::Piano;
        body.removeFromBottom (hasPiano ? (int) ((float) r.getHeight() * 0.24f) + 6 : 16);

        if (piano != nullptr)   // та же геометрия, что и у нарисованной клавиатуры в Skins.h
        {
            const auto rf = r.toFloat();
            piano->setBounds (rf.withTrimmedTop (rf.getHeight() * 0.76f).reduced (12.f, 10.f).toNearestInt());
        }

        if (topWidget != nullptr)
        {
            auto panelBounds = body.removeFromTop (topH);
            body.removeFromTop (6);
            if (hasRenderedAsset)
                panelBounds.translate (0, 52 - topH / 2);
            topWidget->setBounds (panelBounds);
        }

        if (! combos.isEmpty())
        {
            auto row = body.removeFromTop (24);
            const int w = row.getWidth() / combos.size();
            for (auto* c : combos)
                c->box.setBounds (row.removeFromLeft (w).reduced (2, 0));
            body.removeFromTop (6);
        }

        labelRects.clear();
        valueRects.clear();
        const int n = knobs.size();
        if (n == 0) return;

        const bool wideRow = (mod.getId() == "eq");
        const int cols = (n <= 3) ? n : (n == 4 ? (wideRow ? 4 : 2) : 3);
        const int rows = (n + cols - 1) / cols;
        const int cellW = body.getWidth() / cols;
        const int cellH = juce::jmin (88, body.getHeight() / rows);
        const int y0 = body.getY() + (body.getHeight() - cellH * rows) / 2;

        for (int i = 0; i < n; ++i)
        {
            const int cx = i % cols, cy = i / cols;
            const int inRow = (cy == rows - 1) ? n - cy * cols : cols;
            const int rowOffset = (cols - inRow) * cellW / 2;
            const juce::Rectangle<int> cell (body.getX() + rowOffset + cx * cellW, y0 + cy * cellH, cellW, cellH);

            const int d = juce::jmax (24, juce::jmin (cellW - 8, cellH - 30, 56));
            const auto knobR = juce::Rectangle<int> (d, d).withCentre ({ cell.getCentreX(), cell.getY() + d / 2 + 2 });
            knobs[i]->slider.setBounds (knobR);
            labelRects.push_back ({ cell.getX(), knobR.getBottom() + 1, cell.getWidth(), 12 });
            valueRects.push_back ({ cell.getX(), knobR.getBottom() + 13, cell.getWidth(), 12 });
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (onSelect) onSelect (this);
        toFront (false);
        dragger.startDraggingComponent (this, e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        dragger.dragComponent (this, e, nullptr);
        setTopLeftPosition (getX(), restingY);
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (onDropped) onDropped (this);
    }

private:
    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::String label;
    };

    struct ComboItem
    {
        juce::ComboBox box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
    };

    int moduleIndex;
    sad::Module& mod;
    const Skin& skin;
    SadLookAndFeel& laf;

    RoundIconButton led;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ledAtt;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<ComboItem> combos;
    std::vector<juce::Rectangle<int>> labelRects, valueRects;
    std::unique_ptr<juce::Component> topWidget;
    std::unique_ptr<juce::Component> piano;
    int topH = 0;
    juce::ComponentDragger dragger;
    int restingY = 0;
    bool selected = false;
};
} // namespace sad::ui
